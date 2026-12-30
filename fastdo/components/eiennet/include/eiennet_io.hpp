#ifndef __EIENNET_IO_HPP__
#define __EIENNET_IO_HPP__

namespace eiennet
{
namespace async
{
    class Socket;
    class Timer;
    typedef winux::SharedPointer<Socket> SocketSharedPtr;
    typedef winux::SharedPointer<Timer> TimerSharedPtr;
} // namespace async

} // namespace eiennet

/** \brief IO模型 */
namespace io
{
using eiennet::async::SocketSharedPtr;
using eiennet::async::TimerSharedPtr;

/** \brief IO类型 */
enum IoType
{
    ioNone, //!< 无IO场景
    ioAccept, //!< 接受场景
    ioConnect, //!< 连接场景
    ioRecv, //!< 接收场景
    ioSend, //!< 发送场景
    ioRecvFrom, //!< 接收从场景
    ioSendTo, //!< 发送到场景
    ioTimer //!< 定时器场景
};

/** \brief IO状态 */
enum IoState
{
    statePrePost, //!< 投递前状态
    stateNormal, //!< 正常状态
    stateCancel, //!< 取消状态
    stateError, //!< 错误状态
    stateFinish, //!< 完成状态
};

/** \brief 取消类型 */
enum CancelType
{
    cancelUnknown, //!< 未知取消
    cancelProactive, //!< 主动取消
    cancelTimeout, //!< 超时取消
    cancelRemove, //!< 移除取消
};

/** \brief IO模型 */
enum IoModel
{
    modelAuto, //!< 自动。Windows平台优先使用IOCP，Linux平台优先使用epoll，如果系统不支持则退回到select。
    modelEpoll, //!< epoll模型
    modelIocp, //!< IOCP模型
    modelPoll, //!< poll模型
    modelSelect, //!< select模型
};

/** \brief IO场景基类（提供引用计数功能） */
struct IoCtx
{
    IoType type; //!< IO类型
    IoState state; //!< IO状态
    CancelType cancelType; //!< 取消类型
    winux::uint64 startTime; //!< 请求开启的时间
    winux::uint64 timeoutMs; //!< 超时时间

protected:
    IoCtx() : type(ioNone), state(statePrePost), cancelType(cancelUnknown), startTime( winux::GetUtcTimeMs() ), timeoutMs(-1), _uses(1) { }
    virtual ~IoCtx() { }

public:
    /** \brief 增加引用计数 */
    void incRef()
    {
        _uses.fetch_add( 1, std::memory_order_acq_rel );
    }

    /** \brief 减少引用计数。当引用计数为0时销毁资源 */
    void decRef()
    {
        if ( _uses.fetch_sub( 1, std::memory_order_acq_rel ) == 1 )
        {
            std::atomic_thread_fence(std::memory_order_acquire);
            delete this;
        }
    }

    /** \brief 改变IO状态 */
    virtual bool changeState( IoState state )
    {
        this->state = state;
        return true;
    }

    /** \brief 取消 */
    virtual bool cancel( CancelType cancelType )
    {
        this->cancelType = cancelType;
        return true;
    }

    /** \brief 实际开启这个IoCtx
     *
     *  IOCP里为实际投递；select里ioConnect为实际connect()；ioTimer为实际timer.set() */
    virtual bool startup()
    {
        return false;
    }

private:
    std::atomic<long> _uses; // 引用计数
};

struct IoTimerCtx;
/** \brief 套接字IO场景 */
struct IoSocketCtx : virtual IoCtx
{
    SocketSharedPtr sock; //!< 异步套接字
    IoTimerCtx * timerCtx;  //!< 超时场景

protected:
    IoSocketCtx() : timerCtx(nullptr) { }
    virtual ~IoSocketCtx() { }
};

/** \brief 接受场景接口 */
struct IoAcceptCtx : IoSocketCtx
{
    using OkFn = std::function< bool ( SocketSharedPtr servSock, SocketSharedPtr clientSock, eiennet::ip::EndPoint const & ep ) >;
    using TimeoutFn = std::function< bool ( SocketSharedPtr servSock, IoAcceptCtx * ctx ) >;

    OkFn cbOk; //!< 成功回调函数
    TimeoutFn cbTimeout; //!< 超时回调函数

    eiennet::ip::EndPoint clientEp; //!< 客户连接IP地址

protected:
    IoAcceptCtx()
    {
        this->type = ioAccept;
    }
    virtual ~IoAcceptCtx() { }
};

/** \brief 连接场景接口 */
struct IoConnectCtx : IoSocketCtx
{
    using OkFn = std::function< void ( SocketSharedPtr sock, winux::uint64 costTimeMs ) >;
    using TimeoutFn = std::function< void ( SocketSharedPtr sock, IoConnectCtx * ctx ) >;

    OkFn cbOk; //!< 成功回调函数
    TimeoutFn cbTimeout; //!< 超时回调函数

    winux::SimplePointer<eiennet::EndPoint> ep; //!< 连接的EP
    winux::uint64 costTimeMs; //!< 总花费时间

protected:
    IoConnectCtx() : costTimeMs(0)
    {
        this->type = ioConnect;
    }
    virtual ~IoConnectCtx() { }
};

/** \brief 数据接收场景接口 */
struct IoRecvCtx : IoSocketCtx
{
    using OkFn = std::function< void ( SocketSharedPtr sock, winux::Buffer & data ) >;
    using FailFn = std::function< void ( SocketSharedPtr sock, IoRecvCtx * ctx ) >;
    using TimeoutFn = std::function< void ( SocketSharedPtr sock, IoRecvCtx * ctx ) >;

    OkFn cbOk; //!< 成功回调函数
    FailFn cbFail; //!< 失败回调函数
    TimeoutFn cbTimeout; //!< 超时回调函数

    size_t hadBytes;        //!< 已接收数据量
    size_t targetBytes;     //!< 目标数据量
    winux::GrowBuffer data; //!< 已接收的数据
    bool cnnAvail; //!< 连接是否有效
    bool discard; //!< 丢弃数据不接收

protected:
    IoRecvCtx() : hadBytes(0), targetBytes(0), cnnAvail(true), discard(false)
    {
        this->type = ioRecv;
    }
    virtual ~IoRecvCtx() { }
};

/** \brief 数据发送场景接口 */
struct IoSendCtx : IoSocketCtx
{
    using OkFn = std::function< void ( SocketSharedPtr sock, winux::Buffer & data, size_t hadBytes, winux::uint64 costTimeMs ) >;
    using FailFn = std::function< void ( SocketSharedPtr sock, IoSendCtx * ctx ) >;
    using TimeoutFn = std::function< void ( SocketSharedPtr sock, IoSendCtx * ctx ) >;

    OkFn cbOk; //!< 成功回调函数
    FailFn cbFail; //!< 失败回调函数
    TimeoutFn cbTimeout; //!< 超时回调函数

    size_t hadBytes;    //!< 已发送数据量
    winux::uint64 costTimeMs; //!< 总花费时间
    winux::Buffer data; //!< 待发送的数据
    bool sendOk; //!< 连接是否有效

protected:
    IoSendCtx() : hadBytes(0), costTimeMs(0), sendOk(true)
    {
        this->type = ioSend;
    }
    virtual ~IoSendCtx() { }
};

/** \brief 无连接，数据接收场景接口 */
struct IoRecvFromCtx : IoSocketCtx
{
    using OkFn = std::function< void ( SocketSharedPtr sock, winux::Buffer & data, eiennet::EndPoint const & ep ) >;
    using FailFn = std::function< void ( SocketSharedPtr sock, IoRecvFromCtx * ctx ) >;
    using TimeoutFn = std::function< void ( SocketSharedPtr sock, IoRecvFromCtx * ctx ) >;

    OkFn cbOk; //!< 成功回调函数
    FailFn cbFail; //!< 失败回调函数
    TimeoutFn cbTimeout; //!< 超时回调函数

    size_t hadBytes;        //!< 已接收数据量
    size_t targetBytes;     //!< 目标数据量
    winux::GrowBuffer data; //!< 已接收的数据
    eiennet::ip::EndPoint epFrom;    //!< 数据来自的EP
    bool discard; //!< 丢弃数据不接收

protected:
    IoRecvFromCtx() : hadBytes(0), targetBytes(0), discard(false)
    {
        this->type = ioRecvFrom;
    }
    virtual ~IoRecvFromCtx() { }
};

/** \brief 无连接，数据发送场景接口 */
struct IoSendToCtx : IoSocketCtx
{
    using OkFn = std::function< void ( SocketSharedPtr sock, winux::Buffer & data, size_t hadBytes, winux::uint64 costTimeMs ) >;
    using FailFn = std::function< void ( SocketSharedPtr sock, IoSendToCtx * ctx ) >;
    using TimeoutFn = std::function< void ( SocketSharedPtr sock, IoSendToCtx * ctx ) >;

    OkFn cbOk; //!< 成功回调函数
    FailFn cbFail; //!< 失败回调函数
    TimeoutFn cbTimeout; //!< 超时回调函数

    size_t hadBytes;    //!< 已发送数据量
    winux::uint64 costTimeMs; //!< 总花费时间
    winux::Buffer data; //!< 待发送的数据
    winux::SimplePointer<eiennet::EndPoint> epTo; //!< 数据发送到的EP

protected:
    IoSendToCtx() : hadBytes(0), costTimeMs(0)
    {
        this->type = ioSendTo;
    }
    virtual ~IoSendToCtx() { }
};

/** \brief 定时器场景 */
struct EIENNET_DLL IoTimerCtx : virtual IoCtx
{
    using OkFn = std::function< void ( TimerSharedPtr timer, IoTimerCtx * ctx ) >;

    OkFn cbOk; //!< 回调函数

    TimerSharedPtr timer; //!< 定时器
    IoSocketCtx * assocCtx; //!< 关联的IO场景
    bool periodic; //!< 是否为周期的

    virtual bool cancel( CancelType cancelType ) override;

protected:
    IoTimerCtx() : assocCtx(nullptr), periodic(false)
    {
        this->type = ioTimer;
    }

    virtual ~IoTimerCtx() { }
};

/** \brief IoService线程 */
class IoServiceThread : public winux::Thread
{
public:
    IoServiceThread() : _weight(0)
    {
    }

    virtual void run() override = 0;

    /** \brief 获取权重值 */
    size_t getWeight() const { return _weight.load(std::memory_order_acquire); }

    /** \brief 增加权重值 */
    void incWeight() { _weight.fetch_add( 1, std::memory_order_acq_rel ); }

    /** \brief 减少权重值 */
    void decWeight() { _weight.fetch_sub( 1, std::memory_order_acq_rel ); }

    /** \brief 定时器IO触发器，直接发送到处理循环里 */
    virtual void timerTrigger( IoTimerCtx * timerCtx ) { }

    /** \brief 获取套接字IO数 */
    virtual size_t getSockIoCount() const { return 0; }
    /** \brief 获取定时器IO数 */
    virtual size_t getTimerIoCount() const { return 0; }

private:
    std::atomic<size_t> _weight;
};

class IoService;
typedef winux::SharedPointer<IoService> IoServiceSharedPtr;

/** \brief IoService基类 */
class IoService
{
public:
    /** \brief 创建IoService实例
     *
     *  \param threadCount 线程数量
     *  \param model IO模型
     *  \return SharedPointer<IoService> */
    static EIENNET_FUNC_DECL(IoServiceSharedPtr) New( size_t threadCount = 4, IoModel model = modelAuto );

    /** \brief 构造函数 */
    IoService() : _model(modelAuto)
    {
    }

    /** \brief 析构函数 */
    virtual ~IoService() { }

    /** \brief 停止运行 */
    virtual void stop() = 0;

    /** \brief 运行 */
    virtual int run() = 0;

    virtual void postAccept(
        SocketSharedPtr sock,
        IoAcceptCtx::OkFn cbOk,
        winux::uint64 timeoutMs = -1,
        IoAcceptCtx::TimeoutFn cbTimeout = nullptr,
        IoServiceThread * th = nullptr
    ) = 0;
    virtual void postConnect(
        SocketSharedPtr sock,
        eiennet::EndPoint const & ep,
        IoConnectCtx::OkFn cbOk,
        winux::uint64 timeoutMs = -1,
        IoConnectCtx::TimeoutFn cbTimeout = nullptr,
        IoServiceThread * th = (IoServiceThread *)-1
    ) = 0;
    virtual void postRecv(
        SocketSharedPtr sock,
        bool discard,
        size_t targetSize,
        IoRecvCtx::OkFn cbOk,
        IoRecvCtx::FailFn cbFail = nullptr,
        winux::uint64 timeoutMs = -1,
        IoRecvCtx::TimeoutFn cbTimeout = nullptr,
        IoServiceThread * th = (IoServiceThread *)-1
    ) = 0;
    virtual void postSend(
        SocketSharedPtr sock,
        winux::Buffer && data,
        IoSendCtx::OkFn cbOk,
        IoSendCtx::FailFn cbFail = nullptr,
        winux::uint64 timeoutMs = -1,
        IoSendCtx::TimeoutFn cbTimeout = nullptr,
        IoServiceThread * th = (IoServiceThread *)-1
    ) = 0;
    virtual void postRecvFrom(
        SocketSharedPtr sock,
        bool discard,
        size_t targetSize,
        IoRecvFromCtx::OkFn cbOk,
        IoRecvFromCtx::FailFn cbFail = nullptr,
        winux::uint64 timeoutMs = -1,
        IoRecvFromCtx::TimeoutFn cbTimeout = nullptr,
        IoServiceThread * th = (IoServiceThread *)-1
    ) = 0;
    virtual void postSendTo(
        SocketSharedPtr sock,
        eiennet::EndPoint const & ep,
        winux::Buffer && data,
        IoSendToCtx::OkFn cbOk,
        IoSendToCtx::FailFn cbFail = nullptr,
        winux::uint64 timeoutMs = -1,
        IoSendToCtx::TimeoutFn cbTimeout = nullptr,
        IoServiceThread * th = (IoServiceThread *)-1
    ) = 0;
    virtual void postTimer(
        TimerSharedPtr timer,
        winux::uint64 timeoutMs,
        bool periodic,
        IoTimerCtx::OkFn cbOk,
        IoSocketCtx * assocCtx = nullptr,
        IoServiceThread * th = (IoServiceThread *)-1
    ) = 0;

    /** \brief 定时器IO触发器，直接发送到处理循环里 */
    virtual void timerTrigger( IoTimerCtx * timerCtx ) { }

    /** \brief 标记删除指定sock所有IO监听 */
    virtual void removeSock( SocketSharedPtr sock ) { }

    /** \brief 获取套接字IO数 */
    virtual size_t getSockIoCount() const { return 0; }
    /** \brief 获取定时器IO数 */
    virtual size_t getTimerIoCount() const { return 0; }

    /** \brief 获取最小负载线程 */
    template < typename _ThreadCls = IoServiceThread >
    _ThreadCls * getMinWeightThread() const
    {
        if ( _group.count() > 0 )
        {
            auto th0 = this->getThread<_ThreadCls>(0);
            for ( size_t i = 1; i < _group.count(); i++ )
            {
                auto th = this->getThread<_ThreadCls>(i);
                if ( th->getWeight() < th0->getWeight() )
                {
                    th0 = th;
                }
            }
            return th0;
        }
        return nullptr;
    }

    /** \brief 获取指定索引的线程 */
    template < typename _ThreadCls = IoServiceThread >
    _ThreadCls * getThread( size_t i ) const
    {
        return static_cast<_ThreadCls *>( _group.threadAt(i).get() );
    }

    /** \brief 获取线程数 */
    size_t getThreadCount() const { return _group.count(); }

    /** \brief 获取IO模型类型 */
    io::IoModel getModel() const { return _model; }

protected:
    winux::ThreadGroup _group;
    io::IoModel _model;

};


} // namespace io


#endif // __EIENNET_IO_HPP__


#ifndef __EIENNET_IO_EPOLL_HPP__
#define __EIENNET_IO_EPOLL_HPP__

struct epoll_event;
/** \brief IO模型 */
namespace io
{
/** \brief epoll封装 */
class EIENNET_DLL Epoll
{
public:
    /** \brief 枚举事件函数 */
    using EvtFn = std::function< void ( int fd, uint32_t events, void * data ) >;

    /** \brief Epoll 构造函数
     * 
     *  \param maxEvents 单次`wait()`最大处理事件
     *  \param mts 是否多线程安全 */
    Epoll( size_t maxEvents = 64, bool mts = false );

    ~Epoll();

    /** \brief 添加fd到epoll
     *
     *  \param fd 对象文件描述符fd
     *  \param events 事件类型（EPOLLET | EPOLLIN | EPOLLOUT | EPOLLERR）
     *  \param data 关联数据
     *  \return 成功返回0，失败返回-1 */
    int add( int fd, uint32_t events, void * data = nullptr );

    /** \brief 修改fd的epoll事件
     *
     *  \param fd 对象文件描述符fd
     *  \param events 事件类型（EPOLLET | EPOLLIN | EPOLLOUT | EPOLLERR）
     *  \param data 关联数据
     *  \return 成功返回0，失败返回-1 */
    int mod( int fd, uint32_t events, void * data = nullptr );

    /** \brief 从epoll删除fd
     *
     *  \param fd 对象文件描述符fd
     *  \return 成功返回0，失败返回-1 */
    int del( int fd );

    /** \brief 等待事件发生
     *
     *  \param timeout 超时时间（毫秒），-1表示无限等待
     *  \return 成功返回事件数量，失败返回-1 */
    int wait( int timeout = -1 );

    /** \brief 遍历事件 */
    size_t traverseEvents( EvtFn cbEvt );

    int get() const { return _epollFd; }

    size_t evtsCount() const { return _evtsCount; }

    winux::Mutex & getMutex() const { return const_cast<winux::Mutex &>(_mtx); }

private:
    int _epollFd;
    size_t _maxEvents;
    winux::Mutex _mtx;
    bool _mts;  // 是否多线程安全（加锁）
    std::vector<epoll_event> _evts; // 最大事件返回
    size_t _evtsCount; // 返回事件数量
};


/** \brief epoll 模型 */
namespace epoll
{
/** \brief 接受场景接口 */
struct IoAcceptCtx : io::IoAcceptCtx, winux::EnableStaticNew<IoAcceptCtx>
{
    EIENNET_DLL bool startup() override;

protected:
    IoAcceptCtx() { }
    virtual ~IoAcceptCtx() { }

    FRIEND_ENABLE_STATIC_NEW;
};

/** \brief 连接场景接口 */
struct IoConnectCtx : io::IoConnectCtx, winux::EnableStaticNew<IoConnectCtx>
{
    EIENNET_DLL bool startup() override;

protected:
    IoConnectCtx() { }
    virtual ~IoConnectCtx() { }

    FRIEND_ENABLE_STATIC_NEW;
};

/** \brief 数据接收场景接口 */
struct IoRecvCtx : io::IoRecvCtx, winux::EnableStaticNew<IoRecvCtx>
{
    EIENNET_DLL bool startup() override;

protected:
    IoRecvCtx() { }
    virtual ~IoRecvCtx() { }

    FRIEND_ENABLE_STATIC_NEW;
};

/** \brief 数据发送场景接口 */
struct IoSendCtx : io::IoSendCtx, winux::EnableStaticNew<IoSendCtx>
{
    EIENNET_DLL bool startup() override;

protected:
    IoSendCtx() { }
    virtual ~IoSendCtx() { }

    FRIEND_ENABLE_STATIC_NEW;
};

/** \brief 无连接，数据接收场景接口 */
struct IoRecvFromCtx : io::IoRecvFromCtx, winux::EnableStaticNew<IoRecvFromCtx>
{
    EIENNET_DLL bool startup() override;

protected:
    IoRecvFromCtx() { }
    virtual ~IoRecvFromCtx() { }

    FRIEND_ENABLE_STATIC_NEW;
};

/** \brief 无连接，数据发送场景接口 */
struct IoSendToCtx : io::IoSendToCtx, winux::EnableStaticNew<IoSendToCtx>
{
    EIENNET_DLL bool startup() override;

protected:
    IoSendToCtx() { }
    virtual ~IoSendToCtx() { }

    FRIEND_ENABLE_STATIC_NEW;
};

/** \brief 定时器IO场景 */
struct IoTimerCtx : io::IoTimerCtx, winux::EnableStaticNew<IoTimerCtx>
{
    EIENNET_DLL bool startup() override;

protected:
    IoTimerCtx() { }
    virtual ~IoTimerCtx() { }

    FRIEND_ENABLE_STATIC_NEW;
};


class IoService;
class IoServiceThread;

/** \brief IO事件数据：fd到IoCtxs的映射 */
class EIENNET_DLL IoEventsData
{
public:
    enum WakeUpType
    {
        wutWantNone, //!< 无目的单纯唤醒
        wutWantStop, //!< 欲要停止，唤醒
        wutWantUpdate, //!< 欲要更新IO事件，唤醒以更新事件监听
        wutWantRemoveSock, //!< 欲要移除Socket的IO事件，配合_wantRemoveSocks使用
    };
    struct IoVecStruct
    {
        std::vector<IoCtx *> ctxs; //!< IoCtx vector
        uint32_t events; //!< epoll事件掩码

        IoVecStruct() : events(0) { }
    };

    using IoVecMap = std::map< int, IoVecStruct >;

    /** \brief 构造函数 */
    IoEventsData();

    /** \brief 唤醒沉默的epoll等待
     *
     *  \param type 唤醒类型 */
    void wakeUpTrigger( WakeUpType type );

    /** \brief 预投递`IoCtx`
     *
     *  \param ioCtx IoCtx实例 */
    void prePost( IoCtx * ioCtx );

    /** \brief 投递`IoCtx`
     *
     *  \param ioCtx IoCtx实例 */
    void post( IoCtx * ioCtx );

private:
    // 处理IoCtxs投递
    void _handleIoCtxsPost();
    // 处理IoCtxs事件回调
    void _handleIoCtxsCallback( int rc );
    // 处理IoCtxs超时响应以及删除取消的IO
    void _handleIoCtxsTimeoutAndDelete();
    // 处理wantRemoveSock唤醒
    void _handleWantRemoveSock();

    std::vector<IoCtx *> _preIoCtxs; //!< 预投递的IoCtxs
    winux::Mutex _mtxPreIoCtxs; //!< 互斥量，保护PreIoCtxs数据

    std::vector<SocketSharedPtr> _wantRemoveSocks; //!< 要移除全部IO的sockets
    winux::Mutex _mtxWantRemoveSocks; //!< 互斥量，保护`_wantRemoveSocks`

    IoVecMap _ioVecMap; //!< IoCtx vector的映射

    Epoll _epoll; //!< epoll实例

    eiennet::ip::udp::Socket _sockWakeUp; //!< UDP套接字，用于发送唤醒poll()信号
    winux::ushort _portSockWakeUp; //!< 唤醒信号套接字端口

    size_t _sockIoCount; // 套接字IO数
    size_t _timerIoCount; // 定时器IO数

    friend void _EpollWorkerFunc( IoService * serv, IoServiceThread * thread, IoEventsData & ioEvents, bool * stop );
    friend class IoService;
    friend class IoServiceThread;
};

/** \brief Io服务线程 */
class EIENNET_DLL IoServiceThread : public io::IoServiceThread
{
public:
    IoServiceThread( IoService * serv ) : _serv(serv), _stop(false)
    {
    }

    virtual void run() override;

    virtual void timerTrigger( io::IoTimerCtx * timerCtx ) override;

    IoEventsData & getIoEvents() { return _ioEvents; }

    /** \brief 获取套接字IO数 */
    virtual size_t getSockIoCount() const override { return _ioEvents._sockIoCount; }
    /** \brief 获取定时器IO数 */
    virtual size_t getTimerIoCount() const override { return _ioEvents._timerIoCount; }

private:
    IoEventsData _ioEvents;
    IoService * _serv;
    bool _stop;

    friend struct IoAcceptCtx;
    friend struct IoConnectCtx;
    friend struct IoRecvCtx;
    friend struct IoSendCtx;
    friend struct IoRecvFromCtx;
    friend struct IoSendToCtx;
    friend struct IoTimerCtx;

    friend class IoService;

    DISABLE_OBJECT_COPY(IoServiceThread)
};

/** \brief Io服务类 */
class EIENNET_DLL IoService : public io::IoService
{
public:
    IoService( size_t threadCount = 4 );

    virtual void stop() override;
    virtual int run() override;

    virtual void postAccept(
        SocketSharedPtr sock,
        IoAcceptCtx::OkFn cbOk,
        winux::uint64 timeoutMs = -1,
        IoAcceptCtx::TimeoutFn cbTimeout = nullptr,
        io::IoServiceThread * th = nullptr
    ) override;
    virtual void postConnect(
        SocketSharedPtr sock,
        eiennet::EndPoint const & ep,
        IoConnectCtx::OkFn cbOk,
        winux::uint64 timeoutMs = -1,
        IoConnectCtx::TimeoutFn cbTimeout = nullptr,
        io::IoServiceThread * th = (io::IoServiceThread *)-1
    ) override;
    virtual void postRecv(
        SocketSharedPtr sock,
        bool discard,
        size_t targetSize,
        IoRecvCtx::OkFn cbOk,
        IoRecvCtx::FailFn cbFail = nullptr,
        winux::uint64 timeoutMs = -1,
        IoRecvCtx::TimeoutFn cbTimeout = nullptr,
        io::IoServiceThread * th = (io::IoServiceThread *)-1
    ) override;
    virtual void postSend(
        SocketSharedPtr sock,
        winux::Buffer && data,
        IoSendCtx::OkFn cbOk,
        IoSendCtx::FailFn cbFail = nullptr,
        winux::uint64 timeoutMs = -1,
        IoSendCtx::TimeoutFn cbTimeout = nullptr,
        io::IoServiceThread * th = (io::IoServiceThread *)-1
    ) override;
    virtual void postRecvFrom(
        SocketSharedPtr sock,
        bool discard,
        size_t targetSize,
        IoRecvFromCtx::OkFn cbOk,
        IoRecvFromCtx::FailFn cbFail = nullptr,
        winux::uint64 timeoutMs = -1,
        IoRecvFromCtx::TimeoutFn cbTimeout = nullptr,
        io::IoServiceThread * th = (io::IoServiceThread *)-1
    ) override;
    virtual void postSendTo(
        SocketSharedPtr sock,
        eiennet::EndPoint const & ep,
        winux::Buffer && data,
        IoSendToCtx::OkFn cbOk,
        IoSendToCtx::FailFn cbFail = nullptr,
        winux::uint64 timeoutMs = -1,
        IoSendToCtx::TimeoutFn cbTimeout = nullptr,
        io::IoServiceThread * th = (io::IoServiceThread *)-1
    ) override;
    virtual void postTimer(
        TimerSharedPtr timer,
        winux::uint64 timeoutMs,
        bool periodic,
        IoTimerCtx::OkFn cbOk,
        IoSocketCtx * assocCtx = nullptr,
        io::IoServiceThread * th = (io::IoServiceThread *)-1
    ) override;

    virtual void timerTrigger( io::IoTimerCtx * timerCtx ) override;

    /** \brief 标记删除指定sock所有IO监听 */
    virtual void removeSock( SocketSharedPtr sock ) override;

    /** \brief 关联线程
     *
     *  \param sock 异步套接字
     *  \param th 为空表示主线程，为-1表示自动分配，其他则为指定线程 */
    bool associate( SocketSharedPtr sock, io::IoServiceThread * th = (io::IoServiceThread *)-1 );

    /** \brief 获取套接字IO数 */
    virtual size_t getSockIoCount() const override { return _ioEvents._sockIoCount; }
    /** \brief 获取定时器IO数 */
    virtual size_t getTimerIoCount() const override { return _ioEvents._timerIoCount; }

private:
    IoEventsData _ioEvents;
    bool _stop;

    friend struct IoAcceptCtx;
    friend struct IoConnectCtx;
    friend struct IoRecvCtx;
    friend struct IoSendCtx;
    friend struct IoRecvFromCtx;
    friend struct IoSendToCtx;
    friend struct IoTimerCtx;

    DISABLE_OBJECT_COPY(IoService)
};


} // namespace epoll


} // namespace io


#endif // __EIENNET_IO_EPOLL_HPP__

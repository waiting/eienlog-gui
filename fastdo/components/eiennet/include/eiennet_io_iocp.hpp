#ifndef __EIENNET_IO_IOCP_HPP__
#define __EIENNET_IO_IOCP_HPP__

/** \brief IO模型 */
namespace io
{
namespace iocp
{
    class IoService;
    struct IoAcceptCtx;
    struct IoConnectCtx;
    struct IoRecvCtx;
    struct IoSendCtx;
    struct IoRecvFromCtx;
    struct IoSendToCtx;
    struct IoTimerCtx;
    EIENNET_FUNC_DECL(bool) _PostAccept( IoService * serv, IoAcceptCtx * ctx );
    EIENNET_FUNC_DECL(bool) _PostConnect( IoService * serv, IoConnectCtx * ctx );
    EIENNET_FUNC_DECL(bool) _PostRecv( IoService * serv, IoRecvCtx * ctx );
    EIENNET_FUNC_DECL(bool) _PostSend( IoService * serv, IoSendCtx * ctx );
    EIENNET_FUNC_DECL(bool) _PostRecvFrom( IoService * serv, IoRecvFromCtx * ctx );
    EIENNET_FUNC_DECL(bool) _PostSendTo( IoService * serv, IoSendToCtx * ctx );
    EIENNET_FUNC_DECL(bool) _PostTimer( IoService * serv, IoTimerCtx * ctx );
}
/** \brief IOCP封装 */
class EIENNET_DLL Iocp
{
public:
    Iocp();
    ~Iocp();

    // 初始化一些函数，因为这是属于WinSock2规范之外的微软另外提供的扩展函数，所以需要额外获取一下函数的指针
    bool initFuncs();

    // 关联句柄到IOCP
    bool associate( HANDLE h, ULONG_PTR key );

    // 投递自定义IOCP完成消息
    void postCustom( DWORD bytesTransferred, ULONG_PTR key, LPOVERLAPPED ol );

    HANDLE get() const;
    operator bool() const;

private:
    winux::PlainMembers< struct Iocp_Data, sizeof(HANDLE) * 5 > _self;
    friend bool iocp::_PostAccept( iocp::IoService * serv, iocp::IoAcceptCtx * ctx );
    friend bool iocp::_PostConnect( iocp::IoService * serv, iocp::IoConnectCtx * ctx );
    friend class iocp::IoService;

    DISABLE_OBJECT_COPY(Iocp)
};

/** \brief IOCP 模型 */
namespace iocp
{
/** \brief IO场景 */
struct IoCtx : virtual io::IoCtx
{
    OVERLAPPED ol;

    // 实际投递到系统
    virtual bool post()
    {
        return false;
    }

protected:
    IoCtx()
    {
        this->state = stateNormal;
        ZeroMemory( &this->ol, sizeof(OVERLAPPED) );
    }
    virtual ~IoCtx() { }
};

/** \brief 接受场景接口 */
struct IoAcceptCtx : IoCtx, io::IoAcceptCtx, winux::EnableStaticNew<IoAcceptCtx>
{
public:
    winux::Buffer outputBuf; // for AcceptEx() lpOutputBuffer
    winux::uint32 localAddrLen;
    winux::uint32 remoteAddrLen;
    SocketSharedPtr clientSock;

    bool cancel( CancelType cancelType ) override
    {
        IoCtx::cancel(cancelType);
        if ( this->sock && this->sock->operator bool() )
        {
            if ( CancelIoEx( (HANDLE)(INT_PTR)this->sock->get(), &this->ol ) )
            {
                return true;
            }
        }
        return false;
    }

    bool post() override
    {
        auto * serv = this->sock->getService<io::iocp::IoService>();
        return _PostAccept( serv, this );
    }

protected:
    IoAcceptCtx() : localAddrLen(0), remoteAddrLen(0) { }
    virtual ~IoAcceptCtx() { }

    FRIEND_ENABLE_STATIC_NEW;
};

/** \brief 连接场景接口 */
struct IoConnectCtx : IoCtx, io::IoConnectCtx, winux::EnableStaticNew<IoConnectCtx>
{
public:
    bool cancel( CancelType cancelType ) override
    {
        IoCtx::cancel(cancelType);
        if ( this->sock && this->sock->operator bool() )
        {
            //ColorOutput( winux::fgPurple, sock->get(), ": CancelIoEx()" );
            if ( CancelIoEx( (HANDLE)(INT_PTR)this->sock->get(), &this->ol ) )
            {
                DWORD err = WSAGetLastError();
                //ColorOutputLine( winux::fgPurple, "=true, ", err );
                return true;
            }
        }
        return false;
    }

    bool post() override
    {
        auto * serv = this->sock->getService<io::iocp::IoService>();
        return _PostConnect( serv, this );
    }

protected:
    IoConnectCtx() { }
    virtual ~IoConnectCtx() { }

    FRIEND_ENABLE_STATIC_NEW;
};

/** \brief 数据接收场景接口 */
struct IoRecvCtx : IoCtx, io::IoRecvCtx, winux::EnableStaticNew<IoRecvCtx>
{
    WSABUF wsabuf;

public:
    bool cancel( CancelType cancelType ) override
    {
        IoCtx::cancel(cancelType);
        if ( this->sock && this->sock->operator bool() )
        {
            if ( CancelIoEx( (HANDLE)(INT_PTR)this->sock->get(), &this->ol ) )
            {
                return true;
            }
        }
        return false;
    }

    bool post() override
    {
        auto * serv = this->sock->getService<io::iocp::IoService>();
        return _PostRecv( serv, this );
    }

protected:
    IoRecvCtx()
    {
        ZeroMemory( &this->wsabuf, sizeof(WSABUF) );
    }
    virtual ~IoRecvCtx() { }

    FRIEND_ENABLE_STATIC_NEW;
};

/** \brief 数据发送场景接口 */
struct IoSendCtx : IoCtx, io::IoSendCtx, winux::EnableStaticNew<IoSendCtx>
{
    WSABUF wsabuf;

public:
    bool cancel( CancelType cancelType ) override
    {
        IoCtx::cancel(cancelType);
        if ( this->sock && this->sock->operator bool() )
        {
            if ( CancelIoEx( (HANDLE)(INT_PTR)this->sock->get(), &this->ol ) )
            {
                return true;
            }
        }
        return false;
    }

    bool post() override
    {
        auto * serv = this->sock->getService<io::iocp::IoService>();
        return _PostSend( serv, this );
    }

protected:
    IoSendCtx()
    {
        ZeroMemory( &this->wsabuf, sizeof(WSABUF) );
    }
    virtual ~IoSendCtx() { }

    FRIEND_ENABLE_STATIC_NEW;
};

/** \brief 无连接，数据接收场景接口 */
struct IoRecvFromCtx : IoCtx, io::IoRecvFromCtx, winux::EnableStaticNew<IoRecvFromCtx>
{
    WSABUF wsabuf;

public:
    bool cancel( CancelType cancelType ) override
    {
        IoCtx::cancel(cancelType);
        if ( this->sock && this->sock->operator bool() )
        {
            if ( CancelIoEx( (HANDLE)(INT_PTR)this->sock->get(), &this->ol ) )
            {
                return true;
            }
        }
        return false;
    }

    bool post() override
    {
        auto * serv = this->sock->getService<io::iocp::IoService>();
        return _PostRecvFrom( serv, this );
    }

protected:
    IoRecvFromCtx()
    {
        ZeroMemory( &this->wsabuf, sizeof(WSABUF) );
    }
    virtual ~IoRecvFromCtx() { }

    FRIEND_ENABLE_STATIC_NEW;
};

/** \brief 无连接，数据发送场景接口 */
struct IoSendToCtx : IoCtx, io::IoSendToCtx, winux::EnableStaticNew<IoSendToCtx>
{
    WSABUF wsabuf;

public:
    bool cancel( CancelType cancelType ) override
    {
        IoCtx::cancel(cancelType);
        if ( this->sock && this->sock->operator bool() )
        {
            if ( CancelIoEx( (HANDLE)(INT_PTR)this->sock->get(), &this->ol ) )
            {
                return true;
            }
        }
        return false;
    }

    bool post() override
    {
        auto * serv = this->sock->getService<io::iocp::IoService>();
        return _PostSendTo( serv, this );
    }

protected:
    IoSendToCtx()
    {
        ZeroMemory( &this->wsabuf, sizeof(WSABUF) );
    }
    virtual ~IoSendToCtx() { }

    FRIEND_ENABLE_STATIC_NEW;
};

/** \brief 定时器IO场景 */
struct IoTimerCtx : IoCtx, io::IoTimerCtx, winux::EnableStaticNew<IoTimerCtx>
{
    //eiennet::ip::udp::Socket _sockSignal; //!< UDP套接字，用于发送定时信号的管道
    //winux::ushort _portSockSignal; //!< 信号套接字端口

    //WSABUF wsabuf;
    //winux::uint64 data;
    //size_t hadBytes;
    //eiennet::ip::EndPoint epFrom;

    bool cancel( CancelType cancelType ) override
    {
        return io::IoTimerCtx::cancel(cancelType);
    }

    bool post() override
    {
        auto * serv = this->timer->getService<io::iocp::IoService>();
        return _PostTimer( serv, this );
    }

protected:
    IoTimerCtx()
    {
        //_portSockSignal = 0;
        //if ( _sockSignal.bind( eiennet::ip::EndPoint( "", 0 ) ) )
        //{
        //    eiennet::ip::EndPoint ep;
        //    _sockSignal.getBoundEp(&ep);
        //    _portSockSignal = ep.getPort();
        //}

        //ZeroMemory( &this->wsabuf, sizeof(WSABUF) );
        //this->data = 0;
        //this->hadBytes = 0;
    }
    virtual ~IoTimerCtx() { }

    FRIEND_ENABLE_STATIC_NEW;
};


class IoService;
class IoServiceThread;

/** \brief IO事件数据 */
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

        IoVecStruct() { }
    };

    using IoVecMap = std::map< int, IoVecStruct >;

    /** \brief 构造函数 */
    IoEventsData();

    /** \brief 唤醒沉默的iocp等待
     *
     *  \param type 唤醒类型 */
    void wakeUpTrigger( WakeUpType type );

    /** \brief 预投递
     *
     *  \param ioCtx IoCtx实例 */
    void prePost( IoCtx * ioCtx );

    /** \brief 投递IO事件
     *
     *  \param ioCtx IoCtx实例 */
    void post( IoCtx * ioCtx );

private:
    // 处理IoCtxs投递
    void _handleIoCtxsPost();
    // 处理IoCtxs超时响应以及删除取消的IO
    void _handleIoCtxsTimeoutAndDelete();
    // 处理wantRemoveSock唤醒
    void _handleWantRemoveSock();

    std::vector<IoCtx *> _preIoCtxs; //!< 预投递的IoCtx
    winux::Mutex _mtxPreIoCtxs; //!< 互斥量，保护PreIoCtxs数据

    std::vector<SocketSharedPtr> _wantRemoveSocks; //!< 要移除全部IO的sockets
    winux::Mutex _mtxWantRemoveSocks; //!< 互斥量，保护`_wantRemoveSocks`

    IoVecMap _ioVecMap; //!< 监听IO事件数据结构

    Iocp _iocp; //!< iocp实例

    size_t _sockIoCount; // 套接字IO数
    size_t _timerIoCount; // 定时器IO数

    friend void _IocpWorkerFunc( IoService * serv, IoServiceThread * thread, IoEventsData & ioEvents, bool * stop );
    friend bool _PostAccept( IoService * serv, IoAcceptCtx * ctx );
    friend bool _PostConnect( IoService * serv, IoConnectCtx * ctx );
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

    /** \brief 获取套接字IO数 */
    virtual size_t getSockIoCount() const override { return _ioEvents._sockIoCount; }
    /** \brief 获取定时器IO数 */
    virtual size_t getTimerIoCount() const override { return _ioEvents._timerIoCount; }

private:
    IoEventsData _ioEvents;
    IoService * _serv;
    bool _stop;

    friend bool _PostAccept( IoService * serv, IoAcceptCtx * ctx );
    friend bool _PostConnect( IoService * serv, IoConnectCtx * ctx );
    friend bool _PostRecv( IoService * serv, IoRecvCtx * ctx );
    friend bool _PostSend( IoService * serv, IoSendCtx * ctx );
    friend bool _PostRecvFrom( IoService * serv, IoRecvFromCtx * ctx );
    friend bool _PostSendTo( IoService * serv, IoSendToCtx * ctx );
    friend bool _PostTimer( IoService * serv, IoTimerCtx * ctx );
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

    friend bool _PostAccept( IoService * serv, IoAcceptCtx * ctx );
    friend bool _PostConnect( IoService * serv, IoConnectCtx * ctx );
    friend bool _PostRecv( IoService * serv, IoRecvCtx * ctx );
    friend bool _PostSend( IoService * serv, IoSendCtx * ctx );
    friend bool _PostRecvFrom( IoService * serv, IoRecvFromCtx * ctx );
    friend bool _PostSendTo( IoService * serv, IoSendToCtx * ctx );
    friend bool _PostTimer( IoService * serv, IoTimerCtx * ctx );

    DISABLE_OBJECT_COPY(IoService)
};


} // namespace iocp


} // namespace io


#endif // __EIENNET_IO_IOCP_HPP__


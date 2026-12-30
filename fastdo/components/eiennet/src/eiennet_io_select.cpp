#include "system_detection.inl"

#if defined(OS_WIN)

    #define FD_SETSIZE 1024
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #include <windows.h>

    #define socket_errno (WSAGetLastError())
    // in6_addr
    #define s6_addr16 s6_words
#else

    #include <unistd.h>
    #include <sys/types.h>
    #include <sys/socket.h>
    #include <sys/ioctl.h>
    #include <sys/select.h>
    #include <netinet/in.h>
    #include <arpa/inet.h>
    #include <netdb.h>

    #include <pthread.h>

    #define ioctlsocket ::ioctl
    #define closesocket ::close
    #define socket_errno (errno)
    #define SOCKET_ERROR (-1)
    #define INVALID_SOCKET (~0)
#endif

#include "eiennet_base.hpp"
#include "eiennet_socket.hpp"
#include "eiennet_io.hpp"
#include "eiennet_async.hpp"
#include "eiennet_io_select.hpp"

namespace io
{
// struct SelectRead_Data ---------------------------------------------------------------------
struct SelectRead_Data
{
    int readFdsCount;
    int maxFd;
    fd_set readFds;

    SelectRead_Data() { this->zeroInit(); }

    void zeroInit()
    {
        FD_ZERO(&this->readFds);
        this->readFdsCount = 0;

        this->maxFd = -2;
    }
};

// class SelectRead ---------------------------------------------------------------------------
SelectRead::SelectRead()
{
}

SelectRead::SelectRead( int fd )
{
    this->setReadFd(fd);
}

SelectRead::SelectRead( winux::Mixed const & fds )
{
    this->setReadFds(fds);
}

SelectRead::~SelectRead()
{
}

bool SelectRead::setReadFd( int fd )
{
    if ( Select::ValidFd(fd) )
    {
        FD_SET( fd, &_self->readFds );
        if ( fd > _self->maxFd ) _self->maxFd = fd;
        _self->readFdsCount++;
        return true;
    }
    return false;
}

bool SelectRead::delReadFd( int fd )
{
    if ( Select::ValidFd(fd) )
    {
        FD_CLR( fd, &_self->readFds );
        _self->readFdsCount--;
        return true;
    }
    return false;
}

bool SelectRead::setReadFds( winux::Mixed const & fds )
{
    bool b = true;
    if ( fds.isArray() )
    {
        size_t n = fds.getCount();
        for ( size_t i = 0; i < n; i++ )
        {
            if ( !this->setReadFd(fds[i]) )
                b = false;
        }
    }
    else
    {
        b = this->setReadFd(fds);
    }

    return b;
}

void SelectRead::clear()
{
    FD_ZERO(&_self->readFds);
    _self->maxFd = -2;
    _self->readFdsCount = 0;
}

int SelectRead::hasReadFd( int fd ) const
{
    return FD_ISSET( fd, &_self->readFds );
}

int SelectRead::getReadFdsCount() const
{
    return _self->readFdsCount;
}

int SelectRead::getReadMaxFd() const
{
    return _self->maxFd;
}

int SelectRead::wait( double sec )
{
    fd_set * pReadFds = NULL;

    if ( _self->readFdsCount > 0 ) pReadFds = &_self->readFds;

    if ( sec < 0 )
    {
        return ::select( _self->maxFd + 1, pReadFds, NULL, NULL, NULL );
    }
    else
    {
        long intsec = (long)sec;
        long microsec = (long)( ( sec - (double)intsec ) * 1e6 );
        struct timeval tv = { intsec, microsec };
        return ::select( _self->maxFd + 1, pReadFds, NULL, NULL, &tv );
    }
}

// struct SelectWrite_Data --------------------------------------------------------------------
struct SelectWrite_Data
{
    int writeFdsCount;
    int maxFd;
    fd_set writeFds;

    SelectWrite_Data() { this->zeroInit(); }

    void zeroInit()
    {
        FD_ZERO(&this->writeFds);
        this->writeFdsCount = 0;

        this->maxFd = -2;
    }
};

// class SelectWrite --------------------------------------------------------------------------
SelectWrite::SelectWrite()
{
}

SelectWrite::SelectWrite( int fd )
{
    this->setWriteFd(fd);
}

SelectWrite::SelectWrite( winux::Mixed const & fds )
{
    this->setWriteFds(fds);
}

SelectWrite::~SelectWrite()
{
}

bool SelectWrite::setWriteFd( int fd )
{
    if ( Select::ValidFd(fd) )
    {
        FD_SET( fd, &_self->writeFds );
        if ( fd > _self->maxFd ) _self->maxFd = fd;
        _self->writeFdsCount++;
        return true;
    }
    return false;
}

bool SelectWrite::delWriteFd( int fd )
{
    if ( Select::ValidFd(fd) )
    {
        FD_CLR( fd, &_self->writeFds );
        _self->writeFdsCount--;
        return true;
    }
    return false;
}

bool SelectWrite::setWriteFds( winux::Mixed const & fds )
{
    bool b = true;
    if ( fds.isArray() )
    {
        size_t n = fds.getCount();
        for ( size_t i = 0; i < n; i++ )
        {
            if ( !this->setWriteFd(fds[i]) )
                b = false;
        }
    }
    else
    {
        b = this->setWriteFd(fds);
    }

    return b;
}

void SelectWrite::clear()
{
    FD_ZERO(&_self->writeFds);
    _self->maxFd = -2;
    _self->writeFdsCount = 0;
}

int SelectWrite::hasWriteFd( int fd ) const
{
    return FD_ISSET( fd, &_self->writeFds );
}

int SelectWrite::getWriteFdsCount() const
{
    return _self->writeFdsCount;
}

int SelectWrite::getWriteMaxFd() const
{
    return _self->maxFd;
}

int SelectWrite::wait( double sec )
{
    fd_set * pWriteFds = NULL;

    if ( _self->writeFdsCount > 0 ) pWriteFds = &_self->writeFds;

    if ( sec < 0 )
    {
        return ::select( _self->maxFd + 1, NULL, pWriteFds, NULL, NULL );
    }
    else
    {
        long intsec = (long)sec;
        long microsec = (long)( ( sec - (double)intsec ) * 1e6 );
        struct timeval tv = { intsec, microsec };
        return ::select( _self->maxFd + 1, NULL, pWriteFds, NULL, &tv );
    }
}

// struct SelectExcept_Data -------------------------------------------------------------------
struct SelectExcept_Data
{
    int exceptFdsCount;
    int maxFd;
    fd_set exceptFds;

    SelectExcept_Data() { this->zeroInit(); }

    void zeroInit()
    {
        FD_ZERO(&this->exceptFds);
        this->exceptFdsCount = 0;

        this->maxFd = -2;
    }
};

// class SelectExcept -------------------------------------------------------------------------
SelectExcept::SelectExcept()
{
}

SelectExcept::SelectExcept( int fd )
{
    this->setExceptFd(fd);
}

SelectExcept::SelectExcept( winux::Mixed const & fds )
{
    this->setExceptFds(fds);
}

SelectExcept::~SelectExcept()
{
}

bool SelectExcept::setExceptFd( int fd )
{
    if ( Select::ValidFd(fd) )
    {
        FD_SET( fd, &_self->exceptFds );
        if ( fd > _self->maxFd ) _self->maxFd = fd;
        _self->exceptFdsCount++;
        return true;
    }
    return false;
}

bool SelectExcept::delExceptFd( int fd )
{
    if ( Select::ValidFd(fd) )
    {
        FD_CLR( fd, &_self->exceptFds );
        _self->exceptFdsCount--;
        return true;
    }
    return false;
}

bool SelectExcept::setExceptFds( winux::Mixed const & fds )
{
    bool b = true;
    if ( fds.isArray() )
    {
        size_t n = fds.getCount();
        for ( size_t i = 0; i < n; i++ )
        {
            if ( !this->setExceptFd(fds[i]) )
                b = false;
        }
    }
    else
    {
        b = this->setExceptFd(fds);
    }

    return b;
}

void SelectExcept::clear()
{
    FD_ZERO(&_self->exceptFds);
    _self->maxFd = -2;
    _self->exceptFdsCount = 0;
}

int SelectExcept::hasExceptFd( int fd ) const
{
    return FD_ISSET( fd, &_self->exceptFds );
}

int SelectExcept::getExceptFdsCount() const
{
    return _self->exceptFdsCount;
}

int SelectExcept::getExceptMaxFd() const
{
    return _self->maxFd;
}

int SelectExcept::wait( double sec )
{
    fd_set * pExceptFds = NULL;

    if ( _self->exceptFdsCount > 0 ) pExceptFds = &_self->exceptFds;

    if ( sec < 0 )
    {
        return ::select( _self->maxFd + 1, NULL, NULL, pExceptFds, NULL );
    }
    else
    {
        long intsec = (long)sec;
        long microsec = (long)( ( sec - (double)intsec ) * 1e6 );
        struct timeval tv = { intsec, microsec };
        return ::select( _self->maxFd + 1, NULL, NULL, pExceptFds, &tv );
    }
}

// class Select -------------------------------------------------------------------------------
bool Select::ValidFd( int fd )
{
#if defined(OS_WIN)
    return fd > -1;
#else
    return fd > -1 && fd < FD_SETSIZE;
#endif
}

int Select::wait( double sec )
{
    fd_set * pReadFds = NULL;
    fd_set * pWriteFds = NULL;
    fd_set * pExceptFds = NULL;

    if ( SelectRead::_self->readFdsCount > 0 ) pReadFds = &SelectRead::_self->readFds;
    if ( SelectWrite::_self->writeFdsCount > 0 ) pWriteFds = &SelectWrite::_self->writeFds;
    if ( SelectExcept::_self->exceptFdsCount > 0 ) pExceptFds = &SelectExcept::_self->exceptFds;

    int maxFd;
    maxFd = ( SelectRead::_self->maxFd > SelectWrite::_self->maxFd ? SelectRead::_self->maxFd : SelectWrite::_self->maxFd );
    maxFd = ( SelectExcept::_self->maxFd > maxFd ? SelectExcept::_self->maxFd : maxFd );

    if ( sec < 0 )
    {
        return ::select( maxFd + 1, pReadFds, pWriteFds, pExceptFds, NULL );
    }
    else
    {
        long intsec = (long)sec;
        long microsec = (long)( ( sec - (double)intsec ) * 1e6 );
        struct timeval tv = { intsec, microsec };
        return ::select( maxFd + 1, pReadFds, pWriteFds, pExceptFds, &tv );
    }
}


///////////////////////////////////////////////////////////////////////////////////////////////
namespace select
{
// IoSocketCtx 超时处理
static void _IoSocketCtxTimeoutCallback( TimerSharedPtr timer, io::IoTimerCtx * timerCtx, IoEventsData & ioEvents )
{
    auto * assocCtx = timerCtx->assocCtx;
    if ( assocCtx )
    {
        assocCtx->timerCtx = nullptr; // 取消关联的超时timer场景
        assocCtx->cancel(cancelTimeout); // 超时取消操作
        assocCtx->changeState(stateCancel);
    }
}

// IoSocketCtx 清空超时事件关联，并停止超时定时器
static void _IoSocketCtxClearTimerCtx( io::IoSocketCtx * ctx )
{
    if ( ctx->timerCtx ) // 有超时处理
    {
        auto timer = ctx->timerCtx->timer; // 定时器对象
        ctx->timerCtx->assocCtx = nullptr;
        timer->stop();
        ctx->timerCtx = nullptr;
    }
}

// 取消`IoVecStruct`中的IoCtxs
static void _CancelIoCtxs( IoEventsData::IoVecStruct * ioVecStruct )
{
    bool hasEraseInIoVec = false;
    for ( auto it = ioVecStruct->ctxs.begin(); it != ioVecStruct->ctxs.end(); hasEraseInIoVec = false )
    {
        auto * ioCtx = *it;
        switch ( ioCtx->type )
        {
        case ioTimer:
            {
                auto * timerCtx = dynamic_cast<IoTimerCtx *>(ioCtx);
                auto timer = timerCtx->timer;
                timer->stop();
            }
            break;
        default:
            {
                auto * sockCtx = dynamic_cast<IoSocketCtx *>(ioCtx);
                if ( sockCtx->timerCtx )
                {
                    auto timer = sockCtx->timerCtx->timer;
                    timer->stop();
                }
                sockCtx->cancel(cancelProactive);
                sockCtx->changeState(stateCancel);
            }
            break;
        }

        // 如果已经是end则不能再++it
        if ( !hasEraseInIoVec && it != ioVecStruct->ctxs.end() ) ++it;
    } // for ( auto it = ioVecStruct->ctxs.begin(); it != ioVecStruct->ctxs.end(); hasEraseInIoVec = false )
}

// 获取IoCtx对应的fd
inline static int _GetFdByIoCtx( io::IoCtx * ioCtx )
{
    int fd;
    if ( ioCtx->type == ioTimer )
    {
    #if defined(OS_WIN)
        fd = dynamic_cast<io::select::IoTimerCtx *>(ioCtx)->_sockSignal.get();
    #else
        fd = dynamic_cast<io::select::IoTimerCtx *>(ioCtx)->timer->get();
    #endif
    }
    else
    {
        fd = dynamic_cast<io::IoSocketCtx *>(ioCtx)->sock->get();
    }
    return fd;
}

// Select工作函数
void _SelectWorkerFunc( IoService * serv, IoServiceThread * thread, IoEventsData & ioEvents, bool * stop )
{
    while ( !*stop )
    {
        ioEvents._sel.clear();

        // 处理预投递的IoCtxs
        ioEvents._handleIoCtxsPost();

        // 事件加入select监听
        ioEvents._handleIoCtxsListen();

        // 等待事件就绪
        int rc = ioEvents._sel.wait();

        if ( rc < 0 )
        {
            if ( errno == EINTR ) continue;

        }
        else // rc >= 0
        {
            // 处理IO事件
            ioEvents._handleIoCtxsCallback(rc);
        }

        // 处理超时响应，并删除不是普通状态的IO
        ioEvents._handleIoCtxsTimeoutAndDelete();
    }
}

// class IoEventsData -------------------------------------------------------------------------
IoEventsData::IoEventsData() : _mtxPreIoCtxs(true), _mtxWantRemoveSocks(true), _portSockWakeUp(0), _sockIoCount(0), _timerIoCount(0)
{
    if ( _sockWakeUp.bind( eiennet::ip::EndPoint( "", 0 ) ) )
    {
        eiennet::ip::EndPoint ep;
        _sockWakeUp.getBoundEp(&ep);
        _portSockWakeUp = ep.getPort();
    }
}

void IoEventsData::_handleIoCtxsPost()
{
    winux::ScopeGuard guard(this->_mtxPreIoCtxs);
    for ( size_t i = 0; i < this->_preIoCtxs.size(); )
    {
        auto * ioCtx = this->_preIoCtxs[i];
        switch ( ioCtx->type )
        {
        case ioTimer:
            {
                auto timerFd = _GetFdByIoCtx(ioCtx);
                auto itVecStruct = this->_ioVecMap.find(timerFd);
                if ( itVecStruct != this->_ioVecMap.end() ) // 已存在此timer
                {
                    auto & ioVecStruct = itVecStruct->second;
                    auto & ioVec = ioVecStruct.ctxs;
                    // 一个定时器只会绑定一个IoTimerCtx，因此判断是否存在
                    auto it = std::find( ioVec.begin(), ioVec.end(), ioCtx );
                    if ( it != ioVec.end() ) // 已存在此IoCtx
                    {
                        if ( ioCtx->state <= stateNormal )
                            ioCtx->startup();
                    }
                    else
                    {
                        if ( ioCtx->state > stateNormal )
                        {
                            ioCtx->decRef();
                        }
                        else
                        {
                            if ( ioCtx->startup() )
                            {
                                ioCtx->state = stateNormal; // 投递前状态改为正常状态
                                this->post(ioCtx);
                            }
                            else
                            {
                                ioCtx->decRef();
                            }
                        }
                    }
                }
                else // 未存在此timer
                {
                    if ( ioCtx->state > stateNormal )
                    {
                        ioCtx->decRef();
                    }
                    else
                    {
                        if ( ioCtx->startup() )
                        {
                            ioCtx->state = stateNormal; // 投递前状态改为正常状态
                            this->post(ioCtx);
                        }
                        else
                        {
                            ioCtx->decRef();
                        }
                    }
                }

                // 从`_preIoCtxs`中删除
                this->_preIoCtxs.erase( i + this->_preIoCtxs.begin() );
            }
            break;
        default:
            {
                auto sockFd = _GetFdByIoCtx(ioCtx);
                auto itVecStruct = this->_ioVecMap.find(sockFd);
                if ( itVecStruct != this->_ioVecMap.end() ) // 已存在此socket
                {
                    auto & ioVecStruct = itVecStruct->second;
                    auto & ioVec = ioVecStruct.ctxs;
                    auto it = std::find_if( ioVec.begin(), ioVec.end(), [ioCtx] ( IoCtx * e ) { return e->type == ioCtx->type; } );
                    if ( it != ioVec.end() ) // 已存在此类型的IoCtx
                    {
                        if ( (*it)->type != ioAccept )
                        {
                            i++;
                        }
                        else
                        {
                            ioCtx->decRef();
                            // 从`_preIoCtxs`中删除
                            this->_preIoCtxs.erase( i + this->_preIoCtxs.begin() );
                        }
                    }
                    else // 未存在此类型的IoCtx
                    {
                        bool b;
                        {
                            winux::ScopeUnguard unguard(this->_mtxPreIoCtxs);
                            b = ioCtx->startup();
                        }
                        if ( b )
                        {
                            ioCtx->state = stateNormal; // 投递前状态改为正常状态
                            this->post(ioCtx);
                        }
                        else
                        {
                            ioCtx->decRef();
                        }
                        // 从`_preIoCtxs`中删除
                        this->_preIoCtxs.erase( i + this->_preIoCtxs.begin() );
                    }
                }
                else // 未存在此socket
                {
                    bool b;
                    {
                        winux::ScopeUnguard unguard(this->_mtxPreIoCtxs);
                        b = ioCtx->startup();
                    }
                    if ( b )
                    {
                        ioCtx->state = stateNormal; // 投递前状态改为正常状态
                        this->post(ioCtx);
                    }
                    else
                    {
                        ioCtx->decRef();
                    }
                    // 从`_preIoCtxs`中删除
                    this->_preIoCtxs.erase( i + this->_preIoCtxs.begin() );
                }
            }
            break;
        }
    }
}

void IoEventsData::_handleIoCtxsListen()
{
    // 监听wake up事件
    this->_sel.setReadFd( this->_sockWakeUp.get() );

    // 统计
    size_t sockIoCount = 0, timerIoCount = 0;

    bool hasEraseInIoVecMap = false;
    // 监听IO事件
    for ( auto itVecStruct = this->_ioVecMap.begin(); itVecStruct != this->_ioVecMap.end(); hasEraseInIoVecMap = false )
    {
        auto & ioVecStruct = itVecStruct->second;
        auto & ioVec = ioVecStruct.ctxs;

        if ( ioVec.size() > 0 && ioVec[0]->type != ioTimer )
        {
            auto * sockCtx = dynamic_cast<IoSocketCtx *>(ioVec[0]);
            auto sock = sockCtx->sock;
            if ( io::Select::ValidFd( sock->get() ) )
            {
                // 监听错误
                this->_sel.setExceptFd( sock->get() );
            }
        }

        // 监听IO请求
        bool hasEraseInIoVec = false;
        for ( auto it = ioVec.begin(); it != ioVec.end(); hasEraseInIoVec = false )
        {
            auto * ioCtx = *it;

            if ( ioCtx->state == stateNormal )
            {
                if ( ioCtx->type == ioTimer ) // ioTimer
                {
                    auto * timerCtx = dynamic_cast<IoTimerCtx *>(ioCtx);
                    if ( timerCtx->assocCtx ) // 有关联IO，是超时定时器
                    {
                        if ( io::Select::ValidFd( timerCtx->assocCtx->sock->get() ) ) // 关联IO的sock是否有效
                        {
                            auto timerFd = _GetFdByIoCtx(timerCtx);
                            if ( this->_sel.setReadFd(timerFd) )
                            {
                                timerIoCount++;
                            }
                            else
                            {
                                timerCtx->cancel(cancelProactive);
                                timerCtx->changeState(stateCancel);
                                timerCtx->assocCtx->cancel(cancelProactive);
                                timerCtx->assocCtx->changeState(stateCancel);
                            }
                        }
                        else // sockfd 无效
                        {
                            timerCtx->cancel(cancelProactive);
                            timerCtx->changeState(stateCancel);
                            timerCtx->assocCtx->cancel(cancelProactive);
                            timerCtx->assocCtx->changeState(stateCancel);
                        }
                    }
                    else // 普通定时器
                    {
                        auto timerFd = _GetFdByIoCtx(timerCtx);
                        if ( this->_sel.setReadFd(timerFd) )
                        {
                            timerIoCount++;
                        }
                        else
                        {
                            timerCtx->cancel(cancelProactive);
                            timerCtx->changeState(stateCancel);
                        }
                    }
                }
                else // IoSocketCtx series
                {
                    auto * sockIoCtx = dynamic_cast<IoSocketCtx *>(ioCtx);
                    auto sock = sockIoCtx->sock;
                    if ( io::Select::ValidFd( sock->get() ) )
                    {
                        // 监听socket IO
                        switch ( sockIoCtx->type )
                        {
                        case ioAccept:
                            this->_sel.setReadFd( sock->get() );
                            break;
                        case ioConnect:
                            this->_sel.setWriteFd( sock->get() );
                            break;
                        case ioRecv:
                            this->_sel.setReadFd( sock->get() );
                            break;
                        case ioSend:
                            this->_sel.setWriteFd( sock->get() );
                            break;
                        case ioRecvFrom:
                            this->_sel.setReadFd( sock->get() );
                            break;
                        case ioSendTo:
                            this->_sel.setWriteFd( sock->get() );
                            break;
                        }

                        sockIoCount++;
                    }
                    else // sockfd 无效
                    {
                        sockIoCtx->cancel(cancelProactive);
                        sockIoCtx->changeState(stateCancel);
                        if ( sockIoCtx->timerCtx )
                        {
                            sockIoCtx->timerCtx->cancel(cancelProactive);
                            sockIoCtx->timerCtx->changeState(stateCancel);
                        }
                    }
                }
            }

            // 如果已经是end则不能再++it
            if ( !hasEraseInIoVec && it != ioVec.end() ) ++it;
        } // for ( auto it = ioVec.begin(); it != ioVec.end(); hasEraseInIoVec = false )

        // 如果IO映射表已空，则删除该异步对象
        if ( ioVec.empty() )
        {
            itVecStruct = this->_ioVecMap.erase(itVecStruct);
            hasEraseInIoVecMap = true;
        }

        // 如果已经是end则不能再++it
        if ( !hasEraseInIoVecMap && itVecStruct != this->_ioVecMap.end() ) ++itVecStruct;
    }

    this->_sockIoCount = sockIoCount;
    this->_timerIoCount = timerIoCount;
}

void IoEventsData::_handleIoCtxsCallback( int rc )
{
    if ( rc > 0 )
    {
        // 处理wake up事件
        if ( this->_sel.hasReadFd( this->_sockWakeUp.get() ) )
        {
            eiennet::ip::EndPoint ep;
            auto wutData = this->_sockWakeUp.recvFrom( &ep, sizeof(winux::ushort) * 16 );
            size_t n = wutData.size() / sizeof(winux::ushort);
            for ( size_t i = 0; i < n; i++ )
            {
                auto wut = *wutData.getAt<winux::ushort>(i);
                switch ( wut )
                {
                case wutWantRemoveSock:
                    {
                        this->_handleWantRemoveSock();
                    }
                    break;
                }
            }
            rc--;
        }
    }

    // 处理IO事件
    bool hasEraseInIoVecMap = false;
    for ( auto itVecStruct = this->_ioVecMap.begin(); itVecStruct != this->_ioVecMap.end(); hasEraseInIoVecMap = false )
    {
        auto & ioVecStruct = itVecStruct->second;
        auto & ioVec = ioVecStruct.ctxs;

        if ( ioVec.size() > 0 && ioVec[0]->type != ioTimer && rc > 0 )
        {
            auto * sockCtx = dynamic_cast<IoSocketCtx *>(ioVec[0]);
            // Socket出错处理
            auto sock = sockCtx->sock;
            if ( this->_sel.hasExceptFd( sock->get() ) )
            {
                // 调用sock错误处理
                sock->onError(sock);

                // 取消该sock的所有IO事件
                _CancelIoCtxs(&ioVecStruct);

                // 就绪数-1
                rc--;
                continue;
            }
        }

        // 处理该异步对象的IO事件
        bool hasEraseInIoVec = false;
        for ( auto it = ioVec.begin(); it != ioVec.end(); hasEraseInIoVec = false )
        {
            auto * ioCtx = *it;

            if ( rc > 0 )
            {
                if ( ioCtx->state == stateNormal ) // 普通状态
                {
                    if ( ioCtx->type == ioTimer ) // Timer的事件处理
                    {
                        auto * timerCtx = dynamic_cast<IoTimerCtx *>(ioCtx);
                        auto timer = timerCtx->timer; // 定时器对象
                        auto timerFd = _GetFdByIoCtx(timerCtx);
                        if ( this->_sel.hasReadFd(timerFd) )
                        {
                            // 读取timer
                        #if defined(OS_WIN)
                            eiennet::ip::EndPoint ep;
                            timerCtx->_sockSignal.recvFrom( &ep, sizeof(winux::uint64) );
                        #else
                            uint64_t cnt = 0;
                            read( timerFd, &cnt, sizeof(uint64_t) );
                        #endif
                            bool isCurrent;
                            {
                                winux::ScopeGuard guard( timer->getMutex() );
                                isCurrent = timer->_timerCtx == timerCtx;
                            }

                            if ( isCurrent )
                            {
                                if ( timerCtx->cbOk )
                                {
                                    // 调用回调函数
                                    timerCtx->cbOk( timer, timerCtx );
                                }

                                {
                                    winux::ScopeGuard guard( timer->getMutex() );
                                    if ( timer->_timerCtx == timerCtx )
                                    {
                                        if ( timerCtx->periodic == false ) // 非周期
                                        {
                                            {
                                                winux::ScopeUnguard unguard( timer->getMutex() );
                                                timer->unset();
                                                // 已处理，完成这个请求
                                                timerCtx->changeState(stateFinish);
                                            }
                                            timer->_timerCtx = nullptr;
                                        }
                                        else
                                        {
                                            timer->_posted = false;
                                        }
                                    }
                                    else
                                    {
                                        timerCtx->changeState(stateFinish);
                                    }
                                }
                            }
                            else
                            {
                                timerCtx->changeState(stateFinish);
                            }

                            // 就绪数-1
                            rc--;
                        }
                    }
                    else // Socket的事件处理
                    {
                        auto * sockIoCtx = dynamic_cast<IoSocketCtx *>(ioCtx);
                        auto sock = sockIoCtx->sock; // 套接字对象
                        switch ( sockIoCtx->type )
                        {
                        case ioAccept:
                            if ( this->_sel.hasReadFd( sock->get() ) )
                            {
                                auto * accCtx = static_cast<IoAcceptCtx *>(sockIoCtx);
                                _IoSocketCtxClearTimerCtx(accCtx);

                                // 接受客户连接
                                auto clientSock = sock->accept(&accCtx->clientEp);
                                // 处理回调
                                if ( accCtx->cbOk )
                                {
                                    if ( accCtx->cbOk( sock, clientSock, accCtx->clientEp ) )
                                    {
                                        // 重投这个IO请求和Timer
                                        accCtx->startTime = winux::GetUtcTimeMs();
                                        accCtx->startup();
                                    }
                                    else
                                    {
                                        // 已处理，完成这个请求
                                        accCtx->changeState(stateFinish);
                                    }
                                }
                                else
                                {
                                    // 重投这个IO请求和Timer
                                    accCtx->startTime = winux::GetUtcTimeMs();
                                    accCtx->startup();
                                }

                                // 就绪数-1
                                rc--;
                            }
                            break;
                        case ioConnect:
                            if ( this->_sel.hasWriteFd( sock->get() ) )
                            {
                                auto * cnnCtx = static_cast<IoConnectCtx *>(sockIoCtx);
                                _IoSocketCtxClearTimerCtx(cnnCtx);

                                cnnCtx->costTimeMs = winux::GetUtcTimeMs() - cnnCtx->startTime;
                                // 处理回调
                                if ( cnnCtx->cbOk )
                                {
                                    cnnCtx->cbOk( sock, cnnCtx->costTimeMs );
                                }

                                // 已处理，完成这个请求
                                cnnCtx->changeState(stateFinish);

                                // 就绪数-1
                                rc--;
                            }
                            break;
                        case ioRecv:
                            if ( this->_sel.hasReadFd( sock->get() ) )
                            {
                                auto * recvCtx = static_cast<IoRecvCtx *>(sockIoCtx);
                                _IoSocketCtxClearTimerCtx(recvCtx);

                                size_t wantBytes = 0;
                                if ( recvCtx->targetBytes > 0 )
                                {
                                    wantBytes = recvCtx->targetBytes - recvCtx->hadBytes;
                                }
                                else
                                {
                                    wantBytes = sock->getAvailable();
                                }

                                winux::Buffer data = sock->recv(wantBytes);
                                recvCtx->cnnAvail = (bool)data && data.size() > 0;
                                if ( recvCtx->cnnAvail )
                                {
                                    if ( !recvCtx->discard ) recvCtx->data.append(data);
                                    recvCtx->hadBytes += data.size();
                                }

                                if ( recvCtx->hadBytes >= recvCtx->targetBytes || !recvCtx->cnnAvail )
                                {
                                    if ( recvCtx->cnnAvail ) // 连接有效
                                    {
                                        // 处理成功回调
                                        if ( recvCtx->cbOk )
                                        {
                                            recvCtx->cbOk( sock, recvCtx->data );
                                        }
                                    }
                                    else // 连接无效
                                    {
                                        // 处理失败回调
                                        if ( recvCtx->cbFail )
                                        {
                                            recvCtx->cbFail( sock, recvCtx );
                                        }
                                    }

                                    // 已处理，完成这个请求
                                    recvCtx->changeState(stateFinish);
                                }
                                else
                                {
                                    // 重投这个IO请求和Timer
                                    recvCtx->startTime = winux::GetUtcTimeMs();
                                    recvCtx->startup();
                                }

                                // 就绪数-1
                                rc--;
                            }
                            break;
                        case ioSend:
                            if ( this->_sel.hasWriteFd( sock->get() ) )
                            {
                                auto * sendCtx = static_cast<IoSendCtx *>(sockIoCtx);
                                _IoSocketCtxClearTimerCtx(sendCtx);

                                sendCtx->costTimeMs += winux::GetUtcTimeMs() - sendCtx->startTime;

                                if ( sendCtx->hadBytes < sendCtx->data.size() )
                                {
                                    size_t wantBytes = sendCtx->data.size() - sendCtx->hadBytes;
                                    int sendBytes = sock->send( sendCtx->data.getAt<winux::byte>(sendCtx->hadBytes), wantBytes );
                                    if ( sendBytes > 0 )
                                    {
                                        sendCtx->hadBytes += sendBytes;
                                    }
                                    else // sendBytes <= 0
                                    {
                                        sendCtx->sendOk = false;
                                    }
                                }

                                if ( sendCtx->hadBytes >= sendCtx->data.size() || !sendCtx->sendOk )
                                {
                                    if ( sendCtx->sendOk )
                                    {
                                        // 处理成功回调
                                        if ( sendCtx->cbOk )
                                        {
                                            sendCtx->cbOk( sock, sendCtx->data, sendCtx->hadBytes, sendCtx->costTimeMs );
                                        }
                                    }
                                    else
                                    {
                                        // 处理失败回调
                                        if ( sendCtx->cbFail )
                                        {
                                            sendCtx->cbFail( sock, sendCtx );
                                        }
                                    }

                                    // 已处理，完成这个请求
                                    sendCtx->changeState(stateFinish);
                                }
                                else
                                {
                                    // 重投这个IO请求和Timer
                                    sendCtx->startTime = winux::GetUtcTimeMs();
                                    sendCtx->startup();
                                }

                                // 就绪数-1
                                rc--;
                            }
                            break;
                        case ioRecvFrom:
                            if ( this->_sel.hasReadFd( sock->get() ) )
                            {
                                auto * recvFromCtx = static_cast<IoRecvFromCtx *>(sockIoCtx);
                                _IoSocketCtxClearTimerCtx(recvFromCtx);

                                bool ok = true;
                                size_t wantBytes = 0;
                                if ( recvFromCtx->targetBytes > 0 )
                                {
                                    wantBytes = recvFromCtx->targetBytes - recvFromCtx->hadBytes;
                                }
                                else
                                {
                                    wantBytes = sock->getAvailable();
                                }

                                winux::Buffer data = sock->recvFrom( &recvFromCtx->epFrom, wantBytes );
                                ok = (bool)data && data.size() > 0;
                                if ( ok )
                                {
                                    if ( !recvFromCtx->discard ) recvFromCtx->data.append(data);
                                    recvFromCtx->hadBytes += data.size();
                                }

                                if ( recvFromCtx->hadBytes >= recvFromCtx->targetBytes || !ok )
                                {
                                    if ( ok )
                                    {
                                        // 处理成功回调
                                        if ( recvFromCtx->cbOk )
                                        {
                                            recvFromCtx->cbOk( sock, recvFromCtx->data, recvFromCtx->epFrom );
                                        }
                                    }
                                    else
                                    {
                                        // 处理失败回调
                                        if ( recvFromCtx->cbFail )
                                        {
                                            recvFromCtx->cbFail( sock, recvFromCtx );
                                        }
                                    }

                                    // 已处理，完成这个请求
                                    recvFromCtx->changeState(stateFinish);
                                }
                                else
                                {
                                    // 重投这个IO请求和Timer
                                    recvFromCtx->startTime = winux::GetUtcTimeMs();
                                    recvFromCtx->startup();
                                }

                                // 就绪数-1
                                rc--;
                            }
                            break;
                        case ioSendTo:
                            if ( this->_sel.hasWriteFd( sock->get() ) )
                            {
                                auto * sendToCtx = static_cast<IoSendToCtx *>(sockIoCtx);
                                _IoSocketCtxClearTimerCtx(sendToCtx);

                                bool ok = true;
                                sendToCtx->costTimeMs += winux::GetUtcTimeMs() - sendToCtx->startTime;

                                if ( sendToCtx->hadBytes < sendToCtx->data.size() )
                                {
                                    size_t wantBytes = sendToCtx->data.size() - sendToCtx->hadBytes;
                                    int sendBytes = sock->sendTo( *sendToCtx->epTo.get(), sendToCtx->data.getAt<winux::byte>(sendToCtx->hadBytes), wantBytes );
                                    if ( sendBytes > 0 )
                                    {
                                        sendToCtx->hadBytes += sendBytes;
                                    }
                                    else // sendBytes <= 0
                                    {
                                        ok = false;
                                    }
                                }

                                if ( sendToCtx->hadBytes >= sendToCtx->data.size() || !ok )
                                {
                                    if ( ok )
                                    {
                                        // 处理成功回调
                                        if ( sendToCtx->cbOk )
                                        {
                                            sendToCtx->cbOk( sock, sendToCtx->data, sendToCtx->hadBytes, sendToCtx->costTimeMs );
                                        }
                                    }
                                    else
                                    {
                                        // 处理失败回调
                                        if ( sendToCtx->cbFail )
                                        {
                                            sendToCtx->cbFail( sock, sendToCtx );
                                        }
                                    }

                                    // 已处理，完成这个请求
                                    sendToCtx->changeState(stateFinish);
                                }
                                else
                                {
                                    // 重投这个IO请求和Timer
                                    sendToCtx->startTime = winux::GetUtcTimeMs();
                                    sendToCtx->startup();
                                }

                                // 就绪数-1
                                rc--;
                            }
                            break;
                        }
                    }
                } // if ( ioCtx->state == stateNormal )
            }
            else // rc <= 0
            {
                break;
            }

            // 如果已经是`end`则不能再`++it`
            if ( !hasEraseInIoVec && it != ioVec.end() ) ++it;
        } // for ( auto it = ioVec.begin(); it != ioVec.end(); hasEraseInIoVec = false )

        // 如果IO映射表已空，则删除该异步对象
        if ( ioVec.empty() )
        {
            itVecStruct = this->_ioVecMap.erase(itVecStruct);
            hasEraseInIoVecMap = true;
        }

        // 如果已经是`end`则不能再`++it`
        if ( !hasEraseInIoVecMap && itVecStruct != this->_ioVecMap.end() ) ++itVecStruct;
    }
}

void IoEventsData::_handleIoCtxsTimeoutAndDelete()
{
    bool hasEraseInIoVecMap = false;
    // 枚举IO对象
    for ( auto itVecStruct = this->_ioVecMap.begin(); itVecStruct != this->_ioVecMap.end(); hasEraseInIoVecMap = false )
    {
        auto & ioVecStruct = itVecStruct->second;
        auto & ioVec = itVecStruct->second.ctxs;

        // 枚举IO请求
        bool hasEraseInIoVec = false;
        for ( auto it = ioVec.begin(); it != ioVec.end(); hasEraseInIoVec = false )
        {
            auto * ioCtx = *it;

            if ( ioCtx->state != stateNormal ) // 不是普通状态
            {
                if ( ioCtx->type == ioTimer ) // Timer的事件处理
                {
                    it = ioVec.erase(it); // 删除已取消或者已完成的IO事件
                    hasEraseInIoVec = true;
                    // 删除这个IoCtx
                    ioCtx->decRef();
                }
                else // Socket的事件处理
                {
                    auto * sockCtx = dynamic_cast<IoSocketCtx *>(ioCtx);
                    if ( ioCtx->state == stateCancel && ioCtx->cancelType == cancelTimeout ) // 超时取消，处理超时响应
                    {
                        switch ( sockCtx->type )
                        {
                        case ioAccept:
                            {
                                auto * ctx = static_cast<IoAcceptCtx *>(sockCtx);
                                if ( ctx->cbTimeout )
                                {
                                    if ( ctx->cbTimeout( ctx->sock, ctx ) )
                                    {
                                        ctx->state = stateNormal; // 重新设置为正常状态
                                        // 重投这个IO请求和Timer
                                        ctx->startTime = winux::GetUtcTimeMs();
                                        ctx->startup();
                                    }
                                    else
                                    {
                                        it = ioVec.erase(it); // 删除已取消或者已完成的IO事件
                                        hasEraseInIoVec = true;
                                        // 删除这个IoCtx
                                        ioCtx->decRef();
                                    }
                                }
                                else
                                {
                                    ctx->state = stateNormal; // 重新设置为正常状态
                                    // 重投这个IO请求和Timer
                                    ctx->startTime = winux::GetUtcTimeMs();
                                    ctx->startup();
                                }
                            }
                            break;
                        case ioConnect:
                            {
                                auto * ctx = static_cast<IoConnectCtx *>(sockCtx);
                                if ( ctx->cbTimeout )
                                {
                                    ctx->cbTimeout( ctx->sock, ctx );
                                }

                                it = ioVec.erase(it); // 删除已取消或者已完成的IO事件
                                hasEraseInIoVec = true;
                                // 删除这个IoCtx
                                ioCtx->decRef();
                            }
                            break;
                        case ioRecv:
                            {
                                auto * ctx = static_cast<IoRecvCtx *>(sockCtx);
                                if ( ctx->cbTimeout )
                                {
                                    ctx->cbTimeout( ctx->sock, ctx );
                                }

                                it = ioVec.erase(it); // 删除已取消或者已完成的IO事件
                                hasEraseInIoVec = true;
                                // 删除这个IoCtx
                                ioCtx->decRef();
                            }
                            break;
                        case ioSend:
                            {
                                auto * ctx = static_cast<IoSendCtx *>(sockCtx);
                                if ( ctx->cbTimeout )
                                {
                                    ctx->cbTimeout( ctx->sock, ctx );
                                }

                                it = ioVec.erase(it); // 删除已取消或者已完成的IO事件
                                hasEraseInIoVec = true;
                                // 删除这个IoCtx
                                ioCtx->decRef();
                            }
                            break;
                        case ioRecvFrom:
                            {
                                auto * ctx = static_cast<IoRecvFromCtx *>(sockCtx);
                                if ( ctx->cbTimeout )
                                {
                                    ctx->cbTimeout( ctx->sock, ctx );
                                }

                                it = ioVec.erase(it); // 删除已取消或者已完成的IO事件
                                hasEraseInIoVec = true;
                                // 删除这个IoCtx
                                ioCtx->decRef();
                            }
                            break;
                        case ioSendTo:
                            {
                                auto * ctx = static_cast<IoSendToCtx *>(sockCtx);
                                if ( ctx->cbTimeout )
                                {
                                    ctx->cbTimeout( ctx->sock, ctx );
                                }

                                it = ioVec.erase(it); // 删除已取消或者已完成的IO事件
                                hasEraseInIoVec = true;
                                // 删除这个IoCtx
                                ioCtx->decRef();
                            }
                            break;
                        }
                    }
                    else // ioCtx->state != stateCancel || ioCtx->cancelType != cancelTimeout
                    {
                        it = ioVec.erase(it); // 删除已取消或者已完成的IO事件
                        hasEraseInIoVec = true;
                        // 删除这个IoCtx
                        ioCtx->decRef();
                    }
                }
            } // ioCtx->state != stateNormal

            // 如果已经是end则不能再++it
            if ( !hasEraseInIoVec && it != ioVec.end() ) ++it;
        } // for ( auto it = ioVec.begin(); it != ioVec.end(); hasEraseInIoVec = false )

        // 如果IO映射表已空，则删除该异步对象
        if ( ioVec.empty() )
        {
            itVecStruct = this->_ioVecMap.erase(itVecStruct);
            hasEraseInIoVecMap = true;
        }

        // 如果已经是end则不能再++it
        if ( !hasEraseInIoVecMap && itVecStruct != this->_ioVecMap.end() ) ++itVecStruct;
    }
}

void IoEventsData::_handleWantRemoveSock()
{
    winux::ScopeGuard guard(this->_mtxWantRemoveSocks);
    for ( auto & sock : this->_wantRemoveSocks )
    {
        // 移除`_ioVecNap`中的socket IoCtxs
        auto itVecStruct = this->_ioVecMap.find( sock->get() );
        if ( itVecStruct != this->_ioVecMap.end() )
        {
            for ( auto * ioCtx : itVecStruct->second.ctxs )
            {
                _IoSocketCtxClearTimerCtx( dynamic_cast<IoSocketCtx *>(ioCtx) );
                ioCtx->cancel(cancelRemove);
                ioCtx->changeState(stateCancel);
            }
        }

        // 移除未投递的socket IoCtxs
        {
            winux::ScopeGuard guard(this->_mtxPreIoCtxs);
            for ( auto it = this->_preIoCtxs.begin(); it != this->_preIoCtxs.end(); )
            {
                auto * ioCtx = *it;
                if ( ioCtx->type != ioTimer )
                {
                    auto * sockCtx = dynamic_cast<IoSocketCtx *>(ioCtx);
                    if ( sockCtx->sock.get() == sock.get() )
                    {
                        sockCtx->decRef();
                        it = this->_preIoCtxs.erase(it);
                    }
                    else
                    {
                        it++;
                    }
                }
                else
                {
                    it++;
                }
            }
        }
    }
    this->_wantRemoveSocks.clear();
}

void IoEventsData::wakeUpTrigger( WakeUpType type )
{
    winux::ushort t = (winux::ushort)type;
    _sockWakeUp.sendTo( eiennet::ip::EndPoint( "127.0.0.1", _portSockWakeUp ), &t, sizeof(t) );
}

void IoEventsData::prePost( IoCtx * ioCtx )
{
    winux::ScopeGuard guard(this->_mtxPreIoCtxs);
    this->_preIoCtxs.push_back(ioCtx);
}

void IoEventsData::post( IoCtx * ioCtx )
{
    auto fd = _GetFdByIoCtx(ioCtx);
    auto & ioVecStruct = this->_ioVecMap[fd];
    auto & ioVec = ioVecStruct.ctxs;

    ioVec.push_back(ioCtx);

    //switch ( ioCtx->type )
    //{
    //case ioTimer:
    //    {
    //        auto * timerCtx = dynamic_cast<IoTimerCtx *>(ioCtx);
    //        auto timerFd = _GetFdByIoCtx(timerCtx);
    //        auto itVecStruct = this->_ioVecMap.find(timerFd);
    //        if ( itVecStruct != this->_ioVecMap.end() ) // 已存在此timer
    //        {
    //            auto & ioVecStruct = itVecStruct->second;
    //            auto & ioVec = ioVecStruct.ctxs;
    //            // 一个定时器只会绑定一个IoTimerCtx，因此判断是否存在
    //            auto it = std::find( ioVec.begin(), ioVec.end(), ioCtx );
    //            if ( it != ioVec.end() ) // 已存在此IoCtx
    //            {
    //                //auto * existingTimerCtx = dynamic_cast<IoTimerCtx *>(*it);
    //                //auto timer = existingTimerCtx->timer;
    //                //if ( timer->stop() )
    //                //{
    //                //    existingTimerCtx->decRef();
    //                //    // 删除已释放的`IoTimerCtx`
    //                //    ioVec.erase(it);
    //                //}
    //            }
    //            else
    //            {
    //                ioVec.push_back(timerCtx);
    //            }
    //        }
    //        else // 未存在此timer
    //        {
    //            auto & ioVecStruct = this->_ioVecMap[timerFd];
    //            auto & ioVec = ioVecStruct.ctxs;
    //            ioVec.push_back(timerCtx);
    //        }
    //    }
    //    break;
    //default:
    //    {
    //        auto * sockCtx = dynamic_cast<IoSocketCtx *>(ioCtx);
    //        auto sockFd = _GetFdByIoCtx(sockCtx);
    //        auto itVecStruct = this->_ioVecMap.find(sockFd);
    //        if ( itVecStruct != this->_ioVecMap.end() ) // 已存在此socket
    //        {
    //            auto & ioVecStruct = itVecStruct->second;
    //            auto & ioVec = ioVecStruct.ctxs;
    //            auto it = std::find_if( ioVec.begin(), ioVec.end(), [ioCtx] ( IoCtx * e ) { return e->type == ioCtx->type; } );
    //            if ( it != ioVec.end() ) // 已存在此类型的IoCtx
    //            {
    //                auto * existingCtx = dynamic_cast<IoSocketCtx *>(*it);
    //                if ( existingCtx->timerCtx ) // 如果有超时IO
    //                {
    //                    auto timerFd = _GetFdByIoCtx(existingCtx->timerCtx);
    //                    auto timer = existingCtx->timerCtx->timer;
    //                    existingCtx->timerCtx->assocCtx = nullptr; // 解除关联
    //                    if ( timer->stop() )
    //                    {
    //                        existingCtx->timerCtx->decRef();
    //                        // 删除关联的超时timer
    //                        this->_ioVecMap.erase(timerFd);
    //                    }
    //                    existingCtx->timerCtx = nullptr; // 解除关联
    //                }
    //                existingCtx->decRef(); // 释放已存在的IoCtx
    //                ioVec.erase(it);
    //
    //                ioVec.push_back(sockCtx);
    //            }
    //            else // 未存在此类型的IoCtx
    //            {
    //                ioVec.push_back(sockCtx);
    //            }
    //        }
    //        else // 未存在此socket
    //        {
    //            auto & ioVecStruct = this->_ioVecMap[sockFd];
    //            auto & ioVec = ioVecStruct.ctxs;
    //            ioVec.push_back(sockCtx);
    //        }
    //    }
    //    break;
    //}
}

// class IoServiceThread ----------------------------------------------------------------------
void IoServiceThread::run()
{
    _SelectWorkerFunc( this->_serv, this, this->_ioEvents, &this->_stop );
}

void IoServiceThread::timerTrigger( io::IoTimerCtx * timerCtx )
{
    auto myTimerCtx = static_cast<IoTimerCtx *>(timerCtx);
#if defined(OS_WIN)
    winux::uint64 cnt = 1;
    myTimerCtx->_sockSignal.sendTo( eiennet::ip::EndPoint( "127.0.0.1", myTimerCtx->_portSockSignal ), &cnt, sizeof(cnt) );
#else

#endif
}

// class IoService ----------------------------------------------------------------------------
IoService::IoService( size_t threadCount ) : _stop(false)
{
    // 创建工作线程组
    this->_group.create<IoServiceThread>( threadCount, this );
    // 设置模型类型
    this->_model = modelSelect;
}

void IoService::stop()
{
    this->_stop = true;
    this->_ioEvents.wakeUpTrigger(IoEventsData::wutWantStop);
    for ( size_t i = 0; i < _group.count(); i++ )
    {
        // 给每个线程投递退出信号
        auto * th = this->getThread<IoServiceThread>(i);
        th->_stop = true;
        th->_ioEvents.wakeUpTrigger(IoEventsData::wutWantStop);
    }
}

int IoService::run()
{
    this->_group.startup();
    _SelectWorkerFunc( this, nullptr, this->_ioEvents, &this->_stop );
    this->_group.wait();

    return 0;
}

bool IoAcceptCtx::startup()
{
    IoEventsData & ioEvents = this->sock->getThread() ? this->sock->getThread<IoServiceThread>()->_ioEvents : this->sock->getService<IoService>()->_ioEvents;

    // 超时处理
    if ( this->timeoutMs != -1 )
    {
        eiennet::async::Timer::New( this->sock->getService() )->waitAsyncEx( this->timeoutMs, false, [&ioEvents] ( TimerSharedPtr timer, io::IoTimerCtx * timerCtx ) {
            _IoSocketCtxTimeoutCallback( timer, timerCtx, ioEvents );
        }, this, this->sock->getThread() );
    }

    return true;
}

void IoService::postAccept( SocketSharedPtr sock, IoAcceptCtx::OkFn cbOk, winux::uint64 timeoutMs, IoAcceptCtx::TimeoutFn cbTimeout, io::IoServiceThread * th )
{
    this->associate( sock, th );

    auto * ctx = IoAcceptCtx::New();
    ctx->timeoutMs = timeoutMs;
    ctx->sock = sock;
    ctx->cbOk = cbOk;
    ctx->cbTimeout = cbTimeout;

    IoEventsData & ioEvents = sock->getThread() ? sock->getThread<IoServiceThread>()->_ioEvents : this->_ioEvents;

    // 投递 IO
    ioEvents.prePost(ctx);

    // 唤醒更新
    ioEvents.wakeUpTrigger(IoEventsData::wutWantUpdate);
}

bool IoConnectCtx::startup()
{
    IoEventsData & ioEvents = this->sock->getThread() ? this->sock->getThread<IoServiceThread>()->_ioEvents : this->sock->getService<IoService>()->_ioEvents;

    this->sock->connect( *this->ep.get() );

    // 超时处理
    if ( this->timeoutMs != -1 )
    {
        eiennet::async::Timer::New( this->sock->getService() )->waitAsyncEx( this->timeoutMs, false, [&ioEvents] ( TimerSharedPtr timer, io::IoTimerCtx * timerCtx ) {
            _IoSocketCtxTimeoutCallback( timer, timerCtx, ioEvents );
        }, this, this->sock->getThread() );
    }

    return true;
}

void IoService::postConnect( SocketSharedPtr sock, eiennet::EndPoint const & ep, IoConnectCtx::OkFn cbOk, winux::uint64 timeoutMs, IoConnectCtx::TimeoutFn cbTimeout, io::IoServiceThread * th )
{
    if ( !sock->_tryCreate( ep.getAddrFamily(), true, eiennet::Socket::sockStream, true, eiennet::Socket::protoUnspec, false ) ) return;

    this->associate( sock, th );

    auto * ctx = IoConnectCtx::New();
    ctx->timeoutMs = timeoutMs;
    ctx->sock = sock;
    ctx->cbOk = cbOk;
    ctx->cbTimeout = cbTimeout;
    ctx->ep.attachNew( ep.clone() );

    IoEventsData & ioEvents = sock->getThread() ? sock->getThread<IoServiceThread>()->_ioEvents : this->_ioEvents;

    // 投递 IO
    ioEvents.prePost(ctx);

    // 唤醒更新
    ioEvents.wakeUpTrigger(IoEventsData::wutWantUpdate);
}

bool IoRecvCtx::startup()
{
    IoEventsData & ioEvents = this->sock->getThread() ? this->sock->getThread<IoServiceThread>()->_ioEvents : this->sock->getService<IoService>()->_ioEvents;

    // 超时处理
    if ( this->timeoutMs != -1 )
    {
        eiennet::async::Timer::New( this->sock->getService() )->waitAsyncEx( this->timeoutMs, false, [&ioEvents] ( TimerSharedPtr timer, io::IoTimerCtx * timerCtx ) {
            _IoSocketCtxTimeoutCallback( timer, timerCtx, ioEvents );
        }, this, this->sock->getThread() );
    }

    return true;
}

void IoService::postRecv( SocketSharedPtr sock, bool discard, size_t targetSize, IoRecvCtx::OkFn cbOk, IoRecvCtx::FailFn cbFail, winux::uint64 timeoutMs, IoRecvCtx::TimeoutFn cbTimeout, io::IoServiceThread * th )
{
    this->associate( sock, th );

    auto * ctx = IoRecvCtx::New();
    ctx->timeoutMs = timeoutMs;
    ctx->sock = sock;
    ctx->cbOk = cbOk;
    ctx->cbFail = cbFail;
    ctx->cbTimeout = cbTimeout;
    ctx->targetBytes = targetSize;
    ctx->discard = discard;

    IoEventsData & ioEvents = sock->getThread() ? sock->getThread<IoServiceThread>()->_ioEvents : this->_ioEvents;

    // 投递 IO
    ioEvents.prePost(ctx);

    // 唤醒更新
    ioEvents.wakeUpTrigger(IoEventsData::wutWantUpdate);
}

bool IoSendCtx::startup()
{
    IoEventsData & ioEvents = this->sock->getThread() ? this->sock->getThread<IoServiceThread>()->_ioEvents : this->sock->getService<IoService>()->_ioEvents;

    // 超时处理
    if ( this->timeoutMs != -1 )
    {
        eiennet::async::Timer::New( this->sock->getService() )->waitAsyncEx( this->timeoutMs, false, [&ioEvents] ( TimerSharedPtr timer, io::IoTimerCtx * timerCtx ) {
            _IoSocketCtxTimeoutCallback( timer, timerCtx, ioEvents );
        }, this, this->sock->getThread() );
    }

    return true;
}

void IoService::postSend( SocketSharedPtr sock, winux::Buffer && data, IoSendCtx::OkFn cbOk, IoSendCtx::FailFn cbFail, winux::uint64 timeoutMs, IoSendCtx::TimeoutFn cbTimeout, io::IoServiceThread * th )
{
    this->associate( sock, th );

    auto * ctx = IoSendCtx::New();
    ctx->timeoutMs = timeoutMs;
    ctx->sock = sock;
    ctx->cbOk = cbOk;
    ctx->cbFail = cbFail;
    ctx->cbTimeout = cbTimeout;
    ctx->data = std::move(data);

    IoEventsData & ioEvents = sock->getThread() ? sock->getThread<IoServiceThread>()->_ioEvents : this->_ioEvents;

    // 投递 IO
    ioEvents.prePost(ctx);

    // 唤醒更新
    ioEvents.wakeUpTrigger(IoEventsData::wutWantUpdate);
}

bool IoRecvFromCtx::startup()
{
    IoEventsData & ioEvents = this->sock->getThread() ? this->sock->getThread<IoServiceThread>()->_ioEvents : this->sock->getService<IoService>()->_ioEvents;

    // 超时处理
    if ( this->timeoutMs != -1 )
    {
        eiennet::async::Timer::New( this->sock->getService() )->waitAsyncEx( this->timeoutMs, false, [&ioEvents] ( TimerSharedPtr timer, io::IoTimerCtx * timerCtx ) {
            _IoSocketCtxTimeoutCallback( timer, timerCtx, ioEvents );
        }, this, this->sock->getThread() );
    }

    return true;
}

void IoService::postRecvFrom( SocketSharedPtr sock, bool discard, size_t targetSize, IoRecvFromCtx::OkFn cbOk, IoRecvFromCtx::FailFn cbFail, winux::uint64 timeoutMs, IoRecvFromCtx::TimeoutFn cbTimeout, io::IoServiceThread * th )
{
    this->associate( sock, th );

    auto * ctx = IoRecvFromCtx::New();
    ctx->timeoutMs = timeoutMs;
    ctx->sock = sock;
    ctx->cbOk = cbOk;
    ctx->cbFail = cbFail;
    ctx->cbTimeout = cbTimeout;
    ctx->targetBytes = targetSize;
    ctx->discard = discard;

    IoEventsData & ioEvents = sock->getThread() ? sock->getThread<IoServiceThread>()->_ioEvents : this->_ioEvents;

    // 投递 IO
    ioEvents.prePost(ctx);

    // 唤醒更新
    ioEvents.wakeUpTrigger(IoEventsData::wutWantUpdate);
}

bool IoSendToCtx::startup()
{
    IoEventsData & ioEvents = this->sock->getThread() ? this->sock->getThread<IoServiceThread>()->_ioEvents : this->sock->getService<IoService>()->_ioEvents;

    // 超时处理
    if ( this->timeoutMs != -1 )
    {
        eiennet::async::Timer::New( this->sock->getService() )->waitAsyncEx( this->timeoutMs, false, [&ioEvents] ( TimerSharedPtr timer, io::IoTimerCtx * timerCtx ) {
            _IoSocketCtxTimeoutCallback( timer, timerCtx, ioEvents );
        }, this, this->sock->getThread() );
    }

    return true;
}

void IoService::postSendTo( SocketSharedPtr sock, eiennet::EndPoint const & ep, winux::Buffer && data, IoSendToCtx::OkFn cbOk, IoSendToCtx::FailFn cbFail, winux::uint64 timeoutMs, IoSendToCtx::TimeoutFn cbTimeout, io::IoServiceThread * th )
{
    this->associate( sock, th );

    auto * ctx = IoSendToCtx::New();
    ctx->timeoutMs = timeoutMs;
    ctx->sock = sock;
    ctx->cbOk = cbOk;
    ctx->cbFail = cbFail;
    ctx->cbTimeout = cbTimeout;
    ctx->data = std::move(data);
    ctx->epTo.attachNew( ep.clone() );

    IoEventsData & ioEvents = sock->getThread() ? sock->getThread<IoServiceThread>()->_ioEvents : this->_ioEvents;

    // 投递 IO
    ioEvents.prePost(ctx);

    // 唤醒更新
    ioEvents.wakeUpTrigger(IoEventsData::wutWantUpdate);
}

bool IoTimerCtx::startup()
{
    this->timer->set( this->timeoutMs, this->periodic );
    return true;
}

void IoService::postTimer( TimerSharedPtr timer, winux::uint64 timeoutMs, bool periodic, IoTimerCtx::OkFn cbOk, IoSocketCtx * assocCtx, io::IoServiceThread * th )
{
    IoTimerCtx * timerCtx = nullptr;
    {
        winux::ScopeGuard guard( timer->getMutex() );
        timer->_posted = false;
        if ( timer->_timerCtx )
        {
            timerCtx = static_cast<IoTimerCtx *>(timer->_timerCtx);
        }
        else
        {
            timerCtx = IoTimerCtx::New();
            timer->_timerCtx = timerCtx;
        }
    }

    if ( !timerCtx ) return;

    timerCtx->timeoutMs = timeoutMs;
    timerCtx->cbOk = cbOk; // 回调函数
    timerCtx->timer = timer;
    timerCtx->periodic = periodic;

    if ( assocCtx ) // 关联的IoSocketCtx
    {
        timerCtx->assocCtx = assocCtx;
        assocCtx->timerCtx = timerCtx;
    }

    // 分配处理线程
    if ( !timer->getThread() )
    {
        timer->setThread( th != (IoServiceThread *)-1 ? th : this->getMinWeightThread() );
        if ( timer->getThread() ) timer->getThread()->incWeight(); // 增加线程负载权重
    }

    IoEventsData & ioEvents = timer->getThread() ? timer->getThread<IoServiceThread>()->_ioEvents : this->_ioEvents;

    // 投递 IO
    ioEvents.prePost(timerCtx);

    // 如果有关联的IoSocketCtx就不必唤醒更新，因为IoSocketCtx投递时会唤醒
    if ( !assocCtx ) ioEvents.wakeUpTrigger(IoEventsData::wutWantUpdate);
}

void IoService::timerTrigger( io::IoTimerCtx * timerCtx )
{
    auto myTimerCtx = static_cast<IoTimerCtx *>(timerCtx);
#if defined(OS_WIN)
    winux::uint64 cnt = 1;
    myTimerCtx->_sockSignal.sendTo( eiennet::ip::EndPoint( "127.0.0.1", myTimerCtx->_portSockSignal ), &cnt, sizeof(cnt) );
#endif
}

void IoService::removeSock( SocketSharedPtr sock )
{
    if ( !sock ) return;
    IoEventsData & ioEvents = sock->getThread() ? sock->getThread<IoServiceThread>()->_ioEvents : this->_ioEvents;
    winux::ScopeGuard guard(ioEvents._mtxWantRemoveSocks);
    ioEvents._wantRemoveSocks.push_back(sock);
    ioEvents.wakeUpTrigger(IoEventsData::wutWantRemoveSock);
}

bool IoService::associate( SocketSharedPtr sock, io::IoServiceThread * th )
{
    if ( sock->getThread() == nullptr )
    {
        sock->setThread( th != (IoServiceThread *)-1 ? th : this->getMinWeightThread() );
        if ( sock->getThread() != nullptr )
        {
            sock->getThread()->incWeight(); // 增加线程负载权重
            return true;
        }
        else // sock->getThread() == nullptr
        {
        }
    }
    return true;
}


} // namespace select


} // namespace io


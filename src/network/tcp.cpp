#include "tcp.hpp"
#include <algorithm>
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef _WIN32_WINNT
#define _WIN32_WINNT 0x0601
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#else
#include <sys/socket.h>
#include <sys/select.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <fcntl.h>
#include <unistd.h>
#include <cerrno>
#endif
namespace Network {
namespace {
#ifdef _WIN32
using Socket=SOCKET;
constexpr auto bad=INVALID_SOCKET;
bool startup(){static const bool ready=[](){WSADATA d{};return WSAStartup(MAKEWORD(2,2),&d)==0;}();return ready;}
int errorCode(){return WSAGetLastError();}
bool pending(int n){return n==WSAEWOULDBLOCK||n==WSAEINPROGRESS||n==WSAEALREADY;}
void release(Socket s){closesocket(s);}
bool nonblock(Socket s){u_long value=1;return ioctlsocket(s,FIONBIO,&value)==0;}
using SockLen=int;
#else
using Socket=int;
constexpr Socket bad=-1;
bool startup(){return true;}
int errorCode(){return errno;}
bool pending(int n){return n==EWOULDBLOCK||n==EAGAIN||n==EINPROGRESS||n==EALREADY||n==EINTR;}
void release(Socket s){::close(s);}
bool nonblock(Socket s){int flags=fcntl(s,F_GETFL,0);return flags>=0&&fcntl(s,F_SETFL,flags|O_NONBLOCK)==0;}
using SockLen=socklen_t;
#endif
Socket native(std::uintptr_t s){return static_cast<Socket>(s);}
void fast(Socket s){int one=1;setsockopt(s,IPPROTO_TCP,TCP_NODELAY,reinterpret_cast<const char*>(&one),sizeof(one));}
constexpr std::size_t maxLine=1024*1024,maxQueue=4*maxLine;
}
void Tcp::close(){if(open())release(native(handle));handle=invalid;connecting=false;incoming.clear();outgoing.clear();}
bool Tcp::fail(const char* message){problem=message;close();return false;}
bool Tcp::listen(unsigned short port){
    close();problem.clear();if(!startup())return fail("Socket initialization failed");
    auto s=::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);if(s==bad)return fail("Socket creation failed");handle=static_cast<std::uintptr_t>(s);
#ifndef _WIN32
    int one=1;setsockopt(s,SOL_SOCKET,SO_REUSEADDR,reinterpret_cast<const char*>(&one),sizeof(one));
#endif
    sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(port);a.sin_addr.s_addr=htonl(INADDR_ANY);
    if(::bind(s,reinterpret_cast<sockaddr*>(&a),sizeof(a))!=0||::listen(s,SOMAXCONN)!=0||!nonblock(s))return fail("Cannot listen on LAN port (already in use?)");
    return true;
}
bool Tcp::connect(const std::string& ipv4,unsigned short port){
    close();problem.clear();if(!startup())return fail("Socket initialization failed");
    sockaddr_in a{};a.sin_family=AF_INET;a.sin_port=htons(port);
    if(inet_pton(AF_INET,ipv4.c_str(),&a.sin_addr)!=1)return fail("Enter a valid IPv4 address");
    auto s=::socket(AF_INET,SOCK_STREAM,IPPROTO_TCP);if(s==bad)return fail("Socket creation failed");handle=static_cast<std::uintptr_t>(s);
    if(!nonblock(s))return fail("Cannot set nonblocking mode");
    fast(s);
    if(::connect(s,reinterpret_cast<sockaddr*>(&a),sizeof(a))!=0){if(!pending(errorCode()))return fail("Cannot connect to host");connecting=true;}
    return true;
}
bool Tcp::accept(Tcp& peer){
    if(!ready()||peer.open())return false;
    auto s=::accept(native(handle),nullptr,nullptr);if(s==bad)return false;
    if(!nonblock(s)){release(s);return false;}fast(s);peer.problem.clear();peer.handle=static_cast<std::uintptr_t>(s);return true;
}
bool Tcp::send(const std::string& line){
    if(!open()||line.size()>maxLine||line.find('\n')!=std::string::npos||outgoing.size()+line.size()+1>maxQueue)return fail("LAN send queue limit");
    outgoing+=line;outgoing+='\n';return true;
}
bool Tcp::poll(std::vector<std::string>& messages){
    if(!open())return false;
    const auto s=native(handle);
    if(connecting){
        fd_set write,err;FD_ZERO(&write);FD_ZERO(&err);FD_SET(s,&write);FD_SET(s,&err);timeval tv{};
#ifdef _WIN32
        int n=select(0,nullptr,&write,&err,&tv);
#else
        int n=select(s+1,nullptr,&write,&err,&tv);
#endif
        if(n<0)return fail("Connection check failed");
        if(!n)return true;
        int result=0;SockLen length=sizeof(result);
        if(getsockopt(s,SOL_SOCKET,SO_ERROR,reinterpret_cast<char*>(&result),&length)!=0||result)return fail("Cannot connect to host");
        connecting=false;
    }
    if(!outgoing.empty()){
#ifdef _WIN32
        const int flags=0;
#else
        const int flags=MSG_NOSIGNAL;
#endif
        auto n=::send(s,outgoing.data(),static_cast<int>(std::min<std::size_t>(outgoing.size(),65536)),flags);
        if(n>0)outgoing.erase(0,static_cast<std::size_t>(n));else if(n==0||!pending(errorCode()))return fail("Connection lost while sending");
    }
    char buffer[8192];
    for(int i=0;i<64;++i){
        auto n=::recv(s,buffer,sizeof(buffer),0);
        if(n==0)return fail("Peer disconnected");
        if(n<0){if(pending(errorCode()))break;return fail("Connection lost while receiving");}
        incoming.append(buffer,static_cast<std::size_t>(n));
        std::size_t start=0,end;
        while((end=incoming.find('\n',start))!=std::string::npos){
            if(end-start>maxLine||messages.size()>=512)return fail("LAN message limit");
            messages.push_back(incoming.substr(start,end-start));start=end+1;
        }
        if(start)incoming.erase(0,start);
        if(incoming.size()>maxLine)return fail("LAN message too large");
    }
    return true;
}
}

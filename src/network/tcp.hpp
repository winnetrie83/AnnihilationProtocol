#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace Network {
inline constexpr int lanProtocol=72;
struct HostInfo {std::string address,name,map;unsigned short port=0;int used=0,free=0,teams=0,ping=-1;double seen=0;};
class Discovery {
public:
    Discovery() = default;
    ~Discovery(){close();}
    // Discovery is eigenaar van een UDP-socket. Kopiëren zou dezelfde socket
    // aan twee objecten toewijzen, waardoor die tweemaal gesloten kan worden.
    Discovery(const Discovery&) = delete;
    Discovery& operator=(const Discovery&) = delete;
    bool open(bool host);
    void close();
    void poll(const std::string& advertisement={});
    const std::vector<HostInfo>& hosts()const{return entries;}
    const std::string& error()const{return problem;}
private:
    std::uintptr_t handle=~std::uintptr_t(0);
    bool hosting=false;
    double next=0;
    std::vector<HostInfo> entries;
    std::string problem;
    std::vector<std::uint32_t> broadcasts;
};

// Nonblocking, newline-framed TCP. No graphics or platform headers in the public interface.
class Tcp {
public:
    Tcp()=default;
    ~Tcp(){close();}
    Tcp(const Tcp&)=delete;
    Tcp& operator=(const Tcp&)=delete;
    bool listen(unsigned short port);
    bool connect(const std::string& ipv4,unsigned short port);
    bool accept(Tcp& peer);
    void swap(Tcp& other) noexcept;
    bool poll(std::vector<std::string>& messages);
    bool send(const std::string& line);
    void close();
    bool open()const{return handle!=invalid;}
    bool ready()const{return open()&&!connecting;}
    const std::string& error()const{return problem;}
private:
    static constexpr std::uintptr_t invalid=~std::uintptr_t(0);
    std::uintptr_t handle=invalid;
    bool connecting=false;
    std::string incoming,outgoing,problem;
    bool fail(const char* message);
};
}



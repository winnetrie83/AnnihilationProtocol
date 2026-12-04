#pragma once
#include <cstdint>
#include <string>
#include <vector>
namespace Network {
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

#pragma once
#include "tcp.hpp"
#include "world.hpp"
#include "commander_ai.hpp"
#include <array>
#include <filesystem>
#include <chrono>
#include <string>
#include <vector>
#include <deque>
namespace Network {
inline constexpr unsigned short lanPort=27643;
struct Request {
    enum Kind { Action, Build, Deploy, Order } kind=Action;
    int a=0,b=0;
    float aim=0;
};
struct Slot {unsigned id=0;std::uint8_t team=0;bool ready=false;int mapPercent=-1;std::string name;int pingMs=-1;int ai=0;bool locked=false;int difficulty=1;};
struct MatchSettings { Economy::ResourceCost stock=Economy::initialStock; bool fog=true; bool randomSpawn=true; };
struct ChatLine { std::string name,text; };
// Host orders all commands and fixed simulation ticks; clients replay the same stream.
// This is trusted-LAN lockstep, not an Internet anti-cheat or snapshot protocol.
class Lan {
public:
    enum class State { Offline, HostLobby, ClientConnecting, ClientLobby, HostMatch, ClientMatch, Failed };
    bool host(const Battlefield::MapData& map,unsigned short port=lanPort);
    bool join(const std::string& address,unsigned short port=lanPort);
    void close();
    bool setMap(const Battlefield::MapData& map,const std::string& name="Team template");
    void setMapDirectory(std::filesystem::path path){mapDirectory=std::move(path);}
    void setName(const std::string& name);
    bool setSingleplayer(bool value);
    bool singleplayer()const{return solo;}
    bool setSlot(unsigned id,int type); // 0 open, -1 locked, 1..aiTypes AI personality
    bool cycleBotTeam(unsigned id);
    bool cycleBotDifficulty(unsigned id);
    std::vector<std::pair<unsigned,Battlefield::AIDebug>> aiDebug(const Battlefield::World& world)const;
    int slotType(unsigned id)const;
    unsigned freeSlots()const;
    bool colorAllowed(unsigned id,int color)const;
    void browse();
    const std::vector<HostInfo>& hosts()const{return discovery.hosts();}

    void chooseColor(std::uint8_t color);
    void downloadMap();
    void sendChat(const std::string& text);
    void setSettings(const MatchSettings& value);
    bool setSpawnColors(const std::array<std::uint8_t,14>& colors);
    const MatchSettings& settings()const{return options;}
    const Battlefield::MapData* preview()const{return installed?&map:nullptr;}
    const std::string& mapTitle()const{return title;}
    int mapWidth()const{return width;} int mapHeight()const{return height;}
    bool downloadingMap()const{return downloading;}
    int downloadPercent()const{return installed?100:totalBytes?int(received.size()*100/totalBytes):0;}
    std::uint64_t mapVersion()const{return revision;}
    const std::vector<ChatLine>& chat()const{return chatLines;}
    void chooseTeam(std::uint8_t team);
    void setReady(bool value);
    void swapColor(std::uint8_t team);
    void randomColors();
    bool start(Battlefield::World& world);
    void poll(Battlefield::World& world,float dt);
    void updateInput(Vehicles::Input input);
    void request(Request req);
    unsigned advance(Battlefield::World& world,float dt);
    State state()const{return mode;}
    bool reconnecting()const{return recovering||waitingForPeer;}
    int latency()const{return connectionPing;}
    // Also supports an intentional short reconnection without leaving the match.
    bool retryConnection();
    bool isHost()const{return mode==State::HostLobby||mode==State::HostMatch;}
    bool inMatch()const{return mode==State::HostMatch||mode==State::ClientMatch;}
    bool inLobby()const{return mode==State::HostLobby||mode==State::ClientLobby||mode==State::ClientConnecting;}
    bool canStart()const;
    unsigned localId()const{return local;}
    const std::vector<std::uint8_t>& teams()const{return available;}
    const std::vector<Slot>& roster()const{return lobby;}
    const std::array<std::uint8_t,14>& colors()const{return palette;}
    const std::string& message()const{return status;}
    bool takeDeploymentResult(std::string& message,bool& succeeded){
        if(!deploymentResolved)return false;
        deploymentResolved=false;message=deploymentNotice;succeeded=deployed;return true;
    }
    std::string takeNotice(){auto value=notice;notice.clear();return value;}
private:
    struct Peer {Tcp tcp;std::uint64_t resumeToken=0;std::uint8_t team=0;unsigned id=0;bool ready=false,hello=false;std::string name;std::size_t confirmed=0,sent=0;bool transferring=false,installed=false;int pingMs=-1;unsigned pingToken=0;bool awaitingPing=false;std::chrono::steady_clock::time_point pingSent{};float silent=0;Vehicles::Input input{};std::vector<Request> requests;};
    Tcp listener,server,reconnectCandidate;
    std::string serverAddress;
    std::uint64_t resumeToken=0;
    bool recovering=false,waitingForPeer=false;
    float reconnectElapsed=0.f,retryDelay=0.f,candidateAge=0.f;
    int connectionPing=-1;
    struct HistoryFrame {unsigned tick;std::string line;};
    std::deque<HistoryFrame> history;
    void pollReconnectHost(Battlefield::World& world,float dt);
    void pollReconnectClient(Battlefield::World& world,float dt);
    Discovery discovery;
    bool solo=false;
    unsigned short portNumber=lanPort;
    std::array<int,Battlefield::maxPlayers+1> slotTypes{};
    std::array<std::uint8_t,Battlefield::maxPlayers+1> botTeams{};
    std::array<int,Battlefield::maxPlayers+1> botDifficulty{};
    struct MatchBot {unsigned id;int profile,difficulty;};
    std::vector<MatchBot> matchBots;
    Battlefield::CommanderAI commanderAI;

    std::array<Peer,Battlefield::maxPlayers-1> peers;
    State mode=State::Offline;
    Battlefield::MapData map;
    std::vector<std::uint8_t> available;
    std::vector<Slot> lobby;
    std::array<std::uint8_t,14> palette{};
    unsigned local=1,tick=0;
    std::uint8_t ownTeam=0;
    bool ownReady=true,installed=false,downloading=false;
    std::filesystem::path mapDirectory;
    std::string title="Team template",playerName="Player",mapBytes,received;
    std::uint64_t revision=0,mapHash=0,rulesRevision=0;
    std::size_t totalBytes=0;int width=0,height=0;
    MatchSettings options;std::vector<ChatLine> chatLines;
    void prepareMap(const std::string& name);
    void sendChunk(Peer& peer);
    void findLocalMap();
    void addChat(const std::string& name,const std::string& message);
    bool selectColor(std::uint8_t& team,int color);
    bool deployed=false,deploymentResolved=false,dirty=false;
    float timer=0,serverSilent=0,accumulated=0;
    Vehicles::Input ownInput{};
    std::vector<Request> ownRequests;
    std::vector<std::string> frames;
    std::string status,notice,deploymentNotice;
    void fail(const std::string& message);
    void publishLobby();
    void receivePeer(Peer& peer,const std::string& line);
    void receiveServer(Battlefield::World& world,const std::string& line);
    std::string frame(Battlefield::World& world);
    bool apply(Battlefield::World& world,const std::string& line);
    void broadcast(const std::string& line);
};
}

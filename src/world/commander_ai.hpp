#pragma once
#include "world.hpp"
#include <array>
#include <vector>
namespace Battlefield {
// Host-only planning. Actual actions still pass through World and the LAN frame.
inline constexpr int aiTypes=7;
inline const char* aiName(int type){const char* names[]={"Open","Infantry","Armor","Defense","Balanced","Aggressive","Engineer","Economic"};return type>=1&&type<=aiTypes?names[type]:names[0];}
inline constexpr int aiDifficulties=4;
inline const char* aiDifficultyName(int level){const char* names[]={"Easy","Normal","Hard","Expert"};return names[std::clamp(level,0,aiDifficulties-1)];}
struct AIDebug {const char* task="Deploy"; int objective=-1; EntityId target=0; Vec goal{}; unsigned waypoints=0,stuck=0; bool routeComplete=false;};
struct AIOrder { Input input{}; Object deploy=Object::None,vehicle=Object::None; int build=-1; std::vector<std::pair<Action,float>> actions; };
class CommanderAI {
public:
    void reset(){*this=CommanderAI{};}
    void registerBot(PlayerId id,int personality,int difficulty=1);
    AIOrder decide(const World& world,PlayerId id,int personality,unsigned tick,int difficulty=1);
    AIDebug debug(PlayerId id) const;
private:
    struct Contact {EntityId id=0;Vec pos{},velocity{};Object type=Object::None;int health=0;unsigned seen=0;bool current=false;bool neutral=false,unmanned=false;};
    struct Site {Cell cell{};unsigned seen=0;bool known=false,current=false;};
    struct Navigation {int spacing=0,radius=0,cols=0,rows=0; unsigned built=0; std::vector<unsigned char> blocked;};
    struct Intel {
        unsigned tick=0;int width=0,height=0;
        std::vector<Site> sites;
        std::vector<int> knownStructures,knownLoot,knownBlockers;
        std::vector<Navigation> navigation;
        unsigned nextBuild=0;
        std::vector<Contact> contacts;
        std::vector<unsigned> explored;
        std::vector<unsigned char> centerVisible;
        std::vector<std::pair<Vec,float>> sensors;
        bool sees(Vec p,float limit=10000.f)const;
    };
    struct Bot {Vec goal{},lastPos{};std::vector<Vec> path;unsigned nextPlan=0,nextPath=0,nextStuck=0,avoidUntil=0;int objective=-1;EntityId target=0;int kind=0;unsigned stuck=0;EntityId controlled=0;Vec avoided{};float pathStop=0;bool complete=false,cooling=false,tryingMove=false,recovering=false,engaging=false; unsigned nextFire=0,lastOrderTick=0; EntityId lastEnemy=0;int lastSite=-1;};
    std::array<Intel,neutralTeam> teams;
    std::array<Bot,maxPlayers+1> bots;
    std::array<int,maxPlayers+1> profiles{};
    std::array<int,maxPlayers+1> difficulties{};
    PlayerId engineerCandidate(const World& world,unsigned team) const;
    float structurePriority(const World& world,const Intel& intel,unsigned team,Object object,bool underAttack) const;
    Object chooseVehicle(const World& world,const Intel& intel,unsigned team,PlayerId id,bool reserveEngineer) const;
    void observe(const World& world,Intel& intel,std::uint8_t team,unsigned tick);
    std::vector<Vec> route(const World& world,Intel& intel,const CombatUnit& unit,Vec target,float stop,unsigned tick,bool& complete,bool firingPosition=false,int targetSite=-1);
};
}

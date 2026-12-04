#pragma once
#include "world.hpp"
#include <array>
#include <vector>
namespace Battlefield {
// Host-only planning. Actual actions still pass through World and the LAN frame.
inline constexpr int aiTypes=7;
inline const char* aiName(int type){const char* names[]={"Open","Infantry","Armor","Defense","Balanced","Aggressive","Engineer","Economic"};return type>=1&&type<=aiTypes?names[type]:names[0];}
struct AIOrder { Input input{}; Object deploy=Object::None,vehicle=Object::None; int build=-1; std::vector<std::pair<Action,float>> actions; };
class CommanderAI {
public:
    void reset(){*this=CommanderAI{};}
    AIOrder decide(const World& world,PlayerId id,int personality,unsigned tick);
private:
    struct Contact {EntityId id=0;Vec pos{},velocity{};Object type=Object::None;int health=0;unsigned seen=0;bool current=false;bool neutral=false,unmanned=false;};
    struct Site {Cell cell{};unsigned seen=0;bool known=false,current=false;};
    struct Intel {
        unsigned tick=0;int width=0,height=0;
        std::vector<Site> sites;
        std::vector<int> knownStructures;
        std::vector<Contact> contacts;
        std::vector<unsigned> explored;
        std::vector<std::pair<Vec,float>> sensors;
        bool sees(Vec p,float limit=10000.f)const;
    };
    struct Bot {Vec goal{},lastPos{};std::vector<Vec> path;unsigned nextPlan=0,nextPath=0,nextStuck=0,avoidUntil=0;int objective=-1;EntityId target=0;int kind=0;unsigned stuck=0;EntityId controlled=0;Vec avoided{};float pathStop=0;};
    std::array<Intel,neutralTeam> teams;
    std::array<Bot,maxPlayers+1> bots;
    void observe(const World& world,Intel& intel,std::uint8_t team,unsigned tick);
    std::vector<Vec> route(const World& world,const Intel& intel,const CombatUnit& unit,Vec target,float stop)const;
};
}

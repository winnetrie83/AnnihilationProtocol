#include "world.hpp"
#include <algorithm>
#include <cmath>
namespace Battlefield {
void World::beginDeployment(PlayerId id){
    if(!players.contains(id))return;
    auto& p=players.at(id);
    // Initial class selection is only allowed before the first simulation tick.
    if(lastMetrics.ticks==0&&!p.vehicle&&soldier(p).alive())p.awaitingDeployment=true;
}
bool World::needsDeployment(PlayerId id) const {
    return players.contains(id)&&players.at(id).awaitingDeployment;
}
const char* World::deployPlayer(PlayerId id,Object type){
    if(!players.contains(id))return "Unknown player";
    auto& p=players.at(id);
    if(!p.awaitingDeployment)return "Already deployed";
    if(p.respawnRemaining>0)return "Respawn not ready";
    const auto cost=Players::classCost(type);
    if(!isPlayableClass(type))return "Invalid class";
    if(!teamResources[p.team].canAfford(cost))return "Not enough resources";
    const Vec spawn=originalMap.spawnPosition(p.spawnSlot);
    CombatUnit replacement{type,spawn,p.team};
    replacement.health=unitSpec(type).health;replacement.controller=id;
    // The existing infantry ID remains permanent, including after respawn.
    replacement.id=p.infantry;replacement.spreadSeed=p.infantry;
    bool found=false;
    for(int ring=0;ring<=3&&!found;++ring)for(int i=0;i<(ring?8:1);++i){
        const auto d=AnnihilationProtocol::forward(i*45.f);
        Vec pos{spawn.x+d.x*ring*24.f,spawn.y+d.y*ring*24.f};
        if(!blockedUnit(replacement,pos,0)){replacement.pos=pos;found=true;break;}
    }
    if(!found)return "Spawn blocked - try again";
    auto& old=soldier(p);
    grid.move(old.id,old.pos,replacement.pos);
    old=replacement;
    teamResources[p.team].spend(cost);
    p.vehicle=0;p.passenger=false;p.awaitingDeployment=false;p.respawnRemaining=0;
    p.sentry=true;p.mines=3;p.repairSelected=false;p.repairCredit=0;
    for(int i=0;i<5;++i)p.ammo[i]=Weapons::Ammunition(unitSpec(Object(int(Object::PistolSoldier)+i)).projectile);
    return nullptr;
}
void World::stepResources(float dt){
    for(PlayerId id=1;id<=Players::Roster::capacity;++id){
        if(!players.contains(id))continue;
        auto& p=players.at(id);
        p.respawnRemaining=std::max(0.f,p.respawnRemaining-dt);
        if(p.awaitingDeployment||!active(p).alive())continue;
        auto& u=active(p);
        for(auto& drop:pickups){
            if(drop.amount<=0)continue;
            if(std::hypot(drop.pos.x-u.pos.x,drop.pos.y-u.pos.y)>u.radius()+18)continue;
            teamResources[p.team].add(drop.type,drop.amount);
            drop.amount=0;
        }
    }
    pickups.erase(std::remove_if(pickups.begin(),pickups.end(),[](const Salvage& s){return s.amount==0;}),pickups.end());
}
}

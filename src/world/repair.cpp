#include "world.hpp"
#include <algorithm>

namespace Battlefield {
// Vereiste 29: 29. useful member function
// De straal stopt op het eerste obstakel. Alleen daadwerkelijk herstel verbruikt eigen energie.
void World::repair(Players::PlayerState& player,float dt){
    if(!player.repairReady()){
        player.interruptRepair();
        return;
    }
    const auto& s=soldier(player);
    const auto d=AnnihilationProtocol::forward(s.aim);
    const auto from=s.pos; // Start inside the soldier so the muzzle cannot bypass thin walls.
    const Vec to{from.x+d.x*Players::repairRange,from.y+d.y*Players::repairRange};
    float best=1.f;
    EntityId target=0;
    int site=-1;

    grid.visit(from,Players::repairRange+160.f,[&](EntityId id){
        const auto& u=registry.at(id);
        if(id==s.id||!u.present()||!u.alive())return;
        const float t=Physics::raycast(from,to,collider(u));
        if(t<best){best=t;target=id;}
    });
    const int cx=int(from.x/tile),cy=int(from.y/tile);
    for(int layer=0;layer<map.layers();++layer)
        for(int py=std::max(0,cy-objectSearchPadding);py<=std::min(map.height()-1,cy+objectSearchPadding);++py)
            for(int x=std::max(0,cx-objectSearchPadding);x<=std::min(map.width()-1,cx+objectSearchPadding);++x){
                const int y=py+layer*map.height();
                const auto& c=map.at(x,y);
                if(!c.blocks())continue;
                const float t=Physics::raycast(from,to,objectCollider(c,x,y));
                if(t>=best)continue;
                best=t;
                target=0;
                site=isFunctionalStructure(c.object)?y*map.width()+x:-1;
            }
    visitBarriers(from,to,0,[&](const auto& barrier){
        const float t=Physics::raycast(from,to,barrierCollider(barrier));
        if(t<=best){best=t;target=0;site=-1;}
    });

    int missing=0;
    if(target){
        const auto& u=registry.at(target);
        if(u.team==player.team&&!isPlayableClass(u.type))
            missing=unitSpec(u.type).health-u.health;
    }else if(site>=0){
        const auto& c=map.at(site%map.width(),site/map.width());
        if(c.team==player.team&&c.structureHealth>0)
            missing=structureSpec(c.object).health-c.structureHealth;
    }
    const float distance=Players::repairRange*best;
    const float muzzle=std::min(unitSpec(s.type).muzzle*s.size,distance);
    beams.push_back({{from.x+d.x*muzzle,from.y+d.y*muzzle},
                     {from.x+d.x*distance,from.y+d.y*distance},missing>0,s.id});
    if(missing<=0){player.interruptRepair();return;}

    // A partial tick belongs to this target only. Holding fire on a blocked
    // or healthy target does not spend energy or delay recharge.
    if(player.repairTarget!=target||player.repairSite!=site){
        player.repairProgress=0;
        player.repairTarget=target;
        player.repairSite=site;
    }
    player.repairProgress+=dt;
    if(player.repairProgress+.000001f<Players::repairTickSeconds)return;
    player.repairProgress=std::max(0.f,player.repairProgress-Players::repairTickSeconds);
    const int heal=std::min(missing,Players::repairHPPerTick);
    if(target)registry.at(target).health+=heal;
    else{
        const int x=site%map.width(),y=site/map.width();
        auto c=map.at(x,y);
        c.structureHealth+=heal;
        map.setCell(x,y,c);
    }
    player.repairEnergy-=Players::repairCost;
    player.repairRechargeDelay=Players::repairRechargeWait;
    player.repairDepleted=player.repairEnergy<Players::repairCost;
    if(player.repairDepleted)notify(Engine::EventType::EnergyDepleted,s.pos,player.team,player.id);
    if(player.repairDepleted||heal==missing)player.interruptRepair();
}
}

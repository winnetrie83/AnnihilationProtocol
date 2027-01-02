#include "world.hpp"
#include <algorithm>
#include <cmath>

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
    const auto muzzle=infantryMuzzle(s);
    // Keep the original radius measured from the soldier. The ray is parallel
    // to the weapon, so its lateral offset already uses part of that radius.
    const auto offset=muzzleOffset(s);
    const float reach=std::sqrt(Players::repairRange*Players::repairRange-offset.x*offset.x);
    const Vec end{muzzle.x+d.x*(reach-offset.y),muzzle.y+d.y*(reach-offset.y)};
    EntityId target=0;
    int site=-1;
    auto trace=[&](Vec from,Vec to){
        float best=1.f;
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
        return best;
    };
    // Trace the part inside the gun first. The tool cannot reach through a
    // thin wall, even when the sprite is pressed right against the wall.
    const float inside=trace(s.pos,muzzle);
    const bool clipped=inside<1.f;
    const Vec from=clipped?s.pos:muzzle;
    const Vec to=clipped?muzzle:end;
    const float fraction=clipped?inside:trace(from,to);
    const Vec hit{from.x+(to.x-from.x)*fraction,from.y+(to.y-from.y)*fraction};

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
    beams.push_back({clipped?hit:muzzle,hit,missing>0,s.id});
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
    player.stats.repairHP+=unsigned(heal);
    player.repairEnergy-=Players::repairCost;
    player.repairRechargeDelay=Players::repairRechargeWait;
    player.repairDepleted=player.repairEnergy<Players::repairCost;
    if(player.repairDepleted)notify(Engine::EventType::EnergyDepleted,s.pos,player.team,player.id);
    if(player.repairDepleted||heal==missing)player.interruptRepair();
}
}

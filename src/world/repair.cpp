#include "world.hpp"
#include <algorithm>
namespace Battlefield {
// Vereiste 29: 29. useful member function
// Herstelt beschadigde bevriende voertuigen en ondersteunende units, alleen bij vrij zicht en voldoende metaal.
void World::repair(Players::PlayerState& player,float dt){
    auto& s=soldier(player);auto d=AnnihilationProtocol::forward(s.aim);
    Vec from=s.pos; // Raycast starts at the player, so the muzzle cannot bypass thin walls.
    Vec to{from.x+d.x*160.f,from.y+d.y*160.f};float best=1.f;EntityId target=0;
    grid.visit(from,320.f,[&](EntityId id){
        const auto& u=registry.at(id);if(u.id==s.id||!u.present()||!u.alive())return;
        float t=Physics::raycast(from,to,collider(u));if(t<best){best=t;target=u.id;}
    });
    for(int layer=0;layer<map.layers();++layer)for(int py=std::max(0,int(from.y/tile)-objectSearchPadding);py<std::min(map.height(),int(from.y/tile)+objectSearchPadding+1);++py)
        for(int x=std::max(0,int(from.x/tile)-objectSearchPadding);x<std::min(map.width(),int(from.x/tile)+objectSearchPadding+1);++x){
            const int y=py+layer*map.height();
            const auto& c=map.at(x,y);if(!c.blocks())continue;float t=Physics::raycast(from,to,objectCollider(c,x,y));
            if(t<best){best=t;target=0;}}
    visitBarriers(from,to,0,[&](const auto& b){float t=Physics::raycast(from,to,barrierCollider(b));if(t<best){best=t;target=0;}});
    bool valid=false;
    if(target){const auto& u=registry.at(target);valid=u.team==player.team&&(isTank(u.type)||u.type>=Object::HeavyRobot)&&u.health<unitSpec(u.type).health;}
    valid=valid&&teamResources[player.team].amount(Economy::ResourceType::Metal)>0;
    const float muzzle=std::min(unitSpec(s.type).muzzle*s.size,160.f*best);
    Vec beamStart{from.x+d.x*muzzle,from.y+d.y*muzzle};
    beams.push_back({beamStart,{from.x+(to.x-from.x)*best,from.y+(to.y-from.y)*best},valid,s.id});
    if(player.repairTarget!=target){player.repairCredit=0;player.repairTarget=target;}
    if(!valid){player.repairCredit=0;return;}
    player.repairCredit+=dt*30.f;
    if(player.repairCredit<5.f)return;
    player.repairCredit-=5.f;
    if(!teamResources[player.team].spend({0,1,0,0}))return;
    if(target){auto& u=registry.at(target);u.health=std::min(unitSpec(u.type).health,u.health+5);}
}
}


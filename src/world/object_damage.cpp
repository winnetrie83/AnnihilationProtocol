#include "world.hpp"

namespace Battlefield {
namespace {
struct DestructionRule { Object wreck; unsigned hits; };
DestructionRule ruleFor(Object object) {
    switch (object) {
    case Object::WoodCrate: return {Object::WoodCrateWreck, 2};
    case Object::MetalCrate: return {Object::MetalCrateWreck, 4};
    case Object::RedBarrel: return {Object::RedBarrelWreck, 1};
    case Object::GreenBarrel: return {Object::GreenBarrelWreck, 2};
    case Object::BlackBarrel: return {Object::BlackBarrelWreck, 2};
    case Object::RustBarrel: return {Object::RustBarrelWreck, 2};
    default: return {Object::None, 0};
    }
}
}

// Vereiste 29: 29. useful member function
// Verwerkt een inslag in de lokale simulatie; de oorspronkelijke kaart blijft intact.
void World::damageObject(int index,int damage,unsigned attackerTeam) {
    const int x = index % map.width(), y = index / map.width();
    Cell cell = map.at(x,y);
    if(isBuilding(cell.object)){
        if(cell.team==attackerTeam||cell.building.health<=0)return;
        cell.building.health=std::max(0,cell.building.health-damage);
        if(cell.building.stage(cell.object)>=2)cell.building.gate=0;
        if(cell.building.health==0){cell.building.capture=0;cell.building.capturingTeam=-1;cell.building.constructionRemaining=0;cell.building.gate=0; cell.solid=false; ++destroyed; emit(Engine::EventType::ObjectDestroyed,{float(x*tile+cell.offsetX),float(y*tile+cell.offsetY)});}
        map.setCell(x,y,cell);return;
    }
    const auto rule = ruleFor(cell.object);
    if (!rule.hits) return;
    auto& hits = objectHits.at(static_cast<std::size_t>(index));
    if (++hits < rule.hits) return;
    if(pickups.size()<2048)pickups.push_back({{float(x*tile+cell.offsetX),float(y*tile+cell.offsetY)},20});
    if(pickups.size()<2048){
        const bool crate=cell.object==Object::WoodCrate||cell.object==Object::MetalCrate;
        pickups.push_back({{std::clamp(float(x*tile+cell.offsetX)+24.f,4.f,float(map.width()*tile-4)),float(y*tile+cell.offsetY)},crate?15:20,crate?Economy::ResourceType::Metal:Economy::ResourceType::Fuel});
    }
    cell.object = rule.wreck;
    cell.solid = false;
    map.setCell(x,y,cell);
    emit(Engine::EventType::ObjectDestroyed,{float(x*tile+cell.offsetX),float(y*tile+cell.offsetY)});
    ++destroyed;
}
// Friendly units near the exit trigger the independent gate animation.
void World::stepBuildings(float dt){
    for(int y=0;y<map.height();++y)for(int x=0;x<map.width();++x){
        auto c=map.at(x,y); if(!isBuilding(c.object)||c.building.health<=0)continue;
        if(c.building.constructionRemaining>0){c.building.constructionRemaining=std::max(0.f,c.building.constructionRemaining-dt);map.setCell(x,y,c);continue;}
        if(c.building.stage(c.object)>=2)continue;
        auto size=c.objectSize(); Vec pos{float(x*tile+c.offsetX),float(y*tile+c.offsetY)};
        auto dir=AnnihilationProtocol::forward(90.f*c.rotation+180.f);
        Vec exit{pos.x+dir.x*size.y*.43f,pos.y+dir.y*size.y*.43f};
        bool open=false;
        for(const auto& order:orders)if(order.x==x&&order.y==y&&order.team==c.team){open=order.remaining<=.68f;break;}
        for(const auto& u:registry.all())if(u.present()&&u.alive()&&u.team==c.team&&std::hypot(u.pos.x-exit.x,u.pos.y-exit.y)<(isTank(u.type)?125.f:60.f)){open=true;break;}
        const float next=std::clamp(c.building.gate+(open?1.f:-1.f)*dt/.68f,0.f,1.f);
        if(next!=c.building.gate){c.building.gate=next;map.setCell(x,y,c);}
    }
}
} // namespace Battlefield

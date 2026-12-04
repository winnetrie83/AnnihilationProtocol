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
void World::damageObject(int index,int damage,std::uint8_t attackerTeam) {
    const int x = index % map.width(), y = index / map.width();
    Cell cell = map.at(x,y);
    if(isStructure(cell.object)){
        if(!isFunctionalStructure(cell.object)||cell.team==attackerTeam||cell.structureHealth<=0)return;
        signal({float(x*tile+cell.offsetX),float(y*tile+cell.offsetY)},cell.team,0,true,cell.object==Object::MainBuilding);
        cell.structureHealth=std::max(0,cell.structureHealth-damage);
        if(!cell.structureHealth){
            const int group=cell.linkGroup;cell.linkGroup=0;
            cell.object=platformFor(cell.object);cell.team=neutralTeam;cell.captureProgress=0;cell.capturingTeam=neutralTeam;
            emit(Engine::EventType::ObjectDestroyed,{float(x*tile+cell.offsetX),float(y*tile+cell.offsetY)});++destroyed;
            map.setCell(x,y,cell);destroyLinked(group);refreshStructureCounts();return;
        }
        map.setCell(x,y,cell);refreshStructureCounts();return;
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
    const int group=cell.linkGroup;cell.linkGroup=0;
    cell.object = rule.wreck;
    cell.solid = false;
    map.setCell(x,y,cell);
    emit(Engine::EventType::ObjectDestroyed,{float(x*tile+cell.offsetX),float(y*tile+cell.offsetY)});
    ++destroyed;destroyLinked(group);
}
// Linked members are detached before destruction, so a group fires only once.
// Construction platforms remain protected by the existing construction rules.
void World::destroyLinked(int group){
    if(!group)return;
    for(int y=0;y<map.height();++y)for(int x=0;x<map.width();++x){
        auto c=map.at(x,y);if(c.linkGroup!=group)continue;
        c.linkGroup=0;map.setCell(x,y,c);
        if(isStructurePlatform(c.object))continue;
        if(isFunctionalStructure(c.object)){damageObject(y*map.width()+x,c.structureHealth,neutralTeam);continue;}
        if(c.object==Object::None)continue;
        const auto rule=ruleFor(c.object);
        if(rule.hits){objectHits.at(y*map.width()+x)=rule.hits-1;damageObject(y*map.width()+x,1,neutralTeam);}
        else{const Vec p{float(x*tile+c.offsetX),float(y*tile+c.offsetY)};c.clearObject();map.setCell(x,y,c);emit(Engine::EventType::ObjectDestroyed,p);++destroyed;}
    }
    for(auto& u:registry.all())if(u.linkGroup==group){u.linkGroup=0;if(u.alive())damageUnit(u,u.health);}
}
} // namespace Battlefield

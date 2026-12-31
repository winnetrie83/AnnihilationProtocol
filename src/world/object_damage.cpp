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
        signal({float(x*tile+cell.offsetX),float(map.physicalY(y)*tile+cell.offsetY)},cell.team,0,true,cell.object==Object::MainBuilding);
        cell.structureHealth=std::max(0,cell.structureHealth-damage);
        if(!cell.structureHealth){
            const int group=cell.linkGroup;cell.linkGroup=0;
            cell.object=platformFor(cell.object);cell.team=neutralTeam;cell.captureProgress=0;cell.capturingTeam=neutralTeam;
            emit(Engine::EventType::ObjectDestroyed,{float(x*tile+cell.offsetX),float(map.physicalY(y)*tile+cell.offsetY)});++destroyed;
            map.setCell(x,y,cell);destroyLinked(group);refreshStructureCounts();return;
        }
        map.setCell(x,y,cell);refreshStructureCounts();return;
    }
    if(cell.object==Object::None||cell.indestructible||!cell.blocks())return;
    auto rule=ruleFor(cell.object);
    if(!rule.hits&&cell.walkMode!=WalkMode::Block)return;
    auto& hits=objectHits.at(static_cast<std::size_t>(index));
    const unsigned threshold=rule.hits?rule.hits:3;
    if(++hits<threshold)return;
    const auto p=map.position(x,y,cell);
    if(cell.walkMode==WalkMode::Legacy){
        if(pickups.size()<2048)pickups.push_back({p,20});
        if(pickups.size()<2048){const bool crate=cell.object==Object::WoodCrate||cell.object==Object::MetalCrate;pickups.push_back({{std::clamp(p.x+24.f,4.f,float(map.width()*tile-4)),p.y},crate?15:20,crate?Economy::ResourceType::Metal:Economy::ResourceType::Fuel});}
    }else if(cell.lootAmount>0&&pickups.size()<2048)pickups.push_back({p,cell.lootAmount,Economy::ResourceType(cell.lootType)});
    const int group=cell.linkGroup;const bool explosion=cell.canExplode;
    const Cell former=cell;
    cell.clearObject();cell.object=rule.wreck;cell.solid=false;cell.walkMode=WalkMode::OnTop;
    if(rule.wreck!=Object::None){cell.offsetX=former.offsetX;cell.offsetY=former.offsetY;
        cell.rotation=former.rotation;cell.sizePercent=former.sizePercent;cell.drawOrder=former.drawOrder;cell.opacity=former.opacity;}
    map.setCell(x,y,cell);emit(Engine::EventType::ObjectDestroyed,p);++destroyed;
    if(explosion){
        // Neutral hazard: nearby units on either team can take damage, but cover blocks the blast.
        for(auto& u:registry.all())if(u.alive()&&u.present()){
            float d=std::hypot(u.pos.x-p.x,u.pos.y-p.y);if(d<96.f&&clearShot(p,u.pos))damageUnit(u,std::max(1,int(100.f*(1.f-d/96.f))));
        }
        // Chain reaction only through nearby destructible props; clear the source first.
        for(int yy=0;yy<map.objectRows();++yy)for(int xx=0;xx<map.width();++xx){const auto& other=map.at(xx,yy);if(other.object==Object::None||!other.canExplode||other.indestructible||!other.blocks()||isStructure(other.object))continue;auto q=map.position(xx,yy,other);if(std::hypot(q.x-p.x,q.y-p.y)<96.f){auto& h=objectHits[yy*map.width()+xx];h=255-1;damageObject(yy*map.width()+xx,100,neutralTeam);}}
    }
    destroyLinked(group);
}
// Linked members are detached before destruction, so a group fires only once.
// Construction platforms remain protected by the existing construction rules.
void World::destroyLinked(int group){
    if(!group)return;
    for(int y=0;y<map.objectRows();++y)for(int x=0;x<map.width();++x){
        auto c=map.at(x,y);if(c.linkGroup!=group)continue;
        c.linkGroup=0;map.setCell(x,y,c);
        if(isStructurePlatform(c.object)||c.indestructible)continue;
        if(isFunctionalStructure(c.object)){damageObject(y*map.width()+x,c.structureHealth,neutralTeam);continue;}
        if(c.object==Object::None)continue;
        const auto rule=ruleFor(c.object);
        if(c.blocks()&&(rule.hits||c.walkMode==WalkMode::Block)){objectHits.at(y*map.width()+x)=rule.hits?rule.hits-1:2;damageObject(y*map.width()+x,1,neutralTeam);}
        else{const Vec p{float(x*tile+c.offsetX),float(map.physicalY(y)*tile+c.offsetY)};c.clearObject();map.setCell(x,y,c);emit(Engine::EventType::ObjectDestroyed,p);++destroyed;}
    }
    for(auto& u:registry.all())if(u.linkGroup==group){u.linkGroup=0;if(u.alive())damageUnit(u,u.health);}
}
} // namespace Battlefield


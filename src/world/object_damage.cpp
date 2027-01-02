#include "world.hpp"

namespace Battlefield {
namespace {
unsigned hitsFor(Object object) {
    switch (object) {
    case Object::WoodCrate: return 2;
    case Object::MetalCrate: return 4;
    case Object::RedBarrel: return 1;
    case Object::GreenBarrel: return 2;
    case Object::BlackBarrel: return 2;
    case Object::RustBarrel: return 2;
    default: return 0;
    }
}
}

// Vereiste 29: 29. useful member function
// Verwerkt een inslag in de lokale simulatie; de oorspronkelijke kaart blijft intact.
void World::damageObject(int index,int damage,std::uint8_t attackerTeam,PlayerId attacker) {
    const int x = index % map.width(), y = index / map.width();
    Cell cell = map.at(x,y);
    if(isStructure(cell.object)){
        if(!isFunctionalStructure(cell.object)||cell.team==attackerTeam||cell.structureHealth<=0)return;
        const auto position=map.position(x,y,cell);
        const bool headquarters=cell.object==Object::MainBuilding;
        signal(position,cell.team,0,true,headquarters);
        if(attacker&&players.contains(attacker))players.at(attacker).stats.damage+=unsigned(std::min(cell.structureHealth,damage));
        cell.structureHealth=std::max(0,cell.structureHealth-damage);
        if(headquarters&&cell.team<neutralTeam&&cell.structureHealth>0&&lastMetrics.ticks>=hqAlertTick[cell.team]){
            // At most one warning per team every eight seconds at 60 ticks/s.
            hqAlertTick[cell.team]=lastMetrics.ticks+480;
            notify(Engine::EventType::HQAttacked,position,cell.team,0,unsigned(cell.object));
        }
        if(!cell.structureHealth){
            if(attacker&&players.contains(attacker))++players.at(attacker).stats.structuresDestroyed;
            notify(headquarters?Engine::EventType::HQDestroyed:Engine::EventType::StructureLost,
                   position,cell.team,0,unsigned(cell.object));
            const int group=cell.linkGroup;cell.linkGroup=0;
            cell.object=platformFor(cell.object);cell.team=neutralTeam;cell.captureProgress=0;cell.capturingTeam=neutralTeam;
            emit(Engine::EventType::ObjectDestroyed,position);++destroyed;
            map.setCell(x,y,cell);destroyLinked(group);refreshStructureCounts();return;
        }
        map.setCell(x,y,cell);refreshStructureCounts();return;
    }
    if(cell.object==Object::None||cell.indestructible||(!cell.blocks()&&!cell.canBreakLoot())||(cell.configuredLoot()&&cell.lootMode==LootMode::Open))return;
    const auto thresholdHits=hitsFor(cell.object);
    if(!thresholdHits&&cell.walkMode!=WalkMode::Block)return;
    auto& hits=objectHits.at(static_cast<std::size_t>(index));
    const unsigned threshold=thresholdHits?thresholdHits:3;
    if(++hits<threshold)return;
    if(cell.configuredLoot()){finishLoot(index,false,attackerTeam);return;}
    const auto p=map.position(x,y,cell);
    // An exploding crate destroys its contents, including legacy crates.
    // Ordinary crates and all existing barrel salvage stay unchanged.
    if(!(isLootCrate(cell.object)&&cell.canExplode)){
        if(cell.walkMode==WalkMode::Legacy){
            if(pickups.size()<2048)pickups.push_back({p,20});
            if(pickups.size()<2048){const bool crate=isLootCrate(cell.object);pickups.push_back({{std::clamp(p.x+24.f,4.f,float(map.width()*tile-4)),p.y},crate?15:20,crate?Economy::ResourceType::Metal:Economy::ResourceType::Fuel});}
        }else if(cell.lootAmount>0&&pickups.size()<2048)pickups.push_back({p,cell.lootAmount,Economy::ResourceType(cell.lootType)});
    }
    const int group=cell.linkGroup;const bool explosion=cell.canExplode;
    const Cell former=cell;
    cell.clearObject();cell.solid=false;cell.walkMode=WalkMode::OnTop;
    map.setCell(x,y,cell);
    if(isLootCrate(former.object))emit(Engine::EventType::CrateDestroyed,p,0,0,Weapons::ProjectileType::Pistol,90.f*former.rotation,(former.object==Object::MetalCrate?1u:0u)|(explosion?2u:0u),former.sizePercent/100.f);
    else if(isBarrel(former.object))emit(Engine::EventType::BarrelDestroyed,p,0,0,Weapons::ProjectileType::Pistol,90.f*former.rotation,(unsigned(former.object)<<2)|(explosion?2u:0u)|1u,former.sizePercent/100.f);
    else emit(Engine::EventType::ObjectDestroyed,p);
    ++destroyed;
    if(explosion)explodeProp(p);
    destroyLinked(group);
}

void World::explodeProp(Vec p){

        // Neutral hazard: nearby units on either team can take damage, but cover blocks the blast.
        for(auto& u:registry.all())if(u.alive()&&u.present()){
            float d=std::hypot(u.pos.x-p.x,u.pos.y-p.y);if(d<96.f&&clearShot(p,u.pos))damageUnit(u,std::max(1,int(100.f*(1.f-d/96.f))),0,Weapons::ProjectileType::CannonShell);
        }
        // Chain reaction only through nearby destructible props; clear the source first.
        for(int yy=0;yy<map.objectRows();++yy)for(int xx=0;xx<map.width();++xx){const auto& other=map.at(xx,yy);if(other.object==Object::None||!other.canExplode||other.indestructible||(!other.blocks()&&!other.canBreakLoot())||isStructure(other.object))continue;auto q=map.position(xx,yy,other);if(std::hypot(q.x-p.x,q.y-p.y)<96.f){auto& h=objectHits[yy*map.width()+xx];h=255-1;damageObject(yy*map.width()+xx,100,neutralTeam);}}
    
}
// Opening gives the resource to the team; ordinary shooting leaves salvage.
// An exploding crate loses its contents.
void World::finishLoot(int index,bool opened,std::uint8_t team,PlayerId opener){
    int x=index%map.width(),y=index/map.width();
    const auto former=map.at(x,y);
    if(!former.configuredLoot())return;
    if(opened&&!former.canOpenLoot())return;
    if(!opened&&!former.canBreakLoot())return;
    const auto p=map.position(x,y,former);
    int amount=former.lootAmount;
    if(former.lootMin>0&&former.lootMin<amount){
        // Stable pseudo-random roll shared by LAN lockstep clients.
        std::uint32_t seed=std::uint32_t(index+1)*2654435761u^(former.lootCycle+1)*2246822519u^lastMetrics.ticks;
        seed^=seed>>16;seed*=0x7feb352du;seed^=seed>>15;seed*=0x846ca68bu;seed^=seed>>16;
        amount=former.lootMin+int(seed%unsigned(amount-former.lootMin+1));
    }
    const auto resource=Economy::ResourceType(former.lootType);
    if(opened&&team<teamResources.size())collectResource(opener,p,resource,amount);
    else if(!opened&&!former.canExplode&&pickups.size()<2048)pickups.push_back({p,amount,resource});
    Cell empty=former;empty.clearObject();empty.solid=false;empty.walkMode=WalkMode::OnTop;
    empty.lootCycle=former.lootCycle;
    empty.lootRemaining=float(former.lootRespawn);
    map.setCell(x,y,empty);objectHits.at(index)=0;
    if(former.lootRespawn>0)respawningLoot.push_back(index);
    // Opening plays only a lid animation; destruction generates fragments.
    const unsigned variant=(former.object==Object::MetalCrate?1u:0u)|(!opened&&former.canExplode?2u:0u);
    emit(opened?Engine::EventType::CrateOpened:Engine::EventType::CrateDestroyed,p,0,opener,Weapons::ProjectileType::Pistol,90.f*former.rotation,variant,former.sizePercent/100.f,team);
    if(!opened){
        ++destroyed;
        if(former.canExplode)explodeProp(p);
        destroyLinked(former.linkGroup);
    }
}
void World::stepLoot(float dt){
    for(auto it=respawningLoot.begin();it!=respawningLoot.end();){
        int index=*it,x=index%map.width(),y=index/map.width();
        auto c=map.at(x,y);
        c.lootRemaining=std::max(0.f,c.lootRemaining-dt);
        if(c.lootRemaining<=0.f){
            auto original=originalMap.at(x,y);
            bool occupied=false;
            if(original.blocks())for(const auto& u:registry.all())
                if(u.alive()&&u.present()&&Physics::overlaps(objectCollider(original,x,y),collider(u))){occupied=true;break;}
            if(!occupied){
                original.lootCycle=c.lootCycle+1;original.lootRemaining=0;
                map.setCell(x,y,original);objectHits.at(index)=0;it=respawningLoot.erase(it);continue;
            }
        }
        map.setCell(x,y,c);++it;
    }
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
        const auto hits=hitsFor(c.object);
        if(c.blocks()&&(hits||c.walkMode==WalkMode::Block)){objectHits.at(y*map.width()+x)=hits?hits-1:2;damageObject(y*map.width()+x,1,neutralTeam);}
        else{const Vec p=map.position(x,y,c);const auto former=c;c.clearObject();map.setCell(x,y,c);if(isLootCrate(former.object))emit(Engine::EventType::CrateDestroyed,p,0,0,Weapons::ProjectileType::Pistol,90.f*former.rotation,former.object==Object::MetalCrate?1u:0u,former.sizePercent/100.f);else if(isBarrel(former.object))emit(Engine::EventType::BarrelDestroyed,p,0,0,Weapons::ProjectileType::Pistol,90.f*former.rotation,(unsigned(former.object)<<2)|1u,former.sizePercent/100.f);else emit(Engine::EventType::ObjectDestroyed,p);++destroyed;}
    }
    for(auto& u:registry.all())if(u.linkGroup==group){u.linkGroup=0;if(u.alive())damageUnit(u,u.health);}
}
} // namespace Battlefield



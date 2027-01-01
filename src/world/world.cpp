#include "world.hpp"
#include "weapon_balance.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
namespace Battlefield {
namespace {
using namespace Physics;
float distance(Vec a,Vec b){return std::hypot(a.x-b.x,a.y-b.y);}
// All editor scales are 50..200%; the largest mobile box has <128 px half diagonal.
constexpr float maxExtent=160.f;
Engine::ImpactMaterial impactMaterial(Object type){
    using Material=Engine::ImpactMaterial;
    if(isPlayableClass(type))return Material::Flesh;
    if(isCombatUnit(type)||isBarrel(type)||type==Object::MetalCrate||type==Object::MetalBarricade||
       type==Object::RedFence||type==Object::YellowFence||type==Object::StraightWire||type==Object::CrookedWire)
        return Material::Metal;
    if(type==Object::WoodCrate||type==Object::WoodBarricade||type==Object::Tree||
       type==Object::BrownTreeSmall||type==Object::GreenTreeSmall||type==Object::BrownTreeLarge)
        return Material::Wood;
    if(isStructure(type)||isTileObject(type))return Material::Stone;
    return Material::Other;
}
int damageAgainst(Weapons::ProjectileType type,Object target,int damage){
    const bool armored=isTank(target)||isDefenseTurret(target)||target==Object::HeavyRobot;
    if(type==Weapons::ProjectileType::Flame)return armored?std::max(1,damage/4):damage;
    if(type==Weapons::ProjectileType::Microwave)return armored?damage+damage/2:std::max(1,damage*2/3);
    if(type==Weapons::ProjectileType::BazookaRocket)return armored?damage+damage/2:std::max(1,damage/2);
    if(type==Weapons::ProjectileType::CannonShell)return armored?damage:std::max(1,damage*3/4);
    if(!armored)return damage;
    if(type==Weapons::ProjectileType::Pistol||type==Weapons::ProjectileType::ShotgunPellet||type==Weapons::ProjectileType::Rifle){
        return std::max(1,damage/(target==Object::HeavyTank||target==Object::MicrowaveTank||target==Object::MammothTank?8:(target==Object::MediumTank||target==Object::FlamethrowerTank)?6:4));
    }
    if(type==Weapons::ProjectileType::Mag||type==Weapons::ProjectileType::Gatling)return std::max(1,damage/(target==Object::HeavyTank||target==Object::MicrowaveTank||target==Object::MammothTank?4:2));
    return damage;
}

}
// Vereiste 25: 25. member initialization in constructors
World::World():map(MapData::training()),originalMap(map){resetBattlefield();}
World::World(const Physics::MaskCatalog& masks):spriteMasks(&masks),map(MapData::training()),originalMap(map){resetBattlefield();}
void World::loadMap(const MapData& newMap,int playerNumber){
    newMap.spawnPosition(playerNumber); // Validate before changing the current match.
    // Build the replacement first. A blocked HQ must not corrupt the running world.
    World candidate=*this;
    candidate.localPlayerId=1;candidate.competitive=false;candidate.localSpawnSlot=playerNumber;candidate.originalMap=newMap;
    auto old=players.contains(1)?players.at(1):Players::PlayerState{};
    old.team=newMap.spawnTeam(playerNumber);
    candidate.players.clear();candidate.players.add(old);candidate.resetBattlefield();
    *this=std::move(candidate);
}
void World::loadMatch(const MapData& newMap,int playerNumber){newMap.validateMatch();loadMap(newMap,playerNumber);competitive=true;setPlayerTeam(newMap.spawnTeam(playerNumber));}
void World::loadTraining(){loadMap(MapData::training());}
void World::startLanMatch(const MapData& newMap,const std::vector<std::uint8_t>& teams,PlayerId localId){
    newMap.validateMatch();
    if(teams.size()<2||teams.size()>Players::Roster::capacity||localId<1||localId>teams.size())throw std::runtime_error("Invalid LAN roster");
    const auto available=newMap.spawnTeams();
    for(auto t:teams)if(std::find(available.begin(),available.end(),t)==available.end())throw std::runtime_error("Team has no HQ");
    // Identical initial state and entity IDs on every replica, independent of previous training/editor sessions.
    players.clear();registry.resetMatch();originalMap=newMap;localSpawnSlot=1;localPlayerId=1;
    Players::PlayerState host;host.team=teams.front();players.add(host);
    competitive=true;resetBattlefield();
    for(PlayerId id=2;id<=teams.size();++id)if(!addPlayer(id,int(id),teams[id-1]))throw std::runtime_error("LAN spawn area blocked");
    for(PlayerId id=1;id<=teams.size();++id)beginDeployment(id);
    localPlayerId=localId;
}


unsigned World::playerCount() const {
    unsigned n=0;for(PlayerId id=1;id<=Players::Roster::capacity;++id)if(players.contains(id))++n;
    return n;
}
bool World::addPlayer(PlayerId id,int spawnSlot,std::uint8_t team,Object infantryClass){
    if(id<1||id>Players::Roster::capacity||players.contains(id)||team>=14||!isPlayableClass(infantryClass)||!originalMap.hasSpawn(spawnSlot))return false;
    for(const auto& u:registry.all())if(u.crew.passenger()==id)return false;
    // No ID collision with the local seat test.
    for(PlayerId other=1;other<=Players::Roster::capacity;++other)
        if(players.contains(other)&&players.at(other).spawnSlot==spawnSlot)return false;
    const Vec spawn{};
    const auto cost=Players::classCost(infantryClass);
    if(!teamResources[team].canAfford(cost))return false;
    CombatUnit unit{infantryClass,spawn,team};
    unit.health=unitSpec(unit.type).health;
    unit.controller=id;
    if(!findSpawn(team,unit))return false;
    Players::PlayerState player;player.id=id;player.team=team;player.spawnSlot=spawnSlot;
    for(int i=0;i<5;++i)player.ammo[i]=Weapons::Ammunition(unitSpec(Object(int(Object::PistolSoldier)+i)).projectile);
    player.infantry=addUnit(unit);
    if(!players.add(std::move(player)))return false;
    teamResources[team].spend(cost);return true;
}
void World::resetBattlefield(){
    // Reset restores the existing roster and selected spawn slots, not old damage.
    std::vector<Players::PlayerState> previous;
    for(PlayerId id=1;id<=Players::Roster::capacity;++id)if(players.contains(id))previous.push_back(players.at(id));
    std::uint8_t team=previous.empty()?0:previous.front().team;
    players.clear();
    registry.clear();
    map=originalMap;
    grid.reset(map.width()*tile,map.height()*tile);
    indexBarriers();
    for(auto& stock:teamResources)stock.reset();
    for(auto& income:passiveIncome) income.fill(0.f);
    pickups.clear();respawningLoot.clear();
    beams.clear();
    shots.clear();
    activeImpacts.clear();
    minesPlaced.clear();
    pendingEvents.clear();signals.clear();
    hqAlertTick.fill(0);contestedSites.clear();
    counters={};
    lastMetrics={};
    fired=destroyed=0;
    matchEnded=false;winner=-1;eliminated.fill(false);
    objectHits.assign(std::size_t(map.width()*map.objectRows()),0);
    collisionPadding=3;
    structureCells.clear();
    for(int y=0;y<map.objectRows();++y)for(int x=0;x<map.width();++x){
        auto c=map.at(x,y);if(!isStructure(c.object))continue;
        c.structureHealth=isFunctionalStructure(c.object)?structureSpec(c.object).health:0;
        c.buildRemaining=c.captureProgress=0;c.capturingTeam=neutralTeam;c.solid=true;
        map.setCell(x,y,c);structureCells.push_back(y*map.width()+x);
    }
    refreshStructureCounts();
    spawnUnits();
    if(!addPlayer(1,localSpawnSlot,team))throw std::runtime_error("Main Building spawn area blocked");
    for(const auto& player:previous)if(player.id!=1)addPlayer(player.id,player.spawnSlot,player.team);
}
EntityId World::addUnit(CombatUnit unit) {
    auto id=registry.add(unit);
    registry.at(id).spreadSeed=id;
    grid.insert(id,unit.pos);
    return id;
}
void World::setPlayerTeam(std::uint8_t team) {
    if(!inTank()&&infantry().alive()) {
        if(!teamHasStructure(team,Object::MainBuilding))return;
        local().team=team%14;
        soldier(local()).team=local().team;
    }
}
Physics::Collider World::objectCollider(const Cell& c,int x,int y) const {
    const Vec pos{float(x*tile+c.offsetX),float(map.physicalY(y)*tile+c.offsetY)};
    if(isTurretPlatform(c.object)){CombatUnit u{baseStructure(c.object),pos,c.team,90.f*c.rotation,90.f*c.rotation,0,c.sizePercent/100.f};return collider(u,pos,u.heading);}
    if(isCombatUnit(c.object)){
        CombatUnit unit{c.object,pos,c.team,90.f*c.rotation,90.f*c.rotation,0,c.sizePercent/100.f};
        return collider(unit);
    }
    // Lege, actieve en afgewerkte bouwplaatsen gebruiken hetzelfde alpha-masker.
    if(spriteMasks){
        const auto& mask=spriteMasks->objects.at(int(c.object));
        if(mask){auto size=c.objectSize();return Physics::spriteCollider(*mask,pos,{size.x/mask->width,size.y/mask->height},90.f*c.rotation);}
    }
    return Physics::rectangle(pos,c.objectHalfExtents());
}
Physics::Collider World::collider(const CombatUnit& unit,Vec p,float angle) const {
    if(spriteMasks){
        const auto& mask=spriteMasks->units.at(unitIndex(unit.type)).at((isDefenseTurret(unit.type)||unit.team==neutralTeam)?0:Vehicles::colorForTeam(unit.team));
        if(mask){
            const bool infantry=(unit.type>=Object::PistolSoldier&&unit.type<=Object::HeavyRobot)||unit.type==Object::CombatRobot;
            const float scale=unitSpec(unit.type).scale*unit.size;
            const float rotation=isTank(unit.type)?angle+180.f:infantry?angle-90.f:unit.heading;
            return Physics::spriteCollider(*mask,p,{scale,scale},rotation,{infantry?.38f:.5f,.5f});
        }
    }
    // Geometry-only fallback for headless tests with no graphical resources.
    if(isTank(unit.type)){
        const auto& sprite=objectCatalog.at(int(unit.type));
        return Physics::rectangle(p,{sprite.width*.25f*unit.size,sprite.height*.25f*unit.size},angle);
    }
    return Physics::circle(p,unit.radius());
}
bool World::outside(const Physics::Collider& shape) const{
    float x=Physics::projection(shape,{1,0}),y=Physics::projection(shape,{0,1});
    const bool boundsOutside=shape.center.x-x<0||shape.center.y-y<0||shape.center.x+x>=map.width()*tile||shape.center.y+y>=map.height()*tile;
    if(!boundsOutside||!shape.mask)return boundsOutside;
    // The mask's rotated bounding rectangle may reach past the map while all
    // opaque pixels still fit. Only test actual outline vertices in that case.
    for(const auto& edge:shape.mask->edges)for(Vec pixel:{edge.a,edge.b}){
        auto p=Physics::spritePoint(shape,pixel);
        if(p.x<-.0001f||p.y<-.0001f||p.x>map.width()*tile+.0001f||p.y>map.height()*tile+.0001f)return true;
    }
    return false;
}
void World::indexBarriers(){
    barrierColumns=(map.width()*tile+barrierBucketSize-1)/barrierBucketSize;
    barrierRows=(map.height()*tile+barrierBucketSize-1)/barrierBucketSize;
    barrierBuckets.assign(barrierColumns*barrierRows,{});
    for(std::size_t i=0;i<map.barriers().size();++i){
        const auto& b=map.barriers()[i];
        for(int y=b.y/barrierBucketSize;y<=std::min(barrierRows-1,(b.y+b.h)/barrierBucketSize);++y)
            for(int x=b.x/barrierBucketSize;x<=std::min(barrierColumns-1,(b.x+b.w)/barrierBucketSize);++x)
                barrierBuckets[y*barrierColumns+x].push_back(i);
    }
}
int World::blockingObject(Vec p,float r) const{return blockingObject(Physics::circle(p,r));}
int World::blockingObject(const Physics::Collider& shape) const{
    auto p=shape.center;float r=Physics::extent(shape);
    bool barrierHit=false;visitBarriers(p,p,r,[&](const auto& b){if(!barrierHit)barrierHit=Physics::overlaps(shape,barrierCollider(b));});
    if(barrierHit)return -2;
    for(int layer=0;layer<map.layers();++layer)for(int py=std::max(0,int((p.y-r)/tile)-collisionPadding);py<=std::min(map.height()-1,int((p.y+r)/tile)+collisionPadding);++py)
        for(int x=std::max(0,int((p.x-r)/tile)-collisionPadding);x<=std::min(map.width()-1,int((p.x+r)/tile)+collisionPadding);++x) {
            const int y=py+layer*map.height();
            const auto& c=at(x,y);
            if(!c.blocks())continue;
            ++counters.collisionChecks;
            if(Physics::overlaps(shape,objectCollider(c,x,y)))return y*map.width()+x;
        }
    return -1;
}
std::set<std::pair<int,int>> World::fadedPrefabLayers(std::uint8_t team) const{
    std::set<std::pair<int,int>> result;
    for(const auto& u:units())if(u.team==team&&u.alive()&&u.present()){
        const int ux=int(u.pos.x/tile),uy=int(u.pos.y/tile);
        for(int l=0;l<map.layers();++l)
            for(int py=std::max(0,uy-objectSearchPadding);py<=std::min(map.height()-1,uy+objectSearchPadding);++py)
                for(int x=std::max(0,ux-objectSearchPadding);x<=std::min(map.width()-1,ux+objectSearchPadding);++x){
                    const int y=py+l*map.height();const auto& c=at(x,y);
                    if(!c.prefabId||!c.overhead()||!c.seeThrough||result.count({c.prefabId,c.drawOrder}))continue;
                    if(Physics::overlaps(Physics::circle(u.pos,1),objectCollider(c,x,y)))result.emplace(c.prefabId,c.drawOrder);
                }
    }
    return result;
}
bool World::concealed(Vec p) const {
    for(int layer=0;layer<map.layers();++layer)for(int py=std::max(0,int(p.y/tile)-objectSearchPadding);py<=std::min(map.height()-1,int(p.y/tile)+objectSearchPadding);++py)for(int x=std::max(0,int(p.x/tile)-objectSearchPadding);x<=std::min(map.width()-1,int(p.x/tile)+objectSearchPadding);++x){int y=py+layer*map.height();const auto& c=at(x,y);if(c.overhead()&&Physics::overlaps(Physics::circle(p,1),objectCollider(c,x,y)))return true;}
    return false;
}
float World::surfaceSpeed(Vec p) const {
    float speed=1.f;
    for(int layer=0;layer<map.layers();++layer)for(int py=std::max(0,int(p.y/tile)-objectSearchPadding);py<=std::min(map.height()-1,int(p.y/tile)+objectSearchPadding);++py)for(int x=std::max(0,int(p.x/tile)-objectSearchPadding);x<=std::min(map.width()-1,int(p.x/tile)+objectSearchPadding);++x){int y=py+layer*map.height();const auto& c=at(x,y);if(c.object!=Object::None&&c.movementMode()==WalkMode::OnTop&&(c.sticky||c.slippery)&&Physics::overlaps(Physics::circle(p,1),objectCollider(c,x,y)))speed=std::min(speed,c.sticky?.55f:1.f);}
    return speed;
}
bool World::slipperySurface(Vec p) const {
    for(int layer=0;layer<map.layers();++layer)for(int py=std::max(0,int(p.y/tile)-objectSearchPadding);py<=std::min(map.height()-1,int(p.y/tile)+objectSearchPadding);++py)for(int x=std::max(0,int(p.x/tile)-objectSearchPadding);x<=std::min(map.width()-1,int(p.x/tile)+objectSearchPadding);++x){int y=py+layer*map.height();const auto& c=at(x,y);if(c.object!=Object::None&&c.movementMode()==WalkMode::OnTop&&c.slippery&&Physics::overlaps(Physics::circle(p,1),objectCollider(c,x,y)))return true;}
    return false;
}
Vec World::surfaceMotion(CombatUnit& u,Vec desired,float dt) const {
    float speed=surfaceSpeed(u.pos);desired.x*=speed;desired.y*=speed;
    float alpha=slipperySurface(u.pos)?std::min(1.f,dt*3.f):1.f;
    u.surfaceVelocity.x+=(desired.x-u.surfaceVelocity.x)*alpha;u.surfaceVelocity.y+=(desired.y-u.surfaceVelocity.y)*alpha;
    return {u.surfaceVelocity.x*dt,u.surfaceVelocity.y*dt};
}
bool World::unitBlocked(const Physics::Collider& shape,EntityId ignore,EntityId ignore2) const{
    bool hit=false;
    grid.visit(shape.center,Physics::extent(shape)+maxExtent,[&](EntityId id) {
        if(hit||id==ignore||id==ignore2)return;
        const auto& u=registry.at(id);
        if(!u.present()||!u.alive()||!u.solid)return;
        ++counters.collisionChecks;
        hit=Physics::overlaps(shape,collider(u));
    });
    return hit;
}
bool World::blocked(Vec p,float r,EntityId ignore,EntityId ignore2) const{
    if(!std::isfinite(p.x)||!std::isfinite(p.y)||!std::isfinite(r)||r<0)return true;
    auto shape=Physics::circle(p,r);
    return outside(shape)||blockingObject(shape)!=-1||unitBlocked(shape,ignore,ignore2);
}
bool World::blockedUnit(const CombatUnit& unit,Vec p,float angle,EntityId ignore) const{
    auto shape=collider(unit,p,angle);
    return outside(shape)||blockingObject(shape)!=-1||unitBlocked(shape,unit.id,ignore);
}
bool World::unitPathClear(const CombatUnit& unit,Vec from,Vec to,float angle,EntityId ignore) const {
    // Interaction clearance uses the same physical shape, not an oversized circle.
    const int steps=std::max(1,int(std::ceil(distance(from,to)/2.f)));
    for(int i=1;i<=steps;++i){
        const float t=float(i)/steps;
        if(blockedUnit(unit,{from.x+(to.x-from.x)*t,from.y+(to.y-from.y)*t},angle,ignore))return false;
    }
    return true;
}
// Signals are simulation data, not the audio/UI queue that is cleared each frame.
void World::signal(Vec p,std::uint8_t team,float radius,bool distress,bool headquarters){
    const unsigned tick=lastMetrics.ticks;
    // Merge bursts into a single sector report, without exposing a hidden shooter ID.
    if(!distress){p.x=std::floor(p.x/64.f)*64.f+32.f;p.y=std::floor(p.y/64.f)*64.f+32.f;}
    for(auto& report:signals)if(report.team==team&&report.distress==distress&&distance(report.pos,p)<48.f){report.tick=tick;report.radius=std::max(report.radius,radius);report.headquarters|=headquarters;return;}
    if(signals.size()>=256)signals.erase(signals.begin());
    signals.push_back({p,team,radius,tick,distress,headquarters});
}
bool World::clearShot(Vec from,Vec to,int targetSite) const {
    bool barrierHit=false;visitBarriers(from,to,0,[&](const auto& b){if(!barrierHit)barrierHit=std::isfinite(Physics::raycast(from,to,barrierCollider(b)));});
    if(barrierHit)return false;
    for(int layer=0;layer<map.layers();++layer)for(int py=std::max(0,int(std::min(from.y,to.y)/tile)-collisionPadding);py<=std::min(map.height()-1,int(std::max(from.y,to.y)/tile)+collisionPadding);++py)
        for(int x=std::max(0,int(std::min(from.x,to.x)/tile)-collisionPadding);x<=std::min(map.width()-1,int(std::max(from.x,to.x)/tile)+collisionPadding);++x){
            const int y=py+layer*map.height();
            if(y*map.width()+x==targetSite||!at(x,y).blocks())continue;
            if(std::isfinite(Physics::raycast(from,to,objectCollider(at(x,y),x,y))))return false;
        }
    return true;
}
void World::notify(Engine::EventType type,Vec position,unsigned team,PlayerId player,unsigned variant){
    emit(type,position,0,player,Weapons::ProjectileType::Pistol,0.f,variant,1.f,team);
}
void World::emit(Engine::EventType type,Vec p,EntityId id,PlayerId player,Weapons::ProjectileType projectile,float heading,unsigned variant,float scale,unsigned team) {
    pendingEvents.push_back({type,id,player,p,projectile,heading,variant,scale,team});
    if(type==Engine::EventType::WeaponFired&&id){const auto& source=registry.at(id);signal(p,source.team,isStealth(source.type)?140.f:Weapons::explosive(projectile)?620.f:420.f,false);}
    if(type==Engine::EventType::UnitDestroyed||type==Engine::EventType::MineExploded||type==Engine::EventType::ObjectDestroyed||(type==Engine::EventType::CrateDestroyed&&(variant&2u)))activeImpacts.push_back({p,0.f});
}
void World::damageUnit(CombatUnit& unit,int damage,PlayerId attacker,Weapons::ProjectileType cause,float heading){
    if(!unit.alive()||unit.deploymentPlaceholder)return;
    if(attacker&&players.contains(attacker))players.at(attacker).stats.damage+=unsigned(std::min(unit.health,damage));
    signal(unit.pos,unit.team,0,true);
    const bool human=isPlayableClass(unit.type);
    unit.health=std::max(0,unit.health-damage);
    if(unit.health){if(human)emit(Engine::EventType::InfantryHit,unit.pos,unit.id,unit.controller,cause,heading,0,unit.size);return;}
    const int group=unit.linkGroup;unit.linkGroup=0;
    // Include captured map sentries, but exclude portable sentries carried by players.
    if(isDefenseTurret(unit.type)&&!unit.creditOwner&&unit.team!=neutralTeam)
        notify(Engine::EventType::StructureLost,unit.pos,unit.team,0,unsigned(unit.type));
    if(isTurret(unit.type)&&unit.turretSite>=0){
        const int x=unit.turretSite%map.width(),y=unit.turretSite/map.width();
        auto c=map.at(x,y);c.object=platformFor(unit.type);c.team=neutralTeam;c.solid=true;
        c.offsetX=int(unit.pos.x)-x*tile;c.offsetY=int(unit.pos.y)-map.physicalY(y)*tile;
        c.rotation=(int(std::lround(unit.heading/90.f))%4+4)%4;c.sizePercent=int(std::lround(unit.size*100));
        map.setCell(x,y,c);unit.turretSite=-1;
    }
    if(attacker&&players.contains(attacker)){
        auto& stats=players.at(attacker).stats;
        ++stats.kills;if(isTank(unit.type))++stats.vehiclesDestroyed;
    }
    if(pickups.size()<2048)pickups.push_back({unit.pos,isTank(unit.type)?40:15});
    if(pickups.size()<2048 && isTank(unit.type))pickups.push_back({{std::clamp(unit.pos.x+24.f,4.f,float(map.width()*tile-4)),unit.pos.y},25,Economy::ResourceType::Metal});
    if(pickups.size()<2048 && (unit.type==Object::CombatRobot||unit.type==Object::HeavyRobot||unit.type==Object::GatlingTurret||unit.type==Object::CannonTurret||unit.type==Object::RocketTurret||unit.type==Object::SentryGun))
        pickups.push_back({{std::clamp(unit.pos.x+24.f,4.f,float(map.width()*tile-4)),unit.pos.y},15,Economy::ResourceType::Electronics});
    if(human){
        // Heavy explosive hits sometimes disperse a stylized infantry sprite.
        unit.dispersed=Weapons::explosive(cause)&&(damage>=60||((unit.id+lastMetrics.ticks)%3==0));
        emit(Engine::EventType::InfantryKilled,unit.pos,unit.id,unit.controller,cause,heading,unit.dispersed?1u:0u,unit.size);
    }else if(unit.type==Object::CombatRobot||unit.type==Object::HeavyRobot)emit(Engine::EventType::RobotDestroyed,unit.pos,unit.id,unit.controller,cause,heading,0,unit.size);
    else if(isTank(unit.type)){
        unit.dispersed=true;
        emit(Engine::EventType::TankDestroyed,unit.pos,unit.id,unit.controller,cause,unit.heading,unsigned(unit.type)|(unsigned(unit.team)<<16),unit.size);
    }else emit(Engine::EventType::UnitDestroyed,unit.pos,unit.id,unit.controller,cause,heading);
    bool playerDeath=false;
    for(PlayerId id=1;id<=Players::Roster::capacity;++id){
        if(!players.contains(id))continue;
        auto& player=players.at(id);
        if(player.controlled()!=unit.id||player.vehicle)continue;
        playerDeath=true;
        ++player.stats.deaths;player.respawnRemaining=Players::respawnDelay;player.deathRemaining=Players::deathScreenDelay;player.awaitingDeployment=true;
        emit(Engine::EventType::PlayerDied,unit.pos,unit.id,id);
    }
    unit.crew.reset();
    if(isTank(unit.type))unit.controller=0;
    if(!playerDeath)++destroyed;
    destroyLinked(group);
}
void World::stepMines(float dt){
    for(auto& mine:minesPlaced) {
        const bool arming=mine.armTime>0.f;
        mine.armTime=std::max(0.f,mine.armTime-dt);
        if(mine.armTime>0)continue;
        if(arming)notify(Engine::EventType::MineArmed,mine.pos,mine.team,mine.owner);
        grid.visit(mine.pos,mine.triggerRadius+maxExtent,[&](EntityId id) {
            if(!mine.active)return;
            auto& u=registry.at(id);
            if(!u.present()||!u.alive()||u.team==mine.team||!isTank(u.type))return;
            ++counters.collisionChecks;
            if(Physics::overlaps(Physics::circle(mine.pos,mine.triggerRadius),collider(u))) {
                mine.active=false;
                damageUnit(u,180,mine.owner,Weapons::ProjectileType::CannonShell);
                emit(Engine::EventType::MineExploded,mine.pos,id);
            }
        });
    }
    minesPlaced.erase(std::remove_if(minesPlaced.begin(),minesPlaced.end(),[](const Mine& m) {
        return !m.active;
    }),minesPlaced.end());
}
bool World::advanceShot(Shot& shot,Vec from,Vec to,std::vector<EntityId>* hitUnits,std::vector<int>* hitObjects){
    ++counters.raycasts;
    float best=std::numeric_limits<float>::infinity();
    int object=-1;
    EntityId target=0;
    visitBarriers(from,to,0,[&](const auto& b){float t=Physics::raycast(from,to,barrierCollider(b));if(t<best){best=t;object=-2;}});
    for(int layer=0;layer<map.layers();++layer)for(int py=std::max(0,int((std::min(from.y,to.y)-3)/tile)-collisionPadding);py<=std::min(map.height()-1,int((std::max(from.y,to.y)+3)/tile)+collisionPadding);++py)
        for(int x=std::max(0,int((std::min(from.x,to.x)-3)/tile)-collisionPadding);x<=std::min(map.width()-1,int((std::max(from.x,to.x)+3)/tile)+collisionPadding);++x) {
            const int y=py+layer*map.height();
            const auto& c=at(x,y);
            if(!c.blocks()&&!c.canBreakLoot())continue;
            ++counters.collisionChecks;
            float t=Physics::raycast(from,to,objectCollider(c,x,y),0);
            if(t<best) {
                best=t;
                object=y*map.width()+x;
            }
        }
    Vec center{(from.x+to.x)*.5f,(from.y+to.y)*.5f};
    grid.visit(center,distance(from,to)*.5f+maxExtent+3,[&](EntityId id) {
        auto& u=registry.at(id);
        if(!u.present()||!u.alive()||u.team==shot.team||id==shot.source)return;
        ++counters.collisionChecks;
        float t=Physics::raycast(from,to,collider(u),0);
        if(t<best) {
            best=t;
            object=-1;
            target=id;
        }
    });
    if(std::isfinite(best)) {
        shot.pos={from.x+(to.x-from.x)*best,from.y+(to.y-from.y)*best};
        shot.life=0;
        // Each pulse hits a given target at most once, even if several rays intersect it.
        if(target&&hitUnits){if(std::find(hitUnits->begin(),hitUnits->end(),target)!=hitUnits->end())return false;hitUnits->push_back(target);}
        if(object>=0&&hitObjects){if(std::find(hitObjects->begin(),hitObjects->end(),object)!=hitObjects->end())return false;hitObjects->push_back(object);}
        if(!Weapons::areaBeam(shot.type)){
            auto material=Engine::ImpactMaterial::Stone; // invisible barrier
            if(target)material=impactMaterial(registry.at(target).type);
            else if(object>=0)material=impactMaterial(at(object%map.width(),object/map.width()).object);
            emit(Engine::EventType::ProjectileImpact,shot.pos,target,0,shot.type,shot.heading,unsigned(material));
        }
        const float strength=Weapons::beamStrength(shot.type,distance(shot.beamStart,shot.pos),shot.beamRange);
        if(object>=0){const auto& cell=at(object%map.width(),object/map.width());int amount=shot.damage;
            if(isFunctionalStructure(cell.object)&&!Weapons::explosive(shot.type))amount=std::max(1,amount/3);
            amount=int(std::lround(amount*strength));
            if(amount>0)damageObject(object,amount,shot.team);
        }
        else if(target) {
            auto& u=registry.at(target);
            const int amount=int(std::lround(damageAgainst(shot.type,u.type,shot.damage)*strength));
            if(amount>0)damageUnit(u,amount,shot.owner,shot.type,shot.heading);
        }
        const float splash=Weapons::splashRadius(shot.type);
        if(splash>0){
            // Single damage pool; direct target is not hit a second time.
            grid.visit(shot.pos,splash+maxExtent,[&](EntityId id){
                auto& u=registry.at(id);
                if(id==target||id==shot.source||!u.present()||!u.alive()||u.team==shot.team)return;
                const float gap=std::max(0.f,distance(u.pos,shot.pos)-u.radius());
                if(gap>=splash)return;
                // No splash through solid cover. Start a small distance outside the impact.
                const float d=distance(u.pos,shot.pos);
                if(d>3.f){
                    for(int i=1;i<5;++i){
                        const float t=i/5.f;
                        Vec sample{shot.pos.x+(u.pos.x-shot.pos.x)*t,shot.pos.y+(u.pos.y-shot.pos.y)*t};
                        if(blockingObject(sample,1)!=-1)return;
                    }
                }
                const int amount=std::max(1,int(shot.damage*.5f*(1.f-gap/splash)));
                damageUnit(u,damageAgainst(shot.type,u.type,amount),shot.owner,shot.type,shot.heading);
            });
        }
        return false;
    }
    shot.pos=to;
    if(outside(Physics::circle(to,0))){shot.life=0;return false;}
    return true;
}
void World::launchShot(Shot shot,Vec origin){
    // Always consume ammunition/fire. Sweep the segment inside the barrel first,
    // so a nearby obstacle receives the impact instead of suppressing the shot
    // or letting a protruding muzzle shoot through it.
    if(advanceShot(shot,origin,shot.pos))shots.push_back(shot);
}
void World::fireAreaBeam(Shot shot,Vec origin,float range,float width){
    // The front moves in fixed simulation ticks; the tail follows after one
    // pulse interval. Shared hit lists prevent damage from overlapping lanes.
    shot.beamStart=shot.pos;shot.beamRange=range;shot.beamWidth=width;
    shot.beamDuration=shot.type==Weapons::ProjectileType::Microwave?Weapons::microwaveDuration:Weapons::flameDuration;
    shot.life=range/shot.speed+shot.beamDuration;
    for(int i=0;i<Weapons::beamRays;++i){
        Shot ray=shot;ray.beamStart=Weapons::laneStart(shot,i);
        if(!advanceShot(ray,origin,ray.beamStart,&shot.hitUnits,&shot.hitObjects))shot.rays[i].stopped=true;
    }
    shots.push_back(std::move(shot));
}
void World::stepShots(float dt){
    for(auto& shot:shots){
        float elapsed=std::min(dt,shot.life);if(elapsed<=0)continue;
        if(Weapons::areaBeam(shot.type)){
            shot.beamAge+=elapsed;
            const float front=std::min(shot.beamRange,shot.beamAge*shot.speed);
            float longest=0;
            for(int i=0;i<Weapons::beamRays;++i){
                auto& lane=shot.rays[i];
                if(!lane.stopped&&front>lane.length){
                    const Vec start=Weapons::laneStart(shot,i);
                    const Vec from=Weapons::lanePoint(shot,i,lane.length);
                    // Clip at the world boundary, so visuals stay within the map.
                    const auto d=AnnihilationProtocol::forward(Weapons::laneHeading(shot,i));
                    float end=front;
                    if(d.x>0)end=std::min(end,(map.width()*tile-start.x)/d.x);
                    if(d.x<0)end=std::min(end,-start.x/d.x);
                    if(d.y>0)end=std::min(end,(map.height()*tile-start.y)/d.y);
                    if(d.y<0)end=std::min(end,-start.y/d.y);
                    end=std::max(lane.length,end);
                    Shot ray;ray.type=shot.type;ray.team=shot.team;ray.damage=shot.damage;
                    ray.source=shot.source;ray.owner=shot.owner;ray.playerShot=shot.playerShot;
                    ray.beamStart=start;ray.beamRange=shot.beamRange;
                    const bool clear=advanceShot(ray,from,Weapons::lanePoint(shot,i,end),&shot.hitUnits,&shot.hitObjects);
                    lane.length=std::min(end,distance(start,ray.pos));
                    lane.stopped=!clear||end<front||end>=shot.beamRange;
                }
                longest=std::max(longest,lane.length);
            }
            shot.pos=Weapons::lanePoint(shot,Weapons::beamRays/2,longest);
            shot.life-=elapsed;
            if(Weapons::beamTail(shot)>=longest&&shot.beamAge>=shot.beamDuration)shot.life=0;
            continue;
        }
        auto dir=AnnihilationProtocol::forward(shot.heading);
        Vec from=shot.pos,to{from.x+dir.x*shot.speed*elapsed,from.y+dir.y*shot.speed*elapsed};
        if(advanceShot(shot,from,to))shot.life-=elapsed;
    }

    shots.erase(std::remove_if(shots.begin(),shots.end(),[](const Shot& s) {
        return s.life<=0;
    }),shots.end());
}
void World::step(Input input,float dt,PassengerInput passenger){
    stepPlayers({{1,input}},dt,passenger);
}
void World::stepPlayers(const std::vector<PlayerInput>& inputs,float dt,PassengerInput testPassenger) {
    if(matchEnded||!std::isfinite(dt)||dt<=0)return;
    dt=std::min(dt,.05f);counters={};counters.ticks=lastMetrics.ticks+1;
    // Vereiste 49: 49. useful usage of a lambda function — input lookup for the current tick.
    auto read=[&](PlayerId id){
        Input input{};input.aim=active(players.at(id)).aim;input.aimChanged=false;
        for(const auto& frame:inputs)if(frame.player==id){input=frame.input;break;}
        if(!std::isfinite(input.aim)||!std::isfinite(input.turn)||!std::isfinite(input.throttle)) {
            input={};
            input.aim=active(players.at(id)).aim;
            input.aimChanged=false;
        }
        return input;
    };
    beams.clear();
    for(auto& u:registry.all()){
        u.ageWreck(dt);
        u.recoil=std::max(0.f,u.recoil-dt);
        u.rightRecoil=std::max(0.f,u.rightRecoil-dt);
        u.secondary.recoil=std::max(0.f,u.secondary.recoil-dt);
        u.moving=false;
        u.mainRotating=u.secondaryRotating=false;
    }
    for(PlayerId id=1;id<=Players::Roster::capacity;++id){
        if(!players.contains(id))continue;
        auto& player=players.at(id);auto& u=active(player);
        if(!u.alive()||player.awaitingDeployment)continue;
        // Passive recharge also runs with the pistol selected or inside a vehicle.
        player.rechargeRepair(dt);
        if(player.passenger)continue;
        auto old=u.pos;const float oldHeading=u.heading;auto input=read(id);
        checkEmptyTrigger(player,input.fire);
        if(player.vehicle){
            PassengerInput passenger{};
            if(u.crew.passenger()&&players.contains(u.crew.passenger())){
                auto p=read(u.crew.passenger());passenger={p.aim,p.aimChanged,p.fire};
                checkEmptyTrigger(players.at(u.crew.passenger()),p.fire);
            }else if(id==1&&u.crew.passenger())passenger=testPassenger;
            stepMounted(player,input,passenger,dt);
        }else stepInfantry(player,input,dt);
        u.moving=distance(old,u.pos)>.01f;
        advanceTracks(u,old,oldHeading);
        grid.move(u.id,old,u.pos);
    }
    stepUnits(dt);stepMicrowaveHeat(dt);stepMines(dt);stepShots(dt);ejectDestroyedCrews();stepStructures(dt);stepLoot(dt);stepResources(dt);checkMatchResult();
    for(auto& impact:activeImpacts)impact.age+=dt;
    activeImpacts.erase(std::remove_if(activeImpacts.begin(),activeImpacts.end(),[](const Impact& i) {
        return i.age>=.35f;
    }),activeImpacts.end());
    signals.erase(std::remove_if(signals.begin(),signals.end(),[&](const CombatSignal& s){return counters.ticks-s.tick>480;}),signals.end());
    lastMetrics=counters;
}
const char* World::command(PlayerId id,Action action,float aim){
    if(matchFinished())return "Match finished";
    if(!players.contains(id))return "Unknown local player";
    auto& player=players.at(id);
    if(player.awaitingDeployment)return "Select a class to deploy";
    if(soldier(player).ejectionTime>0.f)return "Recovering from vehicle destruction";
    switch(action){
    case Action::Interact:return interact(player);
    case Action::Reload:return reloadWeapon(player);
    case Action::Sentry:return deploySentry(player,aim);
    case Action::Mine:return deployMine(player,aim);
    case Action::CycleClass:return "Choose a class at deployment";
    case Action::MainTurret:return selectTurret(player,Vehicles::TurretSlot::Main);
    case Action::SecondaryTurret:return selectTurret(player,Vehicles::TurretSlot::Secondary);
    case Action::Passenger:return id==1?toggleLocalPassenger():"Local seat test only";
    case Action::PassengerReload:if(id==1)reloadPassenger();return "";
    }
    return "Unknown action";
}
}


#include "world.hpp"
#include <cmath>
namespace Battlefield {
namespace {
Vec center(const Cell& c,int index,int width,int height){return {float(index%width*tile+c.offsetX),float((index/width%height)*tile+c.offsetY)};}
float distance(Vec a,Vec b){return std::hypot(a.x-b.x,a.y-b.y);}
}
const Cell* World::structureCell(int index) const {
    if(index<0||index>=map.width()*map.objectRows())return nullptr;
    const auto& c=map.at(index%map.width(),index/map.width());return isStructure(c.object)?&c:nullptr;
}
int World::structureAt(Vec p) const {
    for(int index:structureCells){const auto* site=structureCell(index);if(!site)continue;const auto& c=*site;if(Physics::overlaps(Physics::circle(p,1.f),objectCollider(c,index%map.width(),index/map.width())))return index;}
    return -1;
}
void World::refreshStructureCounts(){
    for(auto& counts:structureCounts)counts.fill(0);
    for(int index:structureCells){const auto* site=structureCell(index);if(!site)continue;const auto& c=*site;if(isFunctionalStructure(c.object)&&c.team<neutralTeam&&c.structureHealth>0)++structureCounts[c.team][int(c.object)-int(Object::RadarStation)];}
}
int World::teamStructureCount(std::uint8_t team,Object type) const {
    type=baseStructure(type);return team<neutralTeam&&isFunctionalStructure(type)?structureCounts[team][int(type)-int(Object::RadarStation)]:0;
}
int World::structureStacks(std::uint8_t team,Object type) const {return (isFunctionalStructure(type)||(isStructurePlatform(type)&&!isTurretPlatform(type)))?std::min(teamStructureCount(team,type),structureSpec(type).maxStacks):0;}
bool World::radarOnline(std::uint8_t team) const {return structureStacks(team,Object::RadarStation)>0;}
void World::checkMatchResult(){
    if(!competitive||matchEnded)return;
    std::array<bool,14> alive{};
    for(const auto& u:registry.all())if(u.team<neutralTeam&&u.alive())alive[u.team]=true;
    int count=0,last=-1;
    for(auto team:originalMap.spawnTeams()){
        if(!teamHasStructure(team,Object::MainBuilding)&&!alive[team])eliminated[team]=true;
        if(!eliminated[team]){++count;last=team;}
    }
    if(count<=1){matchEnded=true;winner=last;}
}
float World::energyMultiplier(std::uint8_t team) const {return 1.f+structureStacks(team,Object::EnergyPlant)*structureSpec(Object::EnergyPlant).effect;}
float World::vehicleSpeedMultiplier(std::uint8_t team) const {return 1.f+structureStacks(team,Object::OilRefinery)*structureSpec(Object::OilRefinery).effect;}
int World::structuresInRange(std::uint8_t team,Object type,Vec p,float range) const {
    int count=0;
    for(int index:structureCells){const auto* site=structureCell(index);if(!site)continue;const auto& c=*site;if(c.object==type&&c.team==team&&c.structureHealth>0&&distance(center(c,index,map.width(),map.height()),p)<=range)++count;}
    return count;
}
bool World::findSpawn(std::uint8_t team,CombatUnit& unit,const Vec* nearbyHQ) const {
    // Search all friendly HQs. Full alpha collider plus a conservative clearance circle
    // prevents vehicles from spawning against another unit, prop or map boundary.
    const float clearance=isTank(unit.type)?20.f:10.f;
    const float radius=Physics::anchorExtent(collider(unit,unit.pos,0))+clearance;
    auto safe=[&](Vec p){
        if(blockedUnit(unit,p,0)||blocked(p,radius,unit.id))return false;
        for(const auto& other:registry.all()){
            if(other.id==unit.id||!other.alive()||!other.present())continue;
            if(distance(other.pos,p)<radius+Physics::anchorExtent(collider(other))+(isTank(other.type)&&!isTank(unit.type)?10.f:0.f))return false;
        }
        if(isTank(unit.type))for(const auto& mine:minesPlaced)if(mine.active&&mine.team!=team&&distance(mine.pos,p)<radius+mine.triggerRadius)return false;
        return true;
    };
    for(int index:structureCells){
        const auto* site=structureCell(index);if(!site)continue;const auto& c=*site;
        if(c.object!=Object::MainBuilding||c.team!=team||c.structureHealth<=0)continue;
        const Vec origin=center(c,index,map.width(),map.height());
        if(nearbyHQ&&distance(*nearbyHQ,origin)>spawnRadius)continue;
        // Sample rings densely, including the outer edge. No fallback outside the HQ radius.
        for(float r=24.f;r<=spawnRadius+.01f;r=std::min(r+12.f,spawnRadius)){
            const int samples=std::max(16,int(std::ceil(2.f*3.14159265f*r/12.f)));
            for(int i=0;i<samples;++i){auto d=AnnihilationProtocol::forward(i*360.f/samples);Vec p{origin.x+d.x*r,origin.y+d.y*r};if(safe(p)){unit.pos=p;return true;}}
            if(r>=spawnRadius)break;
        }
    }
    return false;
}
const char* World::startConstruction(PlayerId id,int index){
    if(!players.contains(id))return "Unknown player";
    const auto& p=players.at(id);if(matchFinished()||teamEliminated(p.team))return "Team eliminated";if(p.awaitingDeployment||!active(p).alive())return "Deploy first";
    const auto* site=structureCell(index);if(!site||!isStructurePlatform(site->object))return "Not a construction platform";
    if(site->team!=p.team)return "Capture the platform first";
    if(site->buildRemaining>0)return "Already building";
    auto c=*site;const auto& spec=structureSpec(c.object);
    if(!teamResources[p.team].spend(spec.cost))return "Insufficient resources";
    c.buildRemaining=spec.buildSeconds;c.captureProgress=0;c.capturingTeam=neutralTeam;map.setCell(index%map.width(),index/map.width(),c);return nullptr;
}
void World::stepStructures(float dt){
    bool changed=false;
    for(int index:structureCells){
        const auto* site=structureCell(index);if(!site)continue;auto c=*site;if(!isStructurePlatform(c.object))continue;
        const auto& spec=structureSpec(c.object);
        if(c.buildRemaining>0){
            c.buildRemaining=std::max(0.f,c.buildRemaining-dt);
            if(c.buildRemaining<=0){
                c.object=baseStructure(c.object);
                if(isTurret(c.object)){
                    CombatUnit u{c.object,center(c,index,map.width(),map.height()),c.team,90.f*c.rotation,90.f*c.rotation,0,c.sizePercent/100.f,unitSpec(c.object).health,true};
                    u.turretSite=index;u.linkGroup=c.linkGroup;addUnit(u);c.clearObject();
                }else c.structureHealth=spec.health;
                changed=true;
            }
        }else{
            std::array<int,14> counts{};const auto p=center(c,index,map.width(),map.height());
            for(PlayerId id=1;id<=Players::Roster::capacity;++id){if(!players.contains(id))continue;const auto& player=players.at(id);if(player.awaitingDeployment||player.vehicle)continue;const auto& u=soldier(player);if(u.alive()&&u.present()&&distance(u.pos,p)<=captureRange)++counts[player.team];}
            int team=-1;bool contested=false;
            for(int t=0;t<neutralTeam;++t)if(counts[t]){if(team>=0)contested=true;team=t;}
            if(!contested){
                if(team<0||team==c.team){c.captureProgress=std::max(0.f,c.captureProgress-dt/spec.captureSeconds);if(c.captureProgress==0)c.capturingTeam=neutralTeam;}
                else {if(c.capturingTeam!=team){c.captureProgress=0;c.capturingTeam=static_cast<std::uint8_t>(team);}c.captureProgress+=dt*counts[team]/spec.captureSeconds;if(c.captureProgress>=1){c.team=static_cast<std::uint8_t>(team);c.captureProgress=0;c.capturingTeam=neutralTeam;}}
            }
        }
        map.setCell(index%map.width(),index/map.width(),c);
    }
    if(changed)refreshStructureCounts();
    for(auto& u:registry.all()){
        if(!u.alive()||!isDefenseTurret(u.type)||u.team!=neutralTeam)continue;
        std::array<int,14> counts{};
        for(PlayerId id=1;id<=Players::Roster::capacity;++id){
            if(!players.contains(id))continue;
            const auto& p=players.at(id);if(p.vehicle||p.awaitingDeployment)continue;
            const auto& s=soldier(p);if(s.alive()&&s.present()&&distance(s.pos,u.pos)<=captureRange)++counts[p.team];
        }
        int team=-1;bool contested=false;
        for(int t=0;t<neutralTeam;++t)if(counts[t]){if(team>=0)contested=true;team=t;}
        if(contested)continue;
        if(team<0){u.captureProgress=std::max(0.f,u.captureProgress-dt/neutralDefenseCaptureSeconds);if(u.captureProgress==0)u.capturingTeam=neutralTeam;continue;}
        if(u.capturingTeam!=team){u.captureProgress=0;u.capturingTeam=static_cast<std::uint8_t>(team);}
        u.captureProgress+=dt*counts[team]/neutralDefenseCaptureSeconds;
        if(u.captureProgress>=1){u.team=static_cast<std::uint8_t>(team);u.captureProgress=0;u.capturingTeam=neutralTeam;}
    }
}
}

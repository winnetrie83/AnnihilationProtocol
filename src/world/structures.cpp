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
        if(!eliminated[team]&&!teamHasStructure(team,Object::MainBuilding)&&!alive[team]){
            eliminated[team]=true;
            notify(Engine::EventType::TeamEliminated,{},team);
        }
        if(!eliminated[team]){++count;last=team;}
    }
    if(count<=1){
        matchEnded=true;winner=last;
        notify(Engine::EventType::MatchEnded,{},last<0?neutralTeam:last);
    }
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
    const auto position=center(c,index,map.width(),map.height());
    if(!teamResources[p.team].spend(spec.cost)){
        notify(Engine::EventType::InsufficientResources,position,p.team,id);
        return "Insufficient resources";
    }
    c.buildRemaining=spec.buildSeconds;c.captureProgress=0;c.capturingTeam=neutralTeam;map.setCell(index%map.width(),index/map.width(),c);
    notify(Engine::EventType::ConstructionStarted,position,c.team,id,unsigned(baseStructure(c.object)));
    return nullptr;
}
void World::stepStructures(float dt){
    // Only living engineers on foot advance a capture. All opposing infantry
    // can still contest the area, preserving the existing contested rule.
    decltype(contestedSites) nowContested;
    auto capture=[&](Vec position,float seconds,std::uint8_t& owner,
                     float& progress,std::uint8_t& capturingTeam,std::int64_t key,Object type){
        int team=-1;
        bool contested=false,hasEngineer=false;
        std::array<bool,neutralTeam> engineerTeams{};
        for(PlayerId id=1;id<=Players::Roster::capacity;++id){
            if(!players.contains(id))continue;
            const auto& player=players.at(id);
            if(player.awaitingDeployment||player.vehicle)continue;
            const auto& unit=soldier(player);
            if(!unit.alive()||!unit.present()||distance(unit.pos,position)>captureRange)continue;
            if(team>=0&&team!=player.team)contested=true;
            team=player.team;
            if(isEngineer(unit.type)&&unit.ejectionTime<=0.f){
                hasEngineer=true;
                engineerTeams[player.team]=true;
            }
        }
        if(contested){
            // Only signal the transition, even if the engineers stay here for minutes.
            for(unsigned t=0;t<neutralTeam;++t)if(engineerTeams[t]&&t!=owner){
                const auto slot=std::make_pair(key,t);
                nowContested.insert(slot);
                if(!contestedSites.count(slot))notify(Engine::EventType::CaptureContested,position,t,0,unsigned(type));
            }
            return; // pause progress
        }
        if(team<0||team==owner||!hasEngineer){
            progress=std::max(0.f,progress-dt/seconds);
            if(progress==0.f)capturingTeam=neutralTeam;
            return;
        }
        if(capturingTeam!=team){
            progress=0.f;capturingTeam=static_cast<std::uint8_t>(team);
            notify(Engine::EventType::CaptureStarted,position,capturingTeam,0,unsigned(type));
        }
        // One timer per site. More engineers keep it running if one leaves.
        progress+=dt/seconds;
        if(progress>=1.f-.00005f){ // allow for rounding over thousands of simulation ticks
            if(owner!=neutralTeam)notify(Engine::EventType::CaptureLost,position,owner,0,unsigned(type));
            owner=static_cast<std::uint8_t>(team);
            for(PlayerId id=1;id<=Players::Roster::capacity;++id)if(players.contains(id)){
                auto& p=players.at(id);const auto& u=soldier(p);
                if(p.team==owner&&!p.awaitingDeployment&&!p.vehicle&&u.alive()&&u.present()&&isEngineer(u.type)&&u.ejectionTime<=0.f&&distance(u.pos,position)<=captureRange)++p.stats.sitesCaptured;
            }
            notify(Engine::EventType::CaptureCompleted,position,owner,0,unsigned(type));
            progress=0.f;capturingTeam=neutralTeam;
        }
    };
    bool changed=false;
    for(int index:structureCells){
        const auto* site=structureCell(index);if(!site)continue;auto c=*site;if(!isStructurePlatform(c.object))continue;
        const auto& spec=structureSpec(c.object);
        if(c.buildRemaining>0){
            c.buildRemaining=std::max(0.f,c.buildRemaining-dt);
            if(c.buildRemaining<=0){
                c.object=baseStructure(c.object);
                notify(Engine::EventType::ConstructionReady,center(c,index,map.width(),map.height()),c.team,0,unsigned(c.object));
                if(isTurret(c.object)){
                    CombatUnit u{c.object,center(c,index,map.width(),map.height()),c.team,90.f*c.rotation,90.f*c.rotation,0,c.sizePercent/100.f,unitSpec(c.object).health,true};
                    u.turretSite=index;u.linkGroup=c.linkGroup;addUnit(u);c.clearObject();
                }else c.structureHealth=spec.health;
                changed=true;
            }
        }else{
            capture(center(c,index,map.width(),map.height()),spec.captureSeconds,
                    c.team,c.captureProgress,c.capturingTeam,index,c.object);
        }
        map.setCell(index%map.width(),index/map.width(),c);
    }
    if(changed)refreshStructureCounts();
    for(auto& u:registry.all()){
        if(!u.alive()||!isDefenseTurret(u.type)||u.team!=neutralTeam)continue;
        capture(u.pos,neutralDefenseCaptureSeconds,u.team,u.captureProgress,u.capturingTeam,-std::int64_t(u.id),u.type);
    }
    contestedSites.swap(nowContested);
}
}


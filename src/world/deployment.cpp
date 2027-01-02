#include "world.hpp"
#include <algorithm>
#include <cmath>
namespace Battlefield {
void World::beginDeployment(PlayerId id){
    if(!players.contains(id))return;
    auto& p=players.at(id);
    // Initial class selection is only allowed before the first simulation tick.
    if(lastMetrics.ticks==0&&!p.vehicle&&soldier(p).alive()){p.awaitingDeployment=true;soldier(p).health=0;soldier(p).deploymentPlaceholder=true;p.deathRemaining=0;p.respawnRemaining=0;}
}
bool World::needsDeployment(PlayerId id) const {
    return players.contains(id)&&players.at(id).awaitingDeployment;
}
bool World::canRedeploy(PlayerId id) const {
    if(!players.contains(id)||matchFinished())return false;
    const auto& p=players.at(id);
    return !p.vehicle&&!p.awaitingDeployment&&soldier(p).alive()&&soldier(p).ejectionTime<=0.f&&
        structuresInRange(p.team,Object::MainBuilding,soldier(p).pos,spawnRadius)>0;
}
const char* World::deployPlayer(PlayerId id,Object type,Object vehicle){
    if(!players.contains(id))return "Unknown player";
    auto& p=players.at(id);
    if(matchFinished()||teamEliminated(p.team))return "Team eliminated";
    if(!p.awaitingDeployment&&!canRedeploy(id))return "Return to a friendly Main Building on foot";
    if(p.deathRemaining>0||p.respawnRemaining>0)return "Respawn not ready";
    if(!isPlayableClass(type))return "Invalid class";
    if(vehicle!=Object::None&&(!isTank(vehicle)||!canDriveVehicles(type)))return "Selected class cannot drive this vehicle";
    const auto cost=Players::deploymentCost(type,vehicle);
    if(!teamResources[p.team].canAfford(cost)){
        notify(Engine::EventType::InsufficientResources,soldier(p).pos,p.team,id);
        return "Not enough resources";
    }
    const bool newLife=p.awaitingDeployment;
    const Vec previousPosition=soldier(p).pos;
    const Vec* nearbyHQ=p.awaitingDeployment?nullptr:&previousPosition;
    CombatUnit replacement{type,{},p.team};
    replacement.health=unitSpec(type).health;replacement.controller=id;
    if(isStealth(type)){replacement.camouflaged=true;replacement.stillness=10.f;}
    replacement.id=p.infantry;replacement.spreadSeed=p.infantry;
    CombatUnit tank{vehicle==Object::None?type:vehicle,{},p.team};
    if(vehicle==Object::None){
        if(!findSpawn(p.team,replacement,nearbyHQ))return "No operational Main Building or free spawn position";
    }else{
        tank.id=p.infantry; // Ignore only the infantry that is being replaced.
        if(!findSpawn(p.team,tank,nearbyHQ))return "No safe vehicle spawn position";
        tank.id=0;tank.health=unitSpec(vehicle).health;tank.controller=id;tank.crew.enterDriver(id);
        replacement.pos=tank.pos;
    }
    // No payment or player mutation before every check succeeds.
    EntityId mounted=vehicle==Object::None?0:addUnit(tank);
    replacement.aboard=mounted;
    auto& old=soldier(p);
    grid.move(old.id,old.pos,replacement.pos);old=replacement;
    teamResources[p.team].spend(cost);
    p.vehicle=mounted;p.passenger=false;p.awaitingDeployment=false;p.respawnRemaining=0;p.deathRemaining=0;
    // A free voluntary class change must not create another salvageable sentry.
    if(newLife){
        p.sentry=true;
        p.mines=3;p.grenades=2;p.c4=3;
        p.repairEnergy=Players::repairEnergyMax;
        p.repairRechargeDelay=0;
        p.repairDepleted=false;
    }
    p.repairSelected=false;p.interruptRepair();
    for(int i=0;i<5;++i)p.ammo[i]=Weapons::Ammunition(unitSpec(Object(int(Object::PistolSoldier)+i)).projectile);
    notify(Engine::EventType::PlayerDeployed,replacement.pos,p.team,id,unsigned(mounted?vehicle:type));
    return nullptr;
}
void World::collectResource(PlayerId player,Vec position,Economy::ResourceType type,int amount){
    const auto team=players.at(player).team;
    auto& stock=teamResources[team];
    const int before=stock.amount(type);
    stock.add(type,amount);
    if(stock.amount(type)>before){
        players.at(player).stats.collected[Economy::index(type)]+=unsigned(stock.amount(type)-before);
        notify(Engine::EventType::SalvageCollected,position,team,player,unsigned(type));
    }
}
float World::incomeRate(std::uint8_t team,Economy::ResourceType type) const {
    if(team>=neutralTeam)return 0.f;
    switch(type){
        case Economy::ResourceType::Credits:return structureStacks(team,Object::MainBuilding)*structureSpec(Object::MainBuilding).income;
        case Economy::ResourceType::Metal:return structureStacks(team,Object::MetalProcessingPlant)*structureSpec(Object::MetalProcessingPlant).income;
        case Economy::ResourceType::Fuel:return structureStacks(team,Object::OilRefinery)*structureSpec(Object::OilRefinery).income;
        case Economy::ResourceType::Electronics:
            if(const int plants=structureStacks(team,Object::ElectronicsPlant);plants>0)return plants*structureSpec(Object::ElectronicsPlant).income;
            return hasHQ(team)&&resources(team,type)<Players::engineerElectronicsCost? hqEmergencyElectronicsRate:0.f;
        default:return 0.f;
    }
}
void World::stepResources(float dt){
    for(PlayerId id=1;id<=Players::Roster::capacity;++id){
        if(!players.contains(id))continue;
        auto& p=players.at(id);
        const float respawnBoost=energyMultiplier(p.team);
        const float deathTime=std::min(dt,p.deathRemaining);
        const bool waiting=p.awaitingDeployment&&p.respawnRemaining>0.f;
        p.deathRemaining=std::max(0.f,p.deathRemaining-deathTime);
        p.respawnRemaining=std::max(0.f,p.respawnRemaining-(dt-deathTime)*respawnBoost);
        if(waiting&&p.respawnRemaining==0.f&&hasHQ(p.team)&&!teamEliminated(p.team))
            notify(Engine::EventType::RespawnReady,soldier(p).pos,p.team,id);
        if(p.awaitingDeployment||!active(p).alive())continue;
        auto& u=active(p);
        for(auto& drop:pickups){
            if(drop.amount<=0)continue;
            if(std::hypot(drop.pos.x-u.pos.x,drop.pos.y-u.pos.y)>u.radius()+18)continue;
            collectResource(id,drop.pos,drop.type,drop.amount);
            drop.amount=0;
        }
    }
    pickups.erase(std::remove_if(pickups.begin(),pickups.end(),[](const Salvage& s){return s.amount==0;}),pickups.end());

    for(std::uint8_t team=0;team<teamResources.size();++team){
        const int headquarters=structureStacks(team,Object::MainBuilding);
        const int plants=structureStacks(team,Object::ElectronicsPlant);
        passiveIncome[team][Economy::index(Economy::ResourceType::Credits)] += incomeRate(team,Economy::ResourceType::Credits)*dt;
        passiveIncome[team][Economy::index(Economy::ResourceType::Metal)] += incomeRate(team,Economy::ResourceType::Metal)*dt;

        // A team with a working HQ can recover enough electronics for an
        // engineer even when the map has no accessible loot or electronics plant.
        // The small reserve is capped at the unchanged engineer price, so it
        // cannot replace a plant or accumulate unlimited emergency stock.
        auto& electronicsIncome=passiveIncome[team][Economy::index(Economy::ResourceType::Electronics)];
        if(plants>0){
            electronicsIncome+=incomeRate(team,Economy::ResourceType::Electronics)*dt;
        }else{
            const int missing=Players::engineerElectronicsCost-
                teamResources[team].amount(Economy::ResourceType::Electronics);
            if(headquarters>0&&missing>0)
                electronicsIncome=std::min(float(missing),electronicsIncome+hqEmergencyElectronicsRate*dt);
            else electronicsIncome=0.f;
        }
        passiveIncome[team][Economy::index(Economy::ResourceType::Fuel)] += incomeRate(team,Economy::ResourceType::Fuel)*dt;
        for(std::size_t i=0;i<passiveIncome[team].size();++i){
            const int whole=int(passiveIncome[team][i]);
            if(whole<=0) continue;
            teamResources[team].add(Economy::ResourceType(i),whole);
            passiveIncome[team][i]-=whole;
        }
    }

    for(auto& u:registry.all()){
        if(!u.present()||!u.alive()) continue;
        Object support=Object::None;
        if(isTank(u.type))support=Object::VehicleRepairCenter;
        else if(isPlayableClass(u.type)||u.type==Object::HeavyRobot||u.type==Object::CombatRobot)support=Object::Hospital;
        const float rate=support==Object::None?0.f:structureSpec(support).effect*(structureStacks(u.team,support)+std::min(structureStacks(u.team,support),structuresInRange(u.team,support,u.pos,structureSpec(support).radius)));
        if(rate<=0.f||u.health>=unitSpec(u.type).health){u.passiveRepair=0.f;continue;}
        u.passiveRepair += unitSpec(u.type).health*rate*dt;
        const int heal=int(u.passiveRepair);
        if(heal<=0) continue;
        u.health=std::min(unitSpec(u.type).health,u.health+heal);
        u.passiveRepair-=heal;
    }
}
}



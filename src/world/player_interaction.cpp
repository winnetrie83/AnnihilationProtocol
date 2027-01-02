#include "world.hpp"
#include <algorithm>
#include <cmath>
namespace Battlefield {
namespace {float distance(Vec a,Vec b){return std::hypot(a.x-b.x,a.y-b.y);}}
const char* World::playerName() const{return inTank()?Vehicles::model(tankTypeFor(controlled().type)).stats().name:roleName(infantry().type);}
const CombatUnit* World::nearbyTank() const { return nearbyTank(localPlayer(),true); }
const CombatUnit* World::nearbyTank(const Players::PlayerState& player,bool allowPassenger) const {
    const auto& s=soldier(player);
    if(player.vehicle||!s.alive())return nullptr;
    // Vereiste 46: 46. useful usage of nullptr
    // best blijft nullptr zolang geen geschikt voertuig binnen bereik is. Zo kan de aanroeper een mislukte instap herkennen.
    const CombatUnit* best=nullptr;
    float nearest=40.f;
    grid.visit(s.pos,220.f,[&](EntityId id){
        const auto& u=registry.at(id);
        if(!u.present()||!u.alive()||!isTank(u.type))return;
        const bool canDrive=u.unmanned&&!u.controller&&canDriveVehicles(s.type)&&
            (u.team==player.team||u.team==neutralTeam||canHackVehicles(s.type));
        const bool canRide=allowPassenger&&u.type==Object::MammothTank&&u.controller&&u.team==player.team&&
            u.crew.driver()&&!u.crew.passenger();
        if(!canDrive&&!canRide)return;
        float gap=distance(s.pos,u.pos)-Physics::anchorExtent(collider(s))-Physics::anchorExtent(collider(u));
        if(gap>nearest||!unitPathClear(s,s.pos,u.pos,s.aim,u.id))return;
        best=&u;nearest=gap;
    });
    return best;
}
const CombatUnit* World::nearbySentry(const Players::PlayerState& player) const {
    const auto& s=soldier(player);
    if(player.vehicle||player.awaitingDeployment||!s.alive()||!isEngineer(s.type)||s.ejectionTime>0)return nullptr;
    const CombatUnit* best=nullptr;float nearest=40.f;
    grid.visit(s.pos,180.f,[&](EntityId id){
        const auto& u=registry.at(id);
        if(u.type!=Object::SentryGun||u.team!=player.team||!u.alive()||!u.present())return;
        const float gap=distance(s.pos,u.pos)-Physics::anchorExtent(collider(s))-Physics::anchorExtent(collider(u));
        if(gap>nearest||(gap==nearest&&best&&id>best->id)||!clearShot(s.pos,u.pos))return;
        best=&u;nearest=gap;
    });
    return best;
}
int World::nearbyLoot(const Players::PlayerState& player) const {
    const auto& s=soldier(player);
    if(player.vehicle||player.awaitingDeployment||!s.alive())return -1;
    int best=-1;float nearest=40.f;
    const int px=int(s.pos.x)/tile,py=int(s.pos.y)/tile;
    for(int layer=0;layer<map.layers();++layer)
        for(int y=std::max(0,py-3);y<=std::min(map.height()-1,py+3);++y)
            for(int x=std::max(0,px-3);x<=std::min(map.width()-1,px+3);++x){
                int row=y+layer*map.height(),index=row*map.width()+x;
                const auto& c=map.at(x,row);if(!c.canOpenLoot())continue;
                auto p=map.position(x,row,c);
                const float gap=distance(s.pos,p)-Physics::anchorExtent(collider(s))-Physics::anchorExtent(objectCollider(c,x,row));
                if(gap>nearest||!clearShot(s.pos,p,index))continue;
                best=index;nearest=gap;
            }
    return best;
}
const char* World::interact() { return interact(local()); }
const char* World::interact(Players::PlayerState& player) {
    if(!active(player).alive())return "Destroyed - reset training";
    if(soldier(player).ejectionTime>0.f)return "Recovering from vehicle destruction";
    if(player.vehicle){
        if(!player.passenger&&active(player).crew.passenger())return "Passenger must leave first";
        const bool passenger=player.passenger;
        return exitTank(player)?(passenger?"Passenger left":"Vehicle parked"):"No safe exit - move the tank first";
    }
    auto& s=soldier(player);
    const int loot=nearbyLoot(player);
    if(loot>=0){finishLoot(loot,true,player.team,player.id);return "Loot collected";}
    if(const auto* near=nearbySentry(player)){
        auto& sentry=registry.at(near->id);
        // A recovery is not a kill or destroyed linked group; award only once.
        sentry.health=0;sentry.solid=false;sentry.dispersed=true;sentry.linkGroup=0;
        teamResources[player.team].add(Economy::ResourceType::Metal,12);
        teamResources[player.team].add(Economy::ResourceType::Electronics,5);
        emit(Engine::EventType::SentryDismantled,sentry.pos,sentry.id,player.id);
        return "Sentry dismantled: +12 Metal, +5 Electronics";
    }
    const auto* nearby=nearbyTank(player,true);
    if(!nearby)return !canDriveVehicles(s.type)?"This class cannot operate vehicles":
        canHackVehicles(s.type)?"Move near an empty friendly or enemy vehicle":"Move near a friendly empty vehicle";
    auto& u=registry.at(nearby->id);
    const bool captured=!u.controller&&u.team!=player.team;
    if(u.controller){
        if(!u.crew.enterPassenger(player.id))return "Seat unavailable";
        player.passenger=true;
    }else{
        bool capture=u.team!=player.team;
        u.controller=player.id;u.team=player.team;u.unmanned=false;
        u.crew.reset();u.crew.enterDriver(player.id);
        if(capture){++player.stats.vehiclesCaptured;emit(Engine::EventType::UnitCaptured,u.pos,u.id,player.id);}
    }
    if(s.camouflaged)notify(Engine::EventType::StealthOff,s.pos,player.team,player.id);
    player.interruptRepair();
    player.vehicle=u.id;s.aboard=u.id;s.camouflaged=false;s.stillness=0;
    emit(Engine::EventType::VehicleEntered,u.pos,u.id,player.id);
    return player.passenger?"Passenger entered":captured?"Vehicle hacked and entered":"Vehicle entered";
}
bool World::exitTank(Players::PlayerState& player) {
    auto& u=active(player);auto& s=soldier(player);
    float radius=Physics::anchorExtent(collider(u))+Physics::anchorExtent(collider(s,s.pos,u.aim))+5;
    for(int i=0;i<8;++i){
        auto dir=AnnihilationProtocol::forward(u.heading+90.f+45.f*i);
        Vec exit{u.pos.x+dir.x*radius,u.pos.y+dir.y*radius};
        if(!unitPathClear(s,u.pos,exit,u.aim,u.id)||blockedUnit(s,exit,u.aim))continue;
        auto old=s.pos;s.pos=exit;grid.move(s.id,old,exit);s.aboard=0;
        s.aim=s.heading=u.aim;s.camouflaged=false;s.stillness=0;
        if(player.passenger)u.crew.leavePassenger(player.id);
        else{u.unmanned=true;u.controller=0;u.crew.reset();}
        player.vehicle=0;player.passenger=false;
        emit(Engine::EventType::VehicleExited,u.pos,u.id,player.id);return true;
    }
    return false;
}
const char* World::reloadWeapon(){return reloadWeapon(local());}
const char* World::reloadWeapon(Players::PlayerState& player) {
    if(!active(player).alive())return "Destroyed - reset training";
    auto& u=active(player);
    if(u.type==Object::MicrowaveTank)
        return u.microwave.overheated?"Overheated - wait for full cooldown":"Unlimited beam - release fire to cool";
    if(!player.vehicle&&isEngineer(u.type)&&player.repairSelected)return "Repair energy recharges automatically";
    const bool atHQ=structuresInRange(player.team,Object::MainBuilding,u.pos,spawnRadius)>0;
    const bool secondary=secondarySelected(player);
    // Pay only for the missing rounds in selected weapon banks. A MAG passenger can
    // resupply their own weapon but cannot refill the driver's cannons.
    if(atHQ){
        const bool twin=u.type==Object::MammothTank&&!secondary;
        const auto fullMain=unitAmmo(u.type);
        const auto fullRight=Vehicles::mainAmmo(Vehicles::TankType::Mammoth);
        const auto fullMag=Weapons::Ammunition(Vehicles::magAmmo);
        auto missing=[](const Weapons::Ammunition& current,const Weapons::Ammunition& full){
            return std::max(0,full.loaded()+full.remaining()-current.loaded()-current.remaining());
        };
        const bool left=!secondary&&!u.ammo.unlimited()&&missing(u.ammo,fullMain)>0;
        const bool right=twin&&missing(u.rightBarrel,fullRight)>0;
        const bool mag=secondary&&missing(u.secondary.ammo,fullMag)>0;
        if(left||right||mag){
            Economy::ResourceCost cost{};
            const auto fullCost=Players::resupplyCost(u.type,secondary);
            auto addCost=[&](const auto& current,const auto& full){
                const int total=std::max(1,full.loaded()+full.remaining()), deficit=missing(current,full);
                for(std::size_t i=0;i<cost.size();++i)cost[i]+=(fullCost[i]*deficit+total-1)/total;
            };
            if(left)addCost(u.ammo,fullMain);
            if(right)addCost(u.rightBarrel,fullRight);
            if(mag)addCost(u.secondary.ammo,fullMag);
            if(!teamResources[player.team].spend(cost)){
                notify(Engine::EventType::InsufficientResources,u.pos,player.team,player.id);
                return "HQ resupply: insufficient resources";
            }
            if(left)u.ammo=unitAmmo(u.type);
            if(right)u.rightBarrel=Vehicles::mainAmmo(Vehicles::TankType::Mammoth);
            if(mag)u.secondary.ammo=Weapons::Ammunition(Vehicles::magAmmo);
            notify(Engine::EventType::HQResupplied,u.pos,player.team,player.id);
            return "HQ ammunition resupplied";
        }
    }
    if(u.type==Object::MammothTank&&!secondarySelected(player)){
        const bool left=u.ammo.startReload(),right=u.rightBarrel.startReload();
        if(left)emit(Engine::EventType::WeaponReloaded,u.pos,u.id,player.id,Weapons::ProjectileType::CannonShell);
        if(right)emit(Engine::EventType::WeaponReloaded,u.pos,u.id,player.id,Weapons::ProjectileType::CannonShell);
        return left||right?"Reloading barrels":"No barrel needs reload";
    }
    auto& ammo=secondarySelected(player)?u.secondary.ammo:u.nextMainAmmo();
    if(ammo.reloading())return "Already reloading";
    if(ammo.loaded()==ammo.capacity())return "Magazine full";
    if(!ammo.remaining())return "No reserve ammunition";
    ammo.startReload();
    emit(Engine::EventType::WeaponReloaded,u.pos,u.id,player.id,secondarySelected(player)?Weapons::ProjectileType::Mag:unitSpec(u.type).projectile);
    return "Reloading";
}
// Defer emergency exits until after all projectile/mine impacts in this tick.
// That avoids damaging a passenger twice in one blast or moving grid buckets
// while they are being traversed by a splash query.
void World::ejectDestroyedCrews(){
    for(PlayerId id=1;id<=Players::Roster::capacity;++id){
        if(!players.contains(id))continue;
        auto& player=players.at(id);
        if(!player.vehicle||active(player).alive())continue;
        const auto& tank=active(player);auto& s=soldier(player);
        const Vec origin=tank.pos,old=s.pos;
        const float preferred=tank.heading+(player.passenger?-90.f:90.f);
        // Find free launch points inside/near the now non-blocking tank footprint.
        // Separate driver and passenger and prefer opposite sides.
        bool found=false;float angle=preferred;Vec launch=origin;
        const float start=s.radius()+4.f;
        for(float r=start;r<=tank.radius()+36.f&&!found;r+=6.f){
            for(int i=0;i<16;++i){
                const float a=preferred+(i%2?1.f:-1.f)*((i+1)/2)*22.5f;
                const auto d=AnnihilationProtocol::forward(a);
                const Vec q{origin.x+d.x*r,origin.y+d.y*r};
                if(blockedUnit(s,q,a)||!clearShot(origin,q))continue;
                launch=q;angle=a;found=true;break;
            }
        }
        // In a narrow passage there may be no side exit; use the vacated center
        // or the nearest free position within the surrounding footprint.
        if(!found&&!blockedUnit(s,origin,preferred)){found=true;launch=origin;}
        if(!found){
            for(float r=4.f;r<=tank.radius()+72.f&&!found;r+=4.f)
                for(int i=0;i<24;++i){
                    const float a=preferred+i*15.f;const auto d=AnnihilationProtocol::forward(a);
                    Vec q{origin.x+d.x*r,origin.y+d.y*r};
                    if(!blockedUnit(s,q,a)){launch=q;angle=a;found=true;break;}
                }
        }
        // Authoring errors can make even the vacated hull impassable.
        // Fall back to an operational HQ if there is genuinely no local landing.
        if(!found){CombatUnit probe=s;if(findSpawn(player.team,probe)){launch=probe.pos;found=true;}}
        player.vehicle=0;player.passenger=false;player.repairSelected=false;player.interruptRepair();
        s.aboard=0;s.pos=launch;s.aim=s.heading=angle;s.surfaceVelocity={};s.camouflaged=false;s.stillness=0;
        // A living crew member keeps one quarter of their current infantry HP.
        s.health=std::max(1,s.health/4);
        grid.move(s.id,old,launch);
        const auto d=AnnihilationProtocol::forward(angle);
        const float speed=std::clamp(125.f+tank.radius()*2.2f,150.f,300.f);
        s.ejectionTime=.32f;s.ejectionVelocity={d.x*speed,d.y*speed};
        emit(Engine::EventType::VehicleEjected,launch,s.id,id,Weapons::ProjectileType::CannonShell,angle,0,s.size);
    }
}
void World::stepInfantry(Players::PlayerState& player,Input input,float dt){
    auto& s=soldier(player);
    const auto& spec=unitSpec(s.type);
    if(s.ejectionTime>0.f){
        const float step=std::min(dt,s.ejectionTime);
        const Vec next{s.pos.x+s.ejectionVelocity.x*step,s.pos.y+s.ejectionVelocity.y*step};
        // Sweep every step; the launch may stop at a wall or another player.
        if(unitPathClear(s,s.pos,next,s.heading,s.id))s.pos=next;
        else s.ejectionTime=0.f;
        s.ejectionTime=std::max(0.f,s.ejectionTime-step);
        const float drag=std::exp(-step*5.f);
        s.ejectionVelocity.x*=drag;s.ejectionVelocity.y*=drag;
        if(s.ejectionTime<=0.f)s.ejectionVelocity={};
        s.cooldown=std::max(0.f,s.cooldown-dt);s.ammo.update(dt);
        return;
    }
    // A turn is allowed unless opaque sprite pixels actually intersect.
    if(!blockedUnit(s,s.pos,input.aim))s.aim=s.heading=input.aim;
    auto f=AnnihilationProtocol::forward(input.aim),r=AnnihilationProtocol::forward(input.aim+90.f);
    float throttle=std::clamp(input.throttle,-1.f,1.f),turn=std::clamp(input.turn,-1.f,1.f);
    Vec m{f.x*throttle+r.x*turn,f.y*throttle+r.y*turn};
    float length=std::hypot(m.x,m.y);
    if(length>1) {
        m.x/=length;
        m.y/=length;
    }
    const auto old=s.pos;
    const bool wantsSprint=input.sprint&&length>.01f&&!s.sprintExhausted&&s.stamina>0.f;
    s.sprinting=wantsSprint;
    if(wantsSprint){s.stamina=std::max(0.f,s.stamina-25.f*dt);if(s.stamina<=.001f)s.sprintExhausted=true;}
    else {s.stamina=std::min(100.f,s.stamina+18.f*dt);if(s.stamina>=25.f)s.sprintExhausted=false;}
    const float speed=spec.speed*(wantsSprint?1.55f:1.15f);
    auto movement=surfaceMotion(s,{m.x*speed,m.y*speed},dt);
    Vec p{s.pos.x+movement.x,s.pos.y};
    if(!blockedUnit(s,p,s.heading))s.pos.x=p.x;else s.surfaceVelocity.x=0;
    p={s.pos.x,s.pos.y+movement.y};
    if(!blockedUnit(s,p,s.heading))s.pos.y=p.y;else s.surfaceVelocity.y=0;
    if(!blockedUnit(s,s.pos,input.aim))s.aim=s.heading=input.aim;
    s.moving=distance(old,s.pos)>.01f;
    s.cooldown=std::max(0.f,s.cooldown-dt);s.ammo.update(dt);if(input.fire){if(isEngineer(s.type)&&player.repairSelected)repair(player,dt);else fireInfantry(s);}
    else player.interruptRepair();
}
const char* World::deploySentry(float aim){return deploySentry(local(),aim);}
const char* World::deploySentry(Players::PlayerState& player,float aim){
    const auto& s=soldier(player);
    if(player.vehicle||!s.alive())return "Deploy on foot only";
    if(!canDeploySentry(s.type))return "Only the Assault class carries a sentry";
    if(!player.sentry)return "No sentry remaining (reset training)";
    if(!std::isfinite(aim))return "Invalid deployment direction";
    auto dir=AnnihilationProtocol::forward(aim);
    const auto& spec=unitSpec(Object::SentryGun);
    CombatUnit sentry{Object::SentryGun,s.pos,player.team,aim,aim,0,1,spec.health,true,false};
    const float reach=Physics::anchorExtent(collider(s))+Physics::anchorExtent(collider(sentry))+12;
    Vec p{s.pos.x+dir.x*reach,s.pos.y+dir.y*reach};
    if(!unitPathClear(sentry,s.pos,p,aim,s.id)||blockedUnit(sentry,p,aim))return "Sentry placement blocked";
    sentry.pos=p;
    sentry.creditOwner=player.id;
    auto id=addUnit(sentry);
    player.sentry=false;
    emit(Engine::EventType::SentryDeployed,p,id,player.id);
    return "Sentry deployed";
}
const char* World::deployMine(float aim){return deployMine(local(),aim);}
const char* World::deployMine(Players::PlayerState& player,float aim){
    const auto& s=soldier(player);
    if(player.vehicle||!s.alive())return "Deploy on foot only";
    if(!canLayMine(s.type))return "Only the Engineer carries anti-tank mines";
    if(player.mines<=0)return "No mines remaining";
    if(!std::isfinite(aim))return "Invalid deployment direction";
    auto dir=AnnihilationProtocol::forward(aim);
    float reach=s.radius()+14;
    Vec p{s.pos.x+dir.x*reach,s.pos.y+dir.y*reach};
    if(blocked(p,10,s.id))return "Mine placement blocked";
    for(const auto& mine:minesPlaced)if(distance(mine.pos,p)<20)return "Too close to another mine";
    minesPlaced.push_back({p,player.team,13.f,.35f,true,player.id});
    --player.mines;
    notify(Engine::EventType::MinePlaced,p,player.team,player.id);
    return "Anti-tank mine deployed";
}
}


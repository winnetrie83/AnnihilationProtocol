#include "world.hpp"
#include "weapon_balance.hpp"
#include "vision.hpp"
#include <algorithm>
#include <cmath>
namespace Battlefield {
namespace {
float distance(Vec a,Vec b){return std::hypot(a.x-b.x,a.y-b.y);}
float bearing(Vec a,Vec b){return std::atan2(b.x-a.x,-(b.y-a.y))*180.f/AnnihilationProtocol::pi;}
bool visible(const CombatUnit& u,const CombatUnit& observer) {
    return !u.camouflaged||distance(u.pos,observer.pos)<=stealthRevealRange;
}
}
void World::spawnUnits(){
    for(int y=0;y<map.objectRows();++y)for(int x=0;x<map.width();++x) {
        Cell c=map.at(x,y);
        if(!isCombatUnit(c.object))continue;
        CombatUnit u{c.object,{float(x*tile+c.offsetX),float(map.physicalY(y)*tile+c.offsetY)},c.team,90.f*c.rotation,90.f*c.rotation,0,c.sizePercent/100.f,unitSpec(c.object).health,c.solid,c.unmanned};
        if(isDefenseTurret(c.object))u.solid=true;
        if(isTurret(c.object)){u.turretSite=y*map.width()+x;structureCells.push_back(u.turretSite);}
        if(c.team==neutralTeam&&isTank(c.object))u.unmanned=true;
        u.linkGroup=c.linkGroup;
        addUnit(u);
        c.clearObject();
        map.setCell(x,y,c);
        }
}
// Check before consuming a round. A normal reload and the last successful
// shot are both silent. The Mammoth's passenger controls a separate weapon.
void World::checkEmptyTrigger(Players::PlayerState& player,bool fire){
    const auto& u=active(player);
    const bool repair=!player.vehicle&&isEngineer(u.type)&&player.repairSelected;
    const auto& ammo=secondarySelected(player)?u.secondary.ammo:u.usableMainAmmo();
    const bool empty=fire&&!repair&&u.ejectionTime<=0.f&&ammo.empty();
    if(empty&&!player.emptyTrigger)
        notify(Engine::EventType::OutOfAmmo,u.pos,player.team,player.id);
    player.emptyTrigger=empty;
}
void World::stepMicrowaveHeat(float dt){
    // Both autonomous tanks and drivers fire through fireTankWeapon. Its
    // short firing interval covers the pulse, even if the driver lets go.
    for(auto& u:registry.all()){
        if(u.type!=Object::MicrowaveTank||!u.alive())continue;
        auto& beam=u.microwave;
        const bool locked=beam.overheated;
        const bool warning=beam.heat>=Weapons::MicrowaveHeat::warningThreshold;
        beam.update(u.cooldown>0.f,dt);
        if(!u.controller)continue;
        if(locked!=beam.overheated){
            notify(beam.overheated?Engine::EventType::Overheated:Engine::EventType::WeaponReady,
                   u.pos,u.team,u.controller);
        }else if(!warning&&beam.heat>=Weapons::MicrowaveHeat::warningThreshold){
            notify(Engine::EventType::HeatCritical,u.pos,u.team,u.controller);
        }
    }
}
void World::stepCombatStatus(float dt){
    for(auto& u:registry.all()){
        if(!u.alive()||!u.present()){
            u.burnRemaining=u.burnClock=u.suppression=u.disruption=0.f;u.burnOwner=0;u.burnTeam=neutralTeam;
            continue;
        }
        u.suppression=std::max(0.f,u.suppression-dt);
        u.disruption=std::max(0.f,u.disruption-dt);
        if(u.burnRemaining<=0.f)continue;
        if(u.team==u.burnTeam){u.burnRemaining=u.burnClock=0.f;continue;}
        const float burning=std::min(dt,u.burnRemaining);
        u.burnRemaining=std::max(0.f,u.burnRemaining-burning);
        u.burnClock+=burning;
        // Renewing the duration must not reset the clock or stack damage.
        while(u.alive()&&u.burnClock+.00001f>=burnInterval){
            u.burnClock=std::max(0.f,u.burnClock-burnInterval);
            damageUnit(u,burnDamage,u.burnOwner,Weapons::ProjectileType::Flame);
        }
        if(u.burnRemaining<=0.f||!u.alive()){u.burnClock=0.f;u.burnOwner=0;u.burnTeam=neutralTeam;}
    }
}
bool World::fireInfantry(CombatUnit& u,const Vec* target){
    const auto& spec=unitSpec(u.type);if(u.cooldown>0||!u.ammo.canFire())return false;
    const Vec pos=infantryMuzzle(u);
    // Twin defenses keep the mount steadily aimed between the barrels.
    // Converge their fire on the same target without rocking the turret.
    float direction=u.aim;
    if(target&&twinDefense(u.type)&&distance(u.pos,*target)>distance(u.pos,pos))
        direction=bearing(pos,*target);
    Vec flash=pos;
    bool clipped=false;
    u.ammo.consume();u.cooldown=spec.interval/(isDefenseTurret(u.type)?energyMultiplier(u.team):1.f);u.camouflaged=false;u.stillness=0;
    for(int i=0;i<spec.pellets;++i) {
        float spread=(i-(spec.pellets-1)*.5f)*7.f+Weapons::nextSpread(u.spreadSeed,Weapons::spreadDegrees(spec.projectile,u.moving)*u.spreadMultiplier());
        Shot shot{pos,direction+spread,spec.range/spec.shotSpeed,spec.shotSpeed,u.team,spec.damage,
                  u.controller!=0,spec.projectile,u.id,u.controller?u.controller:u.creditOwner};
        if(!launchShot(shot,u.pos)){flash=shot.pos;clipped=true;}
    }
    if(u.controller)++fired;
    if(twinDefense(u.type))u.nextBarrel=1-u.nextBarrel;
    emit(Engine::EventType::WeaponFired,flash,u.id,u.controller,spec.projectile,direction,clipped?1u:0u,u.size);
    if(u.ammo.reloading())emit(Engine::EventType::WeaponReloaded,u.pos,u.id,u.controller,spec.projectile);
    return true;
}
// Map-placed autonomous units use their own sensor, not hidden map-wide enemy positions.
void World::stepUnits(float dt){
    for(auto& u:registry.all()){
        if(!u.alive()||!u.present()||u.controller||u.team==neutralTeam)continue;
        const auto& spec=unitSpec(u.type);u.cooldown=std::max(0.f,u.cooldown-dt);u.updateMainAmmo(dt);
        if(u.type==Object::MammothTank) {
            u.secondary.ammo.update(dt);
            u.secondary.cooldown=std::max(0.f,u.secondary.cooldown-dt);
        }
        if(u.unmanned)continue;
        const float sensor=sightRange(u);float closest=sensor,bestScore=-1e9f;Vec target{};bool found=false;EntityId bestId=0;int targetSite=-1;
        grid.visit(u.pos,sensor,[&](EntityId id) {
            const auto& other=registry.at(id);
            if(!other.present()||!other.alive()||other.team==u.team||other.team==neutralTeam)return;
            ++counters.targetChecks;
            if(concealed(other.pos)||!visible(other,u)||(spec.speed==0&&!clearShot(u.pos,other.pos)))return;
            float d=distance(u.pos,other.pos);
            const float score=targetPreference(u.type,other.type)-d*.2f;
            if(d<=sensor&&(score>bestScore||(found&&score==bestScore&&id<bestId))) {
                bestScore=score;
                closest=d;
                target=other.pos;
                found=true;
                bestId=id;
            }
        });
        // When no enemy unit is nearby, AI may attack an operational enemy structure.
        if(!found)for(int index:structureCells){
            const auto* c=structureCell(index);
            if(!c||!isFunctionalStructure(c->object)||c->team==u.team||c->structureHealth<=0)continue;
            const Vec p{float(index%map.width()*tile+c->offsetX),float(map.physicalY(index/map.width())*tile+c->offsetY)};
            const float d=distance(u.pos,p);if(d<closest&&(spec.speed!=0||clearShot(u.pos,p,index))){closest=d;target=p;found=true;targetSite=index;}
        }
        if(!found) {
            if(isStealth(u.type)) {
                u.stillness=std::min(3.2f,u.stillness+dt);
                u.camouflaged=u.stillness>=3.f;
            }
            continue;
        }
        u.camouflaged=false;u.stillness=0;
        const float oldMain=u.aim-u.heading, oldSecondary=u.secondary.aim-u.heading;

        if(spec.speed>0&&(closest>spec.range*.72f||!clearShot(u.pos,target,targetSite))) {
            float angle=bearing(u.pos,target);
            auto dir=AnnihilationProtocol::forward(angle);
            const float moveSpeed=spec.speed*surfaceSpeed(u.pos)*(isTank(u.type)?vehicleSpeedMultiplier(u.team):1.f);
            Vec next{u.pos.x+dir.x*moveSpeed*dt,u.pos.y+dir.y*moveSpeed*dt};
            const bool lineBlocked=!clearShot(u.pos,target,targetSite);
            const Vec probe{u.pos.x+dir.x*std::max(18.f,u.radius()),u.pos.y+dir.y*std::max(18.f,u.radius())};
            if(blockedUnit(u,next,angle)||blockedUnit(u,probe,angle)||lineBlocked){
                const float sideSign=u.id%2?1.f:-1.f;
                for(float offset:{45.f*sideSign,-45.f*sideSign,90.f*sideSign,-90.f*sideSign,135.f*sideSign,-135.f*sideSign}){
                    const float alternative=angle+offset;const auto side=AnnihilationProtocol::forward(alternative);
                    Vec candidate{u.pos.x+side.x*moveSpeed*dt,u.pos.y+side.y*moveSpeed*dt};
                    const Vec ahead{u.pos.x+side.x*std::max(18.f,u.radius()),u.pos.y+side.y*std::max(18.f,u.radius())};
                    if(!blockedUnit(u,candidate,alternative)&&!blockedUnit(u,ahead,alternative)){next=candidate;angle=alternative;break;}
                }
            }
            auto old=u.pos;const float oldHeading=u.heading;
            if(isTank(u.type)){
                const float delta=std::remainder(angle-u.heading,360.f);
                Input movement{};movement.turn=std::clamp(delta/25.f,-1.f,1.f);movement.throttle=std::abs(delta)<40.f?1.f:0.f;
                const float cooldown=u.cooldown;
                Vehicles::model(tankTypeFor(u.type)).step(*this,u,movement,dt);
                u.cooldown=cooldown; // already ticked above
            }else if(!blockedUnit(u,next,angle)){u.pos=next;u.heading=angle;u.aim=angle;}
            u.moving=distance(old,u.pos)>.01f;
            advanceTracks(u,old,oldHeading);grid.move(u.id,old,u.pos);
        }
        if(isTank(u.type)){
            using namespace Vehicles;
            auto type=tankTypeFor(u.type);
            auto main=turretPosition(u.pos,u.heading,u.size,type,TurretSlot::Main);
            const float desired=bearing(main,target);
            u.aim=Weapons::turnToward(u.aim,desired,turretSpeed(type)*u.turretMultiplier()*dt);
            u.mainRotating=std::abs(std::remainder(u.aim-u.heading-oldMain,360.f))>.01f;
            if((type!=TankType::Microwave||u.microwave.heat<.73f)&&clearShot(main,target,targetSite)&&(bestId?distance(main,target):closest)<=spec.range&&std::abs(std::remainder(desired-u.aim,360.f))<5.f)fireTankWeapon(u,TurretSlot::Main,spec.interval,spec.shotSpeed,spec.range,spec.damage/(type==TankType::Mammoth?2:1));
            if(type==TankType::Mammoth) {
                auto front=turretPosition(u.pos,u.heading,u.size,type,TurretSlot::Secondary);
                const float magAim=bearing(front,target);
                u.secondary.aim=Weapons::turnToward(u.secondary.aim,magAim,420.f*u.turretMultiplier()*dt);
                u.secondaryRotating=std::abs(std::remainder(u.secondary.aim-u.heading-oldSecondary,360.f))>.01f;
                if(clearShot(front,target,targetSite)&&(bestId?distance(front,target):closest)<=magRange&&std::abs(std::remainder(magAim-u.secondary.aim,360.f))<5.f)fireTankWeapon(u,TurretSlot::Secondary,magInterval,magSpeed,magRange,magDamage);
            }
            continue;
        }
        const float aim=spec.speed==0?bearing(u.pos,target):infantryAim(u,target);
        if(spec.speed==0)u.aim=u.disruption>0.f?Weapons::turnToward(u.aim,aim,300.f*u.turretMultiplier()*dt):aim;
        else if(!blockedUnit(u,u.pos,aim))u.aim=aim;
        if(spec.speed==0)u.mainRotating=std::abs(std::remainder(u.aim-u.heading-oldMain,360.f))>.01f;
        if(closest<=spec.range&&clearShot(u.pos,target,targetSite)&&(!u.disruption||std::abs(std::remainder(aim-u.aim,360.f))<7.f))fireInfantry(u,&target);
    }
}
}

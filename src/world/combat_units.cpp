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
    return !u.camouflaged||u.team==observer.team;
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
        if(isStealth(u.type)){u.camouflaged=true;u.stillness=10.f;}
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
        if(isStealth(u.type)){
            const bool before=u.camouflaged;
            u.stillness=std::min(10.f,u.stillness+dt);
            u.camouflaged=u.stillness>=9.9999f;
            if(u.camouflaged&&!before&&u.controller)notify(Engine::EventType::StealthOn,u.pos,u.team,u.controller);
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
bool World::inSmoke(Vec pos) const{
    return std::any_of(smokeFields.begin(),smokeFields.end(),[&](const SmokeZone& smoke){return distance(smoke.pos,pos)<65.f;});
}
// Vereiste 29: 29. useful member function
// World controleert bereik, team en obstakels op de simulatiethread. Een mislukte
// plaatsing kost geen lading. Het plaatsen zelf is geen schot en verbreekt stealth niet.
const char* World::plantCharge(Players::PlayerState& player,float aim) {
    const auto& unit = soldier(player);
    if (player.vehicle || !unit.alive() || !isStealth(unit.type) || !std::isfinite(aim))
        return "C4 unavailable";
    if (player.c4<=0) return "No C4 left";
    const auto dir = AnnihilationProtocol::forward(aim);
    constexpr float reach = 56.f;
    const Vec end{unit.pos.x+dir.x*reach, unit.pos.y+dir.y*reach};
    int target = -1;
    float nearest = 2.f;
    for (int site : structureCells) {
        const auto* cell = structureCell(site);
        if (!cell || !isFunctionalStructure(cell->object) || cell->structureHealth<=0 ||
            cell->team==player.team || cell->team>=neutralTeam || cell->indestructible) continue;
        const auto shape = objectCollider(*cell,site%map.width(),site/map.width());
        const float hit = Physics::raycast(unit.pos,end,shape);
        if (hit>=0.f && hit<=1.f && hit<nearest) {
            nearest = hit;
            target = site;
        }
    }
    if (target<0) return "Aim at a nearby enemy building";
    const Vec pos{unit.pos.x+dir.x*reach*nearest, unit.pos.y+dir.y*reach*nearest};
    if (!clearShot(unit.pos,pos,target)) return "C4 placement blocked";
    for (const auto& charge : plantedCharges)
        if (charge.site==target) return "Building already armed";
    plantedCharges.push_back({target,pos,player.team,player.id});
    --player.c4;
    return "C4 planted - 5 s";
}

// Vereiste 49: 49. useful usage of a lambda function
// De lambda verwerkt elke lading eenmaal per simulatiestap. De timer overleeft
// de dood van de speler. Een verdwenen doel kan geen vervangend gebouw beschadigen.
void World::stepCharges(float dt) {
    const auto expired = [&](PlantedCharge& charge) {
        const auto* cell = structureCell(charge.site);
        if (!cell || !isFunctionalStructure(cell->object) || cell->structureHealth<=0 ||
            cell->team==charge.team || cell->team>=neutralTeam || cell->indestructible) return true;
        charge.remaining -= dt;
        if (charge.remaining>0.000001) return false;
        emit(Engine::EventType::MineExploded,charge.pos);
        damageObject(charge.site,chargeDamage,charge.team,charge.owner);
        return true;
    };
    plantedCharges.erase(std::remove_if(plantedCharges.begin(),plantedCharges.end(),expired),
                         plantedCharges.end());
}

const char* World::throwGrenade(Players::PlayerState& p,float aim){
    const auto& u=soldier(p);
    if(p.vehicle||!u.alive()||(!isAssault(u.type)&&!isEngineer(u.type)))return "Assault or Engineer grenade only";
    if(!p.grenades)return "No grenades left";
    if(!std::isfinite(aim)||thrownGrenades.size()>=48)return "Grenade unavailable";
    const auto dir=AnnihilationProtocol::forward(aim);Vec to=u.pos;
    // Sweep the path in small increments, stop on the near side of a wall.
    for(float d=8.f;d<=160.f;d+=8.f){
        Vec next{u.pos.x+dir.x*d,u.pos.y+dir.y*d};
        if(outside(Physics::circle(next,3))||!clearShot(to,next)||blockingObject(next,3.f)!=-1)break;
        to=next;
    }
    if(distance(u.pos,to)<16.f)return "Throw obstructed";
    --p.grenades;
    thrownGrenades.push_back({u.pos,to,p.team,p.id,isEngineer(u.type)});
    return isEngineer(u.type)?"Smoke grenade thrown":"Frag grenade thrown";
}
void World::stepGrenades(float dt){
    for(auto& cloud:smokeFields)cloud.remaining-=dt;
    smokeFields.erase(std::remove_if(smokeFields.begin(),smokeFields.end(),[](const SmokeZone& cloud){return cloud.remaining<=0.f;}),smokeFields.end());
    for(auto& grenade:thrownGrenades){
        grenade.elapsed+=dt;
        if(grenade.elapsed<.65f)continue;
        if(grenade.smoke){
            if(smokeFields.size()<32)smokeFields.push_back({grenade.to,5.f});
        }else{
            emit(Engine::EventType::MineExploded,grenade.to);
            for(auto& unit:registry.all())if(unit.present()&&unit.alive()&&unit.team!=grenade.team){
                const float d=distance(unit.pos,grenade.to);
                if(d<70.f&&clearShot(grenade.to,unit.pos)){
                    const int dmg=std::max(1,int((isTank(unit.type)?20.f:85.f)*(1.f-d/70.f)));
                    damageUnit(unit,dmg,grenade.owner,Weapons::ProjectileType::CannonShell);
                }
            }
        }
    }
    thrownGrenades.erase(std::remove_if(thrownGrenades.begin(),thrownGrenades.end(),[](const Grenade& g){return g.elapsed>=.65f;}),thrownGrenades.end());
}
void World::igniteGround(Vec pos,std::uint8_t team,PlayerId owner){
    if(blockingObject(pos,4.f)!=-1)return;
    for(auto& f:groundFires)if(distance(f.pos,pos)<26.f&&f.team==team){f.remaining=3.f;f.owner=owner;return;}
    if(groundFires.size()>=96)return;
    groundFires.push_back({pos,team,owner,3.f});
}
void World::stepGroundFire(float dt){
    for(auto& mark:scorches)mark.remaining-=dt;
    scorches.erase(std::remove_if(scorches.begin(),scorches.end(),[](const ScorchMark& m){return m.remaining<=0.f;}),scorches.end());
    for(auto& f:groundFires){
        f.remaining=std::max(0.f,f.remaining-dt);
        if(f.remaining<=0.f){
            if(scorches.size()>=96)scorches.erase(scorches.begin());
            scorches.push_back({f.pos,6.f});
        }
    }
    fireDamageClock+=dt;
    if(fireDamageClock>=.4f){
        fireDamageClock-=.4f;
        for(auto& u:registry.all())if(u.alive()&&u.present()&&isPlayableClass(u.type)){
            for(const auto& f:groundFires)if(f.remaining>0.f&&u.team!=f.team&&distance(u.pos,f.pos)<24.f&&clearShot(f.pos,u.pos)){
                damageUnit(u,5,f.owner,Weapons::ProjectileType::Flame);break;
            }
        }
    }
    groundFires.erase(std::remove_if(groundFires.begin(),groundFires.end(),[](const FireZone& f){return f.remaining<=0.f;}),groundFires.end());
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
    u.ammo.consume();u.cooldown=spec.interval/(isDefenseTurret(u.type)?energyMultiplier(u.team):1.f);
    if(isStealth(u.type)){
        if(u.camouflaged&&u.controller)notify(Engine::EventType::StealthOff,u.pos,u.team,u.controller);
        u.camouflaged=false;u.stillness=0.f;
    }
    const auto shooter=u.controller?u.controller:u.creditOwner;
    if(shooter&&players.contains(shooter))players.at(shooter).stats.shots+=unsigned(spec.pellets);
    for(int i=0;i<spec.pellets;++i) {
        float spread=(i-(spec.pellets-1)*.5f)*7.f+Weapons::nextSpread(u.spreadSeed,Weapons::spreadDegrees(spec.projectile,u.moving)*u.spreadMultiplier());
        Shot shot{pos,direction+spread,spec.range/spec.shotSpeed,spec.shotSpeed,u.team,spec.damage,
                  u.controller!=0,spec.projectile,u.id,u.controller?u.controller:u.creditOwner};
        shot.phantomPistol=isStealth(u.type);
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
            if(concealed(other.pos)||(inSmoke(other.pos)&&distance(other.pos,u.pos)>65.f)||!visible(other,u)||(spec.speed==0&&!clearShot(u.pos,other.pos)))return;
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
        if(!found)continue;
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

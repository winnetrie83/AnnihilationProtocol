#include "world.hpp"
#include "weapon_balance.hpp"
#include <algorithm>
namespace Battlefield {
using namespace Vehicles;
bool World::secondarySelected(const Players::PlayerState& player) const {
    return player.vehicle&&active(player).type==Object::MammothTank&&
        (player.passenger||active(player).crew.driverSlot()==TurretSlot::Secondary);
}
const char* World::selectTurret(TurretSlot slot){return selectTurret(local(),slot);}
const char* World::selectTurret(Players::PlayerState& player,TurretSlot slot){
    if(!player.vehicle&&active(player).alive()&&isEngineer(active(player).type)){
        player.repairSelected=slot==TurretSlot::Secondary;player.repairCredit=0;
        return player.repairSelected?"Repair beam selected":"Shotgun selected";
    }
    if(!player.vehicle||active(player).type!=Object::MammothTank||!active(player).alive())return "Mammoth only";
    if(player.passenger)return "Passenger controls MAG";
    if(!active(player).crew.select(slot))return "MAG controlled by passenger";
    return slot==TurretSlot::Main?"Main twin cannon":"Secondary MAG";
}
// P is a test seat only; an actual registered second player must enter using E.
bool World::enterPassenger(unsigned playerId) {
    return inMammoth()&&playerHealth()>0&&!players.contains(playerId)&&active(local()).crew.enterPassenger(playerId);
}
bool World::leavePassenger(unsigned playerId) {
    return inMammoth()&&!players.contains(playerId)&&active(local()).crew.leavePassenger(playerId);
}
const char* World::toggleLocalPassenger(){
    if(!inMammoth()||playerHealth()<=0)return "Mammoth only";
    if(hasPassenger())return leavePassenger(2)?"Local passenger left":"Seat occupied";
    return enterPassenger(2)?"P2 joined: MAG | driver: main":"Seat unavailable";
}
void World::reloadPassenger() {
    if(hasPassenger()&&playerHealth()>0&&!players.contains(controlled().crew.passenger())){
        auto& u=active(local());
        if(u.secondary.ammo.startReload())emit(Engine::EventType::WeaponReloaded,u.pos,u.id,u.crew.passenger(),Weapons::ProjectileType::Mag);
    }
}
Vec World::playerAimOrigin() const {
    const auto& u=controlled();
    return inTank()?turretPosition(u.pos,u.heading,u.size,tankTypeFor(u.type),secondarySelected()?TurretSlot::Secondary:TurretSlot::Main):u.pos;
}
bool World::fireTankWeapon(CombatUnit& u,TurretSlot slot,float interval,float speed,float range,int damage) {
    const auto type=tankTypeFor(u.type);const auto layout=turretLayout(type,slot);
    auto& ammo=slot==TurretSlot::Main?u.ammo:u.secondary.ammo;
    auto& cooldown=slot==TurretSlot::Main?u.cooldown:u.secondary.cooldown;
    float aim=slot==TurretSlot::Main?u.aim:u.secondary.aim;
    if(cooldown>0||!ammo.canFire(layout.barrels))return false;
    auto center=turretPosition(u.pos,u.heading,u.size,type,slot);Vec muzzles[2]{};
    for(int i=0;i<layout.barrels;++i) {
        muzzles[i]=muzzlePosition(barrelPosition(center,aim,u.size,layout,i),aim,u.size,layout);

    }
    ammo.consume(layout.barrels);
    cooldown=interval;
    (slot==TurretSlot::Main?u.recoil:u.secondary.recoil)=slot==TurretSlot::Main?.16f:.08f;
    auto projectile=slot==TurretSlot::Secondary?Weapons::ProjectileType::Mag:Weapons::ProjectileType::CannonShell;
    for(int i=0;i<layout.barrels;++i)launchShot({muzzles[i],aim+Weapons::nextSpread(u.spreadSeed,Weapons::spreadDegrees(projectile,u.moving)),range/speed,speed,u.team,damage,u.controller!=0,projectile,u.id,slot==TurretSlot::Secondary&&u.crew.passenger()?u.crew.passenger():u.controller},barrelPosition(center,aim,u.size,layout,i));
    if(u.controller)fired+=layout.barrels;
    emit(Engine::EventType::WeaponFired,muzzles[0],u.id,slot==TurretSlot::Secondary&&u.crew.passenger()?u.crew.passenger():u.controller,projectile,aim);
    if(layout.barrels==2)emit(Engine::EventType::MuzzleFlash,muzzles[1],u.id,u.controller,projectile,aim);
    if(ammo.reloading())emit(Engine::EventType::WeaponReloaded,center,u.id,slot==TurretSlot::Secondary&&u.crew.passenger()?u.crew.passenger():u.controller,projectile);
    return true;
}
void World::stepMounted(Players::PlayerState& player,Input input,PassengerInput passenger,float dt) {
    auto& u=active(player);
    u.ammo.update(dt);
    u.secondary.ammo.update(dt);
    u.secondary.cooldown=std::max(0.f,u.secondary.cooldown-dt);
    const auto type=tankTypeFor(u.type);
    const auto& tank=model(type);
    const auto& stats=tank.stats();
    const auto& spec=unitSpec(u.type);
    const float oldMain=u.aim-u.heading, oldSecondary=u.secondary.aim-u.heading;
    float old=u.heading;
    tank.step(*this,u,input,dt);
    float delta=std::remainder(u.heading-old,360.f);
    if(u.type==Object::MammothTank){
        u.secondary.aim=std::remainder(u.secondary.aim+delta,360.f);
        u.secondary.targetAim=std::remainder(u.secondary.targetAim+delta,360.f);
        const bool selected=secondarySelected(player)||u.crew.passenger();
        if(!selected)u.secondary.turning=false;
        if(secondarySelected(player)&&input.aimChanged){u.secondary.targetAim=input.aim;u.secondary.turning=true;}
        if(u.crew.passenger()&&passenger.aimChanged&&std::isfinite(passenger.aim)){u.secondary.targetAim=passenger.aim;u.secondary.turning=true;}
        if(selected&&u.secondary.turning){
            u.secondary.aim=Weapons::turnToward(u.secondary.aim,u.secondary.targetAim,420.f*dt);
            if(std::abs(std::remainder(u.secondary.targetAim-u.secondary.aim,360.f))<.01f)u.secondary.turning=false;
        }
    }
    if(!secondarySelected(player))u.aim=Weapons::turnToward(u.aim,input.aim,turretSpeed(type)*dt);
    else u.aim=std::remainder(u.aim+delta,360.f);
    u.mainRotating=std::abs(std::remainder(u.aim-u.heading-oldMain,360.f))>.01f;
    u.secondaryRotating=u.type==Object::MammothTank&&std::abs(std::remainder(u.secondary.aim-u.heading-oldSecondary,360.f))>.01f;
    if(!secondarySelected(player)&&input.fire)fireTankWeapon(u,TurretSlot::Main,stats.fireInterval,spec.shotSpeed,stats.range,spec.damage/(type==TankType::Mammoth?2:1));
    if(u.type==Object::MammothTank&&((secondarySelected(player)&&input.fire)||(u.crew.passenger()&&passenger.fire)))fireTankWeapon(u,TurretSlot::Secondary,magInterval,magSpeed,magRange,magDamage);
}
}

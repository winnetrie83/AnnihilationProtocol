#include "world.hpp"
#include <algorithm>
namespace Battlefield {
using namespace Vehicles;
const char* World::selectTurret(TurretSlot slot) {
    if (!inMammoth() || tankHealth<=0) return "Mammoth only";
    if (!crew.select(slot)) return "MAG controlled by passenger";
    return slot==TurretSlot::Main?"Main twin cannon":"Secondary MAG";
}
bool World::enterPassenger(unsigned playerId) {
    return inMammoth() && tankHealth>0 && crew.enterPassenger(playerId);
}
bool World::leavePassenger(unsigned playerId) { return crew.leavePassenger(playerId); }
const char* World::toggleLocalPassenger() {
    if (!inMammoth() || tankHealth<=0) return "Mammoth only";
    if (hasPassenger()) return leavePassenger(2)?"Local passenger left":"Seat occupied";
    return enterPassenger(2)?"P2 joined: MAG | driver: main":"Seat unavailable";
}
void World::reloadPassenger() {
    if (hasPassenger() && tankHealth>0) secondary.ammo.startReload();
}
Vec World::playerAimOrigin() const {
    if (!driving) return soldier.pos;
    return turretPosition(tank->position(),tank->heading(),tank->sizeFactor(),tank->type(),crew.driverSlot());
}
CombatUnit World::mountedUnit() const {
    CombatUnit unit{tankObjectFor(tank->type()),tank->position(),playerTeam,tank->heading(),tank->aim(),
                    tank->remainingCooldown(),tank->sizeFactor(),tankHealth,true,false,tankAmmo};
    unit.secondary=secondary;
    return unit;
}
// Both the player and the AI use these exact muzzle positions from the sprite layout.
// Main Mammoth volley consumes two shells and fires one shot from each barrel.
bool World::fireTankWeapon(TankType type,TurretSlot slot,Vec pos,float heading,float aim,float size,
                           std::uint8_t team,bool playerShot,Weapons::Ammunition& ammo,float& cooldown,
                           float interval,float speed,float range,int damage) {
    const auto layout=turretLayout(type,slot);
    if (cooldown>0 || !ammo.canFire(layout.barrels)) return false;
    const auto center=turretPosition(pos,heading,size,type,slot);
    Vec muzzles[2]{};
    for (int i=0;i<layout.barrels;++i) {
        auto base=barrelPosition(center,aim,size,layout,i);
        muzzles[i]=muzzlePosition(base,aim,size,layout);
        // Check the route from hull center to muzzle, including the offset mount.
        for (int j=1;j<=12;++j) {
            Vec sample{pos.x+(muzzles[i].x-pos.x)*j/12.f,pos.y+(muzzles[i].y-pos.y)*j/12.f};
            if (sample.x<0 || sample.y<0 || sample.x>=map.width()*tile || sample.y>=map.height()*tile || blockingObject(sample,2)>=0) return false;
        }
    }
    ammo.consume(layout.barrels); cooldown=interval;
    auto projectile=slot==TurretSlot::Secondary?Weapons::ProjectileType::Mag:Weapons::ProjectileType::CannonShell;
    for (int i=0;i<layout.barrels;++i)
        shots.push_back({muzzles[i],aim,range/speed,speed,team,damage,playerShot,projectile});
    if (playerShot) fired+=layout.barrels;
    return true;
}
void World::stepMounted(Input input,PassengerInput passenger,float dt) {
    tankAmmo.update(dt); secondary.ammo.update(dt);
    secondary.cooldown=std::max(0.f,secondary.cooldown-dt);
    const float previousHeading=tank->heading();
    tank->step(*this,input,dt);
    const float hullRotation=std::remainder(tank->heading()-previousHeading,360.f);
    const auto type=tank->type();
    const auto& spec=unitSpec(tankObjectFor(type));
    const auto& stats=tank->stats();
    // The renderer and projectiles use world angles. Without new aim input,
    // carry the MAG with the hull to preserve its last hull-relative angle.
    if (inMammoth()) {
        secondary.aim=std::remainder(secondary.aim+hullRotation,360.f);
        if (secondarySelected() && input.aimChanged)
            secondary.aim=std::remainder(input.aim,360.f);
        if (hasPassenger() && passenger.aimChanged && std::isfinite(passenger.aim))
            secondary.aim=std::remainder(passenger.aim,360.f);
    }
    if (!secondarySelected()) tank->setAim(input.aim);
    if (!secondarySelected() && input.fire) {
        float cooldown=tank->remainingCooldown();
        fireTankWeapon(type,TurretSlot::Main,tank->position(),tank->heading(),tank->aim(),tank->sizeFactor(),
                       playerTeam,true,tankAmmo,cooldown,stats.fireInterval,stats.projectileSpeed,stats.projectileSpeed*1.8f,
                       spec.damage/(type==TankType::Mammoth?2:1));
        tank->setCooldown(cooldown);
    }
    if (inMammoth() && ((secondarySelected() && input.fire) || (hasPassenger() && passenger.fire))) {
        fireTankWeapon(type,TurretSlot::Secondary,tank->position(),tank->heading(),secondary.aim,tank->sizeFactor(),
                       playerTeam,true,secondary.ammo,secondary.cooldown,magInterval,magSpeed,magRange,magDamage);
    }
}
}

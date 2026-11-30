#include "world.hpp"
#include <algorithm>
#include <cmath>
namespace Battlefield {
namespace {
float distance(Vec a, Vec b) { return std::hypot(a.x-b.x,a.y-b.y); }
float bearing(Vec a,Vec b) { return std::atan2(b.x-a.x,-(b.y-a.y))*180.f/AnnihilationProtocol::pi; }
int damageAgainst(const Weapons::Shot& shot,Object target) {
    if (shot.type!=Weapons::ProjectileType::Mag) return shot.damage;
    // MAG is effective against infantry and light armor; heavy tanks resist it.
    if (target==Object::HeavyTank || target==Object::MammothTank) return std::max(1,shot.damage/4);
    if (target==Object::MediumTank) return std::max(1,shot.damage/2);
    return shot.damage;
}
bool visibleToTeam(const CombatUnit& target,std::uint8_t observerTeam,Vec observerPos) {
    if (!target.camouflaged || target.team==observerTeam) return true;
    return distance(target.pos,observerPos)<=stealthRevealRange;
}
}
int World::maxPlayerHealth() const {
    if (!driving) return unitSpec(soldier.type).health;
    switch (tank->type()) {
    case TankType::Light:return 70;
    case TankType::Heavy:return 170;
    case TankType::Mammoth:return 250;
    default:return 110;
    }
}
void World::spawnUnits() {
    combatants.clear();
    for (int y=0;y<map.height();++y) for(int x=0;x<map.width();++x) {
        Cell c=map.at(x,y);
        if (!isCombatUnit(c.object)) continue;
        combatants.push_back({c.object,{float(x*tile+c.offsetX),float(y*tile+c.offsetY)},c.team,90.f*c.rotation,90.f*c.rotation,0,c.sizePercent/100.f,unitSpec(c.object).health,c.solid,c.unmanned});
        c.clearObject(); map.setCell(x,y,c);
    }
}
bool World::unitBlocked(Vec pos,float radius,const CombatUnit* ignore) const {
    for (const auto& unit:combatants)
        if (&unit!=ignore && unit.alive() && unit.solid && distance(pos,unit.pos)<radius+unit.radius()) return true;
    return false;
}
// Simple local AI: aim at nearest hostile, move towards it if outside firing range.
// No pathfinding; blocked units remain in place. Turrets have zero movement speed.
void World::stepUnits(float dt) {
    for (auto& unit:combatants) {
        if (!unit.alive()) continue;
        const auto& spec=unitSpec(unit.type);
        unit.cooldown=std::max(0.f,unit.cooldown-dt);
        unit.ammo.update(dt);
        if (unit.type==Object::MammothTank) {
            unit.secondary.ammo.update(dt);
            unit.secondary.cooldown=std::max(0.f,unit.secondary.cooldown-dt);
        }
        if (unit.unmanned) continue;
        float closest=spec.range*1.65f;
        Vec target{}; bool found=false;
        const bool visiblePlayer=driving || visibleToTeam(soldier,unit.team,unit.pos);
        if (playerHealth()>0 && unit.team!=playerTeam && visiblePlayer) {
            float d=distance(unit.pos,playerPosition());
            if (d<closest) { closest=d; target=playerPosition(); found=true; }
        }
        for (const auto& other:combatants) {
            if (!other.alive() || other.team==unit.team || !visibleToTeam(other,unit.team,unit.pos)) continue;
            const float d=distance(unit.pos,other.pos);
            if (d<closest) { closest=d; target=other.pos; found=true; }
        }
        if (!found) {
            if (isStealth(unit.type)) {
                unit.stillness=std::min(3.2f,unit.stillness+dt);
                unit.camouflaged=unit.stillness>=3.f;
            }
            continue;
        }
        unit.camouflaged=false;
        unit.stillness=0;
        unit.aim=bearing(unit.pos,target);
        if (spec.speed>0) {
            if (closest>spec.range*.72f) {
                // The hull follows actual movement; aim is independent, even when blocked.
                const float movementHeading=bearing(unit.pos,target);
                auto dir=AnnihilationProtocol::forward(movementHeading);
                Vec next{unit.pos.x+dir.x*spec.speed*dt,unit.pos.y+dir.y*spec.speed*dt};
                float r=unit.radius();
                if(next.x-r>=0 && next.y-r>=0 && next.x+r<map.width()*tile && next.y+r<map.height()*tile &&
                    blockingObject(next,r)<0 && !unitBlocked(next,r,&unit) &&
                    (playerHealth()<=0 || distance(next,playerPosition())>=r+playerRadius())) {
                    unit.pos=next;
                    unit.heading=movementHeading;
                }
            }
        }
        if (isTank(unit.type)) {
            using namespace Vehicles;
            const auto type=tankTypeFor(unit.type);
            auto mainCenter=turretPosition(unit.pos,unit.heading,unit.size,type,TurretSlot::Main);
            unit.aim=bearing(mainCenter,target);
            if (distance(mainCenter,target)<=spec.range)
                fireTankWeapon(type,TurretSlot::Main,unit.pos,unit.heading,unit.aim,unit.size,unit.team,false,
                               unit.ammo,unit.cooldown,spec.interval,spec.shotSpeed,spec.range,
                               spec.damage/(type==TankType::Mammoth?2:1));
            if (type==TankType::Mammoth) {
                auto front=turretPosition(unit.pos,unit.heading,unit.size,type,TurretSlot::Secondary);
                unit.secondary.aim=bearing(front,target);
                if (distance(front,target)<=magRange)
                    fireTankWeapon(type,TurretSlot::Secondary,unit.pos,unit.heading,unit.secondary.aim,unit.size,unit.team,false,
                                   unit.secondary.ammo,unit.secondary.cooldown,magInterval,magSpeed,magRange,magDamage);
            }
            continue;
        }
        if (closest>spec.range || unit.cooldown>0 || !unit.ammo.canFire()) continue;
        auto dir=AnnihilationProtocol::forward(unit.aim);
        // Spawn beyond the source's collision radius; do not fire through a wall.
        float muzzle=std::max(spec.muzzle*unit.size,unit.radius()+4);
        Vec pos{unit.pos.x+dir.x*muzzle,unit.pos.y+dir.y*muzzle};
        bool blockedMuzzle=false;
        for (int i=1;i<=5;++i) {
            Vec sample{unit.pos.x+dir.x*muzzle*i/5,unit.pos.y+dir.y*muzzle*i/5};
            if (blockingObject(sample,2)>=0) { blockedMuzzle=true; break; }
        }
        if(blockedMuzzle) continue;
        unit.ammo.consume(); // One round per trigger, also for a shotgun spread.
        unit.cooldown=spec.interval;
        for(int i=0;i<spec.pellets;++i) {
            const float spread=(i-(spec.pellets-1)*.5f)*7.f;
            shots.push_back({pos,unit.aim+spread,spec.range/spec.shotSpeed,spec.shotSpeed,unit.team,spec.damage,false,spec.projectile});
        }
    }
}
bool World::hitUnit(const Shot& shot) {
    if (!shot.playerShot && playerHealth()>0 && shot.team!=playerTeam && distance(shot.pos,playerPosition())<=playerRadius()+3) {
        int& hp=driving?tankHealth:soldier.health;
        hp=std::max(0,hp-damageAgainst(shot,driving?tankObjectFor(tank->type()):soldier.type));
        if (!hp) { activeImpacts.push_back({playerPosition(),0.f}); if (driving) { soldier.health=0; crew.reset(); } }
        return true;
    }
    for(auto& unit:combatants) {
        if (!unit.alive() || shot.team==unit.team || distance(shot.pos,unit.pos)>unit.radius()+3) continue;
        unit.health=std::max(0,unit.health-damageAgainst(shot,unit.type));
        if(!unit.health) { activeImpacts.push_back({unit.pos,0.f}); ++destroyed; }
        return true;
    }
    return false;
}
}

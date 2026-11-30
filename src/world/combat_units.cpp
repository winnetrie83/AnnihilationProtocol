#include "world.hpp"
#include <algorithm>
#include <cmath>
namespace Battlefield {
namespace {
float distance(Vec a, Vec b) { return std::hypot(a.x-b.x,a.y-b.y); }
float bearing(Vec a,Vec b) { return std::atan2(b.x-a.x,-(b.y-a.y))*180.f/AnnihilationProtocol::pi; }
}
int World::maxPlayerHealth() const {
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
        combatants.push_back({c.object,{float(x*tile+c.offsetX),float(y*tile+c.offsetY)},c.team,90.f*c.rotation,90.f*c.rotation,0,c.sizePercent/100.f,unitSpec(c.object).health,c.solid});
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
        float closest=spec.range*1.65f;
        Vec target{}; bool found=false;
        if (health>0 && unit.team!=playerTeam) {
            float d=distance(unit.pos,tank->position());
            if (d<closest) { closest=d; target=tank->position(); found=true; }
        }
        for (const auto& other:combatants) {
            if (!other.alive() || other.team==unit.team) continue;
            const float d=distance(unit.pos,other.pos);
            if (d<closest) { closest=d; target=other.pos; found=true; }
        }
        if (!found) continue;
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
                    (health<=0 || distance(next,tank->position())>=r+tank->stats().collisionRadius)) {
                    unit.pos=next;
                    unit.heading=movementHeading;
                }
            }
        }
        if (closest>spec.range || unit.cooldown>0) continue;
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
        unit.cooldown=spec.interval;
        for(int i=0;i<spec.pellets;++i) {
            const float spread=(i-(spec.pellets-1)*.5f)*7.f;
            shots.push_back({pos,unit.aim+spread,spec.range/spec.shotSpeed,spec.shotSpeed,unit.team,spec.damage,false,spec.projectile});
        }
    }
}
bool World::hitUnit(const Shot& shot) {
    if (!shot.playerShot && health>0 && shot.team!=playerTeam && distance(shot.pos,tank->position())<=tank->stats().collisionRadius+3) {
        health=std::max(0,health-shot.damage);
        if (!health) activeImpacts.push_back({tank->position(),0.f});
        return true;
    }
    for(auto& unit:combatants) {
        if (!unit.alive() || unit.team==shot.team || distance(shot.pos,unit.pos)>unit.radius()+3) continue;
        unit.health=std::max(0,unit.health-shot.damage);
        if (!unit.health) { ++destroyed; activeImpacts.push_back({unit.pos,0.f}); }
        return true;
    }
    return false;
}
}

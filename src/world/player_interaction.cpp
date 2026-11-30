#include "world.hpp"
#include <algorithm>
#include <cmath>

namespace Battlefield {
namespace {
float distance(Vec a, Vec b) { return std::hypot(a.x-b.x,a.y-b.y); }

}
Vec World::playerPosition() const { return driving?tank->position():soldier.pos; }
float World::playerRadius() const { return driving?tank->stats().collisionRadius*tank->sizeFactor():soldier.radius(); }
const char* World::playerName() const {
    return driving?tank->stats().name:objectCatalog[static_cast<int>(soldier.type)].name;
}
const CombatUnit* World::nearbyTank() const {
    if (driving || !soldier.alive()) return nullptr;
    const CombatUnit* best=nullptr;
    float nearest=40.f; // distance between the outside edges, not sprite centres
    for (const auto& unit:combatants) {
        if (!unit.unmanned || !unit.alive() || !isTank(unit.type) || unit.team!=playerTeam) continue;
        const float gap=distance(soldier.pos,unit.pos)-soldier.radius()-unit.radius();
        if (gap>nearest) continue;
        // Cannot enter through a wall or another solid object.
        bool clear=true;
        for (int i=1;i<=8;++i) {
            Vec p{soldier.pos.x+(unit.pos.x-soldier.pos.x)*i/8.f,soldier.pos.y+(unit.pos.y-soldier.pos.y)*i/8.f};
            if (blockingObject(p,soldier.radius())>=0 || unitBlocked(p,soldier.radius(),&unit)) { clear=false; break; }
        }
        if (clear) { best=&unit; nearest=gap; }
    }
    return best;
}
const char* World::interact() {
    if (playerHealth()<=0) return "Destroyed - F2 to reset";
    if (driving) {
        if (hasPassenger()) return "Passenger must leave first (P)";
        return exitTank()?"Vehicle parked":"No safe exit - move the tank first";
    }
    const auto* unit=nearbyTank();
    if (!unit) return "Move near an unmanned friendly tank";
    const auto index=static_cast<std::size_t>(unit-combatants.data());
    const CombatUnit parked=*unit;
    // Transfer the existing vehicle instead of resetting its damage or spawning a copy.
    selectTank(tankTypeFor(parked.type));
    tank->restoreState(parked.pos,parked.heading,parked.aim,parked.cooldown,parked.size);
    tankHealth=parked.health;
    tankAmmo=parked.ammo; secondary=parked.secondary; crew.reset();
    if (tank->type()==TankType::Mammoth) crew.enterDriver(1); // Local player ID; LAN can supply its own ID later.
    combatants.erase(combatants.begin()+index);
    driving=true;
    return "Vehicle entered";
}
bool World::exitTank() {
    const Vec pos=tank->position();
    const float radius=playerRadius()+soldier.radius()+5;
    for (int i=0;i<8;++i) {
        const float angle=tank->heading()+90.f+45.f*i;
        const auto dir=AnnihilationProtocol::forward(angle);
        const Vec exit{pos.x+dir.x*radius,pos.y+dir.y*radius};
        bool clear=true;
        // Check the whole exit route; don't teleport past a wall or a nearby unit.
        for (int j=1;j<=8;++j) {
            const Vec sample{pos.x+dir.x*radius*j/8.f,pos.y+dir.y*radius*j/8.f};
            if (blocked(sample,soldier.radius())) { clear=false; break; }
        }
        if (!clear) continue;
        combatants.push_back({tankObjectFor(tank->type()),pos,playerTeam,tank->heading(),tank->aim(),
                              tank->remainingCooldown(),tank->sizeFactor(),tankHealth,true,true,tankAmmo});
        combatants.back().secondary=secondary; crew.reset();
        soldier.pos=exit; soldier.aim=soldier.heading=tank->aim();
        driving=false;
        return true;
    }
    return false;
}
void World::cycleWeapon() {
    if (driving || !soldier.alive()) return;
    int current=static_cast<int>(soldier.type)-static_cast<int>(Object::PistolSoldier);
    infantryAmmo[current]=soldier.ammo;
    int next=(current+1)%4;
    soldier.type=static_cast<Object>(static_cast<int>(Object::PistolSoldier)+next);
    soldier.ammo=infantryAmmo[next];
    soldier.health=std::min(soldier.health,unitSpec(soldier.type).health); // no free healing
    soldier.cooldown=std::max(soldier.cooldown,unitSpec(soldier.type).interval);
}
const char* World::reloadWeapon() {
    if (playerHealth()<=0) return "Destroyed - F2 to reset";
    auto& ammo=driving?(secondarySelected()?secondary.ammo:tankAmmo):soldier.ammo;
    if (ammo.reloading()) return "Already reloading";
    if (ammo.loaded()==ammo.capacity()) return "Magazine full";
    if (!ammo.remaining()) return "No reserve ammunition";
    ammo.startReload();
    return "Reloading";
}
void World::stepInfantry(Input input,float dt) {
    if (!soldier.alive()) return;
    const auto& spec=unitSpec(soldier.type);
    soldier.aim=soldier.heading=input.aim;
    // WASD moves in world axes; mouse aim is independent of movement.
    Vec movement{std::clamp(input.turn,-1.f,1.f),-std::clamp(input.throttle,-1.f,1.f)};
    const float length=std::hypot(movement.x,movement.y);
    if (length>1) { movement.x/=length; movement.y/=length; }
    Vec next{soldier.pos.x+movement.x*spec.speed*dt,soldier.pos.y};
    if (!blocked(next,soldier.radius())) soldier.pos.x=next.x;
    next={soldier.pos.x,soldier.pos.y+movement.y*spec.speed*dt};
    if (!blocked(next,soldier.radius())) soldier.pos.y=next.y;
    soldier.cooldown=std::max(0.f,soldier.cooldown-dt);
    soldier.ammo.update(dt);
    if (!input.fire || soldier.cooldown>0 || !soldier.ammo.canFire()) return;
    const auto dir=AnnihilationProtocol::forward(soldier.aim);
    const float muzzle=std::max(spec.muzzle,soldier.radius()+4);
    const Vec pos{soldier.pos.x+dir.x*muzzle,soldier.pos.y+dir.y*muzzle};
    for (int i=1;i<=5;++i) {
        const Vec sample{soldier.pos.x+dir.x*muzzle*i/5.f,soldier.pos.y+dir.y*muzzle*i/5.f};
        if (blockingObject(sample,2)>=0) return;
    }
    soldier.ammo.consume(); // Shotgun pellets together consume one shell.
    soldier.cooldown=spec.interval;
    for (int i=0;i<spec.pellets;++i) {
        const float spread=(i-(spec.pellets-1)*.5f)*7.f;
        shots.push_back({pos,soldier.aim+spread,spec.range/spec.shotSpeed,spec.shotSpeed,playerTeam,spec.damage,true,spec.projectile});
    }
    ++fired;
}
const char* World::deploySentry(float aim) {
    if (driving || !soldier.alive()) return "Deploy on foot only";
    if (!sentryAvailable) return "No sentry remaining (F2 resets)";
    if (!std::isfinite(aim)) return "Invalid deployment direction";
    const auto dir=AnnihilationProtocol::forward(aim);
    const auto& spec=unitSpec(Object::SentryGun);
    const float reach=soldier.radius()+spec.radius+12;
    const Vec pos{soldier.pos.x+dir.x*reach,soldier.pos.y+dir.y*reach};
    for (int i=1;i<=8;++i) {
        Vec sample{soldier.pos.x+dir.x*reach*i/8.f,soldier.pos.y+dir.y*reach*i/8.f};
        if (blocked(sample,spec.radius)) return "Sentry placement blocked";
    }
    combatants.push_back({Object::SentryGun,pos,playerTeam,aim,aim,0,1,spec.health,true,false});
    sentryAvailable=false;
    return "Sentry deployed";
}
}

#pragma once
#include "projectile.hpp"
#include <algorithm>
#include <cmath>

namespace Weapons {
// Magazine capacity, spare rounds and reload duration (seconds).
struct AmmoSpec { int capacity, spare; float reloadSeconds; bool unlimited=false; };
inline constexpr AmmoSpec ammoSpec(ProjectileType type) {
    switch (type) {
    case ProjectileType::Pistol:        return {12,48,1.1f};
    case ProjectileType::ShotgunPellet: return {6,24,2.0f};
    case ProjectileType::Rifle:         return {30,120,1.5f};
    case ProjectileType::Gatling:        return {60,180,2.5f};
    case ProjectileType::CannonShell:   return {1,24,1.6f};
    case ProjectileType::TurretRocket:  return {4,12,2.8f};
    case ProjectileType::BazookaRocket: return {1,8,2.4f};
    case ProjectileType::Mag:            return {50,200,2.5f};
    case ProjectileType::Flame:         return {50,150,2.4f};
    case ProjectileType::Microwave:     return {0,0,0.f,true}; // powered directly, no magazine
    default:                            return {1,0,1.f};
    }
}
// One state per weapon or vehicle. Copies preserve ammunition and reload progress.
// Vereiste 3: 3. useful and correct encapsulation (explain why)
// De methoden bewaken de magazijngrenzen zodat schieten en herladen de voorraad binnen de capaciteit houden.
class Ammunition {
public:
    explicit Ammunition(ProjectileType type=ProjectileType::Rifle)
        : Ammunition(ammoSpec(type)) {}
    explicit Ammunition(AmmoSpec values)
        : spec(values), rounds(spec.capacity), reserve(spec.spare) {}
    int loaded() const { return rounds; }
    int remaining() const { return reserve; }
    int capacity() const { return spec.capacity; }
    bool reloading() const { return reloadLeft>0; }
    // An unlimited turret still has a magazine. Only a direct energy feed has no rounds.
    bool directFeed() const { return spec.unlimited&&spec.capacity==0; }
    bool canFire(int count=1) const { return count>0 && (directFeed()||rounds>=count) && !reloading(); }
    bool unlimited() const { return spec.unlimited; }
    bool empty() const { return rounds==0 && reserve==0 && !unlimited(); }
    float reloadProgress() const { return reloading()?1.f-reloadLeft/spec.reloadSeconds:0.f; }
    bool startReload() {
        if (directFeed() || reloading() || rounds==spec.capacity || (reserve==0&&!unlimited())) return false;
        reloadLeft=spec.reloadSeconds;
        return true;
    }
    bool consume(int count=1) {
        if (!canFire(count)) return false;
        if(directFeed())return true;
        rounds-=count;
        if (rounds==0) startReload();
        return true;
    }
    void update(float dt) {
        if (!reloading() || dt<=0 || !std::isfinite(dt)) return;
        reloadLeft=std::max(0.f,reloadLeft-dt);
        if (reloadLeft>0) return;
        const int count=unlimited()?spec.capacity-rounds:std::min(spec.capacity-rounds,reserve);
        rounds+=count;
        if(!unlimited())reserve-=count;
    }
private:
    AmmoSpec spec;
    int rounds, reserve;
    float reloadLeft=0.f;
};
} // namespace Weapons


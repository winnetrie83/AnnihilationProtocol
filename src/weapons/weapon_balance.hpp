#pragma once
#include "projectile.hpp"
#include <algorithm>
#include <cmath>
namespace Weapons {
// Provisional gameplay tuning; no directional armor zones.
inline constexpr bool areaBeam(ProjectileType t){return t==ProjectileType::Flame||t==ProjectileType::Microwave;}
inline constexpr float flameHalfAngle=22.f, microwaveHalfWidth=36.f, beamLifetime=.15f;
inline constexpr int beamRays=9;
inline constexpr bool explosive(ProjectileType t){return t==ProjectileType::CannonShell||t==ProjectileType::TurretRocket||t==ProjectileType::BazookaRocket;}
inline constexpr float splashRadius(ProjectileType t){return t==ProjectileType::CannonShell?28.f:t==ProjectileType::TurretRocket?38.f:t==ProjectileType::BazookaRocket?24.f:0.f;}
inline constexpr float spreadDegrees(ProjectileType t,bool moving){
    switch(t){
    case ProjectileType::Pistol:return moving?3.f:1.f;
    case ProjectileType::Rifle:return moving?5.f:1.6f;
    case ProjectileType::ShotgunPellet:return moving?4.f:1.f;
    case ProjectileType::Mag:case ProjectileType::Gatling:return 2.f;
    default:return 0.f;
    }
}
// Simple deterministic spread: local PRNG state per entity; reproducible on host.
inline float nextSpread(std::uint32_t& seed,float maximum){
    seed=1664525u*seed+1013904223u;
    return (float(seed>>16)/65535.f*2.f-1.f)*maximum;
}
inline float turnToward(float current,float target,float step){
    return std::remainder(current+std::clamp(std::remainder(target-current,360.f),-step,step),360.f);
}
}

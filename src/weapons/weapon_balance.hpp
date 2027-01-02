#pragma once
#include "projectile.hpp"
#include <algorithm>
#include <cmath>
namespace Weapons {
// Provisional gameplay tuning; no directional armor zones.
inline constexpr bool areaBeam(ProjectileType t){return t==ProjectileType::Flame||t==ProjectileType::Microwave;}
inline constexpr float flameHalfAngle=22.f;
inline constexpr float flameSpeed=310.f, microwaveSpeed=720.f, microwaveRange=520.f;
inline constexpr float flameDuration=.14f, microwaveDuration=.18f;
inline float beamStrength(ProjectileType t,float distance,float range){
    if(t!=ProjectileType::Microwave||range<=0)return 1.f;
    return std::clamp(1.f-.60f*distance/range,.40f,1.f);
}
inline float laneFraction(int i){return (2.f*i+1.f)/beamRays-1.f;}
inline float laneHeading(const Shot& s,int i){
    return s.heading+(s.type==ProjectileType::Flame?laneFraction(i)*flameHalfAngle:0.f);
}
inline AnnihilationProtocol::Vec laneStart(const Shot& s,int i){
    const auto side=AnnihilationProtocol::forward(s.heading+90.f);
    const float offset=s.type==ProjectileType::Microwave?laneFraction(i)*s.beamWidth*.5f:0.f;
    return {s.beamStart.x+side.x*offset,s.beamStart.y+side.y*offset};
}
inline AnnihilationProtocol::Vec lanePoint(const Shot& s,int i,float distance){
    auto p=laneStart(s,i);const auto d=AnnihilationProtocol::forward(laneHeading(s,i));
    return {p.x+d.x*distance,p.y+d.y*distance};
}
inline float beamTail(const Shot& s){return std::max(0.f,(s.beamAge-s.beamDuration)*s.speed);}
inline constexpr bool explosive(ProjectileType t){return t==ProjectileType::CannonShell||t==ProjectileType::TurretRocket||t==ProjectileType::BazookaRocket;}
inline constexpr float splashRadius(ProjectileType t){return t==ProjectileType::CannonShell?28.f:t==ProjectileType::TurretRocket?38.f:t==ProjectileType::BazookaRocket?24.f:0.f;}
inline constexpr float spreadDegrees(ProjectileType t,bool moving){
    switch(t){
    case ProjectileType::Pistol:return moving?3.f:1.f;
    case ProjectileType::Rifle:return moving?5.f:1.6f;
    case ProjectileType::ShotgunPellet:return moving?4.f:1.f;
    case ProjectileType::BazookaRocket:return moving?4.f:0.f;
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

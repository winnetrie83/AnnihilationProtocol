#pragma once
#include "map_data.hpp"
#include "projectile.hpp"
#include "weapon_balance.hpp"
#include "combat_balance.hpp"
#include "ammunition.hpp"
#include "microwave_heat.hpp"
#include "turret_layout.hpp"
#include <array>
#include <algorithm>
#include <cmath>
#include "infantry_classes.hpp"
#include "entity_id.hpp"
namespace Battlefield {
// These 43-pixel-tall sprites point right with one transparent column at
// the tip. Use the same (.38, .50) pivot as drawCombatUnit and the collider.
// Local x is to the shooter's right and local y is forward.
inline constexpr AnnihilationProtocol::Vec spriteMuzzle(float width,float barrelY){
    return {barrelY-43.f*.5f,width-1.f-width*.38f};
}
struct UnitSpec {
    const char* sprite; const char* weapon;
    float speed, range, interval, shotSpeed, radius;
    AnnihilationProtocol::Vec muzzle; // Local texture pixels. Tanks use TurretLayout.
    int health, damage, pellets;
    float scale, weaponScale, weaponPivot;
    Weapons::ProjectileType projectile;
    float weaponPivotX = .5f;
    Vehicles::TankStats driver{}; // Explicit driver-specific balance; all other values are shared.
};
inline constexpr std::array<UnitSpec,17> unitSpecs{{
    {"medium_{color}_outline","specialBarrel2_outline", 245,420,.65f,530,18,{}, 280,55,1, .48f,.40f,.80f, Weapons::ProjectileType::CannonShell,.5f,{245,185,.65f,420.f,"Light tank"}},
    {"tankBody_darkLarge_outline","specialBarrel3_outline", 200,480,.85f,520,23,{}, 460,85,1, 52.f/76.f,.50f,.80f, Weapons::ProjectileType::CannonShell,.5f,{200,150,.85f,480.f,"Medium tank"}},
    {"heavy_{color}_outline","specialBarrel6_outline", 135,540,1.1f,460,32,{}, 700,125,1, 52.f/76.f,.56f,.80f, Weapons::ProjectileType::CannonShell,.5f,{135,95,1.1f,540.f,"Heavy tank"}},
    {"tankBody_huge_outline","specialBarrel4_outline", 95,580,.45f,440,36,{}, 1000,180,1, .62f,.70f,.80f, Weapons::ProjectileType::CannonShell,.5f,{95,75,.45f,580.f,"Mammoth tank"}},
    {"soldier1_shotgun","", 104,145,.65f,500,11,spriteMuzzle(57,32.5f), 200,12,5, .5f,0,0, Weapons::ProjectileType::ShotgunPellet},
    {"soldier1_gun","", 92,220,.36f,580,11,spriteMuzzle(52,31), 230,18,1, .5f,0,0, Weapons::ProjectileType::Pistol},
    {"soldier1_machine","", 96,300,.20f,650,11,spriteMuzzle(52,31), 240,15,1, .5f,0,0, Weapons::ProjectileType::Rifle},
    {"soldier1_rpg","", 78,410,1.8f,380,12,spriteMuzzle(50,34), 210,115,1, .5f,0,0, Weapons::ProjectileType::BazookaRocket},
    {"soldier1_silencer","", 100,260,.30f,620,11,spriteMuzzle(57,31), 180,16,1, .5f,0,0, Weapons::ProjectileType::Pistol},
    {"robot2_machine","", 65,330,.22f,580,14,spriteMuzzle(49,31), 230,17,1, .65f,0,0, Weapons::ProjectileType::Gatling},
    {"towerDefense_tile181","towerDefense_tile250", 0,340,.18f,650,26,{12,76}, 300,12,1, .5f,.5f,84.f/128.f, Weapons::ProjectileType::Gatling},
    {"towerDefense_tile180","towerDefense_tile249", 0,480,1.1f,500,26,{0,78}, 480,95,1, .5f,.5f,88.f/128.f, Weapons::ProjectileType::CannonShell},
    {"towerDefense_tile181","towerDefense_tile205", 0,510,1.6f,380,26,{18,40}, 420,125,1, .5f,.5f,60.f/128.f, Weapons::ProjectileType::TurretRocket},
    {"barricadeMetal","specialBarrel3_outline", 0,230,.22f,580,12,{0,64*(1.f-Vehicles::specialBarrelMount)}, 120,10,1, .50f,.34f,Vehicles::specialBarrelMount, Weapons::ProjectileType::Gatling, .50f},
    {"robot1_gun","", 90,270,.35f,560,12,spriteMuzzle(49,31), 145,18,1, .6f,0,0, Weapons::ProjectileType::Rifle},
    {"tankBody_darkLarge_outline","specialBarrel7_outline", 200,180,.12f,Weapons::flameSpeed,23,{}, 460,flameDamage,1, 52.f/76.f,.50f,.80f, Weapons::ProjectileType::Flame,.5f,{200,150,.12f,180.f,"Flamethrower tank"}},
    {"heavy_{color}_outline","specialBarrel5_outline", 135,Weapons::microwaveRange,.16f,Weapons::microwaveSpeed,32,{}, 700,microwaveDamage,1, 52.f/76.f,.56f,.80f, Weapons::ProjectileType::Microwave,.5f,{135,95,.16f,Weapons::microwaveRange,"Microwave tank"}},
}};
inline const UnitSpec& unitSpec(Object type) { return unitSpecs.at(unitIndex(type)); }
inline constexpr Vehicles::TankType tankTypeFor(Object object) {
    switch (object) {
    case Object::LightTank: return Vehicles::TankType::Light;
    case Object::HeavyTank: return Vehicles::TankType::Heavy;
    case Object::MammothTank: return Vehicles::TankType::Mammoth;
    case Object::FlamethrowerTank: return Vehicles::TankType::Flamethrower;
    case Object::MicrowaveTank: return Vehicles::TankType::Microwave;
    default: return Vehicles::TankType::Medium;
    }
}
inline constexpr Object tankObjectFor(Vehicles::TankType type) {
    switch (type) {
    case Vehicles::TankType::Light: return Object::LightTank;
    case Vehicles::TankType::Heavy: return Object::HeavyTank;
    case Vehicles::TankType::Mammoth: return Object::MammothTank;
    case Vehicles::TankType::Flamethrower: return Object::FlamethrowerTank;
    case Vehicles::TankType::Microwave: return Object::MicrowaveTank;
    default: return Object::MediumTank;
    }
}
// Stationary installed defenses keep their magazine and reload, but never exhaust
// their supply. Portable sentries cannot be resupplied.
inline Weapons::Ammunition unitAmmo(Object type){
    if(isTank(type))return Vehicles::mainAmmo(tankTypeFor(type));
    auto spec=Weapons::ammoSpec(unitSpec(type).projectile);
    if(isTurret(type)){spec.unlimited=true;spec.spare=0;}
    if(type==Object::SentryGun)spec.spare=540; // 60 loaded + 540 reserve
    return Weapons::Ammunition(spec);
}
struct CombatUnit {
    Object type;
    AnnihilationProtocol::Vec pos;
    std::uint8_t team;
    float heading=0, aim=0, cooldown=0, size=1;
    int health=0;
    bool solid=true;
    bool unmanned=false;
    Weapons::Ammunition ammo=unitAmmo(type);
    Weapons::MicrowaveHeat microwave{};
    Vehicles::SecondaryTurret secondary{aim};
    float stillness=0; // seconds since last confirmed shot for Phantom
    bool camouflaged=false;
    float stamina=100.f;
    bool sprinting=false,sprintExhausted=false;
    float recoil=0.f;
    float leftTrack=0.f,rightTrack=0.f;
    bool moving=false;
    std::uint32_t spreadSeed=1;
    Entities::PlayerId creditOwner=0;
    Entities::EntityId id=0;
    Entities::PlayerId controller=0;
    Entities::EntityId aboard=0;
    Vehicles::MammothCrew crew{};
    // Mechanical motion relative to the body, measured in the simulation.
    bool mainRotating=false, secondaryRotating=false;
    Weapons::Ammunition rightBarrel{Vehicles::mainAmmo(Vehicles::TankType::Mammoth)};
    int nextBarrel=0; // 0 = left, 1 = right; only advances after a successful shot.
    float rightRecoil=0.f;
    Weapons::Ammunition& nextMainAmmo() { return type==Object::MammothTank&&nextBarrel==1?rightBarrel:ammo; }
    const Weapons::Ammunition& nextMainAmmo() const { return type==Object::MammothTank&&nextBarrel==1?rightBarrel:ammo; }
    bool mainWeaponsEmpty() const {return ammo.empty()&&(type!=Object::MammothTank||rightBarrel.empty());}
    const Weapons::Ammunition& usableMainAmmo() const {
        if(type==Object::MammothTank&&nextMainAmmo().empty())return nextBarrel==0?rightBarrel:ammo;
        return nextMainAmmo();
    }
    void updateMainAmmo(float dt) { ammo.update(dt); if(type==Object::MammothTank)rightBarrel.update(dt); }
    // Wreck lifetime is simulation time; keep entity IDs stable for player references.
    static constexpr float wreckHold=25.f, wreckFade=5.f;
    float wreckAge=0.f;
    float ejectionTime=0.f;
    AnnihilationProtocol::Vec ejectionVelocity{};
    bool deploymentPlaceholder=false, dispersed=false; // Initial slot is not a casualty.
    static constexpr float infantryWreckHold=7.f, infantryWreckFade=4.f;
    float passiveRepair=0.f;
    int linkGroup=0;
    AnnihilationProtocol::Vec surfaceVelocity{};
    int turretSite=-1; // map index for rebuildable defense turrets; never for sentries
    float captureProgress=0.f;
    std::uint8_t capturingTeam=neutralTeam;
    void ageWreck(float dt) { if(!alive()&&!deploymentPlaceholder)wreckAge=std::min(wreckHold+wreckFade,wreckAge+dt); }
    float wreckOpacity() const {
        if(deploymentPlaceholder||dispersed)return 0.f;
        if(alive())return 1.f;
        if(isDefenseTurret(type)||isTank(type))return 0.f;
        const float hold=infantryWreckHold,fade=infantryWreckFade;
        return std::clamp((hold+fade-wreckAge)/fade,0.f,1.f);
    }
    // Replicated transient combat status, reset with the entity on deployment.
    float burnRemaining=0.f,burnClock=0.f,suppression=0.f,disruption=0.f;
    Entities::PlayerId burnOwner=0;
    std::uint8_t burnTeam=neutralTeam;
    bool criticalDamage() const {return isTank(type)&&alive()&&health*4<=unitSpec(type).health;}
    float movementMultiplier() const {return criticalDamage()?.75f:1.f;}
    float turretMultiplier() const {return disruption>0.f?.8f:1.f;}
    float spreadMultiplier() const {return suppression>0.f?1.35f:1.f;}
    const char* statusLabel() const {
        if(burnRemaining>0.f)return "BURNING";
        if(disruption>0.f)return "DISRUPTED";
        if(criticalDamage())return "CRITICAL DAMAGE";
        if(suppression>0.f)return "SUPPRESSED";
        return "";
    }
    bool alive() const { return health>0; }
    bool present() const { return aboard==0&&!deploymentPlaceholder; }
    float radius() const { return unitSpec(type).radius*size; }
};
inline bool twinDefense(Object type){
    return type==Object::GatlingTurret||type==Object::RocketTurret;
}
inline AnnihilationProtocol::Vec muzzleOffset(const CombatUnit& u){
    const auto& spec=unitSpec(u.type);
    const float scale=u.size*(*spec.weapon?spec.weaponScale:spec.scale);
    const float side=twinDefense(u.type)&&u.nextBarrel==0?-spec.muzzle.x:spec.muzzle.x;
    return {side*scale,spec.muzzle.y*scale};
}
inline AnnihilationProtocol::Vec infantryMuzzle(const CombatUnit& u){
    return AnnihilationProtocol::Transform2D{u.pos,u.aim,1.f}.point(muzzleOffset(u));
}
// Aim through the cursor from the actual barrel, which sits beside the body.
// A cursor inside the gun is clamped to its tip to keep the angle well defined.
inline float infantryAim(const CombatUnit& u,AnnihilationProtocol::Vec target){
    const float dx=target.x-u.pos.x,dy=target.y-u.pos.y;
    const float distance=std::hypot(dx,dy);
    if(distance<.001f)return u.aim;
    const auto tip=muzzleOffset(u);
    const float reach=std::max(distance,std::hypot(tip.x,tip.y));
    return (std::atan2(dx,-dy)-std::asin(tip.x/reach))*180.f/AnnihilationProtocol::pi;
}
inline void advanceTracks(CombatUnit& u,AnnihilationProtocol::Vec old,float oldHeading){
    if(!isTank(u.type))return;
    const auto f=AnnihilationProtocol::forward(u.heading);
    const float distance=(u.pos.x-old.x)*f.x+(u.pos.y-old.y)*f.y;
    const float turn=std::remainder(u.heading-oldHeading,360.f)*AnnihilationProtocol::pi/180.f*u.radius()*.65f;
    u.leftTrack=std::remainder(u.leftTrack+distance+turn,8.f);
    u.rightTrack=std::remainder(u.rightTrack+distance-turn,8.f);
}
struct Mine {
    AnnihilationProtocol::Vec pos;
    std::uint8_t team=0;
    float triggerRadius=13.f;
    float armTime=.35f;
    bool active=true;
    Entities::PlayerId owner=0;
};
}


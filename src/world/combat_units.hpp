#pragma once
#include "map_data.hpp"
#include "projectile.hpp"
#include "ammunition.hpp"
#include "turret_layout.hpp"
#include <array>
#include <algorithm>
#include "infantry_classes.hpp"
#include "entity_id.hpp"
namespace Battlefield {
// Values in world pixels, seconds and hit points; provisional local gameplay balance.
struct UnitSpec {
    const char* sprite; const char* weapon;
    float speed, range, interval, shotSpeed, radius, muzzle;
    int health, damage, pellets;
    float scale, weaponScale, weaponPivot;
    Weapons::ProjectileType projectile;
    float weaponPivotX = .5f;
    Vehicles::TankStats driver{}; // Explicit driver-specific balance; all other values are shared.
};
inline constexpr std::array<UnitSpec,15> unitSpecs{{
    {"medium_{color}_outline","specialBarrel3_outline", 125,260,.35f,530,18,25, 70,12,1, .48f,.40f,.80f, Weapons::ProjectileType::CannonShell,.5f,{245,185,.35f,954.f,"Light tank"}},
    {"tankBody_darkLarge_outline","specialBarrel6_outline", 95,300,.55f,520,23,33, 110,22,1, 52.f/76.f,.50f,.80f, Weapons::ProjectileType::CannonShell,.5f,{200,150,.55f,936.f,"Medium tank"}},
    {"heavy_{color}_outline","specialBarrel5_outline", 65,340,.85f,460,32,36, 170,35,1, 52.f/76.f,.56f,.80f, Weapons::ProjectileType::CannonShell,.5f,{135,95,.85f,828.f,"Heavy tank"}},
    {"tankBody_huge_outline","specialBarrel4_outline", 45,380,.16f,440,36,39, 250,48,1, .62f,.70f,.80f, Weapons::ProjectileType::CannonShell,.5f,{95,75,.16f,792.f,"Mammoth tank"}},
    {"soldier1_shotgun","", 104,115,.32f,500,11,16, 45,8,5, .5f,0,0, Weapons::ProjectileType::ShotgunPellet},
    {"soldier1_gun","", 92,180,.36f,580,11,15, 55,8,1, .5f,0,0, Weapons::ProjectileType::Pistol},
    {"soldier1_machine","", 96,240,.17f,650,11,16, 60,9,1, .5f,0,0, Weapons::ProjectileType::Rifle},
    {"soldier1_rpg","", 78,320,1.45f,340,12,17, 50,42,1, .5f,0,0, Weapons::ProjectileType::BazookaRocket},
    {"soldier1_silencer","", 100,220,.24f,620,11,15, 42,7,1, .5f,0,0, Weapons::ProjectileType::Pistol},
    {"robot2_machine","", 65,260,.2f,580,14,18, 100,13,1, .65f,0,0, Weapons::ProjectileType::Gatling},
    {"towerDefense_tile181","towerDefense_tile250", 0,270,.14f,650,26,38, 100,7,1, .5f,.5f,84.f/128.f, Weapons::ProjectileType::Gatling},
    {"towerDefense_tile180","towerDefense_tile249", 0,350,.85f,500,26,39, 150,35,1, .5f,.5f,88.f/128.f, Weapons::ProjectileType::CannonShell},
    {"towerDefense_tile181","towerDefense_tile205", 0,390,1.25f,330,26,30, 130,48,1, .5f,.5f,60.f/128.f, Weapons::ProjectileType::TurretRocket},
    {"barricadeMetal","specialBarrel3_outline", 0,180,.2f,580,12,19, 45,7,1, .50f,.34f,Vehicles::specialBarrelMount, Weapons::ProjectileType::Gatling, .50f},
    {"robot1_gun","", 90,210,.35f,560,12,16, 65,12,1, .6f,0,0, Weapons::ProjectileType::Rifle},
}};
inline const UnitSpec& unitSpec(Object type) { return unitSpecs.at(unitIndex(type)); }
inline constexpr Vehicles::TankType tankTypeFor(Object object) {
    switch (object) {
    case Object::LightTank: return Vehicles::TankType::Light;
    case Object::HeavyTank: return Vehicles::TankType::Heavy;
    case Object::MammothTank: return Vehicles::TankType::Mammoth;
    default: return Vehicles::TankType::Medium;
    }
}
inline constexpr Object tankObjectFor(Vehicles::TankType type) {
    switch (type) {
    case Vehicles::TankType::Light: return Object::LightTank;
    case Vehicles::TankType::Heavy: return Object::HeavyTank;
    case Vehicles::TankType::Mammoth: return Object::MammothTank;
    default: return Object::MediumTank;
    }
}
struct CombatUnit {
    Object type;
    AnnihilationProtocol::Vec pos;
    std::uint8_t team;
    float heading=0, aim=0, cooldown=0, size=1;
    int health=0;
    bool solid=true;
    bool unmanned=false;
    Weapons::Ammunition ammo=isTank(type)?Vehicles::mainAmmo(tankTypeFor(type)):Weapons::Ammunition(unitSpec(type).projectile);
    Vehicles::SecondaryTurret secondary{aim};
    float stillness=0;
    bool camouflaged=false;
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
    void updateMainAmmo(float dt) { ammo.update(dt); if(type==Object::MammothTank)rightBarrel.update(dt); }
    // Wreck lifetime is simulation time; keep entity IDs stable for player references.
    static constexpr float wreckHold=25.f, wreckFade=5.f;
    float wreckAge=0.f;
    float passiveRepair=0.f;
    int turretSite=-1; // map index for rebuildable defense turrets; never for sentries
    float captureProgress=0.f;
    std::uint8_t capturingTeam=neutralTeam;
    void ageWreck(float dt) { if(!alive()&&isTank(type))wreckAge=std::min(wreckHold+wreckFade,wreckAge+dt); }
    float wreckOpacity() const {
        return !alive()&&isDefenseTurret(type)?0.f:!alive()&&isTank(type)?std::clamp((wreckHold+wreckFade-wreckAge)/wreckFade,0.f,1.f):1.f;
    }
    bool alive() const { return health>0; }
    bool present() const { return aboard==0; }
    float radius() const { return unitSpec(type).radius*size; }
};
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

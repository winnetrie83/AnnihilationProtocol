#pragma once
#include "map_data.hpp"
#include "projectile.hpp"
#include <array>
namespace Battlefield {
// Values in world pixels, seconds and hit points; provisional local gameplay balance.
struct UnitSpec {
    const char* sprite; const char* weapon;
    float speed, range, interval, shotSpeed, radius, muzzle;
    int health, damage, pellets;
    float scale, weaponScale, weaponPivot;
    Weapons::ProjectileType projectile;
    float weaponPivotX = .5f;
};
inline constexpr std::array<UnitSpec,14> unitSpecs{{
    {"medium_{color}_outline","barrel2_{color}_outline", 125,260,.38f,530,18,25, 70,12,1, .48f,.48f,.80f, Weapons::ProjectileType::CannonShell},
    {"medium_{color}_outline","barrel1_{color}_outline", 95,300,.65f,520,23,33, 110,22,1, 52.f/76.f,52.f/76.f,.80f, Weapons::ProjectileType::CannonShell},
    {"heavy_{color}_outline","barrel1_{color}_outline", 65,340,.9f,460,32,36, 170,35,1, 52.f/76.f,52.f/76.f,.80f, Weapons::ProjectileType::CannonShell},
    {"tankBody_huge_outline","specialBarrel5_outline", 45,380,1.1f,440,36,39, 250,48,1, .62f,.62f,.80f, Weapons::ProjectileType::CannonShell},
    {"soldier1_gun","", 100,150,.45f,570,11,16, 30,8,1, .5f,0,0, Weapons::ProjectileType::Pistol},
    {"soldier2_gun","", 85,100,.9f,500,11,16, 40,7,5, .5f,0,0, Weapons::ProjectileType::ShotgunPellet},
    {"soldier1_machine","", 90,230,.22f,640,11,16, 35,9,1, .5f,0,0, Weapons::ProjectileType::Rifle},
    {"soldier2_machine","", 70,310,1.4f,340,12,17, 40,42,1, .5f,0,0, Weapons::ProjectileType::BazookaRocket},
    {"robot1_gun","", 90,210,.35f,560,12,16, 65,12,1, .6f,0,0, Weapons::ProjectileType::Rifle},
    {"robot2_machine","", 65,260,.2f,580,14,18, 100,13,1, .65f,0,0, Weapons::ProjectileType::Gatling},
    {"towerDefense_tile181","towerDefense_tile250", 0,270,.14f,650,26,38, 100,7,1, .5f,.5f,84.f/128.f, Weapons::ProjectileType::Gatling},
    {"towerDefense_tile180","towerDefense_tile249", 0,350,.85f,500,26,39, 150,35,1, .5f,.5f,88.f/128.f, Weapons::ProjectileType::CannonShell},
    {"towerDefense_tile181","towerDefense_tile205", 0,390,1.25f,330,26,30, 130,48,1, .5f,.5f,60.f/128.f, Weapons::ProjectileType::TurretRocket},
    {"barricadeMetal","towerDefense_tile291", 0,180,.2f,580,12,19, 45,7,1, .50f,.27f,.50f, Weapons::ProjectileType::Gatling, 54.f/128.f},
}};
inline const UnitSpec& unitSpec(Object type) { return unitSpecs.at(unitIndex(type)); }
struct CombatUnit {
    Object type;
    AnnihilationProtocol::Vec pos;
    std::uint8_t team;
    float heading=0, aim=0, cooldown=0, size=1;
    int health=0;
    bool solid=true;
    bool alive() const { return health>0; }
    float radius() const { return unitSpec(type).radius*size; }
};
}

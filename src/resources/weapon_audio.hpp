#pragma once
#include "combat_units.hpp"
#include <array>
#include <cstddef>
namespace Resources {
enum class WeaponAudio { Pistol, Silenced, Shotgun, Rifle, Sentry, Gatling, Mag, Bazooka, Rocket, Light, Medium, Heavy, Mammoth, Cannon, Count };
inline constexpr std::array<const char*,static_cast<std::size_t>(WeaponAudio::Count)> weaponNames{{
    "pistol","silenced_pistol","shotgun","assault_rifle","sentry_gun","gatling","mammoth_mag","bazooka","rocket_turret",
    "light_tank_cannon","medium_tank_cannon","heavy_tank_cannon","mammoth_main_cannon","defense_cannon"
}};
inline constexpr WeaponAudio weaponAudio(Battlefield::Object source,Weapons::ProjectileType projectile){
    using Battlefield::Object;
    if(projectile==Weapons::ProjectileType::Mag)return WeaponAudio::Mag;
    switch(source){
    case Object::PistolSoldier:return WeaponAudio::Shotgun;
    case Object::PhantomSoldier:return WeaponAudio::Silenced;
    case Object::ShotgunSoldier:return WeaponAudio::Pistol;
    case Object::RifleSoldier:case Object::CombatRobot:return WeaponAudio::Rifle;
    case Object::BazookaSoldier:return WeaponAudio::Bazooka;
    case Object::SentryGun:return WeaponAudio::Sentry;
    case Object::GatlingTurret:case Object::HeavyRobot:return WeaponAudio::Gatling;
    case Object::RocketTurret:return WeaponAudio::Rocket;
    case Object::CannonTurret:return WeaponAudio::Cannon;
    case Object::LightTank:return WeaponAudio::Light;
    case Object::FlamethrowerTank:case Object::MediumTank:return WeaponAudio::Medium;
    case Object::MicrowaveTank:case Object::HeavyTank:return WeaponAudio::Heavy;
    case Object::MammothTank:return WeaponAudio::Mammoth;
    default:return WeaponAudio::Pistol;
    }
}
enum class TurretAudio { Light, Medium, Heavy, MammothMain, MammothMag, Defense, Count };
inline constexpr std::array<const char*,static_cast<std::size_t>(TurretAudio::Count)> turretNames{{
    "light_tank","medium_tank","heavy_tank","mammoth_main","mammoth_mag","defense_turret"
}};
inline constexpr TurretAudio turretAudio(Battlefield::Object source,bool secondary){
    using Battlefield::Object;
    switch(source){
    case Object::LightTank:return TurretAudio::Light;
    case Object::FlamethrowerTank:case Object::MediumTank:return TurretAudio::Medium;
    case Object::MicrowaveTank:case Object::HeavyTank:return TurretAudio::Heavy;
    case Object::MammothTank:return secondary?TurretAudio::MammothMag:TurretAudio::MammothMain;
    default:return TurretAudio::Defense;
    }
}
}

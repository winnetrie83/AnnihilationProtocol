#pragma once
#include "map_data.hpp"
namespace Battlefield {
inline constexpr bool isCrewman(Object type) { return type==Object::PistolSoldier; }
inline constexpr bool isEngineer(Object type) { return type==Object::ShotgunSoldier; }
inline constexpr bool isAssault(Object type) { return type==Object::RifleSoldier; }
inline constexpr bool isAntiTank(Object type) { return type==Object::BazookaSoldier; }
inline constexpr bool isStealth(Object type) { return type==Object::PhantomSoldier; }
inline constexpr bool isPlayableClass(Object type) {
    return type>=Object::PistolSoldier && type<=Object::PhantomSoldier;
}
inline constexpr bool canDriveVehicles(Object type) { return isCrewman(type) || isEngineer(type); }
inline constexpr bool canHackVehicles(Object type) { return isEngineer(type); }
inline constexpr bool canDeploySentry(Object type) { return isAssault(type); }
inline constexpr bool canLayMine(Object type) { return isEngineer(type); }
inline constexpr const char* roleName(Object type) {
    switch (type) {
    case Object::PistolSoldier: return "Crewman";
    case Object::ShotgunSoldier: return "Engineer";
    case Object::RifleSoldier: return "Assault";
    case Object::BazookaSoldier: return "Anti-tank";
    case Object::PhantomSoldier: return "Phantom";
    case Object::HeavyRobot: return "Heavy android";
    case Object::GatlingTurret: return "Gatling turret";
    case Object::CannonTurret: return "Cannon turret";
    case Object::RocketTurret: return "Rocket turret";
    case Object::SentryGun: return "Sentry gun";
    default: return objectCatalog[static_cast<int>(type)].name;
    }
}
inline constexpr const char* roleAbilitySummary(Object type) {
    switch (type) {
    case Object::PistolSoldier: return "Drives friendly vehicles. Fast handling, six-shell shotgun.";
    case Object::ShotgunSoldier: return "Captures on foot, repairs vehicles and buildings, hacks, lays mines and dismantles sentries.";
    case Object::RifleSoldier: return "General-purpose rifleman. Can deploy a sentry and throw frag grenades.";
    case Object::BazookaSoldier: return "Destroys armor. Slow reload, high burst damage.";
    case Object::PhantomSoldier: return "Heavy silenced pistol vs infantry. 3 C4 charges. Stealth returns 10 s after firing.";
    case Object::HeavyRobot: return "Support android with sustained fire.";
    default: return "";
    }
}
inline constexpr float stealthRevealRange = 96.f;
}



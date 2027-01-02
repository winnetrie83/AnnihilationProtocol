#pragma once
#include "map_data.hpp"
#include "resource_stockpile.hpp"
namespace Battlefield {
struct StructureSpec {int health; float buildSeconds, captureSeconds; Economy::ResourceCost cost; int maxStacks; float income, effect, radius;};
// All provisional balance values in one place. A tick of passive income/healing is one second.
inline constexpr std::array<StructureSpec,8> structureSpecs{{
    {600,10,36,{75,0,10,0},5,0,0,0}, // Radar
    {750,12,36,{80,10,0,0},5,2.5f,.10f,0}, // Oil (existing Fuel resource)
    {850,15,42,{100,20,0,0},5,0,.01f,180}, // Vehicle repair
    {700,12,36,{80,0,10,0},5,0,.01f,180}, // Hospital
    {650,10,36,{65,10,0,0},5,2,0,0}, // Electronics
    {800,10,36,{60,0,0,0},5,3,0,0}, // Metal
    {5000,25,60,{150,40,25,0},5,5,0,spawnRadius}, // Main Building
    {900,15,42,{90,15,10,0},5,0,.20f,0} // Energy
}};
inline constexpr std::array<StructureSpec,3> turretSpecs{{
    {300,10,36,{75,10,5,0},5,0,0,0},
    {480,12,36,{100,20,5,0},5,0,0,0},
    {420,14,42,{120,15,15,0},5,0,0,0}
}};
inline const StructureSpec& structureSpec(Object o){o=baseStructure(o);return isTurret(o)?turretSpecs.at(int(o)-int(Object::GatlingTurret)):structureSpecs.at(int(o)-int(Object::RadarStation));}
inline constexpr float neutralDefenseCaptureSeconds=36.f;
inline constexpr float captureRange=125.f;
inline constexpr float hqEmergencyElectronicsRate=1.f/5.f; // per team, not per HQ
}


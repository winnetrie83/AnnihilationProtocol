#pragma once
#include "infantry_classes.hpp"
#include <array>
#include "resource_stockpile.hpp"
namespace Players {
struct ClassOption { Battlefield::Object type; const char* weapon; Economy::ResourceCost cost; };
inline constexpr std::array<ClassOption,5> classes{{
    {Battlefield::Object::PistolSoldier,"Shotgun",{0,0,0,0}},
    {Battlefield::Object::RifleSoldier,"Machine rifle",{0,0,0,0}},
    {Battlefield::Object::ShotgunSoldier,"Pistol",{50,0,10,0}},
    {Battlefield::Object::PhantomSoldier,"Heavy silenced pistol",{75,0,25,0}},
    {Battlefield::Object::BazookaSoldier,"Rocket launcher",{100,20,0,0}}
}};
inline constexpr Economy::ResourceCost classCost(Battlefield::Object type){
    for(auto option:classes)if(option.type==type)return option.cost;
    return {-1,0,0,0};
}
inline constexpr int engineerElectronicsCost=classCost(Battlefield::Object::ShotgunSoldier)[Economy::index(Economy::ResourceType::Electronics)];
struct VehicleOption { Battlefield::Object type; Economy::ResourceCost cost; };
inline constexpr std::array<VehicleOption,7> vehicles{{
    {Battlefield::Object::None,{0,0,0,0}},
    {Battlefield::Object::LightTank,{50,10,0,5}},
    {Battlefield::Object::MediumTank,{75,20,5,10}},
    {Battlefield::Object::HeavyTank,{125,40,10,15}},
    {Battlefield::Object::MammothTank,{220,60,25,25}},
    {Battlefield::Object::FlamethrowerTank,{95,25,5,20}},
    {Battlefield::Object::MicrowaveTank,{170,45,30,15}}
}};
inline constexpr Economy::ResourceCost vehicleCost(Battlefield::Object type){
    for(auto option:vehicles)if(option.type==type)return option.cost;
    return {-1,0,0,0};
}
inline constexpr Economy::ResourceCost deploymentCost(Battlefield::Object type,Battlefield::Object vehicle){
    auto cost=classCost(type); const auto v=vehicleCost(vehicle);
    if(cost[0]<0||v[0]<0)return {-1,0,0,0};
    for(std::size_t i=0;i<cost.size();++i)cost[i]+=v[i];
    return cost;
}
// A selected weapon bank can buy missing ammunition at the HQ.
// Resource-specific types preserve the value of refineries and metal plants.
inline constexpr Economy::ResourceCost resupplyCost(Battlefield::Object type,bool secondary=false){
    using Battlefield::Object;
    if(secondary)return {15,2,0,0};
    if(type==Object::FlamethrowerTank)return {20,0,0,5};
    if(type==Object::MicrowaveTank)return {0,0,0,0};
    if(Battlefield::isTank(type))return {20,2,0,0};
    return {10,0,0,0};
}
inline constexpr float respawnDelay=3.f, deathScreenDelay=2.5f;
struct MatchStats { unsigned kills=0,deaths=0,damage=0,vehiclesDestroyed=0,vehiclesCaptured=0;
    unsigned damageReceived=0,structuresDestroyed=0,sitesCaptured=0,repairHP=0,shots=0,hits=0;
    std::array<unsigned,Economy::resourceCount> collected{}; };
}



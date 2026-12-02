#pragma once
#include "infantry_classes.hpp"
#include <array>
#include "resource_stockpile.hpp"
namespace Players {
struct ClassOption { Battlefield::Object type; const char* weapon; Economy::ResourceCost cost; };
inline constexpr std::array<ClassOption,5> classes{{
    {Battlefield::Object::PistolSoldier,"Sidearm",{0,0,0,0}},
    {Battlefield::Object::RifleSoldier,"Machine rifle",{0,0,0,0}},
    {Battlefield::Object::ShotgunSoldier,"Shotgun",{50,0,10,0}},
    {Battlefield::Object::PhantomSoldier,"Silenced pistol",{75,0,25,0}},
    {Battlefield::Object::BazookaSoldier,"Rocket launcher",{100,20,0,0}}
}};
inline constexpr float respawnDelay=3.f;
inline constexpr Economy::ResourceCost classCost(Battlefield::Object type){
    for(auto option:classes)if(option.type==type)return option.cost;
    return {-1,0,0,0};
}
struct MatchStats { unsigned kills=0,deaths=0,damage=0,vehiclesDestroyed=0,vehiclesCaptured=0; };
}

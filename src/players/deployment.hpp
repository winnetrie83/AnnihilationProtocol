#pragma once
#include "infantry_classes.hpp"
#include <array>
namespace Players {
struct ClassOption { Battlefield::Object type; const char* weapon; int cost; };
inline constexpr std::array<ClassOption,5> classes{{
    {Battlefield::Object::PistolSoldier,"Sidearm",0},
    {Battlefield::Object::RifleSoldier,"Machine rifle",0},
    {Battlefield::Object::ShotgunSoldier,"Shotgun",50},
    {Battlefield::Object::PhantomSoldier,"Silenced pistol",75},
    {Battlefield::Object::BazookaSoldier,"Rocket launcher",100}
}};
inline constexpr int initialResources=100;
inline constexpr float respawnDelay=3.f;
inline constexpr int classCost(Battlefield::Object type){
    for(auto option:classes)if(option.type==type)return option.cost;
    return -1;
}
struct MatchStats { unsigned kills=0,deaths=0,damage=0,vehiclesDestroyed=0,vehiclesCaptured=0; };
}

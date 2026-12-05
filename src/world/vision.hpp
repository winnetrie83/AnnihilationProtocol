#pragma once
#include "combat_units.hpp"
#include <algorithm>
namespace Battlefield {
// Eén sensorbereik voor de menselijke fog of war en de AI, onafhankelijk van controller.
inline constexpr float structureSight=300.f;
inline float sightRange(const CombatUnit& u){
    if(isDefenseTurret(u.type))return std::max(340.f,unitSpec(u.type).range+35.f);
    if(u.type==Object::FlamethrowerTank)return 550.f;
    if(u.type==Object::MicrowaveTank)return 610.f;
    if(isTank(u.type))return std::max(520.f,unitSpec(u.type).range+70.f);
    return isStealth(u.type)?480.f:420.f;
}
}

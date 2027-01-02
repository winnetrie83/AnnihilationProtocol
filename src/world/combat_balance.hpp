#pragma once
#include "map_data.hpp"
#include "infantry_classes.hpp"
#include "projectile.hpp"
#include <algorithm>

namespace Battlefield {
// Shared combat, AI and deployment information. Values are per damage pulse,
// per pellet or per shell, before distance attenuation.
inline constexpr int flameDamage=34, microwaveDamage=30;
inline bool armoredTarget(Object target){
    return isTank(target)||isDefenseTurret(target)||target==Object::HeavyRobot;
}
inline bool heavyArmor(Object target){
    return target==Object::HeavyTank||target==Object::MicrowaveTank||target==Object::MammothTank;
}
inline constexpr int phantomInfantryDamage = 85;
inline constexpr int chargeDamage = 500;
// Vereiste 30: 30. default values in function definition
// Alleen het gedempte Phantom-pistool krijgt extra schade tegen speelbare infanterie.
// De standaardwaarde houdt gewone pistolen en alle andere wapens ongewijzigd.
inline int unitDamage(Weapons::ProjectileType type,Object target,int damage,bool phantomPistol=false){
    using P=Weapons::ProjectileType;
    if (phantomPistol && type==P::Pistol && isPlayableClass(target)) return phantomInfantryDamage;
    const bool armored=armoredTarget(target);
    const bool machine=armored||target==Object::CombatRobot;
    if(type==P::Flame)return machine?std::max(1,damage*4/flameDamage):damage;
    if(type==P::Microwave)return machine?damage:std::max(1,damage*4/5);
    if(type==P::BazookaRocket)return armored?damage+damage/2:std::max(1,damage/2);
    if(type==P::CannonShell)return armored?damage:std::max(1,damage*3/4);
    if(!armored)return damage;
    if(type==P::Pistol||type==P::ShotgunPellet||type==P::Rifle)
        return std::max(1,damage/(heavyArmor(target)?8:(target==Object::MediumTank||target==Object::FlamethrowerTank)?6:4));
    if(type==P::Mag||type==P::Gatling)return std::max(1,damage/(heavyArmor(target)?4:2));
    return damage;
}
inline int buildingDamage(Weapons::ProjectileType type,int damage,Object source=Object::None){
    using P=Weapons::ProjectileType;
    if(type==P::Flame)return std::max(1,damage*4/flameDamage);
    if(type==P::Microwave)return std::max(1,damage*2/microwaveDamage);
    if(type==P::CannonShell)
        return source==Object::LightTank?damage*3/4:damage;
    if(type==P::TurretRocket||type==P::BazookaRocket)return damage;
    return std::max(1,damage/3);
}
// A modest preference rather than an absolute prohibition; bots still defend
// themselves or damage an undefended building when no better target exists.
inline float targetPreference(Object attacker,Object target){
    if(isFunctionalStructure(target)){
        if(attacker==Object::MicrowaveTank)return -40.f;
        if(attacker==Object::FlamethrowerTank)return -35.f;
        if(attacker==Object::LightTank)return -15.f;
        if(attacker==Object::HeavyTank||attacker==Object::MammothTank)return 28.f;
        return 0.f;
    }
    const bool machine=armoredTarget(target)||target==Object::CombatRobot;
    if(attacker==Object::FlamethrowerTank)return machine?-45.f:75.f;
    if(attacker==Object::MicrowaveTank)return machine?55.f:40.f;
    if(attacker==Object::HeavyTank||attacker==Object::BazookaSoldier)return machine?35.f:-10.f;
    if(attacker==Object::MammothTank)return machine?24.f:12.f;
    if(attacker==Object::LightTank)return machine?-12.f:15.f;
    return 0.f;
}
inline const char* armorLabel(Object type){
    if(heavyArmor(type))return "Heavy";
    if(type==Object::MediumTank||type==Object::FlamethrowerTank)return "Medium";
    return armoredTarget(type)?"Light":"None";
}
inline bool suppressingWeapon(Weapons::ProjectileType type){
    using P=Weapons::ProjectileType;
    return type==P::Rifle||type==P::Mag||type==P::Gatling;
}
inline constexpr float burnDuration=.9f,burnInterval=.3f,suppressionDuration=.7f,disruptionDuration=.8f;
inline constexpr int burnDamage=4;
}

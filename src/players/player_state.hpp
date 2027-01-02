#pragma once
#include "entity_id.hpp"
#include "ammunition.hpp"
#include "deployment.hpp"
#include <array>
#include <algorithm>
#include <string>
namespace Players {
inline constexpr float repairRange=160.f;
inline constexpr float repairEnergyMax=100.f, repairCost=1.f;
inline constexpr float repairTickSeconds=.2f;
inline constexpr int repairHPPerTick=10;
inline constexpr float repairRechargeWait=3.f, repairRechargeRate=1.f;
// A depleted tool must recover a small buffer before it can fire again.
inline constexpr float repairRestartEnergy=5.f;

struct PlayerState {
    Entities::PlayerId id=1;
    std::string callsign;
    Entities::EntityId infantry=0, vehicle=0;
    std::uint8_t team=0;
    int spawnSlot=1;
    bool passenger=false;
    std::array<Weapons::Ammunition,5> ammo{Weapons::Ammunition{},Weapons::Ammunition{},Weapons::Ammunition{},Weapons::Ammunition{},Weapons::Ammunition{}};
    bool sentry=true;
    bool awaitingDeployment=false;
    float respawnRemaining=0, deathRemaining=0;
    MatchStats stats{};
    int mines=3, grenades=2, c4=3;
    bool emptyTrigger=false; // one personal warning per held trigger
    bool repairSelected=false;
    float repairEnergy=repairEnergyMax, repairRechargeDelay=0;
    bool repairDepleted=false;
    float repairProgress=0;
    Entities::EntityId repairTarget=0;
    int repairSite=-1;

    bool repairReady() const { return !repairDepleted && repairEnergy>=repairCost; }
    void interruptRepair(){
        repairProgress=0;
        repairTarget=0;
        repairSite=-1;
    }
    void rechargeRepair(float dt){
        const float waiting=std::min(dt,repairRechargeDelay);
        repairRechargeDelay-=waiting;
        repairEnergy=std::min(repairEnergyMax,repairEnergy+(dt-waiting)*repairRechargeRate);
        // Avoid losing a frame (or one of the five ticks) to accumulated float error.
        if(repairDepleted&&repairEnergy+.0001f>=repairRestartEnergy){
            repairEnergy=std::max(repairEnergy,repairRestartEnergy);
            repairDepleted=false;
        }
    }
    Entities::EntityId controlled() const { return vehicle?vehicle:infantry; }
};
}


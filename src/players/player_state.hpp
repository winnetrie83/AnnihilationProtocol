#pragma once
#include "entity_id.hpp"
#include "ammunition.hpp"
#include "deployment.hpp"
#include <array>
#include <string>
namespace Players {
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
    int mines=3;
    bool repairSelected=false;
    float repairCredit=0;
    Entities::EntityId repairTarget=0;
    Entities::EntityId controlled() const { return vehicle?vehicle:infantry; }
};
}


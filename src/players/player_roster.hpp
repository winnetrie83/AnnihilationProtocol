#pragma once
#include "player_state.hpp"
#include <array>
#include <optional>
#include <stdexcept>
namespace Players {
// Fixed-capacity player roster. The simulation owns player state; the UI or future host supplies input.
class Roster {
public:
    static constexpr unsigned capacity=Battlefield::maxPlayers;
    bool contains(Entities::PlayerId id) const { return id>=1 && id<=capacity && slots[id-1].has_value(); }
    bool add(PlayerState player) {
        if(player.id<1 || player.id>capacity || contains(player.id)) return false;
        slots[player.id-1]=std::move(player); return true;
    }
    PlayerState& at(Entities::PlayerId id) {
        if(!contains(id)) throw std::out_of_range("Player ID");
        return *slots[id-1];
    }
    const PlayerState& at(Entities::PlayerId id) const {
        if(!contains(id)) throw std::out_of_range("Player ID");
        return *slots[id-1];
    }
    void clear(){ for(auto& slot:slots) slot.reset(); }
private:
    std::array<std::optional<PlayerState>,capacity> slots{};
};
}

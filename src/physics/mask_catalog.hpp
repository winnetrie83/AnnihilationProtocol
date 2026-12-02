#pragma once
#include "sprite_mask.hpp"
#include "combat_units.hpp"
#include "team_color.hpp"
#include <memory>
namespace Physics {
// Shared immutable CPU masks. No raylib dependency in the simulation.
struct MaskCatalog {
    std::array<std::shared_ptr<const SpriteMask>,Battlefield::objectCatalog.size()> objects{};
    std::array<std::array<std::shared_ptr<const SpriteMask>,Vehicles::teamColorNames.size()>,Battlefield::unitSpecs.size()> units{};
};
}

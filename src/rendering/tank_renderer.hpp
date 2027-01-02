// Vereiste 13: 13. correct protections (for header files)
// Deze header mag via meerdere includes binnenkomen. De compiler verwerkt de declaraties eenmaal per vertaaleenheid.
#pragma once
#include "game_assets.hpp"
namespace Rendering {
void drawTank(const Battlefield::CombatUnit& unit, const GameAssets& assets, Color tint=WHITE);
}

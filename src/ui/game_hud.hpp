#pragma once
#include "world.hpp"

namespace UI {
void drawGameHud(const Battlefield::World& world, int screenWidth, int screenHeight,
                 bool playtest, const char* message);
}

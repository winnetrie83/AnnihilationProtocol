#pragma once
#include "projectile.hpp"
#include "game_assets.hpp"

namespace Rendering {
void drawProjectile(const Weapons::Shot& shot, const GameAssets& assets);
}

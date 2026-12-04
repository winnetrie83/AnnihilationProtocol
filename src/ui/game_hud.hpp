#pragma once
#include "world.hpp"
#include "game_assets.hpp"
#include "game_layout.hpp"
#include "ui_skin.hpp"
#include "tactical_map.hpp"
#include "game_settings.hpp"
namespace UI {
// UI actions are presentation-only: no simulation state is modified here.
struct HudActions { bool pause=false, tactical=false; int zoomStep=0; bool resetZoom=false; };
HudActions drawGameHud(const Battlefield::World& world,const Rendering::GameAssets& assets,
                       const Skin& skin,const GameLayout& layout,bool playtest,const char* message,
                       float zoom,bool paused,const TacticalIntel& intel,Camera2D camera,const Settings::GameSettings& keys,const Rendering::FogOverlay* fog=nullptr,bool online=false,bool singleplayer=false);
}

// Vereiste 13: 13. correct protections (for header files)
// Voorkomt dat dit headerbestand meermaals wordt verwerkt.
#pragma once
#include "game_assets.hpp"
#include <set>
#include "world.hpp"
#include "debug_draw.hpp"
#include "particles.hpp"
#include "fog_overlay.hpp"
namespace Rendering {
Color teamTint(unsigned team);
void drawCombatUnit(const Battlefield::CombatUnit& unit,const GameAssets& assets,Color tint=WHITE,bool healthBar=false);
void drawObject(const Battlefield::Cell& cell,const GameAssets& assets,float x,float y,Color tint = WHITE);
void drawObjectOverlay(const Battlefield::Cell& cell,const GameAssets& assets,float x,float y,Color tint = WHITE);
void drawMap(const Battlefield::MapData& map, const GameAssets& assets, bool grid, bool showSpawns = false, const Camera2D* camera = nullptr, const Rectangle* viewport = nullptr, bool showObjects=true, bool showUnits=true, const std::set<int>* hiddenLayers=nullptr);
RenderStats drawWorld(const Battlefield::World& world, const GameAssets& assets, Camera2D camera, Rectangle viewport, bool grid, Vehicles::TeamColor teamColor, const DebugOptions& debug={}, const ParticleSystem* particles=nullptr, const UI::TacticalIntel* intel=nullptr, const FogOverlay* fog=nullptr,int selectedStructure=-1);
}


#pragma once
#include "world.hpp"
#include "raylib.h"
#include "game_settings.hpp"
namespace Rendering {
struct DebugOptions { bool overlay=false, colliders=false, ids=false, sectors=false; };
struct RenderStats { unsigned visible=0, total=0; };
void drawCollider(const Physics::Collider& shape,Color color);
void drawDebugOverlay(const Battlefield::World& world,const DebugOptions& debug,RenderStats stats,
                      unsigned textures,unsigned ticks,float simMs,float renderMs,float frameMs,Rectangle viewport,const Settings::GameSettings& keys);
}

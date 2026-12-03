#pragma once
#include "world.hpp"
#include "game_assets.hpp"
#include "ui_skin.hpp"
#include "game_layout.hpp"
#include "game_settings.hpp"
#include <string>
namespace UI {
bool drawProductionMenu(Battlefield::World& world,const Skin& skin,const GameLayout& layout,const Settings::GameSettings& settings,std::string& notice,float& noticeTime);
bool drawConstructionMenu(Battlefield::World& world,const Rendering::GameAssets& assets,const Skin& skin,const GameLayout& layout,Camera2D camera,Battlefield::Object& buildType,int& buildRotation,std::string& notice,float& noticeTime);
}

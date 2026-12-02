// Vereiste 13: 13. correct protections (for header files)
#pragma once
#include "ui_skin.hpp"
namespace UI {
void centered(const char* text, int y, int size, Color color);
enum class MenuAction { None, Training, Host, Join, Editor, Settings, Exit };
MenuAction mainMenu(const Skin& skin,int width,int height);
bool settingsMenu(const Skin& skin,int width,float& volume);
bool pauseMenu(const Skin& skin,int width,int height,bool& paused,bool playtest=false);
bool plannedMenu(const Skin& skin,int width,int height,const char* message);
}

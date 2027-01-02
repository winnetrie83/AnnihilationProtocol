// Vereiste 13: 13. correct protections (for header files)
// Deze header mag via meerdere includes binnenkomen. De compiler verwerkt de declaraties eenmaal per vertaaleenheid.
#pragma once
#include "ui_skin.hpp"
#include "game_settings.hpp"
#include "scroll_region.hpp"
namespace UI {
void centered(const char* text, int y, int size, Color color);
enum class MenuAction { None, Host, Join, Arena, Editor, Settings, Exit };
MenuAction mainMenu(const Skin& skin,int width,int height,std::string& commander);
struct SettingsPage {
    int tab=0,capture=-1;
    std::array<ScrollRegion,3> scroll{};
    const char* trackTitle=nullptr;
    bool previewVoice=false,nextTrack=false;
};
bool settingsMenu(const Skin& skin,int width,int height,Settings::GameSettings& settings,SettingsPage& state);
enum class PauseAction { None, Resume, Settings, Leave };
PauseAction pauseMenu(const Skin& skin,int width,int height,bool playtest=false,bool online=false);
bool plannedMenu(const Skin& skin,int width,int height,const char* message);
}


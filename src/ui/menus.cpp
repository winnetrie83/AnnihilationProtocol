#include "menus.hpp"
#include <algorithm>
namespace UI {
void centered(const char* text, int y, int size, Color color) {
    DrawText(text, (GetScreenWidth()-MeasureText(text,size))/2, y, size, color);
}
MenuAction mainMenu(const Skin& skin,int sw, int sh) {
    centered("ANNIHILATION PROTOCOL",42,42,RAYWHITE);
    centered("TACTICAL ARMORED COMBAT  /  v0.2.22",100,18,LIGHTGRAY);
    float width=std::min(420.f,float(sw-40)), x=(sw-width)/2;
    float h=std::min(48.f,(sh-190)/7.f), y=145;
    skin.panel({x-20,y-16,width+40,6*(h+8)+24});
    const char* labels[]={"Singleplayer - Training","Host LAN Game","Join LAN Game","Map Editor","Settings","Exit"};
    const MenuAction actions[]={MenuAction::Training,MenuAction::Host,MenuAction::Join,MenuAction::Editor,MenuAction::Settings,MenuAction::Exit};
    MenuAction result=MenuAction::None;
    for (int i=0; i<6; ++i) {
        if (skin.button(labels[i],{x,y,width,h})) result=actions[i];
        y+=h+8;
    }
    centered("Kenney assets / Development build",sh-25,14,GRAY);
    return result;
}
// Vereiste 43: 43. 2 useful (modern) call-by-references
// Volume en pauzestatus worden via referentie rechtstreeks in de applicatie aangepast.
bool settingsMenu(const Skin& skin,int sw, float& volume) {
    skin.panel({sw/2.f-180,105,360,260});
    centered("SETTINGS",55,36,RAYWHITE);
    centered(TextFormat("Sound volume: %d%%",int(volume*100)),130,22,RAYWHITE);
    skin.bar({sw/2.f-120,158,240,9},volume);
    if (skin.button("-",{sw/2.f-120,175,100,44})) volume=std::max(0.f,volume-.1f);
    if (skin.button("+",{sw/2.f+20,175,100,44})) volume=std::min(1.f,volume+.1f);
    if (skin.button("Toggle fullscreen",{sw/2.f-150,235,300,45})) ToggleFullscreen();
    return skin.button("Back",{sw/2.f-150,295,300,45});
}
bool pauseMenu(const Skin& skin,int sw,int sh,bool& paused,bool playtest) {
    DrawRectangle(0,0,sw,sh,Fade(BLACK,.65f));
    skin.panel({sw/2.f-170,sh/2.f-140,340,220});
    centered("PAUSED",sh/2-110,35,RAYWHITE);
    if (skin.button("Resume",{sw/2.f-140,sh/2.f-50,280,45})) paused=false;
    return skin.button(playtest ? "Return to editor" : "Main menu",{sw/2.f-140,sh/2.f+8,280,45});
}
bool plannedMenu(const Skin& skin,int sw,int sh,const char* message) {
    skin.panel({sw/2.f-250,sh/2.f-95,500,165});
    centered(message,sh/2-70,20,RAYWHITE);
    centered("Not implemented in this build.",sh/2-35,18,LIGHTGRAY);
    return skin.button("Back",{sw/2.f-130,sh/2.f+10,260,45});
}
}

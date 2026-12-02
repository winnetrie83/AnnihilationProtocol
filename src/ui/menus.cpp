#include "menus.hpp"
#include <algorithm>
namespace UI {
void centered(const char* text, int y, int size, Color color) {
    DrawText(text, (GetScreenWidth()-MeasureText(text,size))/2, y, size, color);
}
MenuAction mainMenu(const Skin& skin,int sw, int sh) {
    centered("ANNIHILATION PROTOCOL",42,42,RAYWHITE);
    centered("TACTICAL ARMORED COMBAT  /  v0.2.23.1",100,18,LIGHTGRAY);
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
bool settingsMenu(const Skin& skin,int sw,int sh,Settings::GameSettings& settings,SettingsPage& state) {
    using namespace Settings;
    const float w=std::min(740.f,float(sw-32)),x=(sw-w)/2,y=16,h=sh-32.f;
    skin.panel({x,y,w,h});
    Skin::label("SETTINGS",{x+16,y+12,w-32,32},30,RAYWHITE,true);
    // Drain queued keys each frame, including frames without a capture request.
    int captured=0;for(int key=GetKeyPressed();key;key=GetKeyPressed())if(GameSettings::validKey(key)&&!captured)captured=key;
    if(state.capture>=0){
        if(IsKeyPressed(KEY_ESCAPE))state.capture=-1;
        else if(captured){settings.rebind(Action(state.capture),captured);state.capture=-1;}
    }
    const float tabW=(w-48)/3;
    const char* tabs[]={"Controls","Audio","Display"};
    for(int i=0;i<3;++i)if(skin.button(tabs[i],{x+16+i*(tabW+8),y+53,tabW,30},state.capture<0&&state.tab!=i))state.tab=i;
    if(state.tab==0){
        Skin::label(TextFormat("Keyboard: %s",settings.layout==Layout::Auto?detectedLayout():settings.layout==Layout::Azerty?"AZERTY (manual)":"QWERTY (manual)"),{x+18,y+92,w-36,22},18);
        const char* layouts[]={"Auto","QWERTY","AZERTY"};
        for(int i=0;i<3;++i)if(skin.button(layouts[i],{x+16+i*(tabW+8),y+118,tabW,30},state.capture<0&&int(settings.layout)!=i))settings.setLayout(Layout(i));
        Skin::label(state.capture>=0?"Press a new key (Esc cancels)":"Select a binding. Duplicate keys swap actions. Layout changes reset bindings.",{x+18,y+151,w-36,20},14,GOLD);
        const int rows=std::max(1,std::min(12,int((h-266)/27)));
        const int pages=(int(count)+rows-1)/rows;
        state.page=std::clamp(state.page,0,pages-1);
        for(int row=0;row<rows;++row){
            const int i=state.page*rows+row;if(i>=int(count))break;
            const float yy=y+177+row*27;
            Skin::label(bindings[i].name,{x+18,yy,w-200,25},17);
            const auto label=settings.label(Action(i));
            if(skin.button(state.capture==i?"Press key...":label.c_str(),{x+w-175,yy,157,24},state.capture<0))state.capture=i;
        }
        const float yy=y+h-82;
        if(skin.button("Previous",{x+16,yy,100,29},state.capture<0&&state.page>0))--state.page;
        Skin::label(TextFormat("%d / %d",state.page+1,pages),{x+120,yy,82,29},16,RAYWHITE,true);
        if(skin.button("Next",{x+206,yy,85,29},state.capture<0&&state.page+1<pages))++state.page;
        if(skin.button("Reset keybinds",{x+w-175,yy,157,29},state.capture<0))settings.resetKeys();
    }else if(state.tab==1){
        auto volume=[&](const char* title,float& value,float yy){
            Skin::label(TextFormat("%s: %d%%",title,int(value*100+.5f)),{x+22,yy,w-44,24},20);
            const Rectangle bar{x+84,yy+29,w-168,16};
            skin.bar(bar,value);
            if(CheckCollisionPointRec(GetMousePosition(),bar)&&IsMouseButtonDown(MOUSE_BUTTON_LEFT))value=std::clamp((GetMousePosition().x-bar.x)/bar.width,0.f,1.f);
            if(skin.button("-",{x+20,yy+23,54,30}))value=std::max(0.f,value-.05f);
            if(skin.button("+",{x+w-74,yy+23,54,30}))value=std::min(1.f,value+.05f);
        };
        volume("Master volume",settings.master,y+100);
        volume("Weapons",settings.weapons,y+181);
        volume("Impacts and explosions",settings.effects,y+262);
        if(skin.button(settings.muted?"Unmute audio":"Mute audio",{x+20,y+352,w-40,34}))settings.muted=!settings.muted;
        Skin::label("Music is not implemented yet.",{x+20,y+394,w-40,22},15,LIGHTGRAY);
    }else{
        Skin::label("Display",{x+20,y+104,w-40,26},23);
        if(skin.button("Toggle fullscreen (F11)",{x+20,y+146,w-40,42}))ToggleFullscreen();
    }
    return skin.button("Save & back",{x+w/2-110,y+h-43,220,32},state.capture<0);
}
PauseAction pauseMenu(const Skin& skin,int sw,int sh,bool playtest) {
    DrawRectangle(0,0,sw,sh,Fade(BLACK,.65f));
    skin.panel({sw/2.f-170,sh/2.f-150,340,270});
    centered("PAUSED",sh/2-120,35,RAYWHITE);
    if(skin.button("Resume",{sw/2.f-140,sh/2.f-62,280,42}))return PauseAction::Resume;
    if(skin.button("Settings",{sw/2.f-140,sh/2.f-12,280,42}))return PauseAction::Settings;
    if(skin.button(playtest?"Return to editor":"Main menu",{sw/2.f-140,sh/2.f+38,280,42}))return PauseAction::Leave;
    return PauseAction::None;
}
bool plannedMenu(const Skin& skin,int sw,int sh,const char* message) {
    skin.panel({sw/2.f-250,sh/2.f-95,500,165});
    centered(message,sh/2-70,20,RAYWHITE);
    centered("Not implemented in this build.",sh/2-35,18,LIGHTGRAY);
    return skin.button("Back",{sw/2.f-130,sh/2.f+10,260,45});
}
}

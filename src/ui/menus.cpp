#include "ui_text.hpp"
#include "menus.hpp"
#include <algorithm>
#include <cmath>
namespace UI {
void centered(const char* text, int y, int size, Color color) {
    Skin::label(text,{8.f,float(y),float(GetScreenWidth()-16),float(size+4)},size,color,true);
}
// Vereiste 56: 56. meaningful usage of a GUI (not just a screen that shows some text and a textfield)
// De speler bewerkt de naam en kiest met knoppen een spelmodus. Het menu geeft de gekozen actie aan de applicatie door.
MenuAction mainMenu(const Skin& skin,int sw,int sh,std::string& commander) {
    skin.drawMainMenuBackground(sw,sh);
    static bool editing=false;
    const float w=std::min(500.f,float(sw-40)),x=(sw-w)/2,h=std::min(48.f,(sh-190)/8.f),total=135+6*(h+8),y=(sh-total)/2;
    skin.header({x,y,w,total});
    Skin::label("ANNIHILATION PROTOCOL",{x+12,y+4,w-24,28},25,Theme::text,true);
    Skin::label("Welcome back Commander",{x+16,y+45,w-32,24},19,Theme::muted,true);
    Rectangle field{x+24,y+75,w-48,34};
    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT))editing=CheckCollisionPointRec(GetMousePosition(),field);
    if(editing){for(int c=GetCharPressed();c;c=GetCharPressed())if(commander.size()<10&&((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='_'||c=='-'||c==' '))commander+=char(c);if(IsKeyPressed(KEY_BACKSPACE)&&!commander.empty())commander.pop_back();if(IsKeyPressed(KEY_ENTER))editing=false;}
    skin.field(field,editing);Skin::label(commander.c_str(),field,20,Theme::text,true);
    const char* labels[]={"Host LAN / Singleplayer - Game","Join LAN Game","Combat Training Arena","Map Editor","Settings","Exit"};
    const MenuAction actions[]={MenuAction::Host,MenuAction::Join,MenuAction::Arena,MenuAction::Editor,MenuAction::Settings,MenuAction::Exit};
    for(int i=0;i<6;++i)if(skin.button(labels[i],{x+24,y+122+i*(h+8),w-48,h})){editing=false;if(commander.find_first_not_of(' ')==std::string::npos)commander="Player";return actions[i];}
    return MenuAction::None;
}
// Vereiste 43: 43. 2 useful (modern) call-by-references
// settings ontvangt de gewijzigde opties. state bewaart de menustatus en geeft acties zoals nextTrack terug aan de aanroeper.
bool settingsMenu(const Skin& skin,int sw,int sh,Settings::GameSettings& settings,SettingsPage& state) {
    using namespace Settings;
    state.previewVoice=state.nextTrack=false;
    skin.drawMainMenuBackground(sw,sh);
    const float w=std::min(640.f,float(sw-32)),h=std::min(775.f,float(sh-40));
    const float x=std::floor((sw-w)/2),y=std::floor((sh-h)/2);
    skin.panel({x,y,w,h});
    Skin::label("SETTINGS",{x+16,y+10,w-32,28},27,RAYWHITE,true);
    // Drain queued keys each frame, including frames without a capture request.
    int captured=0;for(int key=GetKeyPressed();key;key=GetKeyPressed())if(GameSettings::validKey(key)&&!captured)captured=key;
    if(state.capture>=0){
        if(IsKeyPressed(KEY_ESCAPE))state.capture=-1;
        else if(captured){settings.rebind(Action(state.capture),captured);state.capture=-1;}
    }
    const float tabW=(w-48)/3;
    const char* tabs[]={"Controls","Audio","Display"};
    for(int i=0;i<3;++i)if(skin.button(tabs[i],{x+16+i*(tabW+8),y+46,tabW,30},state.capture<0&&state.tab!=i)){
        state.scroll[state.tab].dragging=false;state.tab=i;
    }
    // Header, tabs and footer stay fixed. Only the settings content scrolls.
    const Rectangle body{x+16,y+90,w-50,h-146};
    const Rectangle track{x+w-28,body.y,12,body.height};
    const float content=state.tab==0?128.f+float(count)*28.f:state.tab==1?600.f:130.f;
    auto& scroll=state.scroll[state.tab];
    const auto mouse=GetMousePosition();
    scroll.update(body,track,content,mouse,GetMouseWheelMove(),IsMouseButtonPressed(MOUSE_BUTTON_LEFT),IsMouseButtonDown(MOUSE_BUTTON_LEFT),state.capture<0);
    const float base=body.y-scroll.offset, left=body.x+4, width=body.width-8;
    const float layoutW=(width-16)/3;
    const auto inBody=[&](float yy,float hh){return yy+hh>body.y&&yy<body.y+body.height;};
    const auto button=[&](const char* label,Rectangle r,bool enabled=true){
        return inBody(r.y,r.height)&&skin.button(label,r,enabled&&!scroll.dragging,&body);
    };
    const auto label=[&](const char* text,Rectangle r,int size,Color color=RAYWHITE){
        if(inBody(r.y,r.height))Skin::label(text,r,size,color);
    };
    BeginScissorMode(int(body.x),int(body.y),int(body.width),int(body.height));
    if(state.tab==0){
        label(TextFormat("Keyboard: %s",settings.layout==Layout::Auto?detectedLayout():settings.layout==Layout::Azerty?"AZERTY (manual)":"QWERTY (manual)"),{left,base+2,width,22},18);
        const char* layouts[]={"Auto","QWERTY","AZERTY"};
        for(int i=0;i<3;++i)if(button(layouts[i],{left+i*(layoutW+8),base+28,layoutW,28},state.capture<0&&int(settings.layout)!=i))settings.setLayout(Layout(i));
        label("Select a binding. Duplicate keys swap actions.",{left,base+62,width,19},14,GOLD);
        label("Changing the layout resets keybinds.",{left,base+82,width,19},14,LIGHTGRAY);
        label("ACTION / KEY",{left,base+104,width,20},14,LIGHTGRAY);
        for(std::size_t i=0;i<count;++i){
            const float yy=base+128+float(i)*28.f;
            if(!inBody(yy,26))continue;
            label(bindings[i].name,{left,yy,width-160,26},17);
            const auto key=settings.label(Action(i));
            if(button(state.capture==int(i)?"Press key...":key.c_str(),{left+width-148,yy,148,25},state.capture<0))state.capture=int(i);
        }
    }else if(state.tab==1){
        const float half=(width-10.f)/2;
        float yy=base+4;
        auto volume=[&](const char* title,float& value){
            label(TextFormat("%s: %d%%",title,int(value*100+.5f)),{left,yy,width,20},18);
            const Rectangle bar{left+64,yy+26,width-128,16};
            if(inBody(bar.y,bar.height))skin.bar(bar,value);
            if(!scroll.dragging&&CheckCollisionPointRec(mouse,body)&&CheckCollisionPointRec(mouse,bar)&&IsMouseButtonDown(MOUSE_BUTTON_LEFT))value=std::clamp((mouse.x-bar.x)/bar.width,0.f,1.f);
            if(button("-",{left,yy+21,54,26}))value=std::max(0.f,value-.05f);
            if(button("+",{left+width-54,yy+21,54,26}))value=std::min(1.f,value+.05f);
            yy+=54;
        };
        volume("Master volume",settings.master);
        volume("Music",settings.music);
        const bool device=IsAudioDeviceReady();
        const bool audible=device&&!settings.muted&&settings.master>0;
        const bool hasTrack=state.trackTitle&&*state.trackTitle;
        const bool playing=audible&&settings.musicEnabled&&settings.music>0&&hasTrack;
        const char* status=!device?"No audio device":!settings.musicEnabled?"Music off":
            !audible||settings.music<=0?"Music muted":!hasTrack?"No track available":"Now playing";
        label(status,{left,yy,190,20},15,Theme::muted);
        if(device&&hasTrack)label(state.trackTitle,{left+200,yy,width-200,20},17,playing?Theme::glow:Theme::muted);
        yy+=26;
        if(button(settings.musicEnabled?"Music: on":"Music: off",{left,yy,half,32}))settings.musicEnabled=!settings.musicEnabled;
        state.nextTrack=button("Next track",{left+half+10,yy,half,32},playing);
        yy+=42;
        volume("Weapons",settings.weapons);
        volume("Impacts and explosions",settings.effects);
        volume("Vehicle engines",settings.engines);
        volume("Movement",settings.movement);
        volume("Ambience",settings.ambience);
        volume("Interface",settings.interfaceVolume);
        volume("ARGUS voice",settings.commanderVolume);
        if(button(settings.argusEnabled?"ARGUS voice: on":"ARGUS voice: off",{left,yy,half,32}))settings.argusEnabled=!settings.argusEnabled;
        state.previewVoice=button("Test voice",{left+half+10,yy,half,32},audible&&settings.argusEnabled&&settings.commanderVolume>0);
    }else{
        label("Display",{left,base+4,width,26},23);
        if(button("Toggle fullscreen (F11)",{left,base+38,width,38}))ToggleFullscreen();
        label(TextFormat("UI theme: %s",Theme::name),{left,base+88,width,25},18);
    }
    EndScissorMode();
    if(ScrollRegion::maximum(content,body.height)>0){
        skin.field(track);
        const auto thumb=scroll.thumb(track,content);
        DrawRectangleRec({thumb.x+2,thumb.y+1,thumb.width-4,thumb.height-2},scroll.dragging?Theme::glow:Theme::edge);
    }
    skin.divider({x+16,y+h-49,w-32,2});
    if(state.tab==0&&skin.button("Reset keybinds",{x+16,y+h-40,142,30},state.capture<0))settings.resetKeys();
    if(state.tab==1&&skin.button(settings.muted?"Unmute audio":"Mute audio",{x+16,y+h-40,180,30}))settings.muted=!settings.muted;
    if(state.capture>=0)Skin::label("Press a key / Esc cancels",{x+166,y+h-40,w-360,30},14,GOLD,true);
    return skin.button("Save & back",{x+w-176,y+h-40,160,30},state.capture<0);
}
PauseAction pauseMenu(const Skin& skin,int sw,int sh,bool playtest,bool online) {
    DrawRectangle(0,0,sw,sh,Fade(BLACK,Theme::modalOpacity));
    skin.panel({sw/2.f-170,sh/2.f-150,340,270});
    centered(online?"LAN MENU":"PAUSED",sh/2-120,35,RAYWHITE);
    if(online)centered("Match continues while this menu is open",sh/2-85,14,GOLD);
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


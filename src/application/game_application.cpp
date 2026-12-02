#include "game_application.hpp"
#include "raylib.h"
#include "world.hpp"
#include "game_assets.hpp"
#include "world_renderer.hpp"
#include "menus.hpp"
#include "game_hud.hpp"
#include "map_editor.hpp"
#include "fixed_step.hpp"
#include "debug_draw.hpp"
#include "audio_cache.hpp"
#include <algorithm>
#include <string>
#include <exception>

namespace AnnihilationProtocol {
namespace {
Vector2 toVector2(Vec position) { return {position.x,position.y}; }
Vehicles::Input readInput(Camera2D camera, Vec position,bool inside,bool fire,float previousAim) {
    Vector2 mouse=GetScreenToWorld2D(GetMousePosition(),camera);
    return {float(IsKeyDown(KEY_W))-float(IsKeyDown(KEY_S)),
            float(IsKeyDown(KEY_D))-float(IsKeyDown(KEY_A)),
            inside?std::atan2(mouse.x-position.x,-(mouse.y-position.y))*180/pi:previousAim,
            fire};
}
}
int GameApplication::run() {
    Rendering::GameAssets assets;
    Battlefield::World world(assets.masks);
    UI::Skin skin(assets.root());
    MapEditor::Editor editor(skin);
    bool playtest = false;
    // Local preview only; future multiplayer host assigns team colors.
    auto teamColor=Vehicles::TeamColor::Blue;
    enum class Screen { Menu, Game, Settings, Planned, Editor };
    Screen screen=Screen::Menu;
    std::string planned;
    bool grid=false, paused=false, tactical=false, exit=false;
    UI::TacticalIntel intel;
    float zoom=1, volume=.55f, noticeTime=0;
    Engine::FixedStep fixed;
    Rendering::DebugOptions debug;
    Rendering::ParticleSystem particles;
    float simMs=0,renderMs=0; unsigned ticks=0;
    std::string notice;
    Camera2D camera{};
    Vector2 lastSimMouse=GetMousePosition();
    bool lastSimInside=false;
    UI::FieldPointer fieldPointer;
    bool audio=IsAudioDeviceReady();
    Resources::AudioCache sounds;
    Sound shotSound{};
    if (audio) {
        auto path=(assets.root()/"Sci-Fi Sounds/Audio/laserSmall_000.ogg").string();
        shotSound=sounds.load(path);
        SetSoundVolume(shotSound,volume);
    }
    while (!WindowShouldClose() && !exit) {
        float dt=std::min(GetFrameTime(),.1f);
        if (IsKeyPressed(KEY_F11)) ToggleFullscreen();
        int sw=GetScreenWidth(), sh=GetScreenHeight();
        const auto layout=UI::GameLayout::forWindow(sw,sh);
        const auto mouse=GetMousePosition();
        const bool inside=layout.contains(mouse);
        if(screen!=Screen::Game||paused||tactical) {fieldPointer.reset();lastSimInside=false;}
        bool mapTransition=false;
        if(screen==Screen::Game&&!paused&&IsKeyPressed(KEY_M)){
            tactical=!tactical;mapTransition=true;fieldPointer.reset();lastSimInside=false;
        }
        if (IsKeyPressed(KEY_ESCAPE)) {
            if (screen==Screen::Game) {
                if(tactical||mapTransition){tactical=false;mapTransition=true;fieldPointer.reset();lastSimInside=false;}
                else paused=!paused;
            }
            else if (screen!=Screen::Editor) screen=Screen::Menu;
        }
        if (screen==Screen::Game) {
            if (IsKeyPressed(KEY_G)) grid=!grid;
            if (IsKeyPressed(KEY_F10)) debug.overlay=!debug.overlay;
            if (IsKeyPressed(KEY_F6)) debug.colliders=!debug.colliders;
            if (IsKeyPressed(KEY_F7)) debug.ids=!debug.ids;
            if (IsKeyPressed(KEY_F8)) debug.sectors=!debug.sectors;
            noticeTime=std::max(0.f,noticeTime-dt);
            if (!paused && !tactical && !mapTransition && !world.inTank() && world.playerHealth()>0 && IsKeyPressed(KEY_F4)) {
                world.setPlayerTeam(static_cast<std::uint8_t>(Vehicles::nextTeamColor(teamColor)));
                teamColor=static_cast<Vehicles::TeamColor>(world.team());
            }
            if (!paused && !tactical && !mapTransition && IsKeyPressed(KEY_F2)) { world.resetBattlefield(); intel.reset(); fixed.reset(); particles.clear(); noticeTime=0; }
            if (!paused && !tactical && !mapTransition && IsKeyPressed(KEY_F3)) world.command(world.localPlayer().id,Battlefield::Action::CycleClass);
            if(!paused&&!tactical&&!mapTransition&&inside)zoom=std::clamp(zoom+GetMouseWheelMove()*.12f,.55f,1.8f);
            camera.target=toVector2(world.playerPosition());
            camera.offset=layout.cameraCenter(); camera.zoom=zoom;
            if (!paused && !tactical && !mapTransition) {
                if (IsKeyPressed(KEY_E)) {
                    notice=world.command(world.localPlayer().id,Battlefield::Action::Interact); noticeTime=2.5f;
                    camera.target=toVector2(world.playerPosition());
                }
                if (IsKeyPressed(KEY_ONE)) { notice=world.command(world.localPlayer().id,Battlefield::Action::MainTurret); noticeTime=2.5f; }
                if (IsKeyPressed(KEY_TWO)) { notice=world.command(world.localPlayer().id,Battlefield::Action::SecondaryTurret); noticeTime=2.5f; }
                if (IsKeyPressed(KEY_P)) { notice=world.command(world.localPlayer().id,Battlefield::Action::Passenger); noticeTime=2.5f; }
                const bool fire=fieldPointer.update(inside,IsMouseButtonPressed(MOUSE_BUTTON_LEFT),IsMouseButtonDown(MOUSE_BUTTON_LEFT));
                const float aim=world.secondarySelected()?world.controlled().secondary.aim:world.controlled().aim;
                auto input=readInput(camera,world.playerAimOrigin(),inside,fire,aim);
                input.aimChanged=inside&&(!lastSimInside||mouse.x!=lastSimMouse.x||mouse.y!=lastSimMouse.y);
                // Local passenger seat test: arrows aim, right Ctrl fires, right Shift reloads.
                Battlefield::PassengerInput passenger;
                if (world.hasPassenger()) {
                    const float x=float(IsKeyDown(KEY_RIGHT))-float(IsKeyDown(KEY_LEFT));
                    const float y=float(IsKeyDown(KEY_DOWN))-float(IsKeyDown(KEY_UP));
                    passenger.aimChanged=x!=0 || y!=0;
                    if (passenger.aimChanged) passenger.aim=std::atan2(x,-y)*180/pi;
                    passenger.fire=IsKeyDown(KEY_RIGHT_CONTROL);
                    if (IsKeyPressed(KEY_RIGHT_SHIFT)) world.command(world.localPlayer().id,Battlefield::Action::PassengerReload);
                }
                if (IsKeyPressed(KEY_R)) { notice=world.command(world.localPlayer().id,Battlefield::Action::Reload); noticeTime=2.5f; }
                if (inside&&IsKeyPressed(KEY_Q)) { notice=world.command(world.localPlayer().id,Battlefield::Action::Sentry,input.aim); noticeTime=2.5f; }
                if (inside&&IsKeyPressed(KEY_B)) { notice=world.command(world.localPlayer().id,Battlefield::Action::Mine,input.aim); noticeTime=2.5f; }
                const double start=GetTime();
                ticks=fixed.advance(dt,[&](float step){world.step(input,step,passenger);lastSimInside=inside;if(inside)lastSimMouse=mouse;});
                simMs=float((GetTime()-start)*1000.0);
                particles.update(ticks*Engine::FixedStep::interval);
                for(const auto& event:world.events()){
                    particles.onEvent(event);
                    if(audio&&shotSound.frameCount&&event.type==Engine::EventType::WeaponFired&&event.player)PlaySound(shotSound);
                }
                world.clearEvents();
                camera.target=toVector2(world.playerPosition());
            }
            intel.update(world.mapData(),world.units(),world.team());
        }
        BeginDrawing();
        ClearBackground({17,24,27,255});
        switch (screen) {
        case Screen::Menu:
            switch (UI::mainMenu(skin,sw,sh)) {
            case UI::MenuAction::Training: world.loadTraining(); intel.reset(); tactical=false; playtest=false; paused=false; fixed.reset(); particles.clear(); noticeTime=0; screen=Screen::Game; break;
            case UI::MenuAction::Host: planned="LAN hosting - planned for v0.4"; screen=Screen::Planned; break;
            case UI::MenuAction::Join: planned="LAN joining - planned for v0.4"; screen=Screen::Planned; break;
            case UI::MenuAction::Editor: screen=Screen::Editor; break;
            case UI::MenuAction::Settings: screen=Screen::Settings; break;
            case UI::MenuAction::Exit: exit=true; break;
            default: break;
            }
            break;
        case Screen::Game: {
            if(tactical){
                if(UI::drawTacticalScreen(world,intel,skin,sw,sh,camera,layout.field)){tactical=false;fieldPointer.reset();lastSimInside=false;}
                break;
            }
            camera.target=toVector2(world.playerPosition());
            camera.offset=layout.cameraCenter(); camera.zoom=zoom;
            const double start=GetTime();
            const auto renderStats=Rendering::drawWorld(world,assets,camera,layout.field,grid,teamColor,debug,&particles);
            renderMs=float((GetTime()-start)*1000.0);
            const auto hud=UI::drawGameHud(world,assets,skin,layout,playtest,noticeTime>0?notice.c_str():"",zoom,paused,intel,camera);
            if(hud.tactical){tactical=true;fieldPointer.reset();lastSimInside=false;}
            if(hud.pause){paused=true;fieldPointer.reset();lastSimInside=false;}
            if(hud.resetZoom)zoom=1.f;
            else if(hud.zoomStep)zoom=std::clamp(zoom+hud.zoomStep*.12f,.55f,1.8f);
            Rendering::drawDebugOverlay(world,debug,renderStats,assets.textureCount()+skin.textureCount(),paused?0:ticks,paused?0:simMs,renderMs,GetFrameTime()*1000.f,layout.field);
            if (paused && UI::pauseMenu(skin,sw,sh,paused,playtest)) screen=playtest ? Screen::Editor : Screen::Menu;
            break;
        }
        case Screen::Editor:
            switch (editor.draw(assets,world)) {
            case MapEditor::Action::Back: screen=Screen::Menu; break;
            case MapEditor::Action::Play: intel.reset(); tactical=false; playtest=true; paused=false; fixed.reset(); particles.clear(); noticeTime=0; screen=Screen::Game; break;
            default: break;
            }
            break;
        case Screen::Settings:
            if (UI::settingsMenu(skin,sw,volume)) screen=Screen::Menu;
            if (audio && shotSound.frameCount) SetSoundVolume(shotSound,volume);
            break;
        case Screen::Planned:
            if (UI::plannedMenu(skin,sw,sh,planned.c_str())) screen=Screen::Menu;
            break;
        }
        EndDrawing();
    }
    return 0;
}
// Vereiste 29: 29. useful member function
// execute beheert de levensduur van venster en audioapparaat.
// Vereiste 48: 48. useful exception handling
// Een fout bij het laden van assets wordt gelogd; daarna sluiten audio en venster.
int GameApplication::execute() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE|FLAG_VSYNC_HINT);
    InitWindow(1280,800,"Annihilation Protocol v0.2.22");
    SetWindowMinSize(800,600);
    SetExitKey(KEY_NULL);
    SetTargetFPS(60);
    InitAudioDevice();
    int result=0;
    try { result=run(); }
    catch (const std::exception& e) { TraceLog(LOG_ERROR,"%s",e.what()); result=1; }
    if (IsAudioDeviceReady()) CloseAudioDevice();
    CloseWindow();
    return result;
}
}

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
Vehicles::Input readInput(Camera2D camera, Vec position) {
    Vector2 mouse=GetScreenToWorld2D(GetMousePosition(),camera);
    return {float(IsKeyDown(KEY_W))-float(IsKeyDown(KEY_S)),
            float(IsKeyDown(KEY_D))-float(IsKeyDown(KEY_A)),
            std::atan2(mouse.x-position.x,-(mouse.y-position.y))*180/pi,
            IsMouseButtonDown(MOUSE_BUTTON_LEFT)};
}
}
int GameApplication::run() {
    Rendering::GameAssets assets;
    Battlefield::World world(assets.masks);
    MapEditor::Editor editor;
    bool playtest = false;
    // Local preview only; future multiplayer host assigns team colors.
    auto teamColor=Vehicles::TeamColor::Blue;
    enum class Screen { Menu, Game, Settings, Planned, Editor };
    Screen screen=Screen::Menu;
    std::string planned;
    bool grid=false, paused=false, exit=false;
    float zoom=1, volume=.55f, noticeTime=0;
    Engine::FixedStep fixed;
    Rendering::DebugOptions debug;
    Rendering::ParticleSystem particles;
    float simMs=0,renderMs=0; unsigned ticks=0;
    std::string notice;
    Camera2D camera{};
    Vector2 lastSimMouse=GetMousePosition();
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
        if (IsKeyPressed(KEY_ESCAPE)) {
            if (screen==Screen::Game) paused=!paused;
            else if (screen!=Screen::Editor) screen=Screen::Menu;
        }
        if (screen==Screen::Game) {
            if (IsKeyPressed(KEY_G)) grid=!grid;
            if (IsKeyPressed(KEY_F10)) debug.overlay=!debug.overlay;
            if (IsKeyPressed(KEY_F6)) debug.colliders=!debug.colliders;
            if (IsKeyPressed(KEY_F7)) debug.ids=!debug.ids;
            if (IsKeyPressed(KEY_F8)) debug.sectors=!debug.sectors;
            noticeTime=std::max(0.f,noticeTime-dt);
            if (!paused && !world.inTank() && world.playerHealth()>0 && IsKeyPressed(KEY_F4)) {
                world.setPlayerTeam(static_cast<std::uint8_t>(Vehicles::nextTeamColor(teamColor)));
                teamColor=static_cast<Vehicles::TeamColor>(world.team());
            }
            if (!paused && IsKeyPressed(KEY_F2)) { world.resetBattlefield(); fixed.reset(); particles.clear(); noticeTime=0; }
            if (!paused && IsKeyPressed(KEY_F3)) world.command(world.localPlayer().id,Battlefield::Action::CycleClass);
            zoom=std::clamp(zoom+GetMouseWheelMove()*.12f,.55f,1.8f);
            camera.target=toVector2(world.playerPosition());
            camera.offset={sw*.5f,sh*.5f}; camera.zoom=zoom;
            if (!paused) {
                if (IsKeyPressed(KEY_E)) {
                    notice=world.command(world.localPlayer().id,Battlefield::Action::Interact); noticeTime=2.5f;
                    camera.target=toVector2(world.playerPosition());
                }
                if (IsKeyPressed(KEY_ONE)) { notice=world.command(world.localPlayer().id,Battlefield::Action::MainTurret); noticeTime=2.5f; }
                if (IsKeyPressed(KEY_TWO)) { notice=world.command(world.localPlayer().id,Battlefield::Action::SecondaryTurret); noticeTime=2.5f; }
                if (IsKeyPressed(KEY_P)) { notice=world.command(world.localPlayer().id,Battlefield::Action::Passenger); noticeTime=2.5f; }
                auto input=readInput(camera,world.playerAimOrigin());
                const auto mouse=GetMousePosition();
                input.aimChanged=mouse.x!=lastSimMouse.x || mouse.y!=lastSimMouse.y;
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
                if (IsKeyPressed(KEY_Q)) { notice=world.command(world.localPlayer().id,Battlefield::Action::Sentry,input.aim); noticeTime=2.5f; }
                if (IsKeyPressed(KEY_M)) { notice=world.command(world.localPlayer().id,Battlefield::Action::Mine,input.aim); noticeTime=2.5f; }
                const double start=GetTime();
                ticks=fixed.advance(dt,[&](float step){world.step(input,step,passenger);lastSimMouse=mouse;});
                simMs=float((GetTime()-start)*1000.0);
                particles.update(ticks*Engine::FixedStep::interval);
                for(const auto& event:world.events()){
                    particles.onEvent(event);
                    if(audio&&shotSound.frameCount&&event.type==Engine::EventType::WeaponFired&&event.player)PlaySound(shotSound);
                }
                world.clearEvents();
                camera.target=toVector2(world.playerPosition());
            }
        }
        BeginDrawing();
        ClearBackground({22,29,25,255});
        switch (screen) {
        case Screen::Menu:
            switch (UI::mainMenu(sw,sh)) {
            case UI::MenuAction::Training: world.loadTraining(); playtest=false; paused=false; fixed.reset(); particles.clear(); noticeTime=0; screen=Screen::Game; break;
            case UI::MenuAction::Host: planned="LAN hosting - planned for v0.4"; screen=Screen::Planned; break;
            case UI::MenuAction::Join: planned="LAN joining - planned for v0.4"; screen=Screen::Planned; break;
            case UI::MenuAction::Editor: screen=Screen::Editor; break;
            case UI::MenuAction::Settings: screen=Screen::Settings; break;
            case UI::MenuAction::Exit: exit=true; break;
            default: break;
            }
            break;
        case Screen::Game: {
            camera.target=toVector2(world.playerPosition());
            camera.offset={sw*.5f,sh*.5f}; camera.zoom=zoom;
            const double start=GetTime();
            const auto renderStats=Rendering::drawWorld(world,assets,camera,grid,teamColor,debug,&particles);
            renderMs=float((GetTime()-start)*1000.0);
            UI::drawGameHud(world,sw,sh,playtest,noticeTime>0?notice.c_str():"");
            Rendering::drawDebugOverlay(world,debug,renderStats,assets.textureCount(),paused?0:ticks,paused?0:simMs,renderMs,GetFrameTime()*1000.f,sw,sh);
            if (paused && UI::pauseMenu(sw,sh,paused,playtest)) screen=playtest ? Screen::Editor : Screen::Menu;
            break;
        }
        case Screen::Editor:
            switch (editor.draw(assets,world)) {
            case MapEditor::Action::Back: screen=Screen::Menu; break;
            case MapEditor::Action::Play: playtest=true; paused=false; fixed.reset(); particles.clear(); noticeTime=0; screen=Screen::Game; break;
            default: break;
            }
            break;
        case Screen::Settings:
            if (UI::settingsMenu(sw,volume)) screen=Screen::Menu;
            if (audio && shotSound.frameCount) SetSoundVolume(shotSound,volume);
            break;
        case Screen::Planned:
            if (UI::plannedMenu(sw,sh,planned.c_str())) screen=Screen::Menu;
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
    InitWindow(1280,800,"Annihilation Protocol v0.2.20.1");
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

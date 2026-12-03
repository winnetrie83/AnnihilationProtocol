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
#include "spatial_audio.hpp"
#include "game_settings.hpp"
#include "deployment_menu.hpp"
#include "crosshair.hpp"
#include "building_menu.hpp"
#include <algorithm>
#include <string>
#include <exception>

namespace AnnihilationProtocol {
namespace {
Vector2 toVector2(Vec position) { return {position.x,position.y}; }
Vehicles::Input readInput(Camera2D camera, Vec position,bool inside,bool fire,float previousAim,const Settings::GameSettings& keys) {
    Vector2 mouse=GetScreenToWorld2D(GetMousePosition(),camera);
    return {float(keys.down(Settings::Action::Forward))-float(keys.down(Settings::Action::Backward)),
            float(keys.down(Settings::Action::Right))-float(keys.down(Settings::Action::Left)),
            inside?std::atan2(mouse.x-position.x,-(mouse.y-position.y))*180/pi:previousAim,
            fire};
}
}
int GameApplication::run() {
    Rendering::GameAssets assets;
    Battlefield::World world(assets.masks);
    UI::Skin skin(assets.root());
    MapEditor::Editor editor(skin);
    bool playtest = false, training = false;
    // Local preview only; future multiplayer host assigns team colors.
    auto teamColor=Vehicles::TeamColor::Blue;
    enum class Screen { Menu, Game, Settings, Planned, Editor };
    Screen screen=Screen::Menu;
    std::string planned;
    bool grid=false, paused=false, tactical=false, scoreboard=false, exit=false;
    UI::TacticalIntel intel;
    Rendering::FogOverlay fog;
    UI::TacticalView tacticalView;
    Settings::GameSettings settings;
    const auto configPath=Settings::GameSettings::configPath();
    settings.load(configPath);
    UI::SettingsPage settingsPage;
    UI::DeploymentMenu deployment;
    Screen settingsReturn=Screen::Menu;
    using KeyAction=Settings::Action;
    float zoom=1, noticeTime=0;
    Engine::FixedStep fixed;
    Rendering::DebugOptions debug;
    Rendering::ParticleSystem particles;
    float simMs=0,renderMs=0; unsigned ticks=0;
    std::string notice;
    Camera2D camera{};
    Vector2 lastSimMouse=GetMousePosition();
    bool lastSimInside=false;
    UI::FieldPointer fieldPointer;
    Resources::SpatialAudio audio(assets.root());
    bool cursorHidden=false, productionMenu=false, constructionMenu=false;
    int selectedSite=-1, hoveredSite=-1;
    while (!WindowShouldClose() && !exit) {
        audio.updateSettings(settings);
        float dt=std::min(GetFrameTime(),.1f);
        if (IsKeyPressed(KEY_F11)) ToggleFullscreen();
        int sw=GetScreenWidth(), sh=GetScreenHeight();
        const auto layout=UI::GameLayout::forWindow(sw,sh);
        const auto mouse=GetMousePosition();
        const bool inside=layout.contains(mouse);
        hoveredSite=-1;
        if(screen!=Screen::Game||paused||tactical||scoreboard||world.needsDeployment(1)) {fieldPointer.reset();lastSimInside=false;}
        if(productionMenu&&(screen!=Screen::Game||paused||tactical||scoreboard||world.needsDeployment(1)||world.nearbyProducer(1)<0)){productionMenu=false;fieldPointer.reset();}
        if(constructionMenu&&(screen!=Screen::Game||paused||tactical||scoreboard||world.needsDeployment(1)||world.inTank()||world.playerHealth()<=0||!world.siteInRange(1,selectedSite))){constructionMenu=false;fieldPointer.reset();}
        bool mapTransition=false;
        if(screen==Screen::Game&&!paused&&!scoreboard&&!world.needsDeployment(1)&&settings.pressed(KeyAction::Map)){
            tactical=!tactical;tacticalView.dragging=false;mapTransition=true;fieldPointer.reset();lastSimInside=false;
        }
        if (IsKeyPressed(KEY_ESCAPE)) {
            if (screen==Screen::Game) {
                if(productionMenu||constructionMenu){productionMenu=constructionMenu=false;mapTransition=true;fieldPointer.reset();}
                else if(scoreboard){scoreboard=false;mapTransition=true;}
                else if(tactical||mapTransition){tactical=false;mapTransition=true;fieldPointer.reset();lastSimInside=false;}
                else if(!world.needsDeployment(1))paused=!paused;
            }
            else if (screen!=Screen::Editor&&screen!=Screen::Settings) screen=Screen::Menu;
        }
        if (screen==Screen::Game) {
            if((training||playtest)&&settings.pressed(KeyAction::FogTest)){
                intel.cycleFog();
                notice=intel.fullReveal()?"Fog: disabled (test)":intel.fogMode()==UI::TacticalIntel::FogMode::ExploredOnly?"Fog: explored only (test)":"Fog: normal";
                noticeTime=2.5f;
            }
            if (settings.pressed(KeyAction::Grid)) grid=!grid;
            if (settings.pressed(KeyAction::Debug)) debug.overlay=!debug.overlay;
            if (settings.pressed(KeyAction::Colliders)) debug.colliders=!debug.colliders;
            if (settings.pressed(KeyAction::IDs)) debug.ids=!debug.ids;
            if (settings.pressed(KeyAction::Sectors)) debug.sectors=!debug.sectors;
            noticeTime=std::max(0.f,noticeTime-dt);
            if ((training||playtest) && !paused && !tactical && !scoreboard && !mapTransition && !world.inTank() && world.playerHealth()>0 && settings.pressed(KeyAction::Team)) {
                world.setPlayerTeam(static_cast<std::uint8_t>(Vehicles::nextTeamColor(teamColor)));
                teamColor=static_cast<Vehicles::TeamColor>(world.team());
            }
            if (!paused && !tactical && !scoreboard && !mapTransition && settings.pressed(KeyAction::Reset)) { world.resetBattlefield(); world.beginDeployment(1); deployment={}; intel.reset(); tacticalView.reset(); fixed.reset(); particles.clear(); noticeTime=0; }
            if(!paused&&!tactical&&!mapTransition&&!world.needsDeployment(1)&&settings.pressed(KeyAction::Class)){scoreboard=!scoreboard;mapTransition=true;fieldPointer.reset();lastSimInside=false;}
            if(!paused&&!tactical&&!scoreboard&&!mapTransition&&inside)zoom=std::clamp(zoom+GetMouseWheelMove()*.12f,.55f,1.8f);
            camera.target=toVector2(world.playerPosition());
            camera.offset=layout.cameraCenter(); camera.zoom=zoom;
            if (!paused && !tactical && !scoreboard && !mapTransition && !world.needsDeployment(1)) {
                if(settings.pressed(KeyAction::Production)&&world.nearbyProducer(1)>=0){productionMenu=!productionMenu;constructionMenu=false;fieldPointer.reset();}
                hoveredSite=-1;
                if(inside&&!productionMenu){auto point=GetScreenToWorld2D(mouse,camera);hoveredSite=world.constructionSiteAt(1,{point.x,point.y});}
                if(hoveredSite>=0&&(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)||settings.pressed(KeyAction::Construction))){
                    selectedSite=hoveredSite;constructionMenu=true;productionMenu=false;fieldPointer.reset();
                }
                if (!productionMenu && !constructionMenu && settings.pressed(KeyAction::Interact)) {
                    notice=world.command(world.localPlayer().id,Battlefield::Action::Interact); noticeTime=2.5f;
                    camera.target=toVector2(world.playerPosition());
                }
                if (!productionMenu && !constructionMenu && settings.pressed(KeyAction::MainTurret)) { notice=world.command(world.localPlayer().id,Battlefield::Action::MainTurret); noticeTime=2.5f; }
                if (!productionMenu && !constructionMenu && settings.pressed(KeyAction::SecondaryTurret)) { notice=world.command(world.localPlayer().id,Battlefield::Action::SecondaryTurret); noticeTime=2.5f; }
                if (!productionMenu && !constructionMenu && settings.pressed(KeyAction::Passenger)) { notice=world.command(world.localPlayer().id,Battlefield::Action::Passenger); noticeTime=2.5f; }
                const bool fire=fieldPointer.update(inside,IsMouseButtonPressed(MOUSE_BUTTON_LEFT),IsMouseButtonDown(MOUSE_BUTTON_LEFT));
                const float aim=world.secondarySelected()?world.controlled().secondary.aim:world.controlled().aim;
                auto input=readInput(camera,world.playerAimOrigin(),inside,fire&&!productionMenu&&!constructionMenu,aim,settings);
                if(productionMenu){input.throttle=0;input.turn=0;input.aim=aim;}
                input.aimChanged=inside&&(!lastSimInside||mouse.x!=lastSimMouse.x||mouse.y!=lastSimMouse.y);
                // Local passenger seat test: arrows aim, right Ctrl fires, right Shift reloads.
                Battlefield::PassengerInput passenger;
                if (world.hasPassenger()) {
                    const float x=float(settings.down(KeyAction::PassengerRight))-float(settings.down(KeyAction::PassengerLeft));
                    const float y=float(settings.down(KeyAction::PassengerDown))-float(settings.down(KeyAction::PassengerUp));
                    passenger.aimChanged=x!=0 || y!=0;
                    if (passenger.aimChanged) passenger.aim=std::atan2(x,-y)*180/pi;
                    passenger.fire=settings.down(KeyAction::PassengerFire);
                    if (settings.pressed(KeyAction::PassengerReload)) world.command(world.localPlayer().id,Battlefield::Action::PassengerReload);
                }
                if (!productionMenu && !constructionMenu && settings.pressed(KeyAction::Reload)) { notice=world.command(world.localPlayer().id,Battlefield::Action::Reload); noticeTime=2.5f; }
                if (!productionMenu&&!constructionMenu&&inside&&settings.pressed(KeyAction::Sentry)) { notice=world.command(world.localPlayer().id,Battlefield::Action::Sentry,input.aim); noticeTime=2.5f; }
                if (!productionMenu&&!constructionMenu&&inside&&settings.pressed(KeyAction::Mine)) { notice=world.command(world.localPlayer().id,Battlefield::Action::Mine,input.aim); noticeTime=2.5f; }
                const double start=GetTime();
                ticks=fixed.advance(dt,[&](float step){world.step(input,step,passenger);lastSimInside=inside;if(inside)lastSimMouse=mouse;});
                simMs=float((GetTime()-start)*1000.0);
                particles.update(ticks*Engine::FixedStep::interval);
                particles.observe(world.units(),ticks*Engine::FixedStep::interval);
                particles.observeBuildings(world.mapData(),ticks*Engine::FixedStep::interval);
                intel.update(world.mapData(),world.units(),world.team(),world.controlled().id,ticks*Engine::FixedStep::interval);
                for(const auto& event:world.events()){
                    particles.onEvent(event);
                    const auto source=(event.type==Engine::EventType::WeaponFired||event.type==Engine::EventType::WeaponReloaded)
                        ?world.entity(event.entity).type:Battlefield::Object::None;
                    audio.event(event,world.playerPosition(),settings,source);
                }
                world.clearEvents();
                camera.target=toVector2(world.playerPosition());
            }
            if(world.needsDeployment(1)&&world.playerHealth()<=0){
                const auto deathTicks=fixed.advance(dt,[&](float step){world.step({},step);});
                intel.update(world.mapData(),world.units(),world.team(),world.controlled().id,deathTicks*Engine::FixedStep::interval);
                world.clearEvents();
            }
            if(paused||tactical||scoreboard||mapTransition||world.needsDeployment(1))intel.update(world.mapData(),world.units(),world.team(),world.controlled().id);
        }
        if(screen==Screen::Game)fog.sync(intel);
        BeginDrawing();
        ClearBackground({17,24,27,255});
        switch (screen) {
        case Screen::Menu:
            switch (UI::mainMenu(skin,sw,sh)) {
            case UI::MenuAction::Training: world.loadTraining(); world.beginDeployment(1); deployment={}; intel.reset(); tacticalView.reset(); tactical=false; scoreboard=false; playtest=false; training=true; paused=false; fixed.reset(); particles.clear(); noticeTime=0; screen=Screen::Game; break;
            case UI::MenuAction::Host: planned="LAN hosting - planned for v0.4"; screen=Screen::Planned; break;
            case UI::MenuAction::Join: planned="LAN joining - planned for v0.4"; screen=Screen::Planned; break;
            case UI::MenuAction::Editor: screen=Screen::Editor; break;
            case UI::MenuAction::Settings: settingsReturn=Screen::Menu;settingsPage={};screen=Screen::Settings; break;
            case UI::MenuAction::Exit: exit=true; break;
            default: break;
            }
            break;
        case Screen::Game: {
            if(world.needsDeployment(1)){
                tactical=false;scoreboard=false;paused=false;fieldPointer.reset();lastSimInside=false;
                if(deployment.draw(world,assets,skin,sw,sh))screen=playtest?Screen::Editor:Screen::Menu;
                break;
            }
            if(scoreboard){if(UI::drawScoreboard(world,skin,sw,sh,settings.label(KeyAction::Class).c_str())){scoreboard=false;fieldPointer.reset();lastSimInside=false;}break;}
            if(tactical){
                if(UI::drawTacticalScreen(world,intel,skin,sw,sh,camera,layout.field,tacticalView,settings.label(KeyAction::Map).c_str(),&fog)){tactical=false;fieldPointer.reset();lastSimInside=false;}
                break;
            }
            camera.target=toVector2(world.playerPosition());
            camera.offset=layout.cameraCenter(); camera.zoom=zoom;
            const double start=GetTime();
            const auto renderStats=Rendering::drawWorld(world,assets,camera,layout.field,grid,teamColor,debug,&particles,&intel,&fog);
            renderMs=float((GetTime()-start)*1000.0);
            const auto hud=UI::drawGameHud(world,assets,skin,layout,playtest,noticeTime>0?notice.c_str():"",zoom,paused,intel,camera,settings,&fog);
            if(hud.tactical&&!constructionMenu){tacticalView.dragging=false;tactical=true;fieldPointer.reset();lastSimInside=false;}
            if(hud.pause){paused=true;fieldPointer.reset();lastSimInside=false;}
            if(hud.resetZoom&&!constructionMenu)zoom=1.f;
            else if(hud.zoomStep&&!constructionMenu)zoom=std::clamp(zoom+hud.zoomStep*.12f,.55f,1.8f);
            Rendering::drawDebugOverlay(world,debug,renderStats,assets.textureCount()+skin.textureCount()+fog.textureCount(),paused?0:ticks,paused?0:simMs,renderMs,GetFrameTime()*1000.f,layout.field,settings);
            if(productionMenu&&!paused&&!tactical&&!scoreboard){
                productionMenu=UI::drawProductionMenu(world,skin,layout,settings,notice,noticeTime);
                if(!productionMenu)fieldPointer.reset();
            }
            if(constructionMenu&&!paused&&!tactical&&!scoreboard){
                constructionMenu=UI::drawConstructionMenu(world,skin,layout,selectedSite,notice,noticeTime);
                if(!constructionMenu)fieldPointer.reset();
            }
            if(paused){switch(UI::pauseMenu(skin,sw,sh,playtest)){
                case UI::PauseAction::Resume:paused=false;break;
                case UI::PauseAction::Settings:settingsReturn=Screen::Game;settingsPage={};screen=Screen::Settings;break;
                case UI::PauseAction::Leave:screen=playtest?Screen::Editor:Screen::Menu;break;
                default:break;
            }}
            break;
        }
        case Screen::Editor:
            switch (editor.draw(assets,world)) {
            case MapEditor::Action::Back: screen=Screen::Menu; break;
            case MapEditor::Action::Match: world.beginDeployment(1); deployment={}; intel.reset(); tacticalView.reset(); tactical=false; scoreboard=false; playtest=false; training=false; paused=false; fixed.reset(); particles.clear(); noticeTime=0; screen=Screen::Game; break;
            case MapEditor::Action::Play: world.beginDeployment(1); deployment={}; intel.reset(); tacticalView.reset(); tactical=false; scoreboard=false; playtest=true; training=false; paused=false; fixed.reset(); particles.clear(); noticeTime=0; screen=Screen::Game; break;
            default: break;
            }
            break;
        case Screen::Settings:
            if(UI::settingsMenu(skin,sw,sh,settings,settingsPage)){
                if(!settings.save(configPath))TraceLog(LOG_WARNING,"Could not save settings");
                screen=settingsReturn;
            }
            break;
        case Screen::Planned:
            if (UI::plannedMenu(skin,sw,sh,planned.c_str())) screen=Screen::Menu;
            break;
        }
        const bool showReticle=screen==Screen::Game&&!paused&&!tactical&&!scoreboard&&!world.needsDeployment(1)&&world.playerHealth()>0&&layout.contains(GetMousePosition());
        if(showReticle&&hoveredSite>=0){if(cursorHidden){ShowCursor();cursorHidden=false;}SetMouseCursor(MOUSE_CURSOR_POINTING_HAND);}
        else if(showReticle&&!productionMenu&&!constructionMenu){SetMouseCursor(MOUSE_CURSOR_DEFAULT);UI::drawCrosshair(world,assets,layout,camera);if(!cursorHidden){HideCursor();cursorHidden=true;}}
        else {SetMouseCursor(MOUSE_CURSOR_DEFAULT);if(cursorHidden){ShowCursor();cursorHidden=false;}}
        EndDrawing();
        const bool audioActive=screen==Screen::Game&&!paused&&!tactical&&!scoreboard&&!world.needsDeployment(1);
        audio.movement(world.units(),world.playerPosition(),settings,audioActive);
        audio.updateRepairAudio(world.repairBeams(),world.units(),world.playerPosition(),settings,
                                audioActive&&!productionMenu&&!constructionMenu&&!mapTransition,dt);
    }
    if(cursorHidden)ShowCursor();
    if(!settings.save(configPath))TraceLog(LOG_WARNING,"Could not save settings");
    return 0;
}
// Vereiste 29: 29. useful member function
// execute beheert de levensduur van venster en audioapparaat.
// Vereiste 48: 48. useful exception handling
// Een fout bij het laden van assets wordt gelogd; daarna sluiten audio en venster.
int GameApplication::execute() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE|FLAG_VSYNC_HINT);
    InitWindow(1280,800,"Annihilation Protocol v0.2.35");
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

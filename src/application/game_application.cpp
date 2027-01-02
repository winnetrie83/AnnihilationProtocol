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
#include "battlefield_loops.hpp"
#include "command_radio.hpp"
#include "soundtrack.hpp"
#include "loading_screen.hpp"
#include "game_settings.hpp"
#include "deployment_menu.hpp"
#include "crosshair.hpp"
#include "lan_lobby.hpp"
#include <algorithm>
#include <cmath>
#include <string>
#include <exception>
#include <stdexcept>

namespace AnnihilationProtocol {
namespace {
Vector2 toVector2(Vec position) { return {position.x,position.y}; }
// Keep the entire world on one pixel grid. Only round the final screen
// translation, so all prefab parts, fog, cursor and hit tests share a transform.
Camera2D followCamera(Vec position,Vector2 center,float zoom){
    Camera2D camera{};
    camera.target=toVector2(position);
    camera.zoom=zoom;
    const float x=center.x-position.x*zoom,y=center.y-position.y*zoom;
    camera.offset={center.x+(std::round(x)-x),center.y+(std::round(y)-y)};
    return camera;
}
Vehicles::Input readInput(Vector2 mouse, Vec position,bool inside,bool fire,float previousAim,const Settings::GameSettings& keys) {
    return {float(keys.down(Settings::Action::Forward))-float(keys.down(Settings::Action::Backward)),
            float(keys.down(Settings::Action::Right))-float(keys.down(Settings::Action::Left)),
            inside?std::atan2(mouse.x-position.x,-(mouse.y-position.y))*180/pi:previousAim,
            fire,true,keys.down(Settings::Action::Sprint)};
}
}
int GameApplication::run() {
    UI::LoadingScreen startup;
    double lastLoadingFrame=-1;
    auto loading=[&](float fraction,const char* stage){
        if(WindowShouldClose())throw std::runtime_error("Loading cancelled");
        const double now=GetTime();
        if(lastLoadingFrame>=0&&now-lastLoadingFrame<.033&&fraction<1.f)return;
        lastLoadingFrame=now;
        startup.draw(fraction,stage);
    };
    loading(0.f,"Starting...");
    Rendering::GameAssets assets([&](float fraction,const char* stage){loading(fraction*.91f,stage);});
    loading(.92f,"Preparing battlefield");
    Battlefield::World world(assets.masks);
    loading(.94f,"Loading interface");
    UI::Skin skin(assets.root());
    MapEditor::Editor editor(skin);
    bool playtest = false, training = false;
    // Local preview only; future multiplayer host assigns team colors.
    auto teamColor=Vehicles::TeamColor::Blue;
    enum class Screen { Menu, Game, Settings, Planned, Editor, Lobby };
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
    float zoom=.85f, noticeTime=0;
    Engine::FixedStep fixed;
    Rendering::DebugOptions debug;
    Rendering::ParticleSystem particles;
    float simMs=0,renderMs=0; unsigned ticks=0;
    std::string notice;
    Camera2D camera{};
    Vector2 lastSimMouse=GetMousePosition();
    bool lastSimInside=false;
    UI::FieldPointer fieldPointer;
    loading(.96f,"Loading audio");
    Resources::SpatialAudio audio(assets.root());
    loading(.98f,"Preparing vehicles and ambience");
    Resources::BattlefieldLoops loops(assets.root());
    loading(.99f,"Connecting ARGUS");
    Resources::CommandRadio radio(assets.root());
    Resources::Soundtrack soundtrack(assets.root());
    bool cursorHidden=false;
    int selectedStructure=-1;
    Network::Lan lan;
    UI::LanLobby lobby(assets);
    bool redeployOpen=false,lanGame=false;
    auto teamOrder=Battlefield::TeamOrderType::Attack;
    auto deploymentActive=[&]{return world.needsDeployment(world.localId())||redeployOpen;};
    auto resetView=[&]{radio.reset();deployment={};redeployOpen=false;intel.reset();tacticalView.reset();tactical=false;scoreboard=false;paused=false;fixed.reset();particles.clear();noticeTime=0;selectedStructure=-1;fieldPointer.reset();lastSimInside=false;};
    auto leaveMatch=[&]{const bool wasLan=lanGame;lan.close();lanGame=false;redeployOpen=false;screen=wasLan?Screen::Menu:playtest?Screen::Editor:Screen::Menu;};
    auto commandLocal=[&](Battlefield::Action action,float aim=0.f)->const char*{
        if(lan.inMatch()){lan.request({Network::Request::Action,int(action),0,aim});return "Request sent";}
        return world.command(world.localId(),action,aim);
    };
    loading(1.f,"Ready");
    while (!WindowShouldClose() && !exit) {
        audio.updateSettings(settings);
        float dt=std::min(GetFrameTime(),.1f);
        lan.poll(world,dt);
        if(screen==Screen::Lobby&&lan.inMatch()){lanGame=true;playtest=training=false;resetView();intel.setFogEnabled(lan.settings().fog);screen=Screen::Game;}
        if(lanGame&&lan.state()==Network::Lan::State::Failed){lanGame=false;screen=Screen::Lobby;resetView();}
        const bool online=lan.inMatch();
        Vehicles::Input frameInput{};frameInput.aim=world.controlled().aim;frameInput.aimChanged=false;
        Battlefield::PassengerInput framePassenger{};
        bool runLocalTick=false;
        if (IsKeyPressed(KEY_F11)) ToggleFullscreen();
        int sw=GetScreenWidth(), sh=GetScreenHeight();
        const auto layout=UI::GameLayout::forWindow(sw,sh);
        const auto mouse=GetMousePosition();
        const bool inside=layout.contains(mouse);
        if(screen!=Screen::Game||paused||tactical||scoreboard||deploymentActive()) {fieldPointer.reset();lastSimInside=false;}
        bool mapTransition=false;
        const Rectangle structurePanel{layout.field.x+10,layout.field.y+10,std::min(330.f,layout.field.width-20),182};
        if(screen!=Screen::Game||deploymentActive())selectedStructure=-1;
        if(screen==Screen::Game&&!paused&&!scoreboard&&!deploymentActive()&&settings.pressed(KeyAction::Map)&&world.radarOnline(world.team())){
            tactical=!tactical;tacticalView.dragging=false;mapTransition=true;fieldPointer.reset();lastSimInside=false;
        }
        if(tactical&&screen==Screen::Game&&!world.radarOnline(world.team())){tactical=false;fieldPointer.reset();lastSimInside=false;}
        if (IsKeyPressed(KEY_ESCAPE)) {
            if (screen==Screen::Game) {
                if(scoreboard){scoreboard=false;mapTransition=true;}
                else if(tactical||mapTransition){tactical=false;mapTransition=true;fieldPointer.reset();lastSimInside=false;}
                else if(redeployOpen&&!deployment.pending){redeployOpen=false;deployment={};mapTransition=true;}
                else if(!deploymentActive())paused=!paused;
            }
            else if (screen!=Screen::Editor&&screen!=Screen::Settings&&screen!=Screen::Lobby) screen=Screen::Menu;
        }
        if (screen==Screen::Game&&!world.matchFinished()) {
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
                for(int i=1;i<14;++i){const auto candidate=static_cast<std::uint8_t>((world.team()+i)%14);if(world.structureStacks(candidate,Battlefield::Object::MainBuilding)>0){world.setPlayerTeam(candidate);break;}}
                teamColor=static_cast<Vehicles::TeamColor>(world.team());
            }
            if (!online && !paused && !tactical && !scoreboard && !mapTransition && settings.pressed(KeyAction::Reset)) { radio.reset(); world.resetBattlefield();if(training)world.setInitialResources(Economy::sandboxStock); redeployOpen=false; selectedStructure=-1; world.beginDeployment(world.localId()); deployment={}; intel.reset(); tacticalView.reset(); fixed.reset(); particles.clear(); noticeTime=0; }
            if(!paused&&!tactical&&!scoreboard&&!mapTransition&&!deploymentActive()&&settings.pressed(KeyAction::Deployment)){
                if(world.canRedeploy(world.localId())){deployment={};redeployOpen=true;fieldPointer.reset();lastSimInside=false;}
                else {notice="Return on foot to your Main Building (300 radius)";noticeTime=3.f;}
            }
            if(!paused&&!tactical&&!mapTransition&&!deploymentActive()&&settings.pressed(KeyAction::Class)){scoreboard=!scoreboard;mapTransition=true;fieldPointer.reset();lastSimInside=false;}
            if(!paused&&!tactical&&!scoreboard&&!mapTransition&&inside)zoom=std::clamp(zoom+GetMouseWheelMove()*.12f,.45f,1.8f);
            camera=followCamera(world.playerPosition(),layout.cameraCenter(),zoom);
            if (!paused && !tactical && !scoreboard && !mapTransition && !deploymentActive()) {
                if (settings.pressed(KeyAction::Interact)) {
                    notice=commandLocal(Battlefield::Action::Interact); noticeTime=2.5f;
                    camera=followCamera(world.playerPosition(),layout.cameraCenter(),zoom);
                }
                if (settings.pressed(KeyAction::MainTurret)) { notice=commandLocal(Battlefield::Action::MainTurret); noticeTime=2.5f; }
                if (settings.pressed(KeyAction::SecondaryTurret)) { notice=commandLocal(Battlefield::Action::SecondaryTurret); noticeTime=2.5f; }
                if (!online && settings.pressed(KeyAction::Passenger)) { notice=commandLocal(Battlefield::Action::Passenger); noticeTime=2.5f; }
                bool structureClick=false;
                if(const auto* c=world.structureCell(selectedStructure);c){
                    const Vec p{float(selectedStructure%world.mapData().width()*Battlefield::tile+c->offsetX),float(world.mapData().physicalY(selectedStructure/world.mapData().width())*Battlefield::tile+c->offsetY)};
                    if(!intel.sees(p)&&c->team!=world.team())selectedStructure=-1;
                }
                const bool overPanel=selectedStructure>=0&&CheckCollisionPointRec(mouse,structurePanel);
                if(inside&&!overPanel&&(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)||IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))){
                    const auto point=GetScreenToWorld2D(mouse,camera);
                    const int index=world.structureAt({point.x,point.y});
                    const auto* c=world.structureCell(index);
                    if(c&&(c->team==world.team()||intel.sees({point.x,point.y}))&&(c->team==world.team()||c->team==Battlefield::neutralTeam||IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))){selectedStructure=index;structureClick=true;}
                    else if(IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))selectedStructure=-1;
                }
                const bool fire=fieldPointer.update(inside&&!overPanel&&!structureClick,IsMouseButtonPressed(MOUSE_BUTTON_LEFT),IsMouseButtonDown(MOUSE_BUTTON_LEFT));
                const float aim=world.secondarySelected()?world.controlled().secondary.aim:world.controlled().aim;
                const auto cursor=GetScreenToWorld2D(mouse,camera);
                if(settings.pressed(KeyAction::OrderType)){
                    teamOrder=Battlefield::TeamOrderType((unsigned(teamOrder)+1)%unsigned(Battlefield::TeamOrderType::Count));
                    notice=std::string("Team order: ")+Battlefield::teamOrderName(teamOrder);noticeTime=3.f;
                }
                if(inside&&settings.pressed(KeyAction::OrderSend)){
                    if(online){lan.request({Network::Request::Order,int(cursor.x),int(cursor.y),float(unsigned(teamOrder))});notice="Team order sent";}
                    else notice=world.issueTeamOrder(world.localId(),teamOrder,{cursor.x,cursor.y});
                    noticeTime=3.f;
                }
                auto input=readInput(cursor,world.playerAimOrigin(),inside,fire,aim,settings);
                input.aimChanged=inside&&(!lastSimInside||mouse.x!=lastSimMouse.x||mouse.y!=lastSimMouse.y);
                // Local passenger seat test: arrows aim, right Ctrl fires, right Shift reloads.
                Battlefield::PassengerInput passenger;
                if (!online && world.hasPassenger()) {
                    const float x=float(settings.down(KeyAction::PassengerRight))-float(settings.down(KeyAction::PassengerLeft));
                    const float y=float(settings.down(KeyAction::PassengerDown))-float(settings.down(KeyAction::PassengerUp));
                    passenger.aimChanged=x!=0 || y!=0;
                    if (passenger.aimChanged) passenger.aim=std::atan2(x,-y)*180/pi;
                    passenger.fire=settings.down(KeyAction::PassengerFire);
                    if (settings.pressed(KeyAction::PassengerReload)) commandLocal(Battlefield::Action::PassengerReload);
                }
                if (settings.pressed(KeyAction::Reload)) { notice=commandLocal(Battlefield::Action::Reload); noticeTime=2.5f; }
                if (inside&&settings.pressed(KeyAction::Sentry)) { notice=commandLocal(Battlefield::Action::Sentry,input.aim); noticeTime=2.5f; }
                if(inside&&settings.pressed(KeyAction::Grenade)){notice=commandLocal(Battlefield::Action::Grenade,input.aim);noticeTime=2.5f;}
                if (inside&&settings.pressed(KeyAction::Mine)) { notice=commandLocal(Battlefield::Action::Mine,input.aim); noticeTime=2.5f; }
                // Mine and sentry placements above use the direction from the soldier.
                // For firing, aim the offset barrel itself through the cursor.
                if(inside&&!world.inTank()){
                    const float heading=input.aim;
                    input.aim=Battlefield::infantryAim(world.controlled(),{cursor.x,cursor.y});
                    // WASD stays relative to the cursor, even when the gun is off centre.
                    if(input.throttle!=0.f||input.turn!=0.f){
                        const float move=std::atan2(input.turn,input.throttle)+(heading-input.aim)*pi/180.f;
                        input.throttle=std::cos(move);
                        input.turn=std::sin(move);
                    }
                }
                frameInput=input;framePassenger=passenger;runLocalTick=true;
                lastSimInside=inside;if(inside)lastSimMouse=mouse;
            }
            if(!paused&&(deploymentActive()||tactical||scoreboard||mapTransition))runLocalTick=true;
        }
        // Menus never pause a LAN match. The host supplies the only simulation clock.
        if((online&&(!lan.singleplayer()||(!paused&&screen==Screen::Game)))||(!online&&screen==Screen::Game&&!world.matchFinished()&&runLocalTick)){
            const double start=GetTime();
            if(online){if(!world.matchFinished())lan.updateInput(frameInput);ticks=lan.advance(world,dt);}
            else ticks=fixed.advance(dt,[&](float step){world.step(frameInput,step,framePassenger);});
            simMs=float((GetTime()-start)*1000.0);
            if(online){
                auto result=lan.takeNotice();if(!result.empty()){notice=result;noticeTime=3.f;}
                bool success=false;
                if(lan.takeDeploymentResult(result,success)){
                    deployment.pending=false;deployment.notice=result;
                    if(success){redeployOpen=false;deployment={};}
                }
            }
            if(screen==Screen::Game){
                particles.update(ticks*Engine::FixedStep::interval);
                particles.observe(world.units(),ticks*Engine::FixedStep::interval);
                particles.observeRockets(world.projectiles(),ticks*Engine::FixedStep::interval);
                intel.update(world.mapData(),world.units(),world.team(),world.controlled().id,ticks*Engine::FixedStep::interval);
                for(const auto& event:world.events()){
                    const auto source=(event.type==Engine::EventType::WeaponFired||event.type==Engine::EventType::WeaponReloaded)?world.entity(event.entity).type:Battlefield::Object::None;
                    particles.onEvent(event,source);
                    if(!paused||world.matchFinished())radio.event(event,world.team(),world.localId(),settings);
                    if(paused||tactical||scoreboard||world.matchFinished()||
                       (deploymentActive()&&world.playerState(world.localId()).deathRemaining<=0))continue;
                    using E=Engine::EventType;
                    // Do not announce a hidden mine, sentry or construction site to opponents.
                    if(event.type==E::MinePlaced&&event.player!=world.localId())continue;
                    if((event.type==E::SentryDeployed||event.type==E::SentryDismantled||event.type==E::UnitCaptured||
                        event.type==E::ConstructionStarted||event.type==E::ConstructionReady)&&
                       event.player!=world.localId()&&(!intel.sees(event.position)||world.concealed(event.position)))continue;
                    audio.event(event,world.playerPosition(),settings,source);
                }
                camera=followCamera(world.playerPosition(),layout.cameraCenter(),zoom);
            }
            world.clearEvents();
        }else if(screen==Screen::Game)intel.update(world.mapData(),world.units(),world.team(),world.controlled().id);
        if(redeployOpen&&!world.needsDeployment(world.localId())&&!world.canRedeploy(world.localId())){redeployOpen=false;deployment={};}
        if(screen==Screen::Game)fog.sync(intel);
        skin.volume(settings.muted?0.f:settings.interfaceVolume);
        BeginDrawing();
        ClearBackground(UI::Theme::background);
        switch (screen) {
        case Screen::Menu:
            switch (UI::mainMenu(skin,sw,sh,settings.commander)) {
            case UI::MenuAction::Host: lobby.open(true,lan,settings.commander);screen=Screen::Lobby;break;
            case UI::MenuAction::Join: lobby.open(false,lan,settings.commander);screen=Screen::Lobby;break;
            case UI::MenuAction::Arena:
                lan.close();lanGame=false;playtest=false;training=true;world.loadArena();world.setCallsign(1,settings.commander);
                resetView();intel.setFogEnabled(false);world.beginDeployment(1);screen=Screen::Game;break;
            case UI::MenuAction::Editor: screen=Screen::Editor; break;
            case UI::MenuAction::Settings: settingsReturn=Screen::Menu;settingsPage={};screen=Screen::Settings; break;
            case UI::MenuAction::Exit: exit=true; break;
            default: break;
            }
            break;
        case Screen::Lobby: if(lobby.draw(lan,world,skin,sw,sh))screen=Screen::Menu;break;
        case Screen::Game: {
            if(world.matchFinished()){
                // A LAN match can finish while Settings is open. The result is idempotent.
                radio.result(world.winningTeam(),world.team());
                if(UI::drawScoreboard(world,skin,sw,sh,settings.label(KeyAction::Class).c_str())){if(lanGame)leaveMatch();else screen=Screen::Editor;}
                break;
            }
            if(deploymentActive()){
                tactical=false;scoreboard=false;paused=false;fieldPointer.reset();lastSimInside=false;
                const float deathRemaining=world.playerState(world.localId()).deathRemaining;
                if(deathRemaining>0.f){
                    redeployOpen=false;selectedStructure=-1;
                    camera=followCamera(world.playerPosition(),layout.cameraCenter(),zoom);
                    Rendering::drawWorld(world,assets,camera,layout.field,grid,teamColor,debug,&particles,&intel,&fog,-1);
                    DrawRectangle(0,0,sw,sh,Fade(BLACK,.72f));
                    const float w=std::min(460.f,float(sw-32)),x=(sw-w)/2.f,y=(sh-180.f)/2.f;
                    skin.panel({x,y,w,180});
                    UI::Skin::label("YOU DIED",{x+12,y+18,w-24,62},42,RED,true);
                    UI::Skin::label("Preparing for redeployment",{x+12,y+89,w-24,30},20,LIGHTGRAY,true);
                    skin.bar({x+32,y+137,w-64,12},1.f-deathRemaining/Players::deathScreenDelay);
                    break;
                }
                auto purchase=[&](Battlefield::Object type,Battlefield::Object vehicle){
                    if(online){lan.request({Network::Request::Deploy,int(type),int(vehicle),0});deployment.pending=true;deployment.notice.clear();}
                    else {const auto* error=world.deployPlayer(world.localId(),type,vehicle);if(error)deployment.notice=error;else {redeployOpen=false;deployment={};}}
                };
                auto action=deployment.draw(world,assets,skin,sw,sh,redeployOpen&&!world.needsDeployment(world.localId()),purchase);
                if(action==UI::DeploymentAction::Insufficient)radio.insufficient(settings);
                if(action==UI::DeploymentAction::Cancel){redeployOpen=false;deployment={};}
                if(action==UI::DeploymentAction::Leave)leaveMatch();
                break;
            }
            if(scoreboard){if(UI::drawScoreboard(world,skin,sw,sh,settings.label(KeyAction::Class).c_str())){scoreboard=false;fieldPointer.reset();lastSimInside=false;}break;}
            if(tactical){
                if(UI::drawTacticalScreen(world,intel,skin,sw,sh,camera,layout.field,tacticalView,settings.label(KeyAction::Map).c_str(),&fog)){tactical=false;fieldPointer.reset();lastSimInside=false;}
                break;
            }
            camera=followCamera(world.playerPosition(),layout.cameraCenter(),zoom);
            const double start=GetTime();
            const auto renderStats=Rendering::drawWorld(world,assets,camera,layout.field,grid,teamColor,debug,&particles,&intel,&fog,selectedStructure);
            renderMs=float((GetTime()-start)*1000.0);
            const auto hud=UI::drawGameHud(world,assets,skin,layout,playtest,noticeTime>0?notice.c_str():"",zoom,paused,intel,camera,settings,&fog,online,lan.singleplayer());
            if(const auto* site=world.structureCell(selectedStructure);site&&!paused){
                using namespace Battlefield;
                const auto& spec=structureSpec(site->object);
                skin.panel(structurePanel);
                const float x=structurePanel.x,y=structurePanel.y,w=structurePanel.width;
                UI::Skin::label(objectCatalog[int(baseStructure(site->object))].name,{x+8,y+5,w-48,22},19);
                if(skin.button("X",{x+w-34,y+5,28,25}))selectedStructure=-1;
                if(site->buildRemaining>0){UI::Skin::label(TextFormat("Building: %.1f s",site->buildRemaining),{x+8,y+33,w-16,22},16);skin.bar({x+8,y+67,w-16,14},1-site->buildRemaining/spec.buildSeconds);}
                else if(isStructurePlatform(site->object)){
                    UI::Skin::label(site->team==neutralTeam?"Neutral - Engineer only":site->team==world.team()?"Captured - ready to build":"Enemy - Engineer only",{x+8,y+32,w-16,22},15);
                    if(site->team!=world.team())
                        UI::Skin::label(TextFormat("Capture: %.0f s | Radius: %.0f",spec.captureSeconds,captureRange),{x+8,y+55,w-16,22},14);
                    const Rectangle buildButton{x+8,y+80,w-16,32};
                    const bool own=site->team==world.team(),affordable=world.canAfford(world.team(),spec.cost);
                    if(own&&!affordable&&!paused&&CheckCollisionPointRec(GetMousePosition(),buildButton)&&IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
                        radio.insufficient(settings);
                        notice="Insufficient resources";noticeTime=2.f;
                    }
                    if(skin.button(("Build: "+Economy::costLabel(spec.cost)).c_str(),buildButton,own&&affordable&&!paused)){
                        if(online){lan.request({Network::Request::Build,selectedStructure,0,0});notice="Request sent";}
                        else {const auto* error=world.startConstruction(world.localId(),selectedStructure);notice=error?error:"Construction started";}
                        noticeTime=3.f;
                    }
                }else{
                    UI::Skin::label(TextFormat("HP: %d / %d",site->structureHealth,spec.health),{x+8,y+33,w-16,22},16);
                    skin.bar({x+8,y+57,w-16,10},float(site->structureHealth)/spec.health);
                    if(site->team==world.team()){
                        const int stacks=world.structureStacks(site->team,site->object);
                        UI::Skin::label(TextFormat("Team stacks: %d / %d",stacks,spec.maxStacks),{x+8,y+72,w-16,20},15);
                        std::string effect;
                        switch(site->object){
                        case Object::MainBuilding:effect=TextFormat("+%.0f credits/s | Spawn radius %.0f",stacks*spec.income,spawnRadius);break;
                        case Object::MetalProcessingPlant:effect=TextFormat("+%.0f metal/s",stacks*spec.income);break;
                        case Object::ElectronicsPlant:effect=TextFormat("+%.0f electronics/s",stacks*spec.income);break;
                        case Object::OilRefinery:effect=TextFormat("+%.0f oil/s | +%.0f%% speed",stacks*spec.income,100*stacks*spec.effect);break;
                        case Object::EnergyPlant:effect=TextFormat("+%.0f%% respawn and turret fire rate",100*stacks*spec.effect);break;
                        case Object::Hospital:case Object::VehicleRepairCenter:effect=TextFormat("%.0f%% HP/s | up to %.0f%% nearby",100*stacks*spec.effect,200*stacks*spec.effect);break;
                        case Object::RadarStation:effect="Minimap and tactical map online";break;
                        default:break;
                        }
                        UI::Skin::label(effect.c_str(),{x+8,y+101,w-16,22},15,LIME);
                        if(site->object==Object::MainBuilding){
                            UI::Skin::label(world.structureStacks(site->team,Object::ElectronicsPlant)>0?
                                "Electronics Plant active":
                                TextFormat("EL reserve: 1 / %.0f s (max %d)",1.f/hqEmergencyElectronicsRate,Players::engineerElectronicsCost),
                                {x+8,y+122,w-16,22},13,LIME);
                            if(world.canRedeploy(world.localId())&&skin.button(("Deployment ("+settings.label(KeyAction::Deployment)+")").c_str(),{x+8,y+150,w-16,25})){redeployOpen=true;deployment={};}
                        }
                    }else UI::Skin::label("Enemy structure",{x+8,y+72,w-16,22},15);
                }
            }
            if(online&&!lan.singleplayer()){
                const char* connection=lan.reconnecting()?"LAN paused - reconnecting":lan.latency()>=0?TextFormat("LAN %d ms",lan.latency()):"LAN connected";
                UI::Skin::label(connection,{layout.field.x+10,layout.field.y+6,200,22},14,lan.reconnecting()?ORANGE:SKYBLUE);
            }
            if(hud.tactical){tacticalView.dragging=false;tactical=true;fieldPointer.reset();lastSimInside=false;}
            if(hud.pause){paused=true;fieldPointer.reset();lastSimInside=false;}
            if(hud.resetZoom)zoom=.85f;
            else if(hud.zoomStep)zoom=std::clamp(zoom+hud.zoomStep*.12f,.45f,1.8f);
            Rendering::drawDebugOverlay(world,debug,renderStats,assets.textureCount()+skin.textureCount()+fog.textureCount(),paused?0:ticks,paused?0:simMs,renderMs,GetFrameTime()*1000.f,layout.field,settings);
            if(debug.overlay&&online&&lan.isHost()&&!paused){
                const auto plans=lan.aiDebug(world);
                if(!plans.empty()&&layout.field.width>=220&&layout.field.height>280){
                    const int width=std::min(310,int(layout.field.width)-20);
                    const int x=int(layout.field.x+layout.field.width)-width-10;
                    const int y=int(layout.field.y)+(layout.field.width<640?232:10);
                    const int count=std::min(int(plans.size()),std::max(0,(int(layout.field.y+layout.field.height)-y-42)/25));
                    DrawRectangle(x,y,width,32+25*count,Fade(BLACK,.86f));
                    DrawRectangleLines(x,y,width,32+25*count,DARKGRAY);
                    UI::drawText("TEAM AI / HOST DEBUG",x+8,y+7,15,GOLD);
                    for(int i=0;i<count;++i){const auto& entry=plans[i];const auto& plan=entry.second;
                        const auto& unit=world.entity(world.playerState(entry.first).controlled());
                        UI::drawText(TextFormat("AI %u | %s | HP %d | %u%s%s",entry.first,plan.task,unit.health,plan.waypoints,plan.routeComplete?"":"+ ",plan.stuck?"!":""),x+8,y+31+i*25,12,RAYWHITE);
                    }
                }
            }
            if(paused){switch(UI::pauseMenu(skin,sw,sh,playtest,online&&!lan.singleplayer())){
                case UI::PauseAction::Resume:paused=false;break;
                case UI::PauseAction::Settings:settingsReturn=Screen::Game;settingsPage={};screen=Screen::Settings;break;
                case UI::PauseAction::Leave:leaveMatch();break;
                default:break;
            }}
            break;
        }
        case Screen::Editor:
            switch (editor.draw(assets,world)) {
            case MapEditor::Action::Back: screen=Screen::Menu; break;
            case MapEditor::Action::Match: redeployOpen=false;world.beginDeployment(world.localId()); deployment={}; intel.reset(); tacticalView.reset(); tactical=false; scoreboard=false; playtest=false; training=false; paused=false; fixed.reset(); particles.clear(); noticeTime=0; screen=Screen::Game; break;
            case MapEditor::Action::Play: redeployOpen=false;world.beginDeployment(world.localId()); deployment={}; intel.reset(); tacticalView.reset(); tactical=false; scoreboard=false; playtest=true; training=false; paused=false; fixed.reset(); particles.clear(); noticeTime=0; screen=Screen::Game; break;
            default: break;
            }
            break;
        case Screen::Settings:
            settingsPage.trackTitle=soundtrack.title();
            if(UI::settingsMenu(skin,sw,sh,settings,settingsPage)){
                if(!settings.save(configPath))TraceLog(LOG_WARNING,"Could not save settings");
                screen=settingsReturn;
            }
            break;
        case Screen::Planned:
            if (UI::plannedMenu(skin,sw,sh,planned.c_str())) screen=Screen::Menu;
            break;
        }
        const bool showReticle=screen==Screen::Game&&!world.matchFinished()&&!paused&&!tactical&&!scoreboard&&!deploymentActive()&&world.playerHealth()>0&&layout.contains(GetMousePosition());
        if(showReticle){SetMouseCursor(MOUSE_CURSOR_DEFAULT);UI::drawCrosshair(world,assets,layout,camera);if(!cursorHidden){HideCursor();cursorHidden=true;}}
        else {if(!cursorHidden){HideCursor();cursorHidden=true;}skin.cursor();}
        EndDrawing();
        const bool game=screen==Screen::Game;
        const bool listening=game&&!paused&&!tactical&&!scoreboard&&!world.matchFinished()&&!settings.muted&&settings.master>0;
        const bool audioActive=listening&&!deploymentActive()&&!mapTransition;
        // Let the final impact finish over the death view. The deployment menu is quiet.
        const bool dying=listening&&world.playerState(world.localId()).deathRemaining>0;
        audio.movement(world,intel,settings,audioActive,dying);
        audio.updateFootstepsAndRockets(world,intel,settings,audioActive,dt);
        audio.updateRepairAudio(world,intel,settings,audioActive,dt);
        loops.update(world,settings,intel,audioActive,dt);
        // Team warnings also reach the deployment, tactical and results screens.
        const bool gameSettings=screen==Screen::Settings&&settingsReturn==Screen::Game;
        radio.update(world.team(),world.radarOnline(world.team()),game||gameSettings,
                     gameSettings||(paused&&!world.matchFinished()),settings,dt);
        radio.preview(settings,screen==Screen::Settings&&settingsPage.tab==1,settingsPage.previewVoice);

        // Stay in the same playlist through deployment, map, scoreboard and settings.
        using Resources::MusicScene;
        const auto scene=(game||gameSettings)?MusicScene::Match:
                         screen==Screen::Editor?MusicScene::Editor:MusicScene::Menu;
        const bool quieter=game&&(paused||tactical||scoreboard||deploymentActive()||world.matchFinished());
        const bool nextTrack=screen==Screen::Settings&&settingsPage.tab==1&&settingsPage.nextTrack;
        soundtrack.update(scene,settings,radio.talking(),quieter,nextTrack,dt);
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
    InitWindow(1280,800,"Annihilation Protocol v0.5.1");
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



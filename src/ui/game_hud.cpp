#include "game_hud.hpp"
#include "team_color.hpp"
#include "combat_units.hpp"
#include "raylib.h"
#include <algorithm>

namespace UI {
namespace {
void bar(int x,int y,int width,int height,float fraction,Color color) {
    DrawRectangle(x,y,width,height,{45,54,46,255});
    DrawRectangle(x,y,int(width*std::clamp(fraction,0.f,1.f)),height,color);
    DrawRectangleLines(x,y,width,height,{110,122,105,255});
}
const char* weaponName(const Battlefield::World& world) {
    if (world.inMammoth()) return world.secondarySelected()?"MAG":"Twin cannon";
    if (world.inTank()) return "Cannon";
    switch (world.infantry().type) {
    case Battlefield::Object::PistolSoldier: return "Sidearm";
    case Battlefield::Object::ShotgunSoldier: return "Shotgun";
    case Battlefield::Object::RifleSoldier: return "Machine rifle";
    case Battlefield::Object::BazookaSoldier: return "Rocket launcher";
    case Battlefield::Object::PhantomSoldier: return "Silenced pistol";
    default: return "Support weapon";
    }
}
const char* className(const Battlefield::World& world) {
    return world.inTank()?"Vehicle":Battlefield::roleName(world.infantry().type);
}
const char* classAbility(const Battlefield::World& world) {
    return world.inTank()?"" : Battlefield::roleAbilitySummary(world.infantry().type);
}
}
void drawGameHud(const Battlefield::World& world,int sw,int sh,bool playtest,const char* message) {
    const auto& ammo=world.playerAmmo();
    const bool alive=world.playerHealth()>0;
    DrawRectangle(0,0,sw,64,Fade(BLACK,.84f));
    DrawText(playtest?"MAP PLAYTEST":"TRAINING RANGE",14,10,20,RAYWHITE);
    const char* team=Vehicles::teamColorNames.at(world.team());
    DrawText(TextFormat("Team: %s  |  %s",team,world.playerName()),14,36,16,LIGHTGRAY);
    const char* score=TextFormat("Shots: %u   Targets: %u",world.shotCount(),world.destroyedCount());
    DrawText(score,sw-14-MeasureText(score,18),23,18,RAYWHITE);

    const char* hint=!alive?"Destroyed - F2 to reset":world.inTank()?"E: exit tank":world.nearbyTank()?"E: enter highlighted tank":Battlefield::canDriveVehicles(world.infantry().type)?"Vehicle class: find an empty tank":"This class fights on foot";
    if (*message) DrawText(message,14,74,18,GOLD);
    DrawText(hint,14,98,17,alive?RAYWHITE:RED);

    const int panelY=sh-168;
    DrawRectangle(0,panelY,sw,168,Fade(BLACK,.86f));
    DrawRectangle(0,panelY,sw,1,{105,121,96,255});
    const int healthWidth=std::min(240,sw/3-24);
    DrawText("HEALTH",14,panelY+10,15,LIGHTGRAY);
    DrawText(TextFormat("%d / %d",world.playerHealth(),world.maxPlayerHealth()),14,panelY+28,24,RAYWHITE);
    const float hp=float(world.playerHealth())/world.maxPlayerHealth();
    bar(14,panelY+58,healthWidth,12,hp,hp>.35f?Color{105,170,80,255}:RED);

    const int ammoX=sw/3+10;
    const int ammoWidth=std::min(235,sw/3-24);
    DrawText(TextFormat("%s  |  Loaded / Reserve",weaponName(world)),ammoX,panelY+10,15,LIGHTGRAY);
    DrawText(TextFormat("%d / %d",ammo.loaded(),ammo.remaining()),ammoX,panelY+28,24,ammo.empty()?RED:GOLD);
    const char* status=!alive?"Disabled":ammo.reloading()?"Reloading...":ammo.empty()?"Out of ammunition":ammo.loaded()==ammo.capacity()?"Magazine full":ammo.remaining()==0?"No reserve ammunition":"R: reload";
    DrawText(status,ammoX,panelY+57,15,ammo.empty()?RED:LIGHTGRAY);
    if (alive && ammo.reloading()) bar(ammoX,panelY+77,ammoWidth,8,ammo.reloadProgress(),GOLD);

    const int infoX=2*sw/3+10;
    DrawText("CLASS / EQUIPMENT",infoX,panelY+10,15,LIGHTGRAY);
    DrawText(world.inMammoth()?(world.hasPassenger()?"Crew: 2 / 2":"Crew: 1 / 2"):world.inTank()?"Crew: 1 / 1":className(world),infoX,panelY+31,20,RAYWHITE);
    if (world.inMammoth()) {
        const auto& mag=world.passengerAmmo();
        const auto& main=world.mainTankAmmo();
        DrawText(TextFormat("1 Main: %d/%d  2 MAG: %d/%d",main.loaded(),main.remaining(),mag.loaded(),mag.remaining()),infoX,panelY+57,14,LIGHTGRAY);
        DrawText(world.hasPassenger()?"MAG: P2 control":"P: test passenger",infoX,panelY+77,14,GOLD);
    } else {
        DrawText(classAbility(world),infoX,panelY+57,14,LIGHTGRAY);
        if (Battlefield::canDeploySentry(world.infantry().type))
            DrawText(world.hasSentry()?"Q: deploy sentry":"Sentry already used",infoX,panelY+78,14,GOLD);
        else if (Battlefield::canLayMine(world.infantry().type))
            DrawText(TextFormat("M: mine  (%d left)",world.mineCount()),infoX,panelY+78,14,GOLD);
        else if (Battlefield::isStealth(world.infantry().type))
            DrawText(world.infantry().camouflaged?"Camouflage active":"Hold still 3s to camouflage",infoX,panelY+78,14,GOLD);
        else DrawText("F3: change class",infoX,panelY+78,14,GOLD);
    }
    DrawRectangle(12,panelY+104,sw-24,1,{75,90,75,255});
    DrawText(world.inTank()?"W/S Drive  A/D Turn  Mouse Aim/Fire  E Exit  R Reload":"W/S Forward-back  A/D Strafe  Mouse Aim/Fire  E Enter  R Reload  F3 Class",14,panelY+112,15,RAYWHITE);
    DrawText(world.inMammoth()?(world.hasPassenger()?"P2: arrows aim | Right Ctrl fire | Right Shift reload | P leave":"1 Main / 2 MAG | P local passenger | F2 Reset | ESC Pause"):
             "Q Sentry (Assault)  M Mine (Engineer)  F4 Team test  F2 Reset  ESC Pause",14,panelY+134,14,LIGHTGRAY);
}
}

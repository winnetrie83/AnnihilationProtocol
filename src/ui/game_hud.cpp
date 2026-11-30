#include "game_hud.hpp"
#include "team_color.hpp"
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
    case Battlefield::Object::PistolSoldier: return "Pistol";
    case Battlefield::Object::ShotgunSoldier: return "Shotgun";
    case Battlefield::Object::BazookaSoldier: return "Bazooka";
    default: return "Rifle";
    }
}
}
void drawGameHud(const Battlefield::World& world,int sw,int sh,bool playtest,const char* message) {
    const auto& ammo=world.playerAmmo();
    const bool alive=world.playerHealth()>0;
    DrawRectangle(0,0,sw,58,Fade(BLACK,.82f));
    DrawText(playtest?"MAP PLAYTEST":"TRAINING RANGE",14,9,20,RAYWHITE);
    const char* team=Vehicles::teamColorNames.at(world.team());
    DrawText(TextFormat("Team: %s  |  %s",team,world.playerName()),14,34,16,LIGHTGRAY);
    const char* score=TextFormat("Shots: %u   Targets: %u",world.shotCount(),world.destroyedCount());
    DrawText(score,sw-14-MeasureText(score,18),20,18,RAYWHITE);

    const char* hint=!alive?"Destroyed - F2 to reset":world.inTank()?"E: exit tank":world.nearbyTank()?"E: enter highlighted tank":world.hasSentry()?"Q: deploy sentry in aim direction":"Sentry used";
    if (*message) DrawText(message,14,66,18,GOLD);
    DrawText(hint,14,90,17,alive?RAYWHITE:RED);

    // Bottom HUD uses fixed-size readable sections, also at the 800x600 minimum.
    const int panelY=sh-144;
    DrawRectangle(0,panelY,sw,144,Fade(BLACK,.84f));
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
    DrawText("EQUIPMENT",infoX,panelY+10,15,LIGHTGRAY);
    DrawText(world.inMammoth()?(world.hasPassenger()?"Crew: 2 / 2":"Crew: 1 / 2"):world.inTank()?"Vehicle occupied":"Infantry",infoX,panelY+32,18,RAYWHITE);
    if (world.inMammoth()) {
        const auto& mag=world.passengerAmmo();
        const auto& main=world.mainTankAmmo();
        DrawText(TextFormat("1 Main: %d/%d  2 MAG: %d/%d",main.loaded(),main.remaining(),mag.loaded(),mag.remaining()),infoX,panelY+57,14,LIGHTGRAY);
        DrawText(world.hasPassenger()?"MAG: P2 control":"P: test passenger",infoX,panelY+77,14,GOLD);
    } else DrawText(world.hasSentry()?"Sentry: 1 available":"Sentry: 0 available",infoX,panelY+58,16,LIGHTGRAY);
    DrawRectangle(12,panelY+92,sw-24,1,{75,90,75,255});
    DrawText(world.inTank()?"W/S Drive  A/D Turn  Mouse Aim/Fire  E Exit  R Reload":"WASD Move  Mouse Aim/Fire  E Enter  Q Sentry  R Reload  F3 Weapon",14,panelY+101,15,RAYWHITE);
    DrawText(world.inMammoth()?(world.hasPassenger()?"P2: arrows aim | Right Ctrl fire | Right Shift reload | P leave":"1 Main / 2 MAG | P local passenger | F2 Reset | ESC Pause"):"Wheel Zoom  G Grid  F2 Reset  F4 Team test (on foot)  ESC Pause",14,panelY+122,14,LIGHTGRAY);
}
}

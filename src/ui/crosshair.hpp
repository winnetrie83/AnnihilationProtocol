#pragma once
#include "game_assets.hpp"
#include "game_layout.hpp"
#include "world.hpp"
#include "weapon_balance.hpp"
#include "ui_skin.hpp"
namespace UI {
inline Weapons::ProjectileType selectedProjectile(const Battlefield::World& world){
    return world.secondarySelected()?Weapons::ProjectileType::Mag:Battlefield::unitSpec(world.controlled().type).projectile;
}
// Show actual gameplay spread, including the fixed shotgun pellet fan.
inline float crosshairSpread(const Battlefield::CombatUnit& unit,Weapons::ProjectileType type){
    const int pellets=type==Weapons::ProjectileType::ShotgunPellet?Battlefield::unitSpec(unit.type).pellets:1;
    return Weapons::spreadDegrees(type,unit.moving)+(pellets-1)*3.5f;
}
inline Color heatColor(const Weapons::MicrowaveHeat& beam){
    if(beam.overheated)return Theme::error;
    return beam.heat>=Weapons::MicrowaveHeat::warningThreshold?Theme::warning:Theme::info;
}
inline void drawCrosshair(const Battlefield::World& world,const Rendering::GameAssets& assets,const GameLayout& layout,Camera2D camera){
    const auto mouse=GetMousePosition();
    if(!layout.contains(mouse)||world.playerHealth()<=0)return;
    if(world.repairSelected()){
        BeginScissorMode(int(layout.field.x),int(layout.field.y),int(layout.field.width),int(layout.field.height));
        const auto& player=world.localPlayer();
        const Color color=player.repairReady()?LIME:GOLD;
        DrawCircleLines(int(mouse.x),int(mouse.y),12,Fade(color,.35f));
        const float fraction=player.repairEnergy/Players::repairEnergyMax;
        if(fraction>0.f)DrawRing(mouse,11.f,13.f,-90.f,360.f*fraction-90.f,44,color);
        DrawLine(int(mouse.x)-7,int(mouse.y),int(mouse.x)+7,int(mouse.y),color);
        DrawLine(int(mouse.x),int(mouse.y)-7,int(mouse.x),int(mouse.y)+7,color);
        EndScissorMode();return;
    }
    const auto& u=world.controlled();const auto projectile=selectedProjectile(world);
    const auto texture=assets.crosshairs.at(static_cast<std::size_t>(projectile));
    const auto aimOrigin=world.playerAimOrigin();
    const auto screen=GetWorldToScreen2D({aimOrigin.x,aimOrigin.y},camera);
    const float distance=std::hypot(mouse.x-screen.x,mouse.y-screen.y);
    const float range=world.secondarySelected()?Vehicles::magRange:world.inTank()?Battlefield::unitSpec(u.type).driver.range:Battlefield::unitSpec(u.type).range;
    const float spread=std::tan(crosshairSpread(u,projectile)*AnnihilationProtocol::pi/180.f)*std::min(distance,range*camera.zoom);
    const float cooldown=world.secondarySelected()?u.secondary.cooldown:u.cooldown;
    const bool microwave=u.type==Battlefield::Object::MicrowaveTank;
    const float interval=world.secondarySelected()?Vehicles::magInterval:world.inTank()?Battlefield::unitSpec(u.type).driver.fireInterval:Battlefield::unitSpec(u.type).interval;
    const float kick=microwave?0.f:std::clamp(cooldown/std::max(.01f,interval),0.f,1.f)*6.f;
    const float size=std::clamp(24.f+spread*1.3f+kick,24.f,86.f);
    const float aim=world.secondarySelected()?u.secondary.aim:u.aim;
    const float desired=std::atan2(mouse.x-screen.x,-(mouse.y-screen.y))*180.f/AnnihilationProtocol::pi;
    const bool aligned=!world.inTank()||std::abs(std::remainder(desired-aim,360.f))<5.f;
    const bool reloading=!microwave&&world.playerAmmo().reloading();
    const Color tint=microwave?heatColor(u.microwave):world.playerAmmo().empty()?Theme::error:
        reloading||!aligned||cooldown>0?Color{244,197,95,255}:Color{210,247,233,255};
    BeginScissorMode(int(layout.field.x),int(layout.field.y),int(layout.field.width),int(layout.field.height));
    Skin::icon(texture,{mouse.x-size*.5f,mouse.y-size*.5f,size,size},tint);
    if(world.inTank()&&!aligned&&distance>8.f){
        const auto d=AnnihilationProtocol::forward(aim);
        const Vector2 actual{screen.x+d.x*distance,screen.y+d.y*distance};
        DrawCircleLines(int(actual.x),int(actual.y),5,Fade(tint,.8f));
    }
    if(microwave){
        // A steady arc shows heat without pulsing at the beam's firing interval.
        const float radius=size*.5f+6.f;
        DrawRing(mouse,radius-3.f,radius+1.f,135.f,405.f,48,Fade(BLACK,.55f));
        if(u.microwave.heat>0.f)
            DrawRing(mouse,radius-2.f,radius,135.f,135.f+270.f*u.microwave.heat,48,tint);
        if(u.microwave.overheated){
            DrawLineEx({mouse.x-5,mouse.y-5},{mouse.x+5,mouse.y+5},2.f,tint);
            DrawLineEx({mouse.x-5,mouse.y+5},{mouse.x+5,mouse.y-5},2.f,tint);
        }
    }else if(reloading){
        DrawRectangle(int(mouse.x-16),int(mouse.y+size*.5f+3),32,4,Fade(BLACK,.85f));
        DrawRectangle(int(mouse.x-16),int(mouse.y+size*.5f+3),int(32*world.playerAmmo().reloadProgress()),4,tint);
    }
    EndScissorMode();
}
}

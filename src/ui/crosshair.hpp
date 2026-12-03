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
inline void drawCrosshair(const Battlefield::World& world,const Rendering::GameAssets& assets,const GameLayout& layout,Camera2D camera){
    const auto mouse=GetMousePosition();
    if(!layout.contains(mouse)||world.playerHealth()<=0)return;
    if(world.repairSelected()){
        BeginScissorMode(int(layout.field.x),int(layout.field.y),int(layout.field.width),int(layout.field.height));
        DrawCircleLines(int(mouse.x),int(mouse.y),12,LIME);
        DrawLine(int(mouse.x)-7,int(mouse.y),int(mouse.x)+7,int(mouse.y),LIME);
        DrawLine(int(mouse.x),int(mouse.y)-7,int(mouse.x),int(mouse.y)+7,LIME);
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
    const auto& ammo=world.playerAmmo();
    const float interval=world.secondarySelected()?Vehicles::magInterval:world.inTank()?Battlefield::unitSpec(u.type).driver.fireInterval:Battlefield::unitSpec(u.type).interval;
    const float kick=std::clamp(cooldown/std::max(.01f,interval),0.f,1.f)*6.f;
    const float size=std::clamp(24.f+spread*1.3f+kick,24.f,86.f);
    const float aim=world.secondarySelected()?u.secondary.aim:u.aim;
    const float desired=std::atan2(mouse.x-screen.x,-(mouse.y-screen.y))*180.f/AnnihilationProtocol::pi;
    const bool aligned=!world.inTank()||std::abs(std::remainder(desired-aim,360.f))<5.f;
    const Color tint=ammo.empty()?Color{245,95,85,255}:ammo.reloading()||!aligned||cooldown>0?Color{244,197,95,255}:Color{210,247,233,255};
    BeginScissorMode(int(layout.field.x),int(layout.field.y),int(layout.field.width),int(layout.field.height));
    Skin::icon(texture,{mouse.x-size*.5f,mouse.y-size*.5f,size,size},tint);
    if(world.inTank()&&!aligned&&distance>8.f){
        const auto d=AnnihilationProtocol::forward(aim);
        const Vector2 actual{screen.x+d.x*distance,screen.y+d.y*distance};
        DrawCircleLines(int(actual.x),int(actual.y),5,Fade(tint,.8f));
    }
    if(ammo.reloading()){
        DrawRectangle(int(mouse.x-16),int(mouse.y+size*.5f+3),32,4,Fade(BLACK,.85f));
        DrawRectangle(int(mouse.x-16),int(mouse.y+size*.5f+3),int(32*ammo.reloadProgress()),4,tint);
    }
    EndScissorMode();
}
}

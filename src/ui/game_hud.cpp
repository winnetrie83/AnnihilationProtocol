#include "game_hud.hpp"
#include "team_color.hpp"
#include <algorithm>
namespace UI {
namespace {
constexpr Color muted{171,191,191,255};
constexpr Color accent{103,220,170,255};
const char* weaponName(const Battlefield::World& world) {
    if (world.inMammoth()) return world.secondarySelected()?"MAG":"Twin cannon";
    if (world.inTank()) return "Cannon";
    switch (world.infantry().type) {
    case Battlefield::Object::PistolSoldier:return "Sidearm";
    case Battlefield::Object::ShotgunSoldier:return "Shotgun";
    case Battlefield::Object::RifleSoldier:return "Machine rifle";
    case Battlefield::Object::BazookaSoldier:return "Rocket launcher";
    case Battlefield::Object::PhantomSoldier:return "Silenced pistol";
    default:return "Support weapon";
    }
}
const char* contextHint(const Battlefield::World& world){
    if(world.playerHealth()<=0)return "Destroyed - F2 to reset";
    if(world.inTank())return "E: leave vehicle";
    if(world.nearbyTank())return "E: enter highlighted vehicle";
    if(Battlefield::canDriveVehicles(world.infantry().type))return "Find an empty vehicle";
    return "On-foot combat";
}
void portrait(const Battlefield::World& world,const Rendering::GameAssets& assets,Rectangle area){
    const auto& unit=world.controlled();
    auto t=assets.unitBodies[Battlefield::unitIndex(unit.type)][unit.team];
    if(!t.id||t.width<=0||t.height<=0)return;
    const float scale=std::min((area.width-12)/t.width,(area.height-12)/t.height);
    const float w=t.width*scale,h=t.height*scale;
    DrawTexturePro(t,{0,0,float(t.width),float(t.height)},
        {area.x+(area.width-w)/2,area.y+(area.height-h)/2,w,h},{0,0},0,unit.alive()?WHITE:GRAY);
}
}
HudActions drawGameHud(const Battlefield::World& world,const Rendering::GameAssets& assets,
                       const Skin& skin,const GameLayout& layout,bool playtest,const char* message,
                       float zoom,bool paused){
    HudActions actions;
    const auto top=layout.top, side=layout.side, bottom=layout.bottom;
    const auto& ammo=world.playerAmmo();
    const bool alive=world.playerHealth()>0;
    skin.panel(top);skin.panel(side);skin.panel(bottom);
    DrawRectangleLinesEx(layout.field,1,{95,119,119,255});
    // Top bar: match identity, team and score; pause stays outside the battlefield.
    const float left=top.x+14, titleWidth=top.width*.41f;
    Skin::label(playtest?"MAP PLAYTEST":"ANNIHILATION PROTOCOL",{left,top.y+4,titleWidth,23},21);
    Skin::label(TextFormat("%s  |  Team: %s",playtest?"Local playtest":"Training range",Vehicles::teamColorNames.at(world.team())),{left,top.y+28,titleWidth,18},14,muted);
    const float pauseX=top.x+top.width-110;
    Skin::label(TextFormat("Shots: %u   Targets: %u",world.shotCount(),world.destroyedCount()),{left+titleWidth+8,top.y+9,pauseX-left-titleWidth-20,34},17,muted,true);
    actions.pause=skin.button("Pause",{pauseX,top.y+9,98,36},!paused);
    // Side bar: selected unit, equipment and zoom controls. All text is width-fitted.
    const float sx=side.x+12, sw=side.width-24, sy=side.y+9;
    auto row=[&](const char* s,float y,int size=15,Color color=RAYWHITE){Skin::label(s,{sx,sy+y,sw,21},size,color);};
    row("ACTIVE UNIT",0,14,accent);
    Rectangle image{sx,sy+25,sw,76};skin.field(image);portrait(world,assets,image);
    row(world.playerName(),105,20);
    row(weaponName(world),129,15,muted);
    skin.divider({sx,sy+154,sw,3});
    row("EQUIPMENT",160,14,accent);
    if(world.inMammoth()){
        row(world.hasPassenger()?"Crew: 2 / 2":"Crew: 1 / 2",183);
        const auto& main=world.mainTankAmmo();const auto& mag=world.passengerAmmo();
        row(TextFormat("1  Main: %d / %d",main.loaded(),main.remaining()),205);
        row(TextFormat("2  MAG: %d / %d",mag.loaded(),mag.remaining()),226);
        row(world.hasPassenger()?"MAG: passenger control":"P: test passenger",247,13,muted);
        row(world.secondarySelected()?"Selected: MAG":"Selected: twin cannon",268,13,muted);
    }else if(world.inTank()){
        row("Crew: 1 / 1",183);row("E: leave vehicle",205,14,muted);
    }else{
        using namespace Battlefield;
        auto type=world.infantry().type;
        if(canDeploySentry(type))row(world.hasSentry()?"Q: deploy sentry":"Sentry used",183);
        else if(canLayMine(type)){
            row(TextFormat("M: mines (%d left)",world.mineCount()),183);
            row("E: capture empty vehicle",205,14,muted);
        }else if(isStealth(type)){
            row(world.infantry().camouflaged?"Camouflage active":"Stand still for 3 seconds",183,14,world.infantry().camouflaged?accent:muted);
            row("Silenced weapon",205,14,muted);
        }else if(canDriveVehicles(type))row("E: drive friendly vehicles",183,14);
        else row("Anti-vehicle fire support",183,14);
        row("F3: change class (test)",247,13,muted);
    }
    const float zy=side.y+side.height-65;
    skin.divider({sx,zy-6,sw,3});
    Skin::label(TextFormat("VIEW ZOOM  %d%%",int(zoom*100+.5f)),{sx,zy,sw,19},14,accent);
    const float bw=(sw-12)/3;
    if(skin.button("-",{sx,zy+22,bw,30},!paused&&zoom>.551f))actions.zoomStep=-1;
    if(skin.button("100%",{sx+bw+6,zy+22,bw,30},!paused))actions.resetZoom=true;
    if(skin.button("+",{sx+2*(bw+6),zy+22,bw,30},!paused&&zoom<1.799f))actions.zoomStep=1;
    // Bottom bar: a single health pool, current magazine and interaction messages.
    const float bx=bottom.x+12, by=bottom.y+7, cw=(bottom.width-40)/3;
    Skin::label("HEALTH",{bx,by,cw-10,15},13,accent);
    Skin::label(TextFormat("%d / %d HP",world.playerHealth(),world.maxPlayerHealth()),{bx,by+16,cw-10,25},22);
    const float hp=float(world.playerHealth())/std::max(1,world.maxPlayerHealth());
    skin.bar({bx,by+45,cw-12,13},hp,hp<=.35f);
    const float ax=bx+cw+8;
    Skin::label("AMMUNITION  /  RESERVE",{ax,by,cw-10,15},13,accent);
    Skin::label(TextFormat("%d / %d",ammo.loaded(),ammo.remaining()),{ax,by+16,cw-10,25},22,ammo.empty()?RED:RAYWHITE);
    skin.bar({ax,by+45,cw-12,13},ammo.reloading()?ammo.reloadProgress():float(ammo.loaded())/std::max(1,ammo.capacity()),ammo.empty(),ammo.reloading());
    const float ix=ax+cw+8;
    Skin::label(!alive?"DISABLED":ammo.reloading()?"RELOADING":ammo.empty()?"OUT OF AMMO":"STATUS",{ix,by,cw-6,15},13,accent);
    Skin::label(contextHint(world),{ix,by+17,cw-6,20},16,alive?RAYWHITE:RED);
    Skin::label(*message?message:"R: reload",{ix,by+39,cw-6,20},14,*message?GOLD:muted);
    skin.divider({bx,by+65,bottom.width-24,2});
    Skin::label(world.inTank()?"W/S Drive  |  A/D Turn  |  Mouse Aim/Fire  |  E Exit  |  R Reload":"W/S Forward/back  |  A/D Strafe  |  Mouse Aim/Fire  |  E Interact  |  R Reload",{bx,by+68,bottom.width-24,16},14);
    Skin::label(world.inMammoth()?(world.hasPassenger()?"P2: arrows aim | Right Ctrl fire | Right Shift reload | P leave | ESC Pause":"1 Main / 2 MAG | P local passenger | F2 Reset | ESC Pause"):"Q Sentry | M Mine | F2 Reset | F3 Class | F4 Team | Wheel Zoom | ESC Pause",{bx,by+86,bottom.width-24,15},13,muted);
    return actions;
}
}

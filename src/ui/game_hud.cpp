#include "game_hud.hpp"
#include "team_color.hpp"
#include "crosshair.hpp"
#include <algorithm>
namespace UI {
namespace {
constexpr Color muted=Theme::muted;
constexpr Color accent=Theme::info;
const char* weaponName(const Battlefield::World& world) {
    if(world.repairSelected())return "Repair beam";
    if (world.inMammoth()) return world.secondarySelected()?"MAG":"Twin cannon";
    if(world.controlled().type==Battlefield::Object::FlamethrowerTank)return "Flamethrower";
    if(world.controlled().type==Battlefield::Object::MicrowaveTank)return "Microwave beam";
    if (world.inTank()) return "Cannon";
    switch (world.infantry().type) {
    case Battlefield::Object::PistolSoldier:return "Shotgun";
    case Battlefield::Object::ShotgunSoldier:return "Pistol";
    case Battlefield::Object::RifleSoldier:return "Machine rifle";
    case Battlefield::Object::BazookaSoldier:return "Rocket launcher";
    case Battlefield::Object::PhantomSoldier:return "Heavy silenced pistol";
    default:return "Support weapon";
    }
}
std::string contextHint(const Battlefield::World& world,const Settings::GameSettings& keys){
    using A=Settings::Action;
    if(world.playerHealth()<=0)return "Destroyed - respawn";
    if(world.inTank())return world.nearFriendlyHQ()&&world.controlled().type!=Battlefield::Object::MicrowaveTank?keys.label(A::Reload)+": HQ ammo top-up":keys.label(A::Interact)+": leave vehicle";
    if(world.infantry().ejectionTime>0.f)return "Emergency ejection - recovering";
    if(world.nearbyLoot())return keys.label(A::Interact)+": open loot crate";
    if(world.nearbySentry())return keys.label(A::Interact)+": dismantle friendly sentry (+12 ME, +5 EL)";
    if(world.repairSelected()){
        if(!world.localPlayer().repairReady())return "Energy depleted";
        return "Friendly tanks and buildings";
    }
    if(world.nearbyTank())return keys.label(A::Interact)+": enter highlighted vehicle";
    if(world.playerAmmo().empty()&&world.hasHQ(world.team()))return keys.label(A::Reload)+": resupply near friendly HQ";
    if(world.canRedeploy(world.localId()))return keys.label(A::Reload)+": HQ ammo | "+keys.label(A::Deployment)+": deploy";
    if(Battlefield::canDriveVehicles(world.infantry().type))return "Find an empty vehicle";
    return "On-foot combat";
}
void drawHeatGauge(const Skin& skin,Texture2D icon,const Weapons::MicrowaveHeat& beam,Rectangle area){
    const auto color=heatColor(beam);
    const float x=area.x,y=area.y,w=area.width;
    Skin::icon(icon,{x,y,15,15},color);
    Skin::label("BEAM HEAT",{x+20,y,w-20,15},13,color);
    // Keep 100% reserved for a real lock and avoid showing 0% until firing is possible.
    const int percent=beam.overheated?int(std::ceil(100.f*beam.heat)):int(100.f*beam.heat);
    Skin::label(TextFormat("%d%%",percent),{x,y+16,w,25},22,color);
    skin.bar({x,y+45,w-2,13},0.f);
    const float width=w-6;
    if(beam.heat>0.f)DrawRectangleRec({x+2,y+47,width*beam.heat,9},color);
    const float marker=x+2+width*Weapons::MicrowaveHeat::warningThreshold;
    DrawRectangleRec({marker-1,y+45,2,13},Theme::row);
    DrawRectangleRec({marker-2,y+43,4,3},Theme::warning);
}
void portrait(const Battlefield::World& world,const Rendering::GameAssets& assets,Rectangle area){
    const auto& unit=world.controlled();
    auto t=assets.unitBody(unit.type,unit.team);
    if(!t.id||t.width<=0||t.height<=0)return;
    const float scale=std::min((area.width-12)/t.width,(area.height-12)/t.height);
    const float w=t.width*scale,h=t.height*scale;
    DrawTexturePro(t,{0,0,float(t.width),float(t.height)},
        {area.x+(area.width-w)/2,area.y+(area.height-h)/2,w,h},{0,0},0,unit.alive()?WHITE:GRAY);
}
}
HudActions drawGameHud(const Battlefield::World& world,const Rendering::GameAssets& assets,
                       const Skin& skin,const GameLayout& layout,bool playtest,const char* message,
                       float zoom,bool paused,const TacticalIntel& intel,Camera2D camera,const Settings::GameSettings& keys,const Rendering::FogOverlay* fog,bool online,bool singleplayer){
    using A=Settings::Action;
    auto key=[&](A a){return keys.label(a);};
    HudActions actions;
    const auto top=layout.top, side=layout.side, bottom=layout.bottom;
    const bool alive=world.playerHealth()>0;
    skin.panel(top);skin.panel(side);skin.panel(bottom);
    DrawRectangleLinesEx(layout.field,1,Theme::edge);
    // Top bar: match identity, team and score; pause stays outside the battlefield.
    const float left=top.x+14, titleWidth=top.width*.30f;
    Skin::label(playtest?"MAP PLAYTEST":"ANNIHILATION PROTOCOL",{left,top.y+4,titleWidth,23},21);
    Skin::label(TextFormat("%s  |  Team: %s",singleplayer?"Singleplayer":online?"LAN match":playtest?"Local playtest":"Local battle",Vehicles::teamColorNames.at(Vehicles::colorForTeam(world.team()))),{left,top.y+28,titleWidth,18},14,muted);
    const float pauseX=top.x+top.width-110;
    const float resourceX=left+titleWidth+8;
    const float resourceW=(pauseX-resourceX-8)/Economy::resourceCount;
    std::array<Rectangle,Economy::resourceCount> resourceAreas{};
    for(std::size_t i=0;i<Economy::resourceCount;++i){
        const auto type=Economy::ResourceType(i);
        const Rectangle r{resourceX+i*resourceW,top.y+6,resourceW,42};resourceAreas[i]=r;
        Skin::icon(assets.resourceIcons[i],{r.x+3,r.y+5,23,23},WHITE);
        Skin::label(TextFormat("%d",world.resources(world.team(),type)),{r.x+29,r.y+2,r.width-30,24},18,GOLD);
        Skin::label(TextFormat("%s +%.1f/s",Economy::shortNames[i],world.incomeRate(world.team(),type)),{r.x+29,r.y+26,r.width-30,14},11,muted);
    }
    actions.pause=skin.button(online?"Menu":"Pause",{pauseX,top.y+9,98,36},!paused);
    // The map is always confined to the sidebar. Compact equipment rows at short heights.
    const float sx=side.x+12, sw=side.width-24, sy=side.y+9;
    const float zy=side.y+side.height-65;
    const float mapH=std::clamp(side.height*.32f,104.f,210.f);
    const bool radarOnline=world.radarOnline(world.team());
    Skin::label(radarOnline?"TACTICAL MAP":"RADAR OFFLINE",{sx,sy,sw-66,20},14,radarOnline?accent:muted);
    actions.tactical=radarOnline&&skin.button((key(A::Map)+" / Map").c_str(),{sx+sw-66,sy,66,21},!paused);
    if(radarOnline) drawTacticalMap(world,intel,skin,{sx,sy+24,sw,mapH},camera,layout.field,false,nullptr,fog);
    else {
        skin.field({sx,sy+24,sw,mapH});
        Skin::label("Build a Radar Station to unlock the minimap",{sx+10,sy+24+mapH/2-10,sw-20,20},14,muted,true);
    }
    const float legendY=sy+mapH+27;
    Skin::label("Ally",{sx,legendY,sw/3,15},12,Theme::friendly,true);
    Skin::label("Enemy",{sx+sw/3,legendY,sw/3,15},12,Theme::hostile,true);
    Skin::label("Empty",{sx+2*sw/3,legendY,sw/3,15},12,Theme::parked,true);
    const float infoY=sy+mapH+46;
    const float available=zy-10-infoY;
    // Wide unit portrait on larger sidebars, small portrait next to name on compact windows.
    const float imageH=available>=260?72.f:42.f;
    const bool tall=available>=260;
    const float imageW=tall?sw:46.f;
    Rectangle image{sx,infoY,imageW,imageH};skin.field(image);portrait(world,assets,image);
    const float textX=tall?sx:sx+imageW+7;
    const float textW=tall?sw:sw-imageW-7;
    const float nameY=tall?infoY+imageH+3:infoY;
    Skin::label(world.playerName(),{textX,nameY,textW-20,21},18);
    const Rectangle unitInfo{textX+textW-18,nameY+2,16,16};
    Skin::icon(assets.infoIcon,unitInfo);
    const auto projectile=selectedProjectile(world);
    const auto weaponTexture=world.repairSelected()?assets.abilityIcon:assets.crosshairs.at(static_cast<std::size_t>(projectile));
    const Rectangle weaponArea{textX,nameY+21,textW,18};
    Skin::icon(weaponTexture,{textX,nameY+22,16,16},accent);
    Skin::label(weaponName(world),{textX+20,nameY+21,textW-20,18},14,muted);
    float y=std::max(infoY+imageH,nameY+39)+3;
    auto row=[&](const char* text,int size=14,Color color=RAYWHITE){
        if(y+17<=zy-8){Skin::label(text,{sx,y,sw,17},size,color);y+=18;}
    };
    if(world.inMammoth()){
        row(world.hasPassenger()?"Crew: 2 / 2":"Crew: 1 / 2");
        const auto& tank=world.controlled();const auto& mag=world.passengerAmmo();
        row(TextFormat("L: %d%%  R: %d%%  Next: %s",tank.ammo.reloading()?int(tank.ammo.reloadProgress()*100):tank.ammo.loaded()*100,tank.rightBarrel.reloading()?int(tank.rightBarrel.reloadProgress()*100):tank.rightBarrel.loaded()*100,tank.nextBarrel==0?"L":"R"),13);
        row(TextFormat("%s MAG: %d / %d",key(A::SecondaryTurret).c_str(),mag.loaded(),mag.remaining()));
        if(online)row(world.localPlayer().passenger?"You control the MAG":world.hasPassenger()?"MAG: teammate control":"Passenger seat available",13,muted);
        else row(world.hasPassenger()?"MAG: passenger control":(key(A::Passenger)+": test passenger").c_str(),13,muted);
        row(world.secondarySelected()?"Selected: MAG":"Selected: twin cannon",13,muted);
    }else if(world.inTank()){
        row("Crew: 1 / 1");row((key(A::Interact)+": leave vehicle").c_str(),14,muted);
    }else{
        using namespace Battlefield;
        auto type=world.infantry().type;
        const Texture2D ability=canLayMine(type)?assets.abilityIcon:canDeploySentry(type)?assets.targetIcon:isStealth(type)?assets.stealthIcon:canDriveVehicles(type)?assets.driveIcon:assets.projectileTextures[std::size_t(Weapons::ProjectileType::BazookaRocket)];
        const float abilityY=y;
        if(y+17<=zy-8)Skin::icon(ability,{sx+sw-16,abilityY,15,15},accent);
        if(canDeploySentry(type))row(world.hasSentry()?(key(A::Sentry)+": deploy sentry").c_str():"Sentry used");
        else if(canLayMine(type)){
            row(TextFormat("%s: mines (%d left)",key(A::Mine).c_str(),world.mineCount()));
            row((key(A::MainTurret)+" Pistol | "+key(A::SecondaryTurret)+" Repair").c_str(),13,muted);
            if(!world.repairSelected())row(TextFormat("Repair energy: %d%%",int(world.localPlayer().repairEnergy*100/Players::repairEnergyMax)),13,accent);
        }else if(isStealth(type)){
            row(world.infantry().camouflaged?"STEALTH ACTIVE":TextFormat("Stealth in %.1f s",std::max(0.f,10.f-world.infantry().stillness)),14,world.infantry().camouflaged?accent:muted);
            row(TextFormat("%s: Plant C4 (%d) | 5 s",key(A::Grenade).c_str(),world.localPlayer().c4),14,muted);
        }else if(canDriveVehicles(type))row((key(A::Interact)+": drive friendly vehicles").c_str());
        else row("Anti-vehicle fire support");
        if(isEngineer(type)||isAssault(type))row(TextFormat("%s: %s (%d)",key(A::Grenade).c_str(),isEngineer(type)?"Smoke":"Frag",world.localPlayer().grenades),13);
    }
    skin.divider({sx,zy-6,sw,3});
    Skin::label(TextFormat("VIEW ZOOM  %d%%",int(zoom*100+.5f)),{sx,zy,sw,19},14,accent);
    const float bw=(sw-12)/3;
    if(skin.button("-",{sx,zy+22,bw,30},!paused&&zoom>.451f))actions.zoomStep=-1;
    if(skin.button("85%",{sx+bw+6,zy+22,bw,30},!paused))actions.resetZoom=true;
    if(skin.button("+",{sx+2*(bw+6),zy+22,bw,30},!paused&&zoom<1.799f))actions.zoomStep=1;
    // Bottom bar: a single health pool, weapon gauge and interaction messages.
    const float bx=bottom.x+12, by=bottom.y+7, cw=(bottom.width-40)/3;
    const Rectangle healthArea{bx,by,cw-10,15};
    Skin::icon(assets.healthIcon,{bx,by,15,15});
    const char* condition=world.controlled().statusLabel();
    Skin::label(alive&&*condition?condition:"HEALTH",{bx+20,by,cw-30,15},13,alive&&*condition?ORANGE:accent);
    Skin::label(TextFormat("%d / %d HP",world.playerHealth(),world.maxPlayerHealth()),{bx,by+16,cw-10,25},22);
    const float hp=float(world.playerHealth())/std::max(1,world.maxPlayerHealth());
    skin.bar({bx,by+45,cw-12,world.inTank()?13.f:8.f},hp,hp<=.35f);
    if(!world.inTank()){
        const auto& foot=world.infantry();
        skin.bar({bx,by+55,cw-12,7},foot.stamina/100.f,foot.sprintExhausted);
        Skin::tooltip(TextFormat("Stamina %.0f%% | hold %s to sprint",foot.stamina,key(A::Sprint).c_str()),{bx,by+55,cw-12,7});
    }
    const float ax=bx+cw+8;
    const Rectangle ammoArea{ax,by,cw-10,58};
    const float ix=ax+cw+8;
    const Rectangle statusArea{ix,by,cw-6,15};
    const auto& unit=world.controlled();
    const bool microwave=unit.type==Battlefield::Object::MicrowaveTank;
    if(microwave){
        const auto& beam=unit.microwave;
        const bool hot=beam.heat>=Weapons::MicrowaveHeat::warningThreshold;
        const Color color=heatColor(beam);
        drawHeatGauge(skin,weaponTexture,beam,ammoArea);
        const bool warning=!alive||beam.overheated||hot;
        Skin::icon(warning?assets.warningIcon:assets.readyIcon,{ix,by,15,15},warning?color:LIME);
        const char* status=!alive?"DISABLED":beam.overheated?"OVERHEATED":hot?"HIGH HEAT":"BEAM ONLINE";
        Skin::label(status,{ix+20,by,cw-26,15},13,color);
        if(alive&&beam.overheated){
            const float wait=std::ceil(beam.secondsToReady()*10.f)*.1f;
            Skin::label(TextFormat("Cooling down  %.1f s",wait),{ix,by+17,cw-6,20},16);
        }else Skin::label(contextHint(world,keys).c_str(),{ix,by+17,cw-6,20},16,alive?RAYWHITE:RED);
        const char* hint=beam.overheated?"Locked until 0% heat":hot?"Release fire to cool":"Fire in short bursts";
        Skin::label(*message?message:hint,{ix,by+39,cw-6,20},14,*message?GOLD:muted);
    }else{
        const auto& ammo=world.playerAmmo();
        const auto& player=world.localPlayer();
        const bool repair=world.repairSelected();
        const bool charging=player.repairEnergy<Players::repairEnergyMax&&player.repairRechargeDelay<=0.f;
        const bool twinMain=world.inMammoth()&&!world.secondarySelected();
        Skin::icon(repair?assets.abilityIcon:assets.projectileTextures[std::size_t(projectile)],{ax,by,15,15});
        Skin::label(repair?"REPAIR ENERGY":twinMain?"ACTIVE BARREL / RESERVE":"AMMUNITION  /  RESERVE",{ax+20,by,cw-30,15},13,accent);
        if(repair){
            Skin::label(TextFormat("%d / %d",int(player.repairEnergy),int(Players::repairEnergyMax)),
                        {ax,by+16,cw-10,25},22,player.repairReady()?RAYWHITE:GOLD);
            skin.bar({ax,by+45,cw-12,13},player.repairEnergy/Players::repairEnergyMax,!player.repairReady(),charging);
        }else{
            Skin::label(TextFormat("%d / %d",ammo.loaded(),ammo.remaining()),{ax,by+16,cw-10,25},22,ammo.empty()?RED:RAYWHITE);
        }
        if(!repair&&twinMain){
            const auto& tank=world.controlled();
            const float width=(cw-18)*.5f;
            auto barrelBar=[&](const Weapons::Ammunition& a,float x){
                skin.bar({x,by+45,width,13},a.reloading()?a.reloadProgress():float(a.loaded()),a.empty(),a.reloading());
            };
            barrelBar(tank.ammo,ax);barrelBar(tank.rightBarrel,ax+width+6);
        }else if(!repair)skin.bar({ax,by+45,cw-12,13},ammo.reloading()?ammo.reloadProgress():float(ammo.loaded())/std::max(1,ammo.capacity()),ammo.empty(),ammo.reloading());
        const bool ready=alive&&(repair?player.repairReady():!ammo.reloading()&&!ammo.empty());
        Skin::icon(ready?assets.readyIcon:assets.warningIcon,{ix,by,15,15},ready?LIME:GOLD);
        const char* repairStatus=charging?"RECHARGING":player.repairReady()?"REPAIR MODE":"COOLING DOWN";
        Skin::label(!alive?"DISABLED":repair?repairStatus:ammo.reloading()?"RELOADING":ammo.empty()?"OUT OF AMMO":"STATUS",{ix+20,by,cw-26,15},13,accent);
        Skin::label(contextHint(world,keys).c_str(),{ix,by+17,cw-6,20},16,alive?RAYWHITE:RED);
        const char* instruction=player.repairReady()?"Hold fire to repair":
            TextFormat("Ready in %.0f s",std::ceil(player.repairRechargeDelay+
                (Players::repairRestartEnergy-player.repairEnergy)/Players::repairRechargeRate));
        Skin::label(*message?message:repair?instruction:(key(A::Reload)+": reload").c_str(),{ix,by+39,cw-6,20},14,*message?GOLD:muted);
    }
    skin.divider({bx,by+65,bottom.width-24,2});
    std::string movement=world.localPlayer().passenger?"Mouse Aim/Fire | "+key(A::Interact)+" Leave":key(A::Forward)+"/"+key(A::Backward)+(world.inTank()?" Drive":" Forward/back")+" | "+key(A::Left)+"/"+key(A::Right)+(world.inTank()?" Turn":" Strafe")+" | Mouse Aim/Fire | "+key(A::Interact)+" Interact";
    if(!microwave)movement+=" | "+key(A::Reload)+" Reload";
    Skin::label(movement.c_str(),{bx,by+68,bottom.width-24,16},14);
    const std::string basic=key(A::Map)+" Map | "+key(A::Deployment)+" Deploy | "+key(A::OrderType)+"/"+key(A::OrderSend)+" Orders | ESC Menu";
    std::string extra;
    if(world.inMammoth()){
        if(online)extra=world.localPlayer().passenger?"MAG passenger | ":key(A::MainTurret)+" Main / "+key(A::SecondaryTurret)+" MAG | ";
        else extra=world.hasPassenger()?"P2: "+key(A::PassengerUp)+"/"+key(A::PassengerDown)+"/"+key(A::PassengerLeft)+"/"+key(A::PassengerRight)+" Aim | "+key(A::PassengerFire)+" Fire | "+key(A::PassengerReload)+" Reload | "+key(A::Passenger)+" Leave | ":key(A::MainTurret)+" Main / "+key(A::SecondaryTurret)+" MAG | "+key(A::Passenger)+" Passenger | ";
    }else extra=(world.inTank()?std::string{}:key(A::Sprint)+" Sprint | ")+key(A::Class)+" Score | "+(online?"":key(A::Team)+" Team | ")+"Wheel Zoom | ";
    Skin::label((extra+basic).c_str(),{bx,by+86,bottom.width-24,15},13,muted);
    if(!paused){
        Skin::tooltip(world.inTank()?weaponName(world):Battlefield::roleAbilitySummary(world.infantry().type),unitInfo);
        Skin::tooltip(weaponName(world),weaponArea);
        Skin::tooltip("Current unit hit points",healthArea);
        if(microwave){
            Skin::tooltip("The microwave beam heats up while firing and cools between bursts.",ammoArea);
            Skin::tooltip("At 100% heat, the beam locks until the gauge reaches zero.",statusArea);
        }else if(world.repairSelected()){
            Skin::tooltip(TextFormat("%d HP per %.1f s for %.0f energy. Recharges after %.0f s.",Players::repairHPPerTick,Players::repairTickSeconds,Players::repairCost,Players::repairRechargeWait),ammoArea);
            Skin::tooltip(alive&&world.localPlayer().repairReady()?"Operational":"Waiting for repair energy",statusArea);
        }else{
            const auto& ammo=world.playerAmmo();
            Skin::tooltip(world.inMammoth()&&!world.secondarySelected()?"Next usable barrel ammunition; left and right reload bars":"Loaded rounds and reserve ammunition",ammoArea);
            Skin::tooltip(ammo.reloading()?"Reloading":!alive||ammo.empty()?"Unavailable":"Operational",statusArea);
        }
        for(std::size_t i=0;i<Economy::resourceCount;++i)
            Skin::tooltip(TextFormat("%s: %d (team stockpile)",Economy::names[i],world.resources(world.team(),Economy::ResourceType(i))),resourceAreas[i]);
    }
    return actions;
}
}


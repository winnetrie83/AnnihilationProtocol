#pragma once
#include "world.hpp"
#include "game_assets.hpp"
#include "ui_skin.hpp"
namespace UI {
inline bool drawScoreboard(const Battlefield::World& world,const Skin& skin,int sw,int sh,const char* key){
    const float w=std::min(820.f,float(sw-32)),h=std::min(570.f,float(sh-30)),x=(sw-w)/2,y=(sh-h)/2;
    skin.panel({x,y,w,h});
    Skin::label("MATCH SCOREBOARD",{x+16,y+12,w-32,32},26,RAYWHITE,true);
    Skin::label("Player / team      Kills     Deaths      Damage      Tanks destroyed / captured",{x+16,y+55,w-32,24},17,GOLD);
    int row=0;const float rowHeight=std::min(34.f,(h-140)/std::max(1u,world.playerCount()));
    for(Entities::PlayerId id=1;id<=Players::Roster::capacity;++id){
        if(!world.hasPlayer(id))continue;
        const auto& p=world.playerState(id);const auto& stats=p.stats;const auto name=p.callsign.empty()?"P"+std::to_string(id):p.callsign;
        Skin::label(TextFormat("%s / %s       %u       %u       %u       %u / %u",name.c_str(),Vehicles::teamColorNames[Vehicles::colorForTeam(p.team)],stats.kills,stats.deaths,stats.damage,stats.vehiclesDestroyed,stats.vehiclesCaptured),{x+16,y+85+row++*rowHeight,w-32,rowHeight},18);
    }
    return skin.button(TextFormat("Close (%s)",key),{x+w-175,y+h-45,159,32});
}
enum class DeploymentAction { None, Cancel, Leave, Submitted, Insufficient };
struct DeploymentMenu {
    int selected=1, vehicle=0;
    bool pending=false;
    std::string notice;
    // The caller routes purchases through World directly or through the LAN host.
    template<class Purchase> DeploymentAction draw(const Battlefield::World& world,const Rendering::GameAssets& assets,const Skin& skin,int sw,int sh,bool optional,Purchase purchase){
        using namespace Battlefield;
        const float w=std::min(860.f,float(sw-32)),h=std::min(600.f,float(sh-32));
        const float x=(sw-w)/2,y=(sh-h)/2,half=(w-48)/2;
        skin.panel({x,y,w,h});
        Skin::label("DEPLOYMENT CENTER",{x+16,y+10,w-32,32},26,RAYWHITE,true);
        const auto& player=world.localPlayer();
        const float resourceW=(w-32)/Economy::resourceCount;
        for(std::size_t i=0;i<Economy::resourceCount;++i){
            const Rectangle r{x+16+resourceW*i,y+45,resourceW,24};
            Skin::icon(assets.resourceIcons[i],{r.x,r.y,24,24},WHITE);
            Skin::label(TextFormat("%s %d",Economy::shortNames[i],world.resources(player.team,Economy::ResourceType(i))),{r.x+28,r.y,r.width-30,r.height},17,GOLD);
        }
        Skin::label("INFANTRY",{x+16,y+77,half,23},18,GOLD);
        Skin::label("OPTIONAL VEHICLE",{x+32+half,y+77,half,23},18,GOLD);
        const float row=std::min(36.f,(h-318)/float(Players::vehicles.size())-3.f);
        for(int i=0;i<5;++i){
            const auto& c=Players::classes[i];const Rectangle r{x+16,y+104+i*(row+3),half,row};
            const std::string label=std::string(roleName(c.type))+" | "+Economy::costLabel(c.cost);
            if(skin.button(label.c_str(),r,!pending)){selected=i;if(!canDriveVehicles(c.type))vehicle=0;}
            if(i==selected)DrawRectangleLinesEx(r,2,Theme::glow);
        }
        const auto& choice=Players::classes[selected];const bool driver=canDriveVehicles(choice.type);
        if(!driver)vehicle=0;
        for(int i=0;i<int(Players::vehicles.size());++i){
            const auto& v=Players::vehicles[i];const Rectangle r{x+32+half,y+104+i*(row+3),half,row};
            const std::string label=i?std::string(objectCatalog[int(v.type)].name)+" | "+Economy::costLabel(v.cost):"None - on foot";
            if(skin.button(label.c_str(),r,!pending&&(i==0||driver)))vehicle=i;
            if(i==vehicle)DrawRectangleLinesEx(r,2,Theme::glow);
        }
        const auto& v=Players::vehicles[vehicle];const auto& spec=unitSpec(choice.type);
        const float details=y+104+Players::vehicles.size()*(row+3)+4;
        const auto portrait=[&](Object type,float left){const auto t=assets.unitBody(type,player.team);if(t.id){const float scale=48.f/std::max(t.width,t.height);DrawTexturePro(t,{0,0,float(t.width),float(t.height)},{left+24,details+26,t.width*scale,t.height*scale},{t.width*scale/2,t.height*scale/2},0,WHITE);}};
        // Per-hit figures use the same balance helpers as actual simulation.
        // Falloff, pellets, reloads and the Mammoth's secondary gun remain separate.
        auto weaponDetails=[&](Object type,float left){
            const auto& s=unitSpec(type);
            const bool twin=type==Object::MammothTank;
            const int damage=s.damage/(twin?2:1);
            const float range=isTank(type)?s.driver.range:s.range;
            const float cadence=isTank(type)?s.driver.fireInterval:s.interval;
            portrait(type,left);
            const float tx=left+54,tw=half-54;
            Skin::label(TextFormat("HP %d | Speed %.0f | Armor %s",s.health,isTank(type)?s.driver.speed:s.speed,armorLabel(type)),{tx,details,tw,20},14);
            Skin::label(TextFormat("Range %.0f | %.2f s / hit",range,cadence),{tx,details+20,tw,20},14);
            Skin::label(TextFormat("Dmg: INF %d | ARM %d | BLD %d",
                unitDamage(s.projectile,Object::RifleSoldier,damage),
                unitDamage(s.projectile,Object::HeavyTank,damage),
                buildingDamage(s.projectile,damage,type)),{left,details+43,half,20},14);
            Skin::label(twin?"Per main shell; MAG separate":s.pellets>1?TextFormat("Per pellet (%d pellets / shot)",s.pellets):Weapons::areaBeam(s.projectile)?"Per pulse at close range":"Per projectile",{left,details+63,half,17},13,LIGHTGRAY);
        };
        weaponDetails(choice.type,x+16);
        if(vehicle)weaponDetails(v.type,x+32+half);
        else Skin::label(driver?"On foot; can drive vehicles":"On foot; cannot drive vehicles",{x+32+half,details,half,22},15,LIGHTGRAY);
        const auto total=Players::deploymentCost(choice.type,v.type);const bool affordable=world.canAfford(player.team,total);
        Skin::label(("Total: "+Economy::costLabel(total)).c_str(),{x+16,y+h-118,w-32,25},20,affordable?GOLD:RED,true);
        const bool valid=world.hasHQ(player.team)&&!world.teamEliminated(player.team)&&(world.needsDeployment(player.id)||world.canRedeploy(player.id));
        const bool ready=valid&&player.deathRemaining<=0&&player.respawnRemaining<=0&&affordable&&!pending;
        const char* text=pending?"Waiting for host...":!valid?"No available HQ deployment":player.respawnRemaining>0?TextFormat("Respawn in %.1f s",player.respawnRemaining):!affordable?"Insufficient resources":"DEPLOY";
        if(!notice.empty())Skin::label(notice.c_str(),{x+16,y+h-88,w-32,25},15,RED,true);
        else if(isEngineer(choice.type)&&world.hasHQ(player.team)&&
                world.resources(player.team,Economy::ResourceType::Electronics)<Players::engineerElectronicsCost&&
                world.structureStacks(player.team,Object::ElectronicsPlant)==0)
            Skin::label(TextFormat("HQ restores 1 EL / %.0f s up to %d EL",1.f/hqEmergencyElectronicsRate,Players::engineerElectronicsCost),
                {x+16,y+h-88,w-32,25},15,GOLD,true);
        else if(v.type==Object::MicrowaveTank)
            Skin::label("Unlimited beam. At full heat, let it cool to zero.",{x+16,y+h-88,w-32,25},15,Theme::info,true);
        const Rectangle submit{x+w-245,y+h-48,229,34};
        if(valid&&!pending&&!affordable&&player.deathRemaining<=0&&player.respawnRemaining<=0&&
           CheckCollisionPointRec(GetMousePosition(),submit)&&IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
            return DeploymentAction::Insufficient;
        if(skin.button(text,submit,ready)){purchase(choice.type,v.type);return DeploymentAction::Submitted;}
        if(optional&&skin.button("Cancel",{x+16,y+h-48,145,34},!pending))return DeploymentAction::Cancel;
        if(!optional&&skin.button("Leave match",{x+16,y+h-48,145,34}))return DeploymentAction::Leave;
        return DeploymentAction::None;
    }
};
}



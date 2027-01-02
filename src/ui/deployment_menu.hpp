#pragma once
#include "world.hpp"
#include "game_assets.hpp"
#include "ui_skin.hpp"
namespace UI {
inline bool drawScoreboard(const Battlefield::World& world,const Skin& skin,int sw,int sh,const char* key){
    const float w=std::min(1140.f,float(sw-24)),h=std::min(680.f,float(sh-24)),x=(sw-w)/2,y=(sh-h)/2;
    skin.panel({x,y,w,h});
    const char* title=world.matchFinished()?(world.winningTeam()<0?"DRAW - MATCH REPORT":world.winningTeam()==world.team()?"VICTORY - MATCH REPORT":"DEFEAT - MATCH REPORT"):"MATCH SCOREBOARD";
    Skin::label(title,{x+12,y+10,w-24,32},26,RAYWHITE,true);
    Skin::label(TextFormat("Match time %u:%02u | Damage, support and objective statistics",world.simulationTicks()/3600,world.simulationTicks()/60%60),{x+12,y+43,w-24,22},14,LIGHTGRAY,true);
    const float nameW=w*.16f,col=(w-32-nameW)/10.f;
    const char* headings[]={"K / D","Damage","Taken","Tanks D/C","Buildings","Captures","Repair HP","Resources","Hits / shots","Accuracy"};
    auto cell=[&](const char* t,int i,float yy,float hh,int size,Color c){Skin::label(t,{x+16+nameW+i*col,yy,col-2,hh},size,c,true);};
    Skin::label("Player / team",{x+16,y+71,nameW,24},14,GOLD);
    for(int i=0;i<10;++i)cell(headings[i],i,y+71,24,12,GOLD);
    const float rowH=std::min(32.f,(h-205)/std::max(1u,world.playerCount()));
    std::array<unsigned,14> kills{},damage{},capture{};std::array<bool,14> team{};
    int row=0;
    for(Entities::PlayerId id=1;id<=Players::Roster::capacity;++id){
        if(!world.hasPlayer(id))continue;
        const auto& p=world.playerState(id);const auto& s=p.stats;
        const auto name=p.callsign.empty()?"P"+std::to_string(id):p.callsign;
        const float yy=y+98+row++*rowH;
        DrawRectangleRec({x+12,yy,w-24,rowH-1},Fade(p.team==world.team()?DARKGREEN:DARKGRAY,.31f));
        Skin::label((name+" / "+Vehicles::teamColorNames[Vehicles::colorForTeam(p.team)]).c_str(),{x+16,yy,nameW,rowH},13);
        unsigned total=0;for(auto n:s.collected)total+=n;
        cell(TextFormat("%u / %u",s.kills,s.deaths),0,yy,rowH,14,RAYWHITE);
        cell(TextFormat("%u",s.damage),1,yy,rowH,14,RAYWHITE);
        cell(TextFormat("%u",s.damageReceived),2,yy,rowH,14,RAYWHITE);
        cell(TextFormat("%u / %u",s.vehiclesDestroyed,s.vehiclesCaptured),3,yy,rowH,14,RAYWHITE);
        cell(TextFormat("%u",s.structuresDestroyed),4,yy,rowH,14,RAYWHITE);
        cell(TextFormat("%u",s.sitesCaptured),5,yy,rowH,14,RAYWHITE);
        cell(TextFormat("%u",s.repairHP),6,yy,rowH,14,RAYWHITE);
        cell(TextFormat("%u",total),7,yy,rowH,14,RAYWHITE);
        cell(TextFormat("%u / %u",s.hits,s.shots),8,yy,rowH,14,RAYWHITE);
        cell(s.shots?TextFormat("%.0f%%",100.f*s.hits/s.shots):"-",9,yy,rowH,14,RAYWHITE);
        if(p.team<14){team[p.team]=true;kills[p.team]+=s.kills;damage[p.team]+=s.damage;capture[p.team]+=s.sitesCaptured;}
    }
    int count=0;for(bool t:team)if(t)++count;
    int index=0;const float tw=(w-32)/std::max(1,count);
    for(unsigned t=0;t<14;++t)if(team[t]){
        const float tx=x+16+index++*tw,yy=y+h-101;
        Skin::label(Vehicles::teamColorNames[Vehicles::colorForTeam(t)],{tx,yy,tw,20},14,GOLD,true);
        Skin::label(TextFormat("Kills %u | Dmg %u | Capt. %u",kills[t],damage[t],capture[t]),{tx,yy+22,tw,20},13,RAYWHITE,true);
    }
    return skin.button(world.matchFinished()?"Return to menu":TextFormat("Close (%s)",key),{x+w-175,y+h-45,159,32});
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
        const auto& v=Players::vehicles[vehicle];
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
            Skin::label(TextFormat("HP %d | Speed %.0f | Armor %s",s.health,isTank(type)?s.driver.speed:s.speed*1.15f,armorLabel(type)),{tx,details,tw,20},14);
            Skin::label(TextFormat("Range %.0f | %.2f s / hit",range,cadence),{tx,details+20,tw,20},14);
            Skin::label(TextFormat("Dmg: INF %d | ARM %d | BLD %d",
                unitDamage(s.projectile,Object::RifleSoldier,damage,isStealth(type)),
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



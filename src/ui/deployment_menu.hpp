#pragma once
#include "world.hpp"
#include "game_assets.hpp"
#include "ui_skin.hpp"
namespace UI {
inline bool drawScoreboard(const Battlefield::World& world,const Skin& skin,int sw,int sh,const char* key){
    const float w=std::min(740.f,float(sw-32)),h=420.f,x=(sw-w)/2,y=(sh-h)/2;
    skin.panel({x,y,w,h});
    Skin::label("MATCH SCOREBOARD",{x+16,y+12,w-32,32},26,RAYWHITE,true);
    Skin::label("Player / team      Kills     Deaths      Damage      Tanks destroyed / captured",{x+16,y+55,w-32,24},17,GOLD);
    int row=0;
    for(Entities::PlayerId id=1;id<=Players::Roster::capacity;++id){
        if(!world.hasPlayer(id))continue;
        const auto& p=world.playerState(id);const auto& stats=p.stats;
        Skin::label(TextFormat("P%u / %s       %u       %u       %u       %u / %u",id,Vehicles::teamColorNames[p.team],stats.kills,stats.deaths,stats.damage,stats.vehiclesDestroyed,stats.vehiclesCaptured),{x+16,y+85+row++*34,w-32,28},18);
    }
    return skin.button(TextFormat("Close (%s)",key),{x+w-175,y+h-45,159,32});
}
struct DeploymentMenu {
    int selected=1;
    std::string notice;
    // Returns true if the player chooses to leave the match.
    bool draw(Battlefield::World& world,const Rendering::GameAssets& assets,const Skin& skin,int sw,int sh){
        const float w=std::min(740.f,float(sw-32)),h=std::min(460.f,float(sh-32));
        const float x=(sw-w)/2,y=(sh-h)/2;
        skin.panel({x,y,w,h});
        Skin::label("SELECT YOUR CLASS",{x+16,y+10,w-32,32},26,RAYWHITE,true);
        const auto& player=world.localPlayer();
        const float resourceW=(w-32)/Economy::resourceCount;
        for(std::size_t i=0;i<Economy::resourceCount;++i){
            const Rectangle r{x+16+resourceW*i,y+45,resourceW,24};
            Skin::icon(assets.resourceIcons[i],{r.x,r.y,24,24},i==1?Color{180,190,204,255}:WHITE);
            Skin::label(TextFormat("%s %d",Economy::shortNames[i],world.resources(player.team,Economy::ResourceType(i))),{r.x+28,r.y,r.width-30,r.height},17,GOLD);
        }
        const float left=w*.42f;
        for(int i=0;i<5;++i){
            const auto& c=Players::classes[i];
            const Rectangle r{x+16,y+79+i*48,left-24,42};
            const std::string label=std::string(Battlefield::roleName(c.type))+"  |  "+Economy::costLabel(c.cost);
            if(skin.button(label.c_str(),r,i!=selected))selected=i;
            if(i==selected)DrawRectangleLinesEx(r,2,LIME);
        }
        const auto& choice=Players::classes[selected];
        const auto& spec=Battlefield::unitSpec(choice.type);
        const float px=x+left+10,pw=w-left-26;
        const Rectangle portrait{px,y+79,pw,94};
        skin.field(portrait);
        auto t=assets.unitBodies[Battlefield::unitIndex(choice.type)][player.team];
        if(t.id&&t.width>0&&t.height>0){
            const float scale=std::min((portrait.width-12)/t.width,(portrait.height-12)/t.height);
            DrawTexturePro(t,{0,0,float(t.width),float(t.height)},
                {portrait.x+(portrait.width-t.width*scale)*.5f,portrait.y+(portrait.height-t.height*scale)*.5f,t.width*scale,t.height*scale},{0,0},0,WHITE);
        }
        Skin::label(Battlefield::roleName(choice.type),{px,y+178,pw,26},23);
        Skin::label(choice.weapon,{px,y+205,pw,20},17,LIGHTGRAY);
        Skin::label(Battlefield::roleAbilitySummary(choice.type),{px,y+232,pw,24},15);
        Skin::label(TextFormat("Health: %d  |  Speed: %.0f",spec.health,spec.speed),{px,y+262,pw,22},16);
        Skin::label(TextFormat("Range: %.0f  |  Damage: %d",spec.range,spec.damage),{px,y+287,pw,22},16);
        const bool affordable=world.canAfford(player.team,choice.cost);
        const auto costText=Economy::free(choice.cost)?std::string("Always available"):"Cost: "+Economy::costLabel(choice.cost);
        Skin::label(costText.c_str(),{px,y+313,pw,22},17,affordable?GOLD:RED);
        const bool ready=player.respawnRemaining<=0&&affordable;
        const char* text=player.respawnRemaining>0?TextFormat("Respawn in %.1f s",player.respawnRemaining):!affordable?"Insufficient resources":"DEPLOY";
        if(skin.button(text,{x+w-210,y+h-48,194,34},ready)){
            const auto error=world.deployPlayer(player.id,choice.type);
            notice=error?error:"";
        }
        if(!notice.empty())Skin::label(notice.c_str(),{x+16,y+h-82,w-32,22},16,RED,true);
        const bool leave=skin.button("Leave match",{x+16,y+h-48,145,34});
        for(std::size_t i=0;i<Economy::resourceCount;++i){
            Skin::tooltip(TextFormat("%s: %d (team stockpile)",Economy::names[i],world.resources(player.team,Economy::ResourceType(i))),{x+16+resourceW*i,y+45,resourceW,24});
        }
        return leave;
    }
};
}

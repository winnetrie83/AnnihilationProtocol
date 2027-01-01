#include "ui_text.hpp"
#include "map_editor.hpp"
#include "menus.hpp"
#include <algorithm>
#include <exception>

namespace MapEditor {
using namespace Battlefield;
void Editor::sizeControls() {
    const float left=sidebar+14,y=49;
    const float available=std::max(100.f,GetScreenWidth()-2*(sidebar+10)-12);
    const float factor=std::min(1.f,available/492.f);
    auto box=[&](float x,float w){return Rectangle{left+x*factor,y,w*factor,25};};
    int width=map.width(),height=map.height();const bool enabled=!editingName&&!editingSearch;
    UI::Skin::label(TextFormat("W %d",width),box(0,59),16,UI::Theme::text);
    if(skin.button("-",box(60,27),enabled&&width>minMapSize))width=std::max(minMapSize,width-8);
    if(skin.button("+",box(90,27),enabled&&width<maxMapSize))width=std::min(maxMapSize,width+8);
    UI::Skin::label(TextFormat("H %d",height),box(124,59),16,UI::Theme::text);
    if(skin.button("-",box(184,27),enabled&&height>minMapSize))height=std::max(minMapSize,height-8);
    if(skin.button("+",box(214,27),enabled&&height<maxMapSize))height=std::min(maxMapSize,height+8);
    if(skin.button("Fit",box(250,44),enabled)){editorZoom=1;pan={};}
    UI::Skin::label(TextFormat("Teams: %d",int(map.spawnTeams().size())),box(300,88),15,UI::Theme::text);
    if(!map.hasSpawn(playtestPlayer)){playtestPlayer=1;while(playtestPlayer<maxPlayers&&!map.hasSpawn(playtestPlayer))++playtestPlayer;if(!map.hasSpawn(playtestPlayer))playtestPlayer=1;}
    if(!creator&&skin.button(TextFormat("Test T%d",map.hasSpawn(playtestPlayer)?int(map.spawnTeam(playtestPlayer))+1:1),box(391,95),enabled)){
        for(int i=0;i<maxPlayers;++i){playtestPlayer=playtestPlayer%maxPlayers+1;if(map.hasSpawn(playtestPlayer))break;}if(!map.hasSpawn(playtestPlayer))playtestPlayer=1;
    }
    if (width==map.width() && height==map.height()) return;
    try {
        finishBarrierStroke();
        MapData resized=map;
        resized.resize(width,height);
        remember();
        map=resized;
        cancelTool(); editorZoom=1; pan={}; dirty=true;
        message="Map resized; existing tiles preserved.";
    } catch (const std::exception& e) { message=e.what(); }
}
Rectangle Editor::mapArea(Rectangle viewport,float& scale) {
    const float fit=std::min(viewport.width/(map.width()*tile),viewport.height/(map.height()*tile));
    Vector2 mouse=GetMousePosition();
    if (!editingName&&!editingSearch && CheckCollisionPointRec(mouse,viewport)) {
        float oldZoom=editorZoom;
        editorZoom=std::clamp(editorZoom+GetMouseWheelMove()*.25f*editorZoom,1.f,32.f);
        float ratio=editorZoom/oldZoom;
        const float baseW=map.width()*tile*fit,baseH=map.height()*tile*fit;
        const float oldX=std::max(0.f,(viewport.width-baseW*oldZoom)/2),oldY=std::max(0.f,(viewport.height-baseH*oldZoom)/2);
        const float newX=std::max(0.f,(viewport.width-baseW*editorZoom)/2),newY=std::max(0.f,(viewport.height-baseH*editorZoom)/2);
        pan.x=(oldX+pan.x-(mouse.x-viewport.x))*ratio+(mouse.x-viewport.x)-newX;
        pan.y=(oldY+pan.y-(mouse.y-viewport.y))*ratio+(mouse.y-viewport.y)-newY;
        if (IsMouseButtonDown(MOUSE_BUTTON_MIDDLE)) {
            Vector2 delta=GetMouseDelta(); pan.x+=delta.x; pan.y+=delta.y;
        }
    }
    scale=fit*editorZoom;
    float width=map.width()*tile*scale, height=map.height()*tile*scale;
    pan.x=std::clamp(pan.x,std::min(0.f,viewport.width-width),0.f);
    pan.y=std::clamp(pan.y,std::min(0.f,viewport.height-height),0.f);
    return {viewport.x+std::max(0.f,(viewport.width-width)/2)+pan.x,viewport.y+std::max(0.f,(viewport.height-height)/2)+pan.y,width,height};
}
}


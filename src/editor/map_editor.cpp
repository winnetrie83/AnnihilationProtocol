#include "ui_text.hpp"
#include "map_paths.hpp"
#include "map_editor.hpp"
#include "menus.hpp"
#include "world_renderer.hpp"
#include <algorithm>
#include <exception>
#include <filesystem>

namespace MapEditor {
using namespace Battlefield;
Editor::Editor(const UI::Skin& style) : skin(style), map(MapData::training()), files(Battlefield::customMapDirectory()) {refreshPrefabs();loadFavorites();}
void Editor::reset() {
    finishBarrierStroke();remember();
    map = creator?MapData(8,8):MapData();
    hiddenLayers.clear();lockedLayers.clear();activeLayer=0;autoLayer=!creator;
    if(creator){map.prepareCreator();activeLayer=1;}
    cancelTool();
    editorZoom=1; pan={}; playtestPlayer=1;
    dirty = true;
    message = creator?"New object draft.":"New draft: add team Main Buildings and optional platforms.";
}
void Editor::readName(Rectangle field) {
    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
        editingName = CheckCollisionPointRec(GetMousePosition(),field);
    if (!editingName) return;
    const std::string previousName = name;
    for (int c = GetCharPressed(); c != 0; c = GetCharPressed()) {
        if (name.size() < 32 && ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
            (c >= '0' && c <= '9') || c == '_' || c == '-')) name += char(c);
    }
    if (IsKeyPressed(KEY_BACKSPACE) && !name.empty()) name.pop_back();
    if (name != previousName) confirmSave = confirmLoad = false;
    if (IsKeyPressed(KEY_ENTER)) editingName = false;
}
Action Editor::draw(const Rendering::GameAssets& assets, World& world) {
    editorAssets=&assets;
    if (browserOpen) { browser(); return Action::None; }
    historyInput();
    const int sw = GetScreenWidth(), sh = GetScreenHeight();
    sidebar=std::clamp(sw*.19f,210.f,310.f);
    const float left = sidebar+10, top = 124;
    const Rectangle viewport{left,top,sw-2*left,sh-top-100};
    const Rectangle field{left,float(sh-78),std::clamp(viewport.width*.29f,60.f,220.f),28};
    skin.panel({4,4,sidebar,float(sh-8)});
    skin.panel({left,4,float(sw)-2*left,114});
    readName(field);
    UI::Skin::label(creator?"OBJECT CREATOR":"MAP EDITOR",{12,10,sidebar-16,32},24,RAYWHITE,true);
    const char* modeName = mode==Mode::Select ? "SELECT" : mode==Mode::Terrain ? "TERRAIN" : "BUILD";
    const float tabWidth=std::min(150.f,(viewport.width-20)/3);
    if(skin.button("Map editor",{left+6,10,tabWidth,30},creator))switchCreator();
    if(skin.button("Object creator",{left+12+tabWidth,10,tabWidth,30},!creator))switchCreator();
    UI::Skin::label(modeName,{left+18+2*tabWidth,10,viewport.width-24-2*tabWidth,30},14,LIGHTGRAY);
    if (IsKeyPressed(KEY_ESCAPE)&&!editingSearch) { cancelTool(); editingName=false; }
    palette(assets,sh);
    if (skin.button(snap?"Object snap: on":"Free object move",{12,float(sh-154),sidebar-16,30})) snap=!snap;
    sizeControls();
    const bool layerEnabled=!editingName&&!editingSearch;
    const float bw=(viewport.width-28)/6;
    if(skin.button(showObjects?"Objects: on":"Objects: off",{left+4,82,bw,30},layerEnabled)){showObjects=!showObjects;cancelTool();}
    if(skin.button(showUnits?"Units: on":"Units: off",{left+8+bw,82,bw,30},layerEnabled)){showUnits=!showUnits;cancelTool();}
    if(skin.button(showSpawns?"Radii: on":"Radii: off",{left+12+2*bw,82,bw,30},layerEnabled)){showSpawns=!showSpawns;cancelTool();}
    if(skin.button(TextFormat("Brush %dx%d",brushSize,brushSize),{left+16+3*bw,82,bw,30},layerEnabled))brushSize=brushSize==5?1:brushSize+2;
    if(skin.button(TextFormat("Grid: %d",gridStep),{left+20+4*bw,82,bw,30},layerEnabled))gridStep=gridStep==tile?tile/2:tile;
    if(skin.button("Barrier layer",{left+24+5*bw,82,bw,30},layerEnabled)){int group=editingPrefab;cancelTool();editingPrefab=group;mode=Mode::Barrier;showBarriers=true;}
    if(!creator&&skin.button("Team template",{12,float(sh-82),sidebar-16,27},layerEnabled)){remember();map=MapData::teamScenario();cancelTool();dirty=true;editorZoom=1;pan={};message="Two-team Main Building template generated";}
    if (skin.button(confirmNew ? "Confirm new" : creator?"New object":"New map",{12,float(sh-118),sidebar-16,30})) {
        if (!dirty || confirmNew) { reset(); confirmNew = false; }
        else { confirmNew = true; message = "Click Confirm new to discard unsaved changes."; }
        confirmLoad = confirmSave = false;
    }
    if (skin.button("Back",{12,float(sh-48),sidebar-16,32})) { if(creator){switchCreator();return Action::None;}cancelTool(); return Action::Back; }
    float scale;
    const Rectangle area=mapArea(viewport,scale);
    objectInput(area,scale,viewport);
    BeginScissorMode(int(viewport.x),int(viewport.y),int(viewport.width),int(viewport.height));
    Camera2D camera{};
    camera.offset = {area.x,area.y}; camera.zoom = scale;
    BeginMode2D(camera);
    Rendering::drawMap(map,assets,false,showSpawns,&camera,&viewport,showObjects,showUnits,&hiddenLayers);
    if(showBarriers)for(auto b:map.barriers()){
        DrawRectangle(b.x,b.y,b.w,b.h,Fade(BLACK,.65f));
        DrawRectangleLines(b.x,b.y,b.w,b.h,ORANGE);
    }
    if(mode==Mode::Barrier&&showBarriers){
        // Only draw the barrier grid within the visible area.
        int firstX=std::max(0,int((viewport.x-area.x)/scale/barrierSize)*barrierSize);
        int firstY=std::max(0,int((viewport.y-area.y)/scale/barrierSize)*barrierSize);
        int lastX=std::min(map.width()*tile,int((viewport.x+viewport.width-area.x)/scale));
        int lastY=std::min(map.height()*tile,int((viewport.y+viewport.height-area.y)/scale));
        if(barrierSize*scale>=5){
            for(int yy=firstY;yy<=lastY;yy+=barrierSize)DrawLine(firstX,yy,lastX,yy,Fade(ORANGE,.25f));
            for(int xx=firstX;xx<=lastX;xx+=barrierSize)DrawLine(xx,firstY,xx,lastY,Fade(ORANGE,.25f));
        }
    }

    for(int yy=0;yy<=map.height()*tile;yy+=gridStep)DrawLine(0,yy,map.width()*tile,yy,Fade(BLACK,.3f));
    for(int xx=0;xx<=map.width()*tile;xx+=gridStep)DrawLine(xx,0,xx,map.height()*tile,Fade(BLACK,.3f));
    EndMode2D();
    for(int y=0;y<map.objectRows();++y)for(int x=0;x<map.width();++x){
        const auto& c=map.at(x,y);if(!c.occupied()||(!supportsTeamOwnership(c.object)&&!c.linkGroup)||!layerVisible(c))continue;
        const float cx=area.x+(x*tile+c.offsetX)*scale,cy=area.y+(map.physicalY(y)*tile+c.offsetY+c.objectHalfExtents().y)*scale;
        if(cx<viewport.x-20||cx>viewport.x+viewport.width+20||cy<viewport.y-20||cy>viewport.y+viewport.height)continue;
        std::string owner;if(supportsTeamOwnership(c.object))owner=c.team==neutralTeam?"N":TextFormat("T%d",int(c.team)+1);if(c.linkGroup){if(!owner.empty())owner+=" / ";owner+="L"+std::to_string(c.linkGroup);}
        const int w=UI::measureText(owner.c_str(),12);DrawRectangle(int(cx)-w/2-2,int(cy)+1,w+4,15,Fade(BLACK,.8f));UI::drawText(owner.c_str(),int(cx)-w/2,int(cy)+2,12,RAYWHITE);
    }
    drawSelection(area,scale,assets,viewport);
    DrawRectangleLinesEx(area,1,UI::Theme::edge);
    EndScissorMode();
    DrawRectangleLinesEx(viewport,1,UI::Theme::edge);
    skin.field(field,editingName);
    BeginScissorMode(int(field.x+2),int(field.y+2),int(field.width-4),int(field.height-4));
    UI::drawText(name.c_str(),int(field.x+5),int(field.y+6),15,RAYWHITE);
    EndScissorMode();
    properties({float(sw)-sidebar-4,4,sidebar,float(sh-8)});
    float x = field.x+field.width+8;
    const float buttonW=std::max(42.f,(viewport.x+viewport.width-x-12)/4);
    MapFile store=creator?MapFile(customMapDirectory().parent_path()/"objects"):files;
    try {
        if (skin.button(confirmSave ? "Overwrite?" : creator?"Save object":"Save",{x,field.y,buttonW,28})) {
            const auto path = (creator?customMapDirectory().parent_path()/"objects":customMapDirectory())/(name+".json");
            if (std::filesystem::exists(path) && !confirmSave) {
                confirmSave = true; message = "Click Overwrite? to replace this map.";
            } else {
                if(creator){bool any=false;for(int y=0;y<map.objectRows();++y)for(int x=0;x<map.width();++x){const auto& c=map.at(x,y);any|=c.occupied()||c.prefabTerrain||c.terrain!=Terrain::Grass;}if(!any&&map.barriers().empty())throw std::runtime_error("Add at least one tile, object or barrier");}
                finishBarrierStroke();if(creator)map.mergeBarriers();store.save(name,map);refreshPrefabs();dirty=false;confirmSave=false;message="Saved: "+name+".json";
            }
            confirmLoad = confirmNew = false;
        }
        if (skin.button(confirmLoad ? "Confirm load" : "Load",{x+buttonW+4,field.y,buttonW,28})) {
            if (dirty && !confirmLoad) { confirmLoad = true; message = "Click Confirm load to discard unsaved changes."; }
            else { loadChosen(name); }
            confirmNew = confirmSave = false;
        }
        if (skin.button("Browse",{x+2*(buttonW+4),field.y,buttonW,28})) openBrowser();
        if (!creator&&skin.button("Match",{left+8,field.y+32,85,26})) {world.loadMatch(map,playtestPlayer);return Action::Match;}
        if (!creator&&skin.button("Playtest",{x+3*(buttonW+4),field.y,buttonW,28})) {
            world.loadMap(map,playtestPlayer); world.setPlayerTeam(map.spawnTeam(playtestPlayer));
            message = "Editor map preserved during playtest.";
            return Action::Play;
        }
    } catch (const std::exception& e) { message = e.what(); confirmSave = confirmLoad = false; }
    if(!creator)try{map.validateMatch();UI::Skin::label("MATCH VALID",{left,float(sh-22),viewport.width,20},14,GREEN);}catch(const std::exception& e){UI::Skin::label(TextFormat("DRAFT: %s",e.what()),{left,float(sh-22),viewport.width,20},14,GOLD);}
    UI::Skin::label(message.c_str(),{left+(creator?0:100),float(sh-44),viewport.width-(creator?0:100),26},15,LIGHTGRAY);
    if (dirty) UI::drawText("Unsaved changes",12,sh-99,13,GOLD);
    return Action::None;
}
}


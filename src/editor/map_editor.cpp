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
Editor::Editor(const UI::Skin& style) : skin(style), map(MapData::training()), files(Battlefield::customMapDirectory()) {}
void Editor::reset() {
    remember();
    map = MapData();
    cancelTool();
    editorZoom=1; pan={}; playtestPlayer=1;
    dirty = true;
    message = "New draft: add team Main Buildings and optional platforms.";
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
    if (browserOpen) { browser(); return Action::None; }
    historyInput();
    const int sw = GetScreenWidth(), sh = GetScreenHeight();
    const float left = 200, top = 124;
    const Rectangle viewport{left,top,sw-left-14,sh-top-100};
    const Rectangle field{left,float(sh-78),float(std::max(80,std::min(220,sw-650))),28};
    skin.panel({4,4,190.f,float(sh-8)});
    skin.panel({left,4,float(sw)-left-14,114});
    if (!contextOpen) readName(field);
    UI::Skin::label("MAP EDITOR",{12,10,176,32},26,RAYWHITE,true);
    const char* modeName = mode==Mode::Select ? "SELECT" : mode==Mode::Terrain ? "TERRAIN" : "BUILD";
    UI::Skin::label(TextFormat("%s | Esc: select | Right: properties | Ctrl+C/V/Z/Y | M: move",modeName),{left+8,12,float(sw)-left-30,30},14,LIGHTGRAY);
    if (IsKeyPressed(KEY_ESCAPE)) { cancelTool(); editingName=false; }
    palette(assets,sh);
    if (skin.button(snap?"Snap: on":"Snap: off",{12,float(sh-154),176,30},!contextOpen)) snap=!snap;
    sizeControls();
    const bool layerEnabled=!contextOpen&&!editingName;
    if(skin.button(showObjects?"Objects: on":"Objects: off",{left,82,112,30},layerEnabled)){showObjects=!showObjects;cancelTool();}
    if(skin.button(showUnits?"Units: on":"Units: off",{left+120,82,100,30},layerEnabled)){showUnits=!showUnits;cancelTool();}
    if(skin.button(showSpawns?"Radii: on":"Radii: off",{left+228,82,112,30},layerEnabled)){showSpawns=!showSpawns;cancelTool();}
    if(skin.button(TextFormat("Brush %dx%d",brushSize,brushSize),{left+348,82,112,30},layerEnabled))brushSize=brushSize==5?1:brushSize+2;
    if(mode==Mode::Object && supportsTeamOwnership(brush.object)) {
        const auto shownOwner=brush.team;
        if(skin.button((shownOwner==neutralTeam?"Owner: N":TextFormat("Owner: T%d",int(shownOwner)+1)),{left+468,82,140,30},layerEnabled)) {
            activeTeam=(shownOwner+1)%(isFunctionalStructure(brush.object)?14:15);
            brush.team=activeTeam;
        }
    }
    if(skin.button("Team template",{12,float(sh-82),176,27},layerEnabled)){remember();map=MapData::teamScenario();cancelTool();dirty=true;editorZoom=1;pan={};message="Two-team Main Building template generated";}
    if (skin.button(confirmNew ? "Confirm new" : "New map",{12,float(sh-118),176,30},!contextOpen)) {
        if (!dirty || confirmNew) { reset(); confirmNew = false; }
        else { confirmNew = true; message = "Click Confirm new to discard unsaved changes."; }
        confirmLoad = confirmSave = false;
    }
    if (skin.button("Back",{12,float(sh-48),176,32},!contextOpen)) { cancelTool(); return Action::Back; }
    float scale;
    const Rectangle area=mapArea(viewport,scale);
    objectInput(area,scale,viewport);
    BeginScissorMode(int(viewport.x),int(viewport.y),int(viewport.width),int(viewport.height));
    Camera2D camera{};
    camera.offset = {area.x,area.y}; camera.zoom = scale;
    BeginMode2D(camera);
    Rendering::drawMap(map,assets,true,showSpawns,&camera,&viewport,showObjects,showUnits);
    EndMode2D();
    for(int y=0;y<map.height();++y)for(int x=0;x<map.width();++x){
        const auto& c=map.at(x,y);if(!supportsTeamOwnership(c.object)||!layerVisible(c))continue;
        const float cx=area.x+(x*tile+c.offsetX)*scale,cy=area.y+(y*tile+c.offsetY+c.objectHalfExtents().y)*scale;
        if(cx<viewport.x-20||cx>viewport.x+viewport.width+20||cy<viewport.y-20||cy>viewport.y+viewport.height)continue;
        const char* owner=c.team==neutralTeam?"N":TextFormat("T%d",int(c.team)+1);
        const int w=UI::measureText(owner,12);DrawRectangle(int(cx)-w/2-2,int(cy)+1,w+4,15,Fade(BLACK,.8f));UI::drawText(owner,int(cx)-w/2,int(cy)+2,12,RAYWHITE);
    }
    drawSelection(area,scale,assets,viewport);
    DrawRectangleLinesEx(area,1,LIGHTGRAY);
    EndScissorMode();
    DrawRectangleLinesEx(viewport,1,LIGHTGRAY);
    skin.field(field,editingName);
    BeginScissorMode(int(field.x+2),int(field.y+2),int(field.width-4),int(field.height-4));
    UI::drawText(name.c_str(),int(field.x+5),int(field.y+6),15,RAYWHITE);
    EndScissorMode();
    float x = field.x+field.width+8;
    try {
        if (skin.button(confirmSave ? "Overwrite?" : "Save",{x,field.y,100,28},!contextOpen)) {
            const auto path = Battlefield::customMapDirectory()/(name+".json");
            if (std::filesystem::exists(path) && !confirmSave) {
                confirmSave = true; message = "Click Overwrite? to replace this map.";
            } else { files.save(name,map); dirty = false; confirmSave = false; message = "Saved: "+name+".json"; }
            confirmLoad = confirmNew = false;
        }
        if (skin.button(confirmLoad ? "Confirm load" : "Load",{x+106,field.y,120,28},!contextOpen)) {
            if (dirty && !confirmLoad) { confirmLoad = true; message = "Click Confirm load to discard unsaved changes."; }
            else { loadChosen(name); }
            confirmNew = confirmSave = false;
        }
        if (skin.button("Browse",{x+232,field.y,90,28},!contextOpen)) openBrowser();
        if (skin.button("Match",{left+614,82,85,30},!contextOpen)) {world.loadMatch(map,playtestPlayer);return Action::Match;}
        if (skin.button("Playtest",{x+328,field.y,90,28},!contextOpen)) {
            world.loadMap(map,playtestPlayer); world.setPlayerTeam(map.spawnTeam(playtestPlayer));
            message = "Editor map preserved during playtest.";
            return Action::Play;
        }
    } catch (const std::exception& e) { message = e.what(); confirmSave = confirmLoad = false; }
    try{map.validateMatch();UI::drawText("MATCH VALID",int(left),sh-22,14,GREEN);}catch(const std::exception& e){UI::drawText(TextFormat("DRAFT: %s",e.what()),int(left),sh-22,14,GOLD);}
    UI::drawText(message.c_str(),int(left),sh-42,15,LIGHTGRAY);
    if (dirty) UI::drawText("Unsaved changes",12,sh-82,16,GOLD);
    contextMenu();
    return Action::None;
}
}

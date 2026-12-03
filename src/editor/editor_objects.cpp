#include "map_editor.hpp"
#include "menus.hpp"
#include "world_renderer.hpp"
#include <algorithm>
namespace MapEditor {
using namespace Battlefield;
void Editor::cancelTool() {
    mode=Mode::Select; selectedX=selectedY=-1; contextOpen=false;
}
void Editor::beginMove() {
    if (selectedX<0) return;
    brush=map.at(selectedX,selectedY);
    mode=Mode::Move; contextOpen=false;
    message="Click new position; Esc cancels move";
}
Cell Editor::placement(int x,int y,Vector2 mouse,Rectangle area,float scale) const {
    Cell result=brush;
    if(mode!=Mode::Move)result.team=activeTeam;
    result.offsetX=result.offsetY=tile/2;
    if (!snap && !result.spawn) {
        result.offsetX=std::clamp(int((mouse.x-area.x)/scale)-x*tile,0,tile-1);
        result.offsetY=std::clamp(int((mouse.y-area.y)/scale)-y*tile,0,tile-1);
    }
    return result;
}
bool Editor::canPlace(int x,int y) const {
    if (mode==Mode::Move && x==selectedX && y==selectedY) return true;
    return !map.at(x,y).occupied();
}
bool Editor::footprintClear(int x,int y,const Cell& c) const {
    if(c.object==Object::None&&!c.spawn&&mode!=Mode::Spawn)return true;
    auto half=c.spawn||mode==Mode::Spawn?AnnihilationProtocol::Vec{32,32}:c.objectHalfExtents();
    const float cx=x*tile+c.offsetX,cy=y*tile+c.offsetY;
    if(isBuilding(c.object)&&(cx-half.x<0||cy-half.y<0||cx+half.x>map.width()*tile||cy+half.y>map.height()*tile))return false;
    for(int yy=std::max(0,y-objectSearchPadding);yy<=std::min(map.height()-1,y+objectSearchPadding);++yy)
        for(int xx=std::max(0,x-objectSearchPadding);xx<=std::min(map.width()-1,x+objectSearchPadding);++xx){
            if((xx==x&&yy==y)||(mode==Mode::Move&&xx==selectedX&&yy==selectedY))continue;
            const auto& other=map.at(xx,yy);if(!other.occupied()||(!isBuilding(c.object)&&!isBuilding(other.object)))continue;
            if(!other.spawn&&!other.solid&&!isBuilding(other.object)&&other.object!=Object::ResourceNode)continue;
            auto h=other.spawn?AnnihilationProtocol::Vec{32,32}:other.objectHalfExtents();
            if(std::abs(cx-(xx*tile+other.offsetX))<half.x+h.x&&std::abs(cy-(yy*tile+other.offsetY))<half.y+h.y)return false;
        }
    return true;
}
void Editor::pick(float wx,float wy) {
    selectedX=selectedY=-1;
    // Reverse drawing order: select the uppermost object under the cursor.
    for (int y=std::min(map.height()-1,int(wy/tile)+objectSearchPadding);y>=std::max(0,int(wy/tile)-objectSearchPadding);--y)
        for (int x=std::min(map.width()-1,int(wx/tile)+objectSearchPadding);x>=std::max(0,int(wx/tile)-objectSearchPadding);--x) {
            const Cell& cell=map.at(x,y);
            if (!cell.occupied()||!layerVisible(cell)) continue;
            const auto half=cell.spawn?AnnihilationProtocol::Vec{22.f,22.f}:cell.objectHalfExtents();
            float cx=x*tile+(cell.spawn?tile/2:cell.offsetX), cy=y*tile+(cell.spawn?tile/2:cell.offsetY);
            if (std::abs(wx-cx)<=half.x && std::abs(wy-cy)<=half.y) { selectedX=x; selectedY=y; return; }
        }
}
// Vereiste 29: 29. useful member function
// Verplaatst of kopieert een object zonder de achtergrondlaag te wijzigen.
void Editor::objectInput(Rectangle area,float scale,Rectangle viewport) {
    if (contextOpen || editingName) return;
    bool ctrl=IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL);
    if (mode==Mode::Select && selectedX>=0) {
        Cell cell=map.at(selectedX,selectedY);
        if (ctrl && IsKeyPressed(KEY_C)) { clipboard=cell; message="Object copied"; }
        if (IsKeyPressed(KEY_M)) beginMove();
        if (IsKeyPressed(KEY_DELETE)) {
            remember(); cell.clearObject();
            map.setCell(selectedX,selectedY,cell); dirty=true; cancelTool();
        }
    }
    if (ctrl && IsKeyPressed(KEY_V) && clipboard) {
        brush=*clipboard; cancelTool(); mode=brush.spawn?Mode::Spawn:Mode::Object;
        message="Click to place copy; Esc cancels";
    }
    const Vector2 mouse=GetMousePosition();
    if (!CheckCollisionPointRec(mouse,viewport) || !CheckCollisionPointRec(mouse,area)) return;
    float wx=(mouse.x-area.x)/scale, wy=(mouse.y-area.y)/scale;
    int x=int(wx/tile), y=int(wy/tile);
    if (x<0 || x>=map.width() || y<0 || y>=map.height()) return;
    Cell cell=map.at(x,y);
    if (IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)) {
        cancelTool(); pick(wx,wy);
        if (selectedX>=0) {
            contextOpen=true;
            contextPosition={std::max(0.f,std::min(mouse.x,float(GetScreenWidth()-190))),std::max(0.f,std::min(mouse.y,float(GetScreenHeight()-250)))};
        }
        return;
    }
    if (mode==Mode::Terrain && IsMouseButtonDown(MOUSE_BUTTON_LEFT)) {
        const int radius=brushSize/2;
        for(int yy=std::max(0,y-radius);yy<=std::min(map.height()-1,y+radius);++yy)
            for(int xx=std::max(0,x-radius);xx<=std::min(map.width()-1,x+radius);++xx){
                auto tileCell=map.at(xx,yy);
                if(tileCell.terrain==Terrain(terrainId))continue;
                if(!painting){remember();painting=true;}
                tileCell.terrain=Terrain(terrainId);map.setCell(xx,yy,tileCell);dirty=true;
            }
    } else if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
        if (mode==Mode::Select) { pick(wx,wy); return; }
        if (!canPlace(x,y)) { message="Cell occupied"; return; }
        Cell placed=placement(x,y,mouse,area,scale);
        if(!footprintClear(x,y,placed)){message="Building footprint overlaps an object or map boundary";return;}
        if(!layerVisible(placed)){message="Layer hidden - show it before editing";return;}
        placed.terrain=cell.terrain;
        if (mode==Mode::Spawn) {
            int player=map.nextSpawnPlayer();
            if (!player) { message="Maximum eight spawn points"; return; }
            placed=cell; placed.team=activeTeam; placed.spawn=static_cast<std::uint8_t>(player);
        }
        remember();
        if (mode==Mode::Move) {
            Cell old=map.at(selectedX,selectedY); old.clearObject();
            map.setCell(selectedX,selectedY,old);
        }
        map.setCell(x,y,placed); dirty=true;
        if (mode==Mode::Move) { cancelTool(); selectedX=x; selectedY=y; message="Object moved"; }
    }
}
}

#include "map_editor.hpp"
#include <algorithm>
#include <cmath>
namespace MapEditor {
using namespace Battlefield;
void Editor::syncSelection(){selectedX=selection.empty()?-1:selection.back().first;selectedY=selection.empty()?-1:selection.back().second;}
void Editor::cancelTool(){mode=Mode::Select;selection.clear();syncSelection();dragging=marquee=false;}
void Editor::beginMove(){if(!selection.empty()){mode=Mode::Move;message="Click destination for selection; Esc cancels";}}
void Editor::selectAt(int x,int y,bool toggle){Coord p{x,y};if(!toggle)selection.clear();auto it=std::find(selection.begin(),selection.end(),p);if(it!=selection.end()){if(toggle)selection.erase(it);}else selection.push_back(p);syncSelection();}
Cell Editor::placement(int x,int y,Vector2 mouse,Rectangle area,float scale) const{
    Cell result=brush;result.linkGroup=0;
    auto offset=[&](float v,int cell){int n=std::clamp(int(v)-cell*tile,0,tile-1);return snap?(n/gridStep)*gridStep+gridStep/2:n;};
    result.offsetX=offset((mouse.x-area.x)/scale,x);result.offsetY=offset((mouse.y-area.y)/scale,y);return result;
}
bool Editor::canPlace(int x,int y) const{return !map.at(x,y).occupied();}
void Editor::pick(float wx,float wy){selectedX=selectedY=-1;
    for(int y=std::min(map.height()-1,int(wy/tile)+objectSearchPadding);y>=std::max(0,int(wy/tile)-objectSearchPadding);--y)
        for(int x=std::min(map.width()-1,int(wx/tile)+objectSearchPadding);x>=std::max(0,int(wx/tile)-objectSearchPadding);--x){const auto& c=map.at(x,y);if(!c.occupied()||!layerVisible(c))continue;auto h=c.objectHalfExtents();if(std::abs(wx-x*tile-c.offsetX)<=h.x&&std::abs(wy-y*tile-c.offsetY)<=h.y){selectedX=x;selectedY=y;return;}}
}
void Editor::eraseSelection(){if(selection.empty())return;remember();for(auto [x,y]:selection){auto c=map.at(x,y);if(terrainSelection){c.terrain=Terrain::Grass;c.prefabTerrain=false;}else c.clearObject();map.setCell(x,y,c);}dirty=true;cancelTool();message="Selection deleted";}
bool Editor::moveSelection(int dx,int dy){
    if(selection.empty()||(!dx&&!dy))return false;
    if(terrainSelection){dx=int(std::round(float(dx)/tile))*tile;dy=int(std::round(float(dy)/tile))*tile;}
    struct Move{Coord from,to;Cell cell;};std::vector<Move> moves;
    for(auto p:selection){auto [x,y]=p;auto c=map.at(x,y);int wx=x*tile+(terrainSelection?0:c.offsetX)+dx,wy=y*tile+(terrainSelection?0:c.offsetY)+dy;
        if(wx<0||wy<0||wx>=map.width()*tile||wy>=map.height()*tile){message="Move outside map";return false;}
        Coord to{wx/tile,wy/tile};if(std::any_of(moves.begin(),moves.end(),[&](const Move& m){return m.to==to;})){message="Two objects would occupy one cell";return false;}
        if(!terrainSelection&&map.at(to.first,to.second).occupied()&&std::find(selection.begin(),selection.end(),to)==selection.end()){message="Destination occupied";return false;}
        if(!terrainSelection){c.offsetX=wx%tile;c.offsetY=wy%tile;}moves.push_back({p,to,c});}
    remember();for(const auto& m:moves){auto c=map.at(m.from.first,m.from.second);if(terrainSelection){c.terrain=Terrain::Grass;c.prefabTerrain=false;}else c.clearObject();map.setCell(m.from.first,m.from.second,c);}
    selection.clear();for(const auto& m:moves){auto c=map.at(m.to.first,m.to.second);if(terrainSelection){c.terrain=m.cell.terrain;c.prefabTerrain=m.cell.prefabTerrain;}else{auto t=c.terrain;auto painted=c.prefabTerrain;c=m.cell;c.terrain=t;c.prefabTerrain=painted;}map.setCell(m.to.first,m.to.second,c);selection.push_back(m.to);}syncSelection();dirty=true;message="Selection moved";return true;
}
void Editor::objectInput(Rectangle area,float scale,Rectangle viewport){
    if(editingName)return;
    bool ctrl=IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL),shift=IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT);
    if(mode==Mode::Select){if(ctrl&&IsKeyPressed(KEY_C)&&selectedX>=0&&!terrainSelection){clipboard=map.at(selectedX,selectedY);message="Object copied";}if(IsKeyPressed(KEY_M))beginMove();if(IsKeyPressed(KEY_DELETE))eraseSelection();}
    if(ctrl&&IsKeyPressed(KEY_V)&&clipboard){brush=*clipboard;cancelTool();mode=Mode::Object;message="Click to place copy";}
    Vector2 mouse=GetMousePosition();const bool inside=CheckCollisionPointRec(mouse,viewport)&&CheckCollisionPointRec(mouse,area);
    if(dragging||marquee){dragEnd=mouse;if(!IsMouseButtonDown(MOUSE_BUTTON_LEFT)){const float ax=std::abs(mouse.x-dragStart.x),ay=std::abs(mouse.y-dragStart.y);if(inside&&(ax>4||ay>4)){
        if(dragging){int dx=int(std::round((mouse.x-dragStart.x)/scale)),dy=int(std::round((mouse.y-dragStart.y)/scale));if(snap){int step=terrainSelection?tile:gridStep;dx=int(std::round(float(dx)/step))*step;dy=int(std::round(float(dy)/step))*step;}moveSelection(dx,dy);}
        else{float x0=(std::min(mouse.x,dragStart.x)-area.x)/scale,x1=(std::max(mouse.x,dragStart.x)-area.x)/scale,y0=(std::min(mouse.y,dragStart.y)-area.y)/scale,y1=(std::max(mouse.y,dragStart.y)-area.y)/scale;for(int y=0;y<map.height();++y)for(int x=0;x<map.width();++x){const auto& c=map.at(x,y);float cx=x*tile+(terrainSelection?tile/2:c.offsetX),cy=y*tile+(terrainSelection?tile/2:c.offsetY);if((terrainSelection||(c.occupied()&&layerVisible(c)))&&cx>=x0&&cx<=x1&&cy>=y0&&cy<=y1&&std::find(selection.begin(),selection.end(),Coord{x,y})==selection.end())selection.emplace_back(x,y);}syncSelection();}}
        dragging=marquee=false;}return;}
    if(!inside)return;
    float wx=(mouse.x-area.x)/scale,wy=(mouse.y-area.y)/scale;int x=int(wx/tile),y=int(wy/tile);if(x<0||x>=map.width()||y<0||y>=map.height())return;
    if(IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)){
        const bool terrain=paletteTab==0;
        if(!terrain){pick(wx,wy);x=selectedX;y=selectedY;if(x<0){syncSelection();return;}}
        auto c=map.at(x,y);remember();if(terrain){c.terrain=Terrain::Grass;c.prefabTerrain=false;}else c.clearObject();map.setCell(x,y,c);
        selection.clear();syncSelection();dirty=true;message=terrain?"Tile reset to grass":"Object deleted";return;
    }
    if(mode==Mode::Terrain&&IsMouseButtonDown(MOUSE_BUTTON_LEFT)){int r=brushSize/2;for(int yy=std::max(0,y-r);yy<=std::min(map.height()-1,y+r);++yy)for(int xx=std::max(0,x-r);xx<=std::min(map.width()-1,x+r);++xx){auto c=map.at(xx,yy);if(c.terrain==Terrain(terrainId)&&(!creator||c.prefabTerrain))continue;if(!painting){remember();painting=true;}c.terrain=Terrain(terrainId);c.prefabTerrain=creator;map.setCell(xx,yy,c);dirty=true;}return;}
    if(!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))return;
    if(mode==Mode::Move&&selectedX>=0){int dx=int(wx)-selectedX*tile-(terrainSelection?tile/2:map.at(selectedX,selectedY).offsetX),dy=int(wy)-selectedY*tile-(terrainSelection?tile/2:map.at(selectedX,selectedY).offsetY);if(snap){dx=int(std::round(float(dx)/gridStep))*gridStep;dy=int(std::round(float(dy)/gridStep))*gridStep;}moveSelection(dx,dy);mode=Mode::Select;return;}
    if(mode==Mode::Select){terrainSelection=paletteTab==0;int px=x,py=y;if(!terrainSelection){pick(wx,wy);px=selectedX;py=selectedY;}if(px>=0&&!shift){if(ctrl)selectAt(px,py,true);else if(std::find(selection.begin(),selection.end(),Coord{px,py})==selection.end())selectAt(px,py,false);else syncSelection();dragging=!ctrl;dragStart=dragEnd=mouse;}else{if(!ctrl)selection.clear();syncSelection();marquee=true;dragStart=dragEnd=mouse;}return;}
    if(mode==Mode::Prefab){stamp(x,y,true);return;}
    if(!canPlace(x,y)){message="Cell occupied";return;}auto c=placement(x,y,mouse,area,scale);if(!layerVisible(c)){message="Layer hidden";return;}c.terrain=map.at(x,y).terrain;c.prefabTerrain=map.at(x,y).prefabTerrain;remember();map.setCell(x,y,c);dirty=true;
}
}

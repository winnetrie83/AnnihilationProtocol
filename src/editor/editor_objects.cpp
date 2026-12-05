#include "map_editor.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace MapEditor {
using namespace Battlefield;
void Editor::syncSelection(){inspectorScroll=0;selectedX=selection.empty()?-1:selection.back().first;selectedY=selection.empty()?-1:selection.back().second;}
void Editor::cancelTool(){mode=Mode::Select;selectedPrefab=0;selection.clear();syncSelection();dragging=marquee=barrierStroke=false;}
void Editor::beginMove(){if(!selection.empty()||selectedPrefab){mode=Mode::Move;message="Click destination for selection; Esc cancels";}}
void Editor::selectAt(int x,int y,bool toggle){if(selectedPrefab){selection.clear();selectedPrefab=0;}Coord p{x,y};if(!toggle)selection.clear();auto it=std::find(selection.begin(),selection.end(),p);if(it!=selection.end()){if(toggle)selection.erase(it);}else selection.push_back(p);syncSelection();}
void Editor::selectPrefab(int id){selectedPrefab=id;terrainSelection=false;selection=map.prefabParts(id).objects;syncSelection();}
int Editor::prefabAt(float wx,float wy) const{
    if(selectedX>=0)return map.at(selectedX,selectedY).prefabId;
    if(showBarriers)for(auto it=map.barriers().rbegin();it!=map.barriers().rend();++it)if(it->prefabId&&wx>=it->x&&wx<it->x+it->w&&wy>=it->y&&wy<it->y+it->h)return it->prefabId;
    int x=int(wx/tile),y=int(wy/tile);return map.at(x,y).terrainPrefabId;
}
int Editor::selectionStep() const{
    if(terrainSelection||(selectedPrefab&&!map.prefabParts(selectedPrefab).terrain.empty()))return tile;
    return snap?gridStep:1;
}
Cell Editor::placement(int x,int y,Vector2 mouse,Rectangle area,float scale) const{
    Cell result=brush;result.linkGroup=0;result.prefabId=0;result.terrainPrefabId=0;
    auto offset=[&](float v,int cell){int n=std::clamp(int(v)-cell*tile,0,tile-1);return snap?(n/gridStep)*gridStep+gridStep/2:n;};
    result.offsetX=offset((mouse.x-area.x)/scale,x);result.offsetY=offset((mouse.y-area.y)/scale,y);return result;
}
bool Editor::canPlace(int x,int y) const{return map.freeObjectRow(x,y)>=0;}
void Editor::pick(float wx,float wy,bool cycle){Coord previous{selectedX,selectedY};selectedX=selectedY=-1;std::vector<Coord> hits;
    for(int layer=map.layers()-1;layer>=0;--layer)for(int py=std::min(map.height()-1,int(wy/tile)+objectSearchPadding);py>=std::max(0,int(wy/tile)-objectSearchPadding);--py)
        for(int x=std::min(map.width()-1,int(wx/tile)+objectSearchPadding);x>=std::max(0,int(wx/tile)-objectSearchPadding);--x){const int y=py+layer*map.height();const auto& c=map.at(x,y);if(!c.occupied()||!layerVisible(c))continue;auto h=c.objectHalfExtents();if(std::abs(wx-x*tile-c.offsetX)<=h.x&&std::abs(wy-map.physicalY(y)*tile-c.offsetY)<=h.y){hits.emplace_back(x,y);}}
    if(!hits.empty()){auto it=std::find(hits.begin(),hits.end(),previous);auto chosen=cycle&&it!=hits.end()?hits[(std::size_t(it-hits.begin())+1)%hits.size()]:hits.front();selectedX=chosen.first;selectedY=chosen.second;}
}
void Editor::eraseSelection(){if(selectedPrefab){remember();map.removePrefab(selectedPrefab);dirty=true;cancelTool();message="Custom object deleted";return;}if(selection.empty())return;remember();for(auto [x,y]:selection){auto c=map.at(x,y);if(terrainSelection){c.terrain=Terrain::Grass;c.prefabTerrain=false;c.terrainPrefabId=0;}else c.clearObject();map.setCell(x,y,c);}dirty=true;cancelTool();message="Selection deleted";}
bool Editor::moveSelection(int dx,int dy){
    if(selectedPrefab){MapData next=map;if(!next.movePrefab(selectedPrefab,dx,dy)){message="Cannot move custom object here";return false;}remember();map=std::move(next);selectPrefab(selectedPrefab);dirty=true;message="Custom object moved";return true;}
    if(selection.empty()||(!dx&&!dy))return false;
    if(terrainSelection){dx=int(std::round(float(dx)/tile))*tile;dy=int(std::round(float(dy)/tile))*tile;}
    MapData next=map;std::vector<std::pair<Coord,Cell>> moving;
    for(auto p:selection){auto c=map.at(p.first,p.second);moving.emplace_back(p,c);auto cleared=c;if(terrainSelection){cleared.terrain=Terrain::Grass;cleared.prefabTerrain=false;cleared.terrainPrefabId=0;}else cleared.clearObject();next.setCell(p.first,p.second,cleared);}
    std::vector<Coord> result;
    std::sort(moving.begin(),moving.end(),[](auto& a,auto& b){return a.first.second<b.first.second;});
    for(auto [p,c]:moving){int wx=p.first*tile+(terrainSelection?0:c.offsetX)+dx,wy=map.physicalY(p.second)*tile+(terrainSelection?0:c.offsetY)+dy;
        if(wx<0||wy<0||wx>=map.width()*tile||wy>=map.height()*tile){message="Move outside map";return false;}
        int x=wx/tile,y=wy/tile;
        if(terrainSelection){auto dest=next.at(x,y);if(dest.terrainPrefabId){message="Destination belongs to a custom object";return false;}dest.terrain=c.terrain;dest.prefabTerrain=c.prefabTerrain;next.setCell(x,y,dest);}
        else{c.offsetX=wx%tile;c.offsetY=wy%tile;y=next.placeObject(x,y,c);if(y<0){message="Object layer limit";return false;}}
        result.emplace_back(x,y);
    }
    remember();map=std::move(next);selection=std::move(result);syncSelection();dirty=true;message="Selection moved";return true;
}
void Editor::objectInput(Rectangle area,float scale,Rectangle viewport){
    if(editingName)return;
    bool ctrl=IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL),shift=IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT);
    if(mode==Mode::Select){if(ctrl&&IsKeyPressed(KEY_C)&&selectedPrefab){clipboardPrefab=map.copyPrefab(selectedPrefab);clipboard.reset();message="Custom object copied";}else if(ctrl&&IsKeyPressed(KEY_C)&&selectedX>=0&&!terrainSelection){clipboard=map.at(selectedX,selectedY);clipboardPrefab.reset();message="Object copied";}if(IsKeyPressed(KEY_M))beginMove();if(IsKeyPressed(KEY_DELETE))eraseSelection();}
    if(ctrl&&IsKeyPressed(KEY_V)&&clipboardPrefab){prefabBrush=*clipboardPrefab;cancelTool();mode=Mode::Prefab;paletteTab=4;message="Click to place custom object copy";}
    else if(ctrl&&IsKeyPressed(KEY_V)&&clipboard){brush=*clipboard;cancelTool();mode=Mode::Object;message="Click to place copy";}
    Vector2 mouse=GetMousePosition();const bool inside=CheckCollisionPointRec(mouse,viewport)&&CheckCollisionPointRec(mouse,area);
    if(dragging||marquee){dragEnd=mouse;if(!IsMouseButtonDown(MOUSE_BUTTON_LEFT)){const float ax=std::abs(mouse.x-dragStart.x),ay=std::abs(mouse.y-dragStart.y);if(inside&&(ax>4||ay>4)){
        if(dragging){int dx=int(std::round((mouse.x-dragStart.x)/scale)),dy=int(std::round((mouse.y-dragStart.y)/scale));{int step=selectionStep();dx=int(std::round(float(dx)/step))*step;dy=int(std::round(float(dy)/step))*step;}moveSelection(dx,dy);}
        else{float x0=(std::min(mouse.x,dragStart.x)-area.x)/scale,x1=(std::max(mouse.x,dragStart.x)-area.x)/scale,y0=(std::min(mouse.y,dragStart.y)-area.y)/scale,y1=(std::max(mouse.y,dragStart.y)-area.y)/scale;for(int y=0;y<(terrainSelection?map.height():map.objectRows());++y)for(int x=0;x<map.width();++x){const auto& c=map.at(x,y);float cx=x*tile+(terrainSelection?tile/2:c.offsetX),cy=map.physicalY(y)*tile+(terrainSelection?tile/2:c.offsetY);if((terrainSelection?!c.terrainPrefabId:(c.occupied()&&!c.prefabId&&layerVisible(c)))&&cx>=x0&&cx<=x1&&cy>=y0&&cy<=y1&&std::find(selection.begin(),selection.end(),Coord{x,y})==selection.end())selection.emplace_back(x,y);}syncSelection();}}
        dragging=marquee=barrierStroke=false;}return;}
    if(mode==Mode::Barrier){
        bool erase=IsMouseButtonDown(MOUSE_BUTTON_RIGHT),paint=IsMouseButtonDown(MOUSE_BUTTON_LEFT)||erase;
        if(!inside||!paint){barrierStroke=false;return;}
        Vector2 p{(mouse.x-area.x)/scale,(mouse.y-area.y)/scale};
        if(!barrierStroke){remember();previousBarrier=p;barrierStroke=true;}
        float dx=p.x-previousBarrier.x,dy=p.y-previousBarrier.y;
        int steps=std::max(1,int(std::ceil(std::max(std::abs(dx),std::abs(dy))/std::max(1,barrierSize/2))));
        try{for(int i=1;i<=steps;++i){int x=std::clamp(int(previousBarrier.x+dx*i/steps)-barrierSize/2,0,map.width()*tile-barrierSize),y=std::clamp(int(previousBarrier.y+dy*i/steps)-barrierSize/2,0,map.height()*tile-barrierSize);BarrierBlock b{x,y,barrierSize,barrierSize};if(erase)map.eraseBarrier(b);else map.addBarrier(b);}dirty=true;}
        catch(const std::exception& e){message=e.what();}previousBarrier=p;return;
    }
    if(!inside)return;
    float wx=(mouse.x-area.x)/scale,wy=(mouse.y-area.y)/scale;int x=int(wx/tile),y=int(wy/tile);if(x<0||x>=map.width()||y<0||y>=map.height())return;
    if(IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)){
        const bool terrain=paletteTab==0;
        if(!terrain){pick(wx,wy);int group=prefabAt(wx,wy);if(group){selectPrefab(group);eraseSelection();return;}x=selectedX;y=selectedY;if(x<0){cancelTool();return;}}
        auto c=map.at(x,y);remember();if(terrain){c.terrain=Terrain::Grass;c.prefabTerrain=false;c.terrainPrefabId=0;}else c.clearObject();map.setCell(x,y,c);
        selectedPrefab=0;selection.clear();syncSelection();dirty=true;message=terrain?"Tile reset to grass":"Object deleted";return;
    }
    if(mode==Mode::Terrain&&IsMouseButtonDown(MOUSE_BUTTON_LEFT)){int r=brushSize/2;for(int yy=std::max(0,y-r);yy<=std::min(map.height()-1,y+r);++yy)for(int xx=std::max(0,x-r);xx<=std::min(map.width()-1,x+r);++xx){auto c=map.at(xx,yy);if(c.terrain==Terrain(terrainId)&&(!creator||c.prefabTerrain))continue;if(!painting){remember();painting=true;}c.terrain=Terrain(terrainId);c.prefabTerrain=creator;map.setCell(xx,yy,c);dirty=true;}return;}
    if(!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))return;
    if(mode==Mode::Move&&(selectedX>=0||selectedPrefab)){
        int ax=0,ay=0;
        if(selectedX>=0){const auto& c=map.at(selectedX,selectedY);ax=selectedX*tile+(terrainSelection?tile/2:c.offsetX);ay=map.physicalY(selectedY)*tile+(terrainSelection?tile/2:c.offsetY);}
        else{auto parts=map.prefabParts(selectedPrefab);if(!parts.terrain.empty()){ax=parts.terrain.front().first*tile+tile/2;ay=parts.terrain.front().second*tile+tile/2;}else if(!parts.barriers.empty()){ax=parts.barriers.front().x;ay=parts.barriers.front().y;}}
        int step=selectionStep();moveSelection(int(std::round((wx-ax)/step))*step,int(std::round((wy-ay)/step))*step);mode=Mode::Select;return;
    }
    if(mode==Mode::Select){
        terrainSelection=paletteTab==0;int px=x,py=y,group=0;
        if(!terrainSelection){pick(wx,wy,IsKeyDown(KEY_LEFT_ALT)||IsKeyDown(KEY_RIGHT_ALT));px=selectedX;py=selectedY;group=prefabAt(wx,wy);}
        else group=map.at(x,y).terrainPrefabId;
        if(group&&!shift){selectPrefab(group);dragging=true;dragStart=dragEnd=mouse;return;}
        if(selectedPrefab){selectedPrefab=0;selection.clear();syncSelection();}
        if(px>=0&&!shift){if(ctrl)selectAt(px,py,true);else if(std::find(selection.begin(),selection.end(),Coord{px,py})==selection.end())selectAt(px,py,false);else syncSelection();dragging=!ctrl;dragStart=dragEnd=mouse;}
        else{if(!ctrl)selection.clear();syncSelection();marquee=true;dragStart=dragEnd=mouse;}return;
    }
    if(mode==Mode::Prefab){int ox=snap?(int(wx)%tile/gridStep)*gridStep:int(wx)%tile,oy=snap?(int(wy)%tile/gridStep)*gridStep:int(wy)%tile;stamp(x,y,true,ox,oy);return;}
    if(!canPlace(x,y)){message="Object layer limit (16)";return;}auto c=placement(x,y,mouse,area,scale);if(!layerVisible(c)){message="Layer hidden";return;}c.terrain=map.at(x,y).terrain;c.prefabTerrain=map.at(x,y).prefabTerrain;remember();map.placeObject(x,y,c);dirty=true;
}
}

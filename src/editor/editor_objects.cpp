#include "asset_categories.hpp"
#include "map_editor.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
namespace MapEditor {
using namespace Battlefield;
void Editor::syncSelection(){inspectorScroll=0;selectedX=selection.empty()?-1:selection.back().first;selectedY=selection.empty()?-1:selection.back().second;}
void Editor::finishBarrierStroke(){
    if(!barrierStroke)return;
    barrierStroke=false;
    try{map.mergeBarriers(barrierGroup);}catch(const std::exception& e){message=e.what();}
}
void Editor::cancelTool(){tileStroke.reset();painting=false;finishBarrierStroke();mode=Mode::Select;selectedPrefab=0;editingPrefab=0;selection.clear();syncSelection();dragging=marquee=barrierStroke=false;}
void Editor::beginMove(){if(!selection.empty()||selectedPrefab){mode=Mode::Move;message="Click destination for selection; Esc cancels";}}
void Editor::selectAt(int x,int y,bool toggle){if(selectedPrefab){selection.clear();selectedPrefab=0;}Coord p{x,y};if(!toggle)selection.clear();auto it=std::find(selection.begin(),selection.end(),p);if(it!=selection.end()){if(toggle)selection.erase(it);}else selection.push_back(p);syncSelection();}
void Editor::selectPrefab(int id){auto parts=map.prefabParts(id);selectedPrefab=parts.empty()?0:id;terrainSelection=false;selection=std::move(parts.objects);syncSelection();}
int Editor::prefabAt(float wx,float wy) const{
    if(editingPrefab||creator)return 0;
    if(selectedX>=0)return map.at(selectedX,selectedY).prefabId;
    if(showBarriers)for(auto it=map.barriers().rbegin();it!=map.barriers().rend();++it)if(it->prefabId&&wx>=it->x&&wx<it->x+it->w&&wy>=it->y&&wy<it->y+it->h)return it->prefabId;
    int x=int(wx/tile),y=int(wy/tile);return map.at(x,y).terrainPrefabId;
}
int Editor::selectionStep() const{
    if(terrainSelection||(selectedPrefab&&!map.prefabParts(selectedPrefab).terrain.empty()))return tile;
    return snap?gridStep:1;
}
Cell Editor::placement(int x,int y,Vector2 mouse,Rectangle area,float scale) const{
    Cell result=brush;result.linkGroup=0;result.prefabId=editingPrefab;result.terrainPrefabId=0;
    result.drawOrder=creator?activeLayer:autoLayer?map.topDrawOrder(x,y)+1:activeLayer;
    if(creator)applyCreatorLayer(result,map.creatorLayers().at(activeLayer));
    auto offset=[&](float v,int cell){int n=std::clamp(int(v)-cell*tile,0,tile-1);return snap?(n/gridStep)*gridStep+gridStep/2:n;};
    result.offsetX=offset((mouse.x-area.x)/scale,x);result.offsetY=offset((mouse.y-area.y)/scale,y);return result;
}
bool Editor::canPlace(int x,int y) const {
    int order=creator?activeLayer:autoLayer?map.topDrawOrder(x,y)+1:activeLayer;
    return map.freeObjectRow(x,y)>=0&&order<=maxDrawOrder&&!hiddenLayers.count(order)&&!lockedLayers.count(order);
}
bool Editor::selectionEditable() const {
    for(auto [x,y]:selection)if(!terrainSelection&&!layerEditable(map.at(x,y)))return false;
    return true;
}
void Editor::copySelected(){
    if(selectedPrefab){clipboardPrefab=map.copyPrefab(selectedPrefab);clipboard.reset();message="Custom object copied";return;}
    if(selection.empty())return;
    if(selection.size()==1&&!terrainSelection){clipboard=map.at(selectedX,selectedY);clipboardPrefab.reset();message="Object copied";return;}
    clipboardPrefab=map.copySelection(selection,terrainSelection);clipboard.reset();message="Selection copied";
}
bool Editor::transformSelection(int turns,float factor){
    if(!selectionEditable()||(!selectedPrefab&&selection.empty()))return false;
    if(terrainSelection){if(factor!=1.f)return false;remember();for(auto [x,y]:selection){auto c=map.at(x,y);c.terrainRotation=(c.terrainRotation+turns+4)%4;map.setCell(x,y,c);}dirty=true;return true;}
    MapData next=map;
    if(selectedPrefab){
        if(!next.transformPrefab(selectedPrefab,turns,factor)){message="Transform blocked (bounds, size or terrain grid)";return false;}
        remember();map=std::move(next);selectPrefab(selectedPrefab);dirty=true;return true;
    }
    if(selection.size()==1){
        auto [x,y]=selection.front();auto c=map.at(x,y);
        int size=int(std::lround(c.sizePercent*factor));if(size<50||size>200){message="Size range 50-200%";return false;}
        c.rotation=(c.rotation+turns+4)%4;c.sizePercent=size;
        remember();map.setCell(x,y,c);dirty=true;return true;
    }
    // A temporary prefab rotates/scales the selected parts around one common pivot.
    for(auto [x,y]:selection){auto c=next.at(x,y);c.prefabId=0;next.setCell(x,y,c);}
    const int id=next.groupObjects(selection);
    if(!id||!next.transformPrefab(id,turns,factor)){message="Transform blocked (bounds or size limit)";return false;}
    auto result=next.prefabParts(id).objects;next.removePrefab(id,true);
    if(editingPrefab)for(auto [x,y]:result){auto c=next.at(x,y);c.prefabId=editingPrefab;next.setCell(x,y,c);}
    remember();map=std::move(next);selection=std::move(result);syncSelection();dirty=true;return true;
}
void Editor::pick(float wx,float wy,bool cycle){
    Coord previous{selectedX,selectedY};selectedX=selectedY=-1;std::vector<Coord> hits;
    for(int layer=map.layers()-1;layer>=0;--layer)
        for(int py=std::min(map.height()-1,int(wy/tile)+objectSearchPadding);py>=std::max(0,int(wy/tile)-objectSearchPadding);--py)
            for(int x=std::min(map.width()-1,int(wx/tile)+objectSearchPadding);x>=std::max(0,int(wx/tile)-objectSearchPadding);--x){
                const int y=py+layer*map.height();const auto& c=map.at(x,y);
                if(!c.occupied()||!layerEditable(c)||(editingPrefab&&c.prefabId!=editingPrefab))continue;
                const auto pos=map.position(x,y,c);auto half=c.objectHalfExtents();
                bool hit=std::abs(wx-pos.x)<=half.x&&std::abs(wy-pos.y)<=half.y;
                if(editorAssets&&hit){
                    const auto type=isTurretPlatform(c.object)?baseStructure(c.object):c.object;
                    if(isCombatUnit(type)){
                        const auto& mask=editorAssets->masks.units[unitIndex(type)][0];
                        if(mask){float scale=unitSpec(type).scale*c.sizePercent/100.f;
                            bool infantry=(type>=Object::PistolSoldier&&type<=Object::HeavyRobot)||type==Object::CombatRobot;
                            const float angle=90.f*c.rotation+(isTank(type)?180.f:infantry?-90.f:0.f);
                            hit=Physics::overlaps(Physics::circle({wx,wy},.75f),Physics::spriteCollider(*mask,pos,{scale,scale},angle,{infantry?.38f:.5f,.5f}));
                        }
                    }else if(const auto& mask=editorAssets->masks.objects[int(c.object)]){
                        auto size=c.objectSize();
                        hit=Physics::overlaps(Physics::circle({wx,wy},.75f),Physics::spriteCollider(*mask,pos,{size.x/mask->width,size.y/mask->height},90.f*c.rotation));
                    }
                }
                if(hit)hits.emplace_back(x,y);
            }
    std::stable_sort(hits.begin(),hits.end(),[&](Coord a,Coord b){return map.at(a.first,a.second).drawOrder>map.at(b.first,b.second).drawOrder;});
    if(!hits.empty()){
        auto it=std::find(hits.begin(),hits.end(),previous);
        auto chosen=cycle&&it!=hits.end()?hits[(std::size_t(it-hits.begin())+1)%hits.size()]:hits.front();
        selectedX=chosen.first;selectedY=chosen.second;
    }
}
void Editor::eraseSelection(){
    if(!selectionEditable()){message="Selection has hidden or locked parts";return;}
    if(selectedPrefab){remember();map.removePrefab(selectedPrefab);dirty=true;cancelTool();message="Custom object deleted";return;}
    if(selection.empty())return;
    if(terrainSelection)for(auto [x,y]:selection){
        int id=map.at(x,y).terrainPrefabId;if(id&&id!=editingPrefab){message="Prefab terrain protected";return;}
    }
    remember();
    for(auto [x,y]:selection){
        auto c=map.at(x,y);
        if(terrainSelection){c.terrain=c.terrainPrefabId?c.terrainUnderlay:Terrain::Grass;c.terrainRotation=c.terrainPrefabId?c.terrainUnderlayRotation:0;c.prefabTerrain=false;c.terrainPrefabId=0;c.terrainUnderlay=Terrain::Grass;c.terrainUnderlayRotation=0;}
        else c.clearObject();
        map.setCell(x,y,c);
    }
    int group=editingPrefab;dirty=true;cancelTool();editingPrefab=group;message="Selection deleted";
}
bool Editor::moveSelection(int dx,int dy){
    if(!selectionEditable()){message="Selection has hidden or locked parts";return false;}
    if(selectedPrefab){MapData next=map;if(!next.movePrefab(selectedPrefab,dx,dy)){message="Cannot move custom object here";return false;}remember();map=std::move(next);selectPrefab(selectedPrefab);dirty=true;message="Custom object moved";return true;}
    if(selection.empty()||(!dx&&!dy))return false;
    if(terrainSelection){dx=int(std::round(float(dx)/tile))*tile;dy=int(std::round(float(dy)/tile))*tile;}
    MapData next=map;std::vector<std::pair<Coord,Cell>> moving;
    for(auto p:selection){auto c=map.at(p.first,p.second);moving.emplace_back(p,c);auto cleared=c;if(terrainSelection){if(c.terrainPrefabId&&c.terrainPrefabId!=editingPrefab){message="Prefab terrain protected";return false;}cleared.terrain=c.terrainPrefabId?c.terrainUnderlay:Terrain::Grass;cleared.terrainRotation=c.terrainPrefabId?c.terrainUnderlayRotation:0;cleared.prefabTerrain=false;cleared.terrainPrefabId=0;cleared.terrainUnderlay=Terrain::Grass;cleared.terrainUnderlayRotation=0;}else cleared.clearObject();next.setCell(p.first,p.second,cleared);}
    std::vector<Coord> result;
    std::sort(moving.begin(),moving.end(),[](auto& a,auto& b){return a.first.second<b.first.second;});
    for(auto [p,c]:moving){int wx=p.first*tile+(terrainSelection?0:c.offsetX)+dx,wy=map.physicalY(p.second)*tile+(terrainSelection?0:c.offsetY)+dy;
        if(wx<0||wy<0||wx>=map.width()*tile||wy>=map.height()*tile){message="Move outside map";return false;}
        int x=wx/tile,y=wy/tile;
        if(terrainSelection){auto dest=next.at(x,y);if(dest.terrainPrefabId){message="Destination belongs to a custom object";return false;}dest.terrainUnderlay=c.terrainPrefabId?dest.terrain:Terrain::Grass;dest.terrainUnderlayRotation=c.terrainPrefabId?dest.terrainRotation:0;dest.terrainPrefabId=c.terrainPrefabId;dest.terrain=c.terrain;dest.terrainRotation=c.terrainRotation;dest.prefabTerrain=c.prefabTerrain;next.setCell(x,y,dest);}
        else{c.offsetX=wx%tile;c.offsetY=wy%tile;y=next.placeObject(x,y,c);if(y<0){message="Object layer limit";return false;}}
        result.emplace_back(x,y);
    }
    remember();map=std::move(next);selection=std::move(result);syncSelection();dirty=true;message="Selection moved";return true;
}
// Look up a centred overlay in the current layer, leaving floors and other props intact.
int Editor::overlayRow(int x,int y) const{
    int result=-1;
    const auto category=terrainCategory(terrainId);
    for(int l=0;l<map.layers();++l){
        const int row=y+l*map.height();
        const auto& c=map.at(x,row);
        if(!isTileObject(c.object)||c.prefabId!=editingPrefab||c.offsetX!=tile/2||
           c.offsetY!=tile/2||c.sizePercent!=100||objectCategory(int(c.object))!=category)continue;
        if(!autoLayer&&c.drawOrder!=activeLayer)continue;
        if(result<0||c.drawOrder>map.at(x,result).drawOrder)result=row;
    }
    return result;
}
void Editor::paintTile(int x,int y){
    auto beginChange=[&]{if(!painting){remember();painting=true;}};
    const auto terrain=Terrain(terrainId);
    if(creator){
        // paintCreatorTile replaces a grid tile only within the active layer.
        for(int l=0;l<map.layers();++l){
            const auto& old=map.at(x,y+l*map.height());
            if(old.drawOrder==activeLayer&&old.object==tileObject(terrain)&&old.rotation==0&&
               old.offsetX==tile/2&&old.offsetY==tile/2&&old.sizePercent==100)return;
        }
        beginChange();
        if(map.paintCreatorTile(x,y,terrain,activeLayer))dirty=true;
        else if(map.freeObjectRow(x,y)<0)message="Tile cell full (16 parts)";
        return;
    }
    if(overlayTile(terrainId)){
        const int row=overlayRow(x,y);
        const bool roof=terrainCategory(terrainId)==AssetCategory::Roofs;
        Cell c;
        if(row>=0){
            c=map.at(x,row);
            if(!layerEditable(c)||(c.object==tileObject(terrain)&&c.rotation==0))return;
        }else{
            if(!canPlace(x,y)){message="Cell full or layer hidden/locked";return;}
            c.drawOrder=autoLayer?map.topDrawOrder(x,y)+1:activeLayer;
            c.prefabId=editingPrefab;
            c.walkMode=roof?WalkMode::Under:WalkMode::Block;
            c.solid=!roof;c.indestructible=true;
        }
        c.object=tileObject(terrain);c.rotation=0;
        beginChange();
        if(row>=0)map.setCell(x,row,c);
        else map.placeObject(x,y,c);
        dirty=true;return;
    }
    auto c=map.at(x,y);
    if(c.terrainPrefabId&&c.terrainPrefabId!=editingPrefab){message="Prefab terrain protected";return;}
    if(c.terrain==terrain&&c.terrainRotation==0&&(!editingPrefab||c.terrainPrefabId==editingPrefab))return;
    beginChange();
    if(editingPrefab&&!c.terrainPrefabId){
        c.terrainUnderlay=c.terrain;c.terrainUnderlayRotation=c.terrainRotation;c.terrainPrefabId=editingPrefab;
    }
    c.terrain=terrain;c.terrainRotation=0;c.prefabTerrain=editingPrefab!=0;
    map.setCell(x,y,c);dirty=true;
}
void Editor::objectInput(Rectangle area,float scale,Rectangle viewport){
    if(editingName||editingSearch)return;
    bool ctrl=IsKeyDown(KEY_LEFT_CONTROL)||IsKeyDown(KEY_RIGHT_CONTROL),shift=IsKeyDown(KEY_LEFT_SHIFT)||IsKeyDown(KEY_RIGHT_SHIFT);
    if(mode==Mode::Select){
        if(ctrl&&IsKeyPressed(KEY_C))copySelected();
        if(ctrl&&IsKeyPressed(KEY_D)&&(!selection.empty()||selectedPrefab)){copySelected();if(clipboardPrefab){prefabBrush=*clipboardPrefab;cancelTool();mode=Mode::Prefab;}else if(clipboard){brush=*clipboard;cancelTool();mode=Mode::Object;autoLayer=false;if(!creator)activeLayer=std::max(0,brush.drawOrder);}message="Click to duplicate selection";}
        if(IsKeyPressed(KEY_M))beginMove();
        if(IsKeyPressed(KEY_DELETE))eraseSelection();
        if(IsKeyPressed(KEY_R))transformSelection(1,1.f);
    }
    if(ctrl&&IsKeyPressed(KEY_V)&&clipboardPrefab){prefabBrush=*clipboardPrefab;cancelTool();mode=Mode::Prefab;paletteTab=4;message="Click to place custom object copy";}
    else if(ctrl&&IsKeyPressed(KEY_V)&&clipboard){brush=*clipboard;cancelTool();mode=Mode::Object;autoLayer=false;if(!creator)activeLayer=std::max(0,brush.drawOrder);message="Click to place copy";}
    Vector2 mouse=GetMousePosition();const bool inside=CheckCollisionPointRec(mouse,viewport)&&CheckCollisionPointRec(mouse,area);
    if(dragging||marquee){dragEnd=mouse;if(!IsMouseButtonDown(MOUSE_BUTTON_LEFT)){const float ax=std::abs(mouse.x-dragStart.x),ay=std::abs(mouse.y-dragStart.y);if(inside&&(ax>4||ay>4)){
        if(dragging){int dx=int(std::round((mouse.x-dragStart.x)/scale)),dy=int(std::round((mouse.y-dragStart.y)/scale));{int step=selectionStep();dx=int(std::round(float(dx)/step))*step;dy=int(std::round(float(dy)/step))*step;}moveSelection(dx,dy);}
        else{float x0=(std::min(mouse.x,dragStart.x)-area.x)/scale,x1=(std::max(mouse.x,dragStart.x)-area.x)/scale,y0=(std::min(mouse.y,dragStart.y)-area.y)/scale,y1=(std::max(mouse.y,dragStart.y)-area.y)/scale;for(int y=0;y<(terrainSelection?map.height():map.objectRows());++y)for(int x=0;x<map.width();++x){const auto& c=map.at(x,y);float cx=x*tile+(terrainSelection?tile/2:c.offsetX),cy=map.physicalY(y)*tile+(terrainSelection?tile/2:c.offsetY);if((terrainSelection?(editingPrefab?c.terrainPrefabId==editingPrefab:!c.terrainPrefabId):(c.occupied()&&(editingPrefab?c.prefabId==editingPrefab:!c.prefabId)&&layerEditable(c)))&&cx>=x0&&cx<=x1&&cy>=y0&&cy<=y1&&std::find(selection.begin(),selection.end(),Coord{x,y})==selection.end())selection.emplace_back(x,y);}syncSelection();}}
        dragging=marquee=barrierStroke=false;}return;}
    if(mode==Mode::Barrier){
        bool erase=IsMouseButtonDown(MOUSE_BUTTON_RIGHT),paint=IsMouseButtonDown(MOUSE_BUTTON_LEFT)||erase;
        if(!inside||!paint){finishBarrierStroke();return;}
        int gx=int((mouse.x-area.x)/scale)/barrierSize,gy=int((mouse.y-area.y)/scale)/barrierSize;
        gx=std::clamp(gx,0,map.width()*tile/barrierSize-1);gy=std::clamp(gy,0,map.height()*tile/barrierSize-1);
        if(barrierStroke&&erase!=barrierErase)finishBarrierStroke();
        bool first=!barrierStroke;
        if(first){remember();previousBarrier={float(gx),float(gy)};barrierStroke=true;barrierGroup=editingPrefab;barrierErase=erase;}
        int px=int(previousBarrier.x),py=int(previousBarrier.y);
        if(!first&&px==gx&&py==gy)return;
        // Bresenham over the barrier grid: only whole aligned blocks, not freehand rectangles.
        int dx=std::abs(gx-px),dy=-std::abs(gy-py),sx=px<gx?1:-1,sy=py<gy?1:-1,error=dx+dy;
        try{
            while(true){
                map.paintBarrierBlock(px*barrierSize,py*barrierSize,barrierSize,erase,barrierGroup);
                if(px==gx&&py==gy)break;
                int twice=2*error;if(twice>=dy){error+=dy;px+=sx;}if(twice<=dx){error+=dx;py+=sy;}
            }
            dirty=true;
        }catch(const std::exception& e){message=e.what();finishBarrierStroke();}
        previousBarrier={float(gx),float(gy)};return;
    }
    if(!inside||IsMouseButtonDown(MOUSE_BUTTON_MIDDLE)){tileStroke.interrupt();return;}
    float wx=(mouse.x-area.x)/scale,wy=(mouse.y-area.y)/scale;int x=int(wx/tile),y=int(wy/tile);if(x<0||x>=map.width()||y<0||y>=map.height())return;
    if(IsMouseButtonPressed(MOUSE_BUTTON_RIGHT)){
        if(!creator&&mode==Mode::Terrain&&overlayTile(terrainId)){
            const int row=overlayRow(x,y);
            if(row<0)return;
            auto cell=map.at(x,row);
            if(!layerEditable(cell))return;
            remember();cell.clearObject();map.setCell(x,row,cell);dirty=true;return;
        }
        const bool terrain=paletteTab==0&&!creator&&category!=int(AssetCategory::Walls)&&category!=int(AssetCategory::Roofs);
        if(!terrain){pick(wx,wy);int group=prefabAt(wx,wy);if(group){selectPrefab(group);eraseSelection();return;}x=selectedX;y=selectedY;if(x<0){cancelTool();return;}}
        auto c=map.at(x,y);
        if(terrain&&c.terrainPrefabId&&c.terrainPrefabId!=editingPrefab){message="Select and edit the prefab instead";return;}
        remember();
        if (terrain) {
            c.terrain = c.terrainPrefabId ? c.terrainUnderlay : Terrain::Grass;
            c.terrainRotation = c.terrainPrefabId ? c.terrainUnderlayRotation : 0;
            c.prefabTerrain = false;
            c.terrainPrefabId = 0;
            c.terrainUnderlay = Terrain::Grass;
            c.terrainUnderlayRotation = 0;
        } else {
            c.clearObject();
        }
        // Zowel een herstelde tegel als een gewist object moet terug naar de kaart.
        map.setCell(x,y,c);
        selectedPrefab=0;selection.clear();syncSelection();dirty=true;message=terrain?"Tile reset":"Object deleted";return;
    }
    if(mode==Mode::Terrain&&IsMouseButtonDown(MOUSE_BUTTON_LEFT)){
        if(!tileStroke.active&&!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))return;
        if(creator&&!creatorLayerEditable()){message="Selected layer hidden or locked";return;}
        if(creator&&map.creatorLayers().at(activeLayer).interactive){message="Tiles belong on a visual layer";return;}
        tileStroke.extend(x,y,brushSize/2,map.width(),map.height(),[&](int xx,int yy){paintTile(xx,yy);});
        return;
    }
    if(!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))return;
    if(mode==Mode::Move&&(selectedX>=0||selectedPrefab)){
        int ax=0,ay=0;
        if(selectedX>=0){const auto& c=map.at(selectedX,selectedY);ax=selectedX*tile+(terrainSelection?tile/2:c.offsetX);ay=map.physicalY(selectedY)*tile+(terrainSelection?tile/2:c.offsetY);}
        else{auto parts=map.prefabParts(selectedPrefab);if(!parts.terrain.empty()){ax=parts.terrain.front().first*tile+tile/2;ay=parts.terrain.front().second*tile+tile/2;}else if(!parts.barriers.empty()){ax=parts.barriers.front().x;ay=parts.barriers.front().y;}}
        int step=selectionStep();moveSelection(int(std::round((wx-ax)/step))*step,int(std::round((wy-ay)/step))*step);mode=Mode::Select;return;
    }
    if(mode==Mode::Select){
        terrainSelection=paletteTab==0&&!creator&&category!=int(AssetCategory::Walls)&&category!=int(AssetCategory::Roofs);int px=x,py=y,group=0;
        if(!terrainSelection){pick(wx,wy,IsKeyDown(KEY_LEFT_ALT)||IsKeyDown(KEY_RIGHT_ALT));px=selectedX;py=selectedY;group=prefabAt(wx,wy);}
        else {group=editingPrefab?0:map.at(x,y).terrainPrefabId;if(editingPrefab&&map.at(x,y).terrainPrefabId!=editingPrefab)px=-1;}
        if(group&&!shift){selectPrefab(group);dragging=true;dragStart=dragEnd=mouse;return;}
        if(selectedPrefab){selectedPrefab=0;selection.clear();syncSelection();}
        if(px>=0&&!shift){if(ctrl)selectAt(px,py,true);else if(std::find(selection.begin(),selection.end(),Coord{px,py})==selection.end())selectAt(px,py,false);else syncSelection();dragging=!ctrl;dragStart=dragEnd=mouse;}
        else{if(!ctrl)selection.clear();syncSelection();marquee=true;dragStart=dragEnd=mouse;}return;
    }
    if(mode==Mode::Prefab){int ox=snap?(int(wx)%tile/gridStep)*gridStep:int(wx)%tile,oy=snap?(int(wy)%tile/gridStep)*gridStep:int(wy)%tile;stamp(x,y,true,ox,oy);return;}
    if(creator&&mode==Mode::Object&&isLootCrate(brush.object)&&!map.creatorLayers().at(activeLayer).interactive){message="Choose an interactive layer for loot crates";return;}
    if(!canPlace(x,y)){message="Cell full or target layer hidden/locked";return;}auto c=placement(x,y,mouse,area,scale);if(!layerEditable(c)){message="Layer hidden or locked";return;}c.terrain=map.at(x,y).terrain;c.prefabTerrain=map.at(x,y).prefabTerrain;remember();map.placeObject(x,y,c);dirty=true;
}
}


#include "map_editor.hpp"
#include "asset_categories.hpp"
#include "menus.hpp"
#include "world_renderer.hpp"
#include <algorithm>
namespace MapEditor {
using namespace Battlefield;
void Editor::drawSelection(Rectangle area,float scale,const Rendering::GameAssets& assets,Rectangle viewport) {
    float size=tile*scale;
    if(selectedPrefab){
        auto parts=map.prefabParts(selectedPrefab);
        float dx=0,dy=0;if(dragging){int step=selectionStep();dx=std::round((dragEnd.x-dragStart.x)/scale/step)*step;dy=std::round((dragEnd.y-dragStart.y)/scale/step)*step;}
        auto outline=[&](float x,float y,float w,float h){DrawRectangleLinesEx({area.x+x*scale,area.y+y*scale,w*scale,h*scale},2,UI::Theme::glow);if(dx||dy)DrawRectangleLinesEx({area.x+(x+dx)*scale,area.y+(y+dy)*scale,w*scale,h*scale},2,UI::Theme::success);};
        for(auto [x,y]:parts.terrain){outline(x*tile,y*tile,tile,tile);if(dx||dy){auto t=assets.terrain[int(map.at(x,y).terrain)];DrawTexturePro(t,{0,0,float(t.width),float(t.height)},{area.x+(x*tile+dx)*scale+size/2,area.y+(y*tile+dy)*scale+size/2,size,size},{size/2,size/2},90.f*map.at(x,y).terrainRotation,Fade(WHITE,.7f));}}
        if(showBarriers)for(auto b:parts.barriers){outline(b.x,b.y,b.w,b.h);if(dx||dy)DrawRectangleRec({area.x+(b.x+dx)*scale,area.y+(b.y+dy)*scale,b.w*scale,b.h*scale},Fade(BLACK,.65f));}
    }
    for(auto [sx,sy]:selection){const auto& c=map.at(sx,sy);auto half=c.objectHalfExtents();float cx=area.x+(sx*tile+c.offsetX)*scale,cy=area.y+(map.physicalY(sy)*tile+c.offsetY)*scale;
        if(terrainSelection)DrawRectangleLinesEx({area.x+sx*size,area.y+sy*size,size,size},2,UI::Theme::glow);
        else{DrawRectangleLinesEx({cx-half.x*scale,cy-half.y*scale,half.x*2*scale,half.y*2*scale},2,UI::Theme::glow);if(c.object==Object::MainBuilding)DrawCircleLines(int(cx),int(cy),spawnRadius*scale,GRAY);if(dragging){float dx=dragEnd.x-dragStart.x,dy=dragEnd.y-dragStart.y;DrawRectangleLinesEx({cx-half.x*scale+dx,cy-half.y*scale+dy,half.x*2*scale,half.y*2*scale},2,UI::Theme::success);}}
    }
    if(dragging&&!selection.empty()){
        float dx=(dragEnd.x-dragStart.x)/scale,dy=(dragEnd.y-dragStart.y)/scale;
        {int step=selectionStep();dx=std::round(dx/step)*step;dy=std::round(dy/step)*step;}
        if(std::abs(dragEnd.x-dragStart.x)>4||std::abs(dragEnd.y-dragStart.y)>4){
            Camera2D camera{};camera.offset={area.x,area.y};camera.zoom=scale;BeginMode2D(camera);
            for(auto [sx,sy]:selection){auto c=map.at(sx,sy);if(terrainSelection){auto t=assets.terrain[int(c.terrain)];DrawTexturePro(t,{0,0,float(t.width),float(t.height)},{sx*tile+dx+tile/2,sy*tile+dy+tile/2,float(tile),float(tile)},{tile/2.f,tile/2.f},90.f*c.terrainRotation,Fade(WHITE,.7f));}else{c.team=neutralTeam;Rendering::drawObject(c,assets,sx*tile+c.offsetX+dx,map.physicalY(sy)*tile+c.offsetY+dy,Fade(WHITE,.7f));Rendering::drawObjectOverlay(c,assets,sx*tile+c.offsetX+dx,map.physicalY(sy)*tile+c.offsetY+dy,Fade(WHITE,.7f));}}
            EndMode2D();
        }
    }
    if(marquee){Rectangle r{std::min(dragStart.x,dragEnd.x),std::min(dragStart.y,dragEnd.y),std::abs(dragEnd.x-dragStart.x),std::abs(dragEnd.y-dragStart.y)};DrawRectangleRec(r,Fade(UI::Theme::glow,.15f));DrawRectangleLinesEx(r,1,UI::Theme::glow);}
    if (mode==Mode::Select || mode==Mode::Move || editingName||editingSearch) return;
    Vector2 mouse=GetMousePosition();
    if (!CheckCollisionPointRec(mouse,viewport) || !CheckCollisionPointRec(mouse,area)) return;
    int x=int((mouse.x-area.x)/size),y=int((mouse.y-area.y)/size);
    if (x<0||x>=map.width()||y<0||y>=map.height()) return;
    if(mode==Mode::Barrier){if(showBarriers){float sz=barrierSize*scale;float bx=area.x+int((mouse.x-area.x)/sz)*sz,by=area.y+int((mouse.y-area.y)/sz)*sz;Rectangle block{bx,by,sz,sz};DrawRectangleRec(block,Fade(BLACK,.7f));DrawRectangleLinesEx(block,1,ORANGE);}return;}
    if(mode==Mode::Prefab){
        int x0,y0,x1,y1;if(!prefabBounds(x0,y0,x1,y1))return;
        int ox=snap?(int((mouse.x-area.x)/scale)%tile/gridStep)*gridStep:int((mouse.x-area.x)/scale)%tile,oy=snap?(int((mouse.y-area.y)/scale)%tile/gridStep)*gridStep:int((mouse.y-area.y)/scale)%tile;
        // Een prefab met terrein moet exact op het tegelraster blijven.
        for (int b=0; b<prefabBrush->height(); ++b) {
            for (int a=0; a<prefabBrush->width(); ++a) {
                const auto& c = prefabBrush->at(a,b);
                if (c.prefabTerrain || c.terrainPrefabId || c.terrain!=Terrain::Grass)
                    ox = oy = 0;
            }
        }
        const bool valid = stamp(x,y,false,ox,oy);
        Color tint = Fade(valid ? WHITE : RED,.55f);
        Camera2D camera{};camera.offset={area.x,area.y};camera.zoom=scale;BeginMode2D(camera);
        struct PreviewPart{int x,y;Cell cell;};
        std::vector<PreviewPart> parts;
        for(int b=0;b<prefabBrush->objectRows();++b)for(int a=x0;a<=x1;++a){
            int py=prefabBrush->physicalY(b);if(py<y0||py>y1)continue;
            auto c=prefabBrush->at(a,b);int xx=x+a-x0,yy=y+py-y0;
            if(b<prefabBrush->height()&&(c.prefabTerrain||c.terrainPrefabId||c.terrain!=Terrain::Grass)){
                auto t=assets.terrain[int(c.terrain)];
                DrawTexturePro(t,{0,0,float(t.width),float(t.height)},{float(xx*tile+tile/2),float(yy*tile+tile/2),float(tile),float(tile)},{tile/2.f,tile/2.f},90.f*c.terrainRotation,tint);
            }
            if(c.occupied())parts.push_back({xx,yy,c});
        }
        std::stable_sort(parts.begin(),parts.end(),[](const auto& a,const auto& b){return a.cell.drawOrder<b.cell.drawOrder;});
        for(auto part:parts){
            auto c=part.cell;c.team=neutralTeam;
            Rendering::drawObject(c,assets,part.x*tile+c.offsetX+ox,part.y*tile+c.offsetY+oy,tint);
            Rendering::drawObjectOverlay(c,assets,part.x*tile+c.offsetX+ox,part.y*tile+c.offsetY+oy,tint);
        }
        if(showBarriers)for(auto b:prefabBrush->barriers())DrawRectangle(b.x+(x-x0)*tile+ox,b.y+(y-y0)*tile+oy,b.w,b.h,Fade(BLACK,.65f));
        EndMode2D();DrawRectangleLinesEx({area.x+x*size,area.y+y*size,(x1-x0+1)*size,(y1-y0+1)*size},3,valid?UI::Theme::success:UI::Theme::error);return;
    }
    Rectangle box{area.x+x*size,area.y+y*size,size,size};
    bool valid=(mode==Mode::Terrain&&(!creator||creatorLayerEditable()))||(canPlace(x,y)&&layerEditable(placement(x,y,mouse,area,scale)));
    if (mode==Mode::Object || mode==Mode::Move) {
        Cell preview=placement(x,y,mouse,area,scale);
        Camera2D camera{}; camera.offset={area.x,area.y}; camera.zoom=scale;
        BeginMode2D(camera);
        preview.team=neutralTeam;
        Rendering::drawObject(preview,assets,x*tile+preview.offsetX,y*tile+preview.offsetY,Fade(valid?WHITE:RED,.55f));
        Rendering::drawObjectOverlay(preview,assets,float(x*tile+preview.offsetX),float(y*tile+preview.offsetY),Fade(valid?WHITE:RED,.55f));
        EndMode2D();
        const auto half=preview.objectHalfExtents();
        box={area.x+(x*tile+preview.offsetX-half.x)*scale,
             area.y+(y*tile+preview.offsetY-half.y)*scale,
             half.x*2*scale,half.y*2*scale};
    } else if (mode==Mode::Terrain) {
        const int r=brushSize/2;
        const int x0=std::max(0,x-r),y0=std::max(0,y-r),x1=std::min(map.width()-1,x+r),y1=std::min(map.height()-1,y+r);
        auto t=overlayTile(terrainId)?assets.objectTexture(tileObject(Terrain(terrainId))):assets.terrain[terrainId];
        for(int yy=y0;yy<=y1;++yy)for(int xx=x0;xx<=x1;++xx)
            DrawTexturePro(t,{0,0,float(t.width),float(t.height)},{area.x+xx*size,area.y+yy*size,size,size},{0,0},0,Fade(valid?WHITE:RED,.55f));
        box={area.x+x0*size,area.y+y0*size,(x1-x0+1)*size,(y1-y0+1)*size};
    }
    DrawRectangleLinesEx(box,2,valid?UI::Theme::success:UI::Theme::error);
}
}


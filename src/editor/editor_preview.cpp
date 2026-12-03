#include "map_editor.hpp"
#include "menus.hpp"
#include "world_renderer.hpp"
#include <algorithm>
namespace MapEditor {
using namespace Battlefield;
void Editor::drawSelection(Rectangle area,float scale,const Rendering::GameAssets& assets,Rectangle viewport) {
    float size=tile*scale;
    if (selectedX>=0) {
        const Cell& cell=map.at(selectedX,selectedY);
        const auto half=cell.spawn?AnnihilationProtocol::Vec{22.f,22.f}:cell.objectHalfExtents();
        float cx=area.x+(selectedX*tile+(cell.spawn?tile/2:cell.offsetX))*scale;
        float cy=area.y+(selectedY*tile+(cell.spawn?tile/2:cell.offsetY))*scale;
        DrawRectangleLinesEx({cx-half.x*scale,cy-half.y*scale,half.x*2*scale,half.y*2*scale},2,GOLD);
    }
    if (mode==Mode::Select || contextOpen || editingName) return;
    Vector2 mouse=GetMousePosition();
    if (!CheckCollisionPointRec(mouse,viewport) || !CheckCollisionPointRec(mouse,area)) return;
    int x=int((mouse.x-area.x)/size),y=int((mouse.y-area.y)/size);
    if (x<0||x>=map.width()||y<0||y>=map.height()) return;
    Rectangle box{area.x+x*size,area.y+y*size,size,size};
    bool valid=mode==Mode::Terrain||(canPlace(x,y)&&layerVisible(brush));
    if (mode==Mode::Spawn) valid=valid && map.playerCapacity()<maxPlayers;
    if (mode==Mode::Object || (mode==Mode::Move && !brush.spawn)) {
        Cell preview=placement(x,y,mouse,area,scale);
        valid=valid&&footprintClear(x,y,preview);
        Camera2D camera{}; camera.offset={area.x,area.y}; camera.zoom=scale;
        BeginMode2D(camera);
        Rendering::drawObject(preview,assets,x*tile+preview.offsetX,y*tile+preview.offsetY,Fade(valid?WHITE:RED,.55f));
        EndMode2D();
        const auto half=preview.objectHalfExtents();
        box={area.x+(x*tile+preview.offsetX-half.x)*scale,
             area.y+(y*tile+preview.offsetY-half.y)*scale,
             half.x*2*scale,half.y*2*scale};
    } else if (mode==Mode::Terrain) {
        const int r=brushSize/2;
        const int x0=std::max(0,x-r),y0=std::max(0,y-r),x1=std::min(map.width()-1,x+r),y1=std::min(map.height()-1,y+r);
        auto t=assets.terrain[terrainId];
        for(int yy=y0;yy<=y1;++yy)for(int xx=x0;xx<=x1;++xx)
            DrawTexturePro(t,{0,0,float(t.width),float(t.height)},{area.x+xx*size,area.y+yy*size,size,size},{0,0},0,Fade(WHITE,.55f));
        box={area.x+x0*size,area.y+y0*size,(x1-x0+1)*size,(y1-y0+1)*size};
    } else {
        valid=valid&&footprintClear(x,y,placement(x,y,mouse,area,scale));
        DrawCircle(int(box.x+size/2),int(box.y+size/2),size*.3f,Fade(valid?GREEN:RED,.55f));
        DrawText(TextFormat("%d",mode==Mode::Move?int(brush.spawn):map.nextSpawnPlayer()),int(box.x+size*.35f),int(box.y+size*.25f),std::max(8,int(size*.5f)),WHITE);
    }
    DrawRectangleLinesEx(box,2,valid?GREEN:RED);
}
}

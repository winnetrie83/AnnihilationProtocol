#include "map_editor.hpp"
#include "menus.hpp"
#include "world_renderer.hpp"
#include <algorithm>
namespace MapEditor {
using namespace Battlefield;
void Editor::palette(const Rendering::GameAssets& assets, int height) {
    if (skin.button("Tiles",{12,58,42,30},!contextOpen)) { paletteTab=0; page=0; }
    if (skin.button("Props",{56,58,44,30},!contextOpen)) { paletteTab=1; page=0; }
    if (skin.button("Units",{102,58,34,30},!contextOpen)) { paletteTab=2; page=0; }
    if (skin.button("Bldgs",{138,58,50,30},!contextOpen)) { paletteTab=3; page=0; }
    const Rectangle tabs[]={{12,58,42,30},{56,58,44,30},{102,58,34,30},{138,58,50,30}};
    DrawRectangleLinesEx(tabs[paletteTab],2,GOLD);
    const bool terrainTab=paletteTab==0;
    const int count = terrainTab ? int(terrainCatalog.size()) : paletteTab==1 ? int(Object::LightTank)-1 : paletteTab==2?int(unitSpecs.size()):9;
    const int perPage = std::max(1,(height-326)/34);
    const int lastPage = (count-1)/perPage;
    page=std::clamp(page,0,lastPage);
    for (int row=0; row<perPage && page*perPage+row<count; ++row) {
        int id=page*perPage+row+(terrainTab?0:paletteTab==1?1:paletteTab==2?int(Object::LightTank):int(Object::VehiclePlant));
        Rectangle r{12,96.f+row*34,176,30};
        bool hover=CheckCollisionPointRec(GetMousePosition(),r);
        skin.field(r,hover);
        const auto texture=terrainTab?assets.terrain[id]:paletteTab==2?assets.unitBodies[unitIndex(Object(id))][1]:assets.objects[id];
        float factor=24.f/std::max(1,std::max(texture.width,texture.height));
        if (paletteTab==2) {
            CombatUnit icon{Object(id),{r.x+15,r.y+15},1,0,0,0,
                22.f/(std::max(texture.width,texture.height)*unitSpec(Object(id)).scale),unitSpec(Object(id)).health,true};
            Rendering::drawCombatUnit(icon,assets);
        } else if(texture.id) DrawTextureEx(texture,{r.x+3,r.y+3},0,factor,WHITE); else DrawRectangleRec({r.x+4,r.y+4,22,22},GRAY);
        const char* label=terrainTab?terrainCatalog[id].name:objectCatalog[id].name;
        UI::Skin::label(label,{44,r.y+2,r.width-36,r.height-4},13,RAYWHITE);
        if ((terrainTab && mode==Mode::Terrain && terrainId==id) || (!terrainTab && mode==Mode::Object && int(brush.object)==id)) DrawRectangleLinesEx(r,2,GOLD);
        if (!contextOpen && hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            cancelTool();
            if (terrainTab) { mode=Mode::Terrain; terrainId=id; }
            else { mode=Mode::Object; brush=Cell{}; brush.object=Object(id); brush.solid=defaultSolid(brush.object); brush.team=activeTeam; if(isBuilding(brush.object)){brush.buildSite=true;brush.solid=false;} }
        }
    }
    float y=96.f+perPage*34;
    if (skin.button("<",{12,y,45,27},!contextOpen && page>0)) --page;
    if (skin.button(">",{143,y,45,27},!contextOpen && page<lastPage)) ++page;
    DrawText(TextFormat("%d/%d",page+1,lastPage+1),76,int(y+6),14,LIGHTGRAY);
    if (skin.button("Spawn point",{12,y+32,176,30},!contextOpen)) { cancelTool(); brush=Cell{}; mode=Mode::Spawn; }
}
}

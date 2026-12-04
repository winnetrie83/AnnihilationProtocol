#include "ui_text.hpp"
#include "map_editor.hpp"
#include "menus.hpp"
#include "world_renderer.hpp"
#include <algorithm>
namespace MapEditor {
using namespace Battlefield;
void Editor::palette(const Rendering::GameAssets& assets, int height) {
    if (skin.button("Tiles",{12,58,40,30},!contextOpen)) { paletteTab=0; page=0; }
    if (skin.button("Props",{54,58,40,30},!contextOpen)) { paletteTab=1; page=0; }
    if (skin.button("Units",{96,58,40,30},!contextOpen)) { paletteTab=2; page=0; }
    if (skin.button("Bases",{138,58,50,30},!contextOpen)) { paletteTab=3; page=0; }
    const Rectangle tabs[]={{12,58,40,30},{54,58,40,30},{96,58,40,30},{138,58,50,30}};
    DrawRectangleLinesEx(tabs[paletteTab],2,GOLD);
    const bool terrainTab=paletteTab==0;
    std::vector<int> entries;
    for(int id=1;id<int(objectCatalog.size());++id){const auto o=Object(id);
        if((paletteTab==1&&!isCombatUnit(o)&&!isStructure(o))||(paletteTab==2&&isMobileUnit(o))||(paletteTab==3&&(isStructure(o)||isDefenseTurret(o))))entries.push_back(id);
    }
    const int count=terrainTab?int(terrainCatalog.size()):int(entries.size());
    const int perPage = std::max(1,(height-326)/34);
    const int lastPage = std::max(0,(count-1)/perPage);
    page=std::clamp(page,0,lastPage);
    for (int row=0; row<perPage && page*perPage+row<count; ++row) {
        const int index=page*perPage+row;
        const int id=terrainTab?index:entries[index];
        Rectangle r{12,96.f+row*34,176,30};
        bool hover=CheckCollisionPointRec(GetMousePosition(),r);
        skin.field(r,hover);
        const bool unit=!terrainTab&&isCombatUnit(Object(id));
        const auto texture=terrainTab?assets.terrain[id]:unit?assets.unitBody(Object(id),neutralTeam):assets.objectTexture(Object(id),neutralTeam);
        float factor=24.f/std::max(1,std::max(texture.width,texture.height));
        if (unit) {
            CombatUnit icon{Object(id),{r.x+15,r.y+15},neutralTeam,0,0,0,
                22.f/(std::max(texture.width,texture.height)*unitSpec(Object(id)).scale),unitSpec(Object(id)).health,true};
            Rendering::drawCombatUnit(icon,assets);
        } else if(texture.id) DrawTextureEx(texture,{r.x+3,r.y+3},0,factor,WHITE); else DrawRectangleRec({r.x+4,r.y+4,22,22},GRAY);
        const char* label=terrainTab?terrainCatalog[id].name:objectCatalog[id].name;
        UI::Skin::label(label,{44,r.y+2,r.width-36,r.height-4},13,RAYWHITE);
        if ((terrainTab && mode==Mode::Terrain && terrainId==id) || (!terrainTab && mode==Mode::Object && int(brush.object)==id)) DrawRectangleLinesEx(r,2,GOLD);
        if (!contextOpen && hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            skin.selectionSound();cancelTool();
            if (terrainTab) { mode=Mode::Terrain; terrainId=id; }
            else { mode=Mode::Object; brush=Cell{}; brush.object=Object(id); brush.solid=defaultSolid(brush.object); brush.team=(isStructurePlatform(brush.object)||isDefenseTurret(brush.object)||!supportsTeamOwnership(brush.object))?neutralTeam:activeTeam; if(isFunctionalStructure(brush.object)&&brush.team==neutralTeam)brush.team=0; }
        }
    }
    float y=96.f+perPage*34;
    if (skin.button("<",{12,y,45,27},!contextOpen && page>0)) --page;
    if (skin.button(">",{143,y,45,27},!contextOpen && page<lastPage)) ++page;
    UI::drawText(TextFormat("%d/%d",page+1,lastPage+1),76,int(y+6),14,LIGHTGRAY);

}
}

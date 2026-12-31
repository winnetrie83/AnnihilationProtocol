#include "ui_text.hpp"
#include "map_paths.hpp"
#include "map_editor.hpp"
#include "menus.hpp"
#include "world_renderer.hpp"
#include <algorithm>
namespace MapEditor {
using namespace Battlefield;
void Editor::palette(const Rendering::GameAssets& assets, int height) {
    const char* labels[]={"Tiles","Props","Units","Bases","Custom"};
    float tw=(sidebar-20)/2;
    for(int t=0;t<5;++t){Rectangle r{12+(t%2)*(tw+4),48.f+(t/2)*31,tw,28};if(skin.button(labels[t],r,(t!=4||!creator)&&(!editingPrefab||t!=4))){int group=editingPrefab;cancelTool();editingPrefab=group;paletteTab=t;page=0;refreshPrefabs();}if(paletteTab==t)DrawRectangleLinesEx(r,2,UI::Theme::glow);}
    const bool terrainTab=paletteTab==0;
    std::vector<int> entries;
    for(int id=1;id<int(objectCatalog.size());++id){const auto o=Object(id);
        if((paletteTab==1&&id<baseTileObjectStart&&!isCombatUnit(o)&&!isStructure(o))||(paletteTab==2&&isMobileUnit(o))||(paletteTab==3&&(isStructure(o)||isDefenseTurret(o))))entries.push_back(id);
    }
    const int count=paletteTab==4?int(prefabs.size()):terrainTab?int(terrainCatalog.size()):int(entries.size());
    const int perPage=20;
    const float rh=std::max(10.f,std::min(32.f,(height-350.f)/20));
    const int lastPage = std::max(0,(count-1)/perPage);
    page=std::clamp(page,0,lastPage);
    for (int row=0; row<perPage && page*perPage+row<count; ++row) {
        const int index=page*perPage+row;
        const int id=terrainTab||paletteTab==4?index:entries[index];
        Rectangle r{12,144.f+row*rh,sidebar-16,rh-2};
        bool hover=CheckCollisionPointRec(GetMousePosition(),r);
        skin.field(r,hover);
        if(paletteTab==4){UI::Skin::label(prefabs[index].c_str(),r,14);if(hover&&IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){try{prefabBrush=MapFile(customMapDirectory().parent_path()/"objects").load(prefabs[index]);prefabBrush->prepareCreator();cancelTool();mode=Mode::Prefab;message="Click to place custom object";}catch(const std::exception& e){message=e.what();}}continue;}
        const bool unit=!terrainTab&&isCombatUnit(Object(id));
        const auto texture=terrainTab?assets.terrain[id]:unit?assets.unitBody(Object(id),neutralTeam):assets.objectTexture(Object(id),neutralTeam);
        float factor=std::min(24.f,r.height-4)/std::max(1,std::max(texture.width,texture.height));
        if (unit) {
            CombatUnit icon{Object(id),{r.x+15,r.y+r.height/2},neutralTeam,0,0,0,
                std::min(22.f,r.height-4)/(std::max(1,std::max(texture.width,texture.height))*unitSpec(Object(id)).scale),unitSpec(Object(id)).health,true};
            Rendering::drawCombatUnit(icon,assets);
        } else if(texture.id) DrawTextureEx(texture,{r.x+3,r.y+3},0,factor,WHITE); else DrawRectangleRec({r.x+4,r.y+2,r.height-4,r.height-4},GRAY);
        const char* label=terrainTab?terrainCatalog[id].name:objectCatalog[id].name;
        UI::Skin::label(label,{44,r.y+2,r.width-36,r.height-4},13,RAYWHITE);
        if ((terrainTab && mode==Mode::Terrain && terrainId==id) || (!terrainTab && mode==Mode::Object && int(brush.object)==id)) DrawRectangleLinesEx(r,2,UI::Theme::glow);
        if (hover && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            skin.selectionSound();int group=editingPrefab;cancelTool();editingPrefab=group;
            if (terrainTab) { mode=Mode::Terrain; terrainId=id; }
            else { mode=Mode::Object; brush=Cell{}; brush.object=Object(id); brush.solid=defaultSolid(brush.object);if(!supportsTeamOwnership(brush.object))brush.walkMode=brush.solid?WalkMode::Block:WalkMode::OnTop; brush.team=(isStructurePlatform(brush.object)||isDefenseTurret(brush.object)||!supportsTeamOwnership(brush.object))?neutralTeam:activeTeam; if(isFunctionalStructure(brush.object)&&brush.team==neutralTeam)brush.team=0; }
        }
    }
    float y=144.f+perPage*rh;
    if (skin.button("<",{12,y,45,27},page>0)) --page;
    if (skin.button(">",{sidebar-49,y,45,27},page<lastPage)) ++page;
    UI::drawText(TextFormat("%d/%d",page+1,lastPage+1),int(sidebar/2-15),int(y+6),14,LIGHTGRAY);

}
}


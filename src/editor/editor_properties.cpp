#include "ui_text.hpp"
#include "map_editor.hpp"
#include "menus.hpp"
#include "world_renderer.hpp"
#include <algorithm>
namespace MapEditor {
using namespace Battlefield;
void Editor::contextMenu() {
    if (!contextOpen || selectedX<0) return;
    float x=contextPosition.x,y=contextPosition.y;
    Rectangle panel{x,y,188,246};
    skin.panel(panel);
    Cell cell=map.at(selectedX,selectedY);
    UI::drawText(objectCatalog[int(cell.object)].name,int(x+8),int(y+8),15,RAYWHITE);
    bool changed=false;
    if (skin.button(TextFormat("Rotate: %d",cell.rotation*90),{x+6,y+30,176,27})) { remember(); cell.rotation=(cell.rotation+1)%4; changed=true; }
    if (supportsTeamOwnership(cell.object)) {
        if (skin.button((cell.team==neutralTeam?"Owner: N":TextFormat("Owner: T%d",int(cell.team)+1)),{x+6,y+60,176,27})) {
            remember(); cell.team=(cell.team+1)%(isFunctionalStructure(cell.object)?14:15); changed=true;
        }
    }
    if(!isTank(cell.object)&&!isStructure(cell.object)&&!isDefenseTurret(cell.object)&&skin.button(cell.solid?"Collision: on":"Collision: off",{x+6,y+120,176,27})){remember();cell.solid=!cell.solid;changed=true;}
    {
        UI::drawText(TextFormat("Size: %d%%",cell.sizePercent),int(x+54),int(y+96),15,RAYWHITE);
        if (skin.button("-",{x+6,y+90,40,27},cell.sizePercent>50)) { remember(); cell.sizePercent=std::max(50,cell.sizePercent-25); changed=true; }
        if (skin.button("+",{x+142,y+90,40,27},cell.sizePercent<200)) { remember(); cell.sizePercent=std::min(200,cell.sizePercent+25); changed=true; }
    }
    if (isTank(cell.object) && skin.button(cell.unmanned?"Control: unmanned":"Control: AI",{x+6,y+120,176,27})) {
        remember(); cell.unmanned=!cell.unmanned; changed=true;
    }
    if (skin.button("Move",{x+6,y+150,176,27})) { beginMove(); return; }
    if (skin.button("Delete object",{x+6,y+180,176,27})) { remember(); cell.clearObject(); changed=true; contextOpen=false; }
    if (changed) { map.setCell(selectedX,selectedY,cell); dirty=true; if (cell.object==Object::None) cancelTool(); }
    if (skin.button("Close",{x+6,y+210,176,27}) || (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)&&!CheckCollisionPointRec(GetMousePosition(),panel))) contextOpen=false;
}
}

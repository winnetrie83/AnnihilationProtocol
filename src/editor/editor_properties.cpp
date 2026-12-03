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
    DrawText(cell.spawn?"Spawn point":objectCatalog[int(cell.object)].name,int(x+8),int(y+8),15,RAYWHITE);
    bool changed=false;
    if (cell.spawn) {
        if (skin.button(TextFormat("Player: %d",int(cell.spawn)),{x+6,y+30,176,27})) {
            remember();
            int next=int(cell.spawn)%maxPlayers+1;
            // Swap slots if the chosen player already has a spawn.
            for (int row=0; row<map.height(); ++row)
                for (int col=0; col<map.width(); ++col) {
                    Cell other=map.at(col,row);
                    if (other.spawn==next) { other.spawn=cell.spawn; map.setCell(col,row,other); }
                }
            cell.spawn=static_cast<std::uint8_t>(next); changed=true;
        }
        DrawText("Cycle 1-8 (swap if used)",int(x+8),int(y+68),13,LIGHTGRAY);
    } else if (skin.button(TextFormat("Rotate: %d",cell.rotation*90),{x+6,y+30,176,27})) { remember(); cell.rotation=(cell.rotation+1)%4; changed=true; }
    if (cell.occupied()) {
        if (skin.button(TextFormat("Team: %s",Vehicles::teamColorNames[cell.team]),{x+6,y+60,176,27})) {
            remember(); cell.team=(cell.team+1)%Vehicles::teamColorNames.size(); changed=true;
        }
    }
    if(!cell.spawn&&!isBuilding(cell.object)&&cell.object!=Object::ResourceNode&&!isTank(cell.object)&&skin.button(cell.solid?"Collision: on":"Collision: off",{x+6,y+120,176,27})){remember();cell.solid=!cell.solid;changed=true;}
    if (!cell.spawn) {
        DrawText(TextFormat("Size: %d%%",cell.sizePercent),int(x+54),int(y+96),15,RAYWHITE);
        if (skin.button("-",{x+6,y+90,40,27},cell.sizePercent>50)) { remember(); cell.sizePercent=std::max(50,cell.sizePercent-25); changed=true; }
        if (skin.button("+",{x+142,y+90,40,27},cell.sizePercent<200)) { remember(); cell.sizePercent=std::min(200,cell.sizePercent+25); changed=true; }
    }
    if(isBuilding(cell.object)&&skin.button(cell.solid?"Starts built":"Starts empty",{x+6,y+120,176,27})){remember();cell.buildSite=true;cell.solid=!cell.solid;changed=true;}
    if (isTank(cell.object) && skin.button(cell.unmanned?"Control: unmanned":"Control: AI",{x+6,y+120,176,27})) {
        remember(); cell.unmanned=!cell.unmanned; changed=true;
    }
    if (skin.button("Move",{x+6,y+150,176,27})) { beginMove(); return; }
    if (skin.button("Delete object",{x+6,y+180,176,27})) { remember(); cell.clearObject(); changed=true; contextOpen=false; }
    if(changed&&!footprintClear(selectedX,selectedY,cell)){message="Building footprint overlaps another object or map boundary";changed=false;}
    if (changed) { map.setCell(selectedX,selectedY,cell); dirty=true; if (cell.object==Object::None&&!cell.spawn) cancelTool(); }
    if (skin.button("Close",{x+6,y+210,176,27}) || (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)&&!CheckCollisionPointRec(GetMousePosition(),panel))) contextOpen=false;
}
}

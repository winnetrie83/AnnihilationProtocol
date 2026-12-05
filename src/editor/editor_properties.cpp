#include "map_editor.hpp"
#include "ui_text.hpp"
#include <algorithm>
namespace MapEditor {
using namespace Battlefield;
int Editor::freeGroup() const{std::vector<bool> used(maxMapSize*maxMapSize+1);for(int y=0;y<map.objectRows();++y)for(int x=0;x<map.width();++x){int g=map.at(x,y).linkGroup;if(g>0&&g<int(used.size()))used[g]=true;}for(int i=1;i<int(used.size());++i)if(!used[i])return i;return 0;}
void Editor::linkSelection(bool unlink){if(selection.empty()||terrainSelection)return;int group=unlink?0:freeGroup();if(!unlink&&!group)return;remember();
    if(!unlink){std::vector<int> oldGroups;for(auto [x,y]:selection){int g=map.at(x,y).linkGroup;if(g)oldGroups.push_back(g);}for(int y=0;y<map.objectRows();++y)for(int x=0;x<map.width();++x){auto c=map.at(x,y);if(c.linkGroup&&std::find(oldGroups.begin(),oldGroups.end(),c.linkGroup)!=oldGroups.end()){c.linkGroup=group;map.setCell(x,y,c);}}}
    for(auto [x,y]:selection){auto c=map.at(x,y);c.linkGroup=group;map.setCell(x,y,c);}dirty=true;message=unlink?"Selection unlinked":"Selection linked";}
void Editor::properties(Rectangle panel){
    skin.panel(panel);
    if(CheckCollisionPointRec(GetMousePosition(),panel))inspectorScroll=std::clamp(inspectorScroll-GetMouseWheelMove()*50.f,0.f,std::max(0.f,inspectorContent-panel.height+20.f));
    float x=panel.x+10,y=panel.y+10-inspectorScroll,w=panel.width-20;
    struct Clip { float& y;float& content;float top,scroll;~Clip(){content=y-top+scroll;EndScissorMode();}};
    BeginScissorMode(int(panel.x+4),int(panel.y+4),int(panel.width-8),int(panel.height-8));Clip clip{y,inspectorContent,panel.y,inspectorScroll};
    auto text=[&](const char* t,int size=15){UI::Skin::label(t,{x,y,w,26},size,UI::Theme::text);y+=29;};
    auto button=[&](const char* t,bool enabled=true){bool b=false;if(y>=panel.y+4&&y+29<=panel.y+panel.height-4)b=skin.button(t,{x,y,w,29},enabled);y+=35;return b;};
    text("INSPECTOR",22);
    if(button(showBarriers?"Barriers: visible":"Barriers: hidden"))showBarriers=!showBarriers;
    if(mode==Mode::Barrier){text("BarrierBlocks");text(TextFormat("Brush: %d px",barrierSize));if(button("Size -1",barrierSize>1))--barrierSize;if(button("Size +1",barrierSize<128))++barrierSize;if(button("Size /2"))barrierSize=std::max(1,barrierSize/2);if(button("Size x2"))barrierSize=std::min(128,barrierSize*2);text("Left: paint | Right: erase");return;}
if(selection.empty()){text("Select an object",16);text("Ctrl: add / remove");text("Alt: cycle overlap");text("Shift + drag: box select");text("Drag: move selection");text("Right click: delete");text("Esc: exit build tool");if(mode==Mode::Object){text(objectCatalog[int(brush.object)].name);if(supportsTeamOwnership(brush.object)&&button(brush.team==neutralTeam?"Owner: N":TextFormat("Owner: T%d",brush.team+1))){brush.team=brush.team==neutralTeam?0:brush.team>=maxTeams-1?(isFunctionalStructure(brush.object)?0:neutralTeam):brush.team+1;activeTeam=brush.team;}if(button("Rotate brush"))brush.rotation=(brush.rotation+1)%4;if(button("Size +25%"))brush.sizePercent=std::min(200,brush.sizePercent+25);if(button("Size -25%"))brush.sizePercent=std::max(50,brush.sizePercent-25);}return;}
    text(TextFormat("%d selected",int(selection.size())),18);auto first=map.at(selectedX,selectedY);text(terrainSelection?terrainCatalog[int(first.terrain)].name:objectCatalog[int(first.object)].name);
    if(terrainSelection){if(button("Reset tiles"))eraseSelection();return;}
    if(selection.size()==1){text(TextFormat("Size: %d%% | %d deg",first.sizePercent,first.rotation*90));text(TextFormat("X: %d  Y: %d",selectedX*tile+first.offsetX,map.physicalY(selectedY)*tile+first.offsetY));}
    auto all=[&](auto predicate){return std::all_of(selection.begin(),selection.end(),[&](Coord p){return predicate(map.at(p.first,p.second));});};
    auto change=[&](auto apply){remember();for(auto [a,b]:selection){auto c=map.at(a,b);apply(c);map.setCell(a,b,c);}dirty=true;};
    if(button("Rotate +90"))change([](Cell& c){c.rotation=(c.rotation+1)%4;});
    if(all([](const Cell& c){return supportsTeamOwnership(c.object);})&&button(first.team==neutralTeam?"Owner: N":TextFormat("Owner: T%d",first.team+1))){auto team=first.team==neutralTeam?0:first.team>=maxTeams-1?neutralTeam:first.team+1;change([&](Cell& c){c.team=team==neutralTeam&&isFunctionalStructure(c.object)?0:team;});}
    if(button("Size +25%"))change([](Cell& c){c.sizePercent=std::min(200,c.sizePercent+25);});
    if(button("Size -25%"))change([](Cell& c){c.sizePercent=std::max(50,c.sizePercent-25);});
    if(all([](const Cell& c){return !isStructure(c.object)&&!isCombatUnit(c.object);})){
        auto mode=first.movementMode();
        if(button(mode==WalkMode::Under?"Walk under":mode==WalkMode::OnTop?"Walk on top":"Block"))change([&](Cell& c){c.walkMode=mode==WalkMode::Block?WalkMode::Under:mode==WalkMode::Under?WalkMode::OnTop:WalkMode::Block;c.solid=c.walkMode==WalkMode::Block;});
        if(mode==WalkMode::Under){if(button(first.seeThrough?"See through: on":"See through: off"))change([&](Cell& c){c.seeThrough=!first.seeThrough;});}
        if(mode==WalkMode::OnTop){if(button(first.slippery?"Slippery: on":"Slippery: off"))change([&](Cell& c){c.slippery=!first.slippery;});if(button(first.sticky?"Sticky: on":"Sticky: off"))change([&](Cell& c){c.sticky=!first.sticky;});}
        if(mode==WalkMode::Block){if(button(first.canExplode?"Explodes: yes":"Explodes: no"))change([&](Cell& c){c.walkMode=WalkMode::Block;c.canExplode=!first.canExplode;});if(button(first.indestructible?"Indestructible: yes":"Indestructible: no"))change([&](Cell& c){c.walkMode=WalkMode::Block;c.indestructible=!first.indestructible;});
            if(button(first.lootAmount?"Has loot: yes":"Has loot: no"))change([&](Cell& c){c.walkMode=WalkMode::Block;c.lootAmount=first.lootAmount?0:20;});
            if(first.lootAmount){const char* names[]={"Credits","Metal","Electronics","Oil"};if(button(names[first.lootType]))change([&](Cell& c){c.lootType=(first.lootType+1)%4;});if(button(TextFormat("Loot: %d (+10)",first.lootAmount)))change([&](Cell& c){c.lootAmount=first.lootAmount>=100?10:first.lootAmount+10;});}
        }
    }
    if(all([](const Cell& c){return isTank(c.object);})&&button(first.unmanned?"Control: unmanned":"Control: AI"))change([&](Cell& c){c.unmanned=!first.unmanned;});
    text(TextFormat("Link group: %d",first.linkGroup));if(button("Link selection",selection.size()>1))linkSelection(false);if(button("Unlink selection"))linkSelection(true);
    if(first.linkGroup&&button("Select linked group")){selection.clear();for(int b=0;b<map.objectRows();++b)for(int a=0;a<map.width();++a)if(map.at(a,b).linkGroup==first.linkGroup)selection.emplace_back(a,b);syncSelection();}
    if(button("Delete selection"))eraseSelection();
}
}

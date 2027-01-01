#include "map_editor.hpp"
#include "ui_text.hpp"
#include <algorithm>
namespace MapEditor {
using namespace Battlefield;
int Editor::freeGroup() const{std::vector<bool> used(maxMapSize*maxMapSize+1);for(int y=0;y<map.objectRows();++y)for(int x=0;x<map.width();++x){int g=map.at(x,y).linkGroup;if(g>0&&g<int(used.size()))used[g]=true;}for(int i=1;i<int(used.size());++i)if(!used[i])return i;return 0;}
void Editor::linkSelection(bool unlink){if(selection.empty()||terrainSelection||!selectionEditable())return;if(!unlink&&std::any_of(selection.begin(),selection.end(),[&](Coord p){return isLootCrate(map.at(p.first,p.second).object); })){message="Loot crates are independent";return;}int group=unlink?0:freeGroup();if(!unlink&&!group)return;remember();
    if(!unlink){std::vector<int> oldGroups;for(auto [x,y]:selection){int g=map.at(x,y).linkGroup;if(g)oldGroups.push_back(g);}for(int y=0;y<map.objectRows();++y)for(int x=0;x<map.width();++x){auto c=map.at(x,y);if(layerEditable(c)&&c.linkGroup&&std::find(oldGroups.begin(),oldGroups.end(),c.linkGroup)!=oldGroups.end()){c.linkGroup=group;map.setCell(x,y,c);}}}
    for(auto [x,y]:selection){auto c=map.at(x,y);c.linkGroup=group;map.setCell(x,y,c);}dirty=true;message=unlink?"Selection unlinked":"Selection linked";}
void Editor::properties(Rectangle panel){
    skin.panel(panel);
    if(CheckCollisionPointRec(GetMousePosition(),panel))inspectorScroll=std::clamp(inspectorScroll-GetMouseWheelMove()*50.f,0.f,std::max(0.f,inspectorContent-panel.height+20.f));
    float x=panel.x+10,y=panel.y+10-inspectorScroll,w=panel.width-20;
    struct Clip { float& y;float& content;float top,scroll;~Clip(){content=y-top+scroll;EndScissorMode();}};
    BeginScissorMode(int(panel.x+4),int(panel.y+4),int(panel.width-8),int(panel.height-8));Clip clip{y,inspectorContent,panel.y,inspectorScroll};
    auto text=[&](const char* t,int size=15){UI::Skin::label(t,{x,y,w,26},size,UI::Theme::text);y+=29;};
    auto button=[&](const char* t,bool enabled=true){bool b=false;if(y>=panel.y+4&&y+29<=panel.y+panel.height-4)b=skin.button(t,{x,y,w,29},enabled);y+=35;return b;};
    auto lootControls=[&](Cell first,auto change){
        text("LOOT CRATE",18);
        if(button(first.lootAmount?"Loot: enabled":"Loot: disabled"))change([&](Cell& c){c.lootAmount=first.lootAmount?0:20;c.lootMin=0;c.lootRespawn=0;c.lootMode=first.lootAmount?LootMode::Break:LootMode::Both;c.walkMode=c.solid?WalkMode::Block:WalkMode::OnTop;c.indestructible=false;c.linkGroup=0;});
        if(!first.lootAmount)return;
        const char* modes[]={"Break by shooting","Open with interact","Open or shoot"};
        if(button(modes[int(first.lootMode)]))change([&](Cell& c){c.lootMode=LootMode((int(first.lootMode)+1)%3);c.indestructible=false;});
        if(button(Economy::names[first.lootType]))change([&](Cell& c){c.lootType=(first.lootType+1)%4;});
        if(button(TextFormat("Amount max: %d (+10)",first.lootAmount)))change([&](Cell& c){c.lootAmount=first.lootAmount>=1000?10:std::min(1000,first.lootAmount+10);c.lootMin=std::min(c.lootMin,c.lootAmount);});
        if(button("Amount max -10"))change([&](Cell& c){c.lootAmount=std::max(1,first.lootAmount-10);c.lootMin=std::min(c.lootMin,c.lootAmount);});
        if(button(first.lootMin?TextFormat("Random min: %d (+10)",first.lootMin):"Amount: fixed (randomize)"))change([&](Cell& c){c.lootMin=first.lootMin>=first.lootAmount?0:std::min(c.lootAmount,first.lootMin+10);});
        if(first.lootMin&&button("Random min -10 / fixed"))change([&](Cell& c){c.lootMin=std::max(0,first.lootMin-10);});
        if(button(first.lootRespawn?TextFormat("Respawn: %d sec",first.lootRespawn):"Respawn: never"))change([&](Cell& c){const int times[]={0,15,30,60,120,300,600};auto it=std::upper_bound(std::begin(times),std::end(times),first.lootRespawn);c.lootRespawn=it==std::end(times)?0:*it;});
        if(button(first.blocks()?"Collision: solid":"Collision: none"))change([&](Cell& c){c.solid=!first.blocks();c.walkMode=c.solid?WalkMode::Block:WalkMode::OnTop;});
        if(button(first.canExplode?"Explodes when shot: yes":"Explodes when shot: no"))change([&](Cell& c){c.canExplode=!first.canExplode;});
        text(first.lootMode==LootMode::Open?"Open only: cannot be shot.":
             first.canExplode?"Shot: contents lost. Opening safe.":"Shot: drops salvage. Opening safe.",13);
    };
    text(creator?"OBJECT LAYERS":"INSPECTOR",22);
    if(creator){
        const auto& styles=map.creatorLayers();
        if(styles.empty())return;
        if(mode==Mode::Barrier){
            text("BARRIER LAYER",18);
            text(TextFormat("%d merged rectangles",int(map.barriers().size())),14);
            if(button(TextFormat("Grid block: %d px",barrierSize))){finishBarrierStroke();barrierSize=barrierSize==64?8:barrierSize*2;}
            if(button(showBarriers?"Hide barriers":"Show barriers"))showBarriers=!showBarriers;
            text("Left: place | Right: remove",14);
            text("Adjacent blocks merge on release.",13);
            if(button("Back to object layers")){finishBarrierStroke();mode=Mode::Select;}
            return;
        }
        // Actual layer selection; only the selected layer is editable.
        for(int i=int(styles.size())-1;i>=0;--i){
            const auto style=styles[i];
            const char* kind=style.interactive?"Interactive":style.mode==WalkMode::Block?"Solid":style.mode==WalkMode::Under?"Walk under":"Floor";
            const char* state=hiddenLayers.count(i)?" (hidden)":lockedLayers.count(i)?" (locked)":"";
            if(button(TextFormat("%s%d: %s%s",i==activeLayer?"> ":"  ",i,kind,state))) {chooseCreatorLayer(i);return;}
        }
        if(button("+ Add layer",int(styles.size())<maxCreatorLayers)){remember();int i=map.addCreatorLayer();chooseCreatorLayer(i);dirty=true;return;}
        if(button("+ Interactive layer",int(styles.size())<maxCreatorLayers)){remember();int i=map.addCreatorLayer(true);chooseCreatorLayer(i);dirty=true;return;}
        if(button("Barrier layer")){cancelTool();mode=Mode::Barrier;showBarriers=true;return;}
        text(TextFormat("LAYER %d SETTINGS",activeLayer),18);
        auto style=styles.at(activeLayer);
        auto apply=[&](CreatorLayer value){remember();map.setCreatorLayer(activeLayer,value);dirty=true;};
        if(style.interactive){
            text("Collision is per object.",14);
            if(mode==Mode::Object&&isLootCrate(brush.object))lootControls(brush,[&](auto apply){apply(brush);});
            else if(!selection.empty()&&selectionEditable()&&!terrainSelection&&std::all_of(selection.begin(),selection.end(),[&](Coord p){return isLootCrate(map.at(p.first,p.second).object);})){
                lootControls(map.at(selection.front().first,selection.front().second),[&](auto apply){remember();for(auto [a,b]:selection){auto c=map.at(a,b);apply(c);map.setCell(a,b,c);}dirty=true;});
            }
        }
        if(!style.interactive&&button(style.mode==WalkMode::Block?"Solid: ON":"Solid: OFF",creatorLayerEditable())){
            style.mode=style.mode==WalkMode::Block?WalkMode::Under:WalkMode::Block;apply(style);return;
        }
        if(!style.interactive&&style.mode!=WalkMode::Block&&button(style.mode==WalkMode::Under?"Render: ABOVE players":"Render: FLOOR / below",creatorLayerEditable())){
            style.mode=style.mode==WalkMode::Under?WalkMode::OnTop:WalkMode::Under;apply(style);return;
        }
        if(!style.interactive&&style.mode==WalkMode::Under&&button(style.seeThrough?"Fade under friendly units: ON":"Fade under friendly units: OFF",creatorLayerEditable())){
            style.seeThrough=!style.seeThrough;apply(style);return;
        }
        if(!style.interactive&&button(TextFormat("Layer opacity: %d%% (+10)",style.opacity),creatorLayerEditable())){style.opacity=std::min(100,style.opacity+10);apply(style);return;}
        if(!style.interactive&&button("Layer opacity -10",creatorLayerEditable())){style.opacity=std::max(10,style.opacity-10);apply(style);return;}
        if(button(hiddenLayers.count(activeLayer)?"Show layer":"Hide layer")){if(!hiddenLayers.erase(activeLayer))hiddenLayers.insert(activeLayer);selection.clear();syncSelection();}
        if(button(lockedLayers.count(activeLayer)?"Unlock layer":"Lock layer")){if(!lockedLayers.erase(activeLayer))lockedLayers.insert(activeLayer);selection.clear();syncSelection();}
        auto moveLayer=[&](int target){
            remember();if(map.swapCreatorLayers(activeLayer,target)){chooseCreatorLayer(target);dirty=true;}
        };
        if(button("Raise layer",creatorLayerEditable()&&activeLayer+1<int(styles.size())&&!hiddenLayers.count(activeLayer+1)&&!lockedLayers.count(activeLayer+1))){moveLayer(activeLayer+1);return;}
        if(button("Lower layer",creatorLayerEditable()&&activeLayer>0&&!hiddenLayers.count(activeLayer-1)&&!lockedLayers.count(activeLayer-1))){moveLayer(activeLayer-1);return;}
        if(button("Delete layer (undoable)",styles.size()>1&&creatorLayerEditable())){
            remember();if(map.deleteCreatorLayer(activeLayer)){hiddenLayers.clear();lockedLayers.clear();chooseCreatorLayer(std::min(activeLayer,int(map.creatorLayers().size())-1));dirty=true;}return;
        }
        text("Only the active layer is editable.",13);
        text("Tiles and props overlap freely.",13);
    }else{
        text(TextFormat("Draw layer: %d",activeLayer),16);
        if(button(autoLayer?"Placement: automatic top":"Placement: selected layer"))autoLayer=!autoLayer;
        if(button("Previous layer",activeLayer>0))--activeLayer;
        if(button("Next layer",activeLayer<maxDrawOrder))++activeLayer;
        if(button(hiddenLayers.count(activeLayer)?"Show layer":"Hide layer")){
            if(!hiddenLayers.erase(activeLayer))hiddenLayers.insert(activeLayer);
            cancelTool();
        }
        if(button(lockedLayers.count(activeLayer)?"Unlock layer":"Lock layer")){
            if(!lockedLayers.erase(activeLayer))lockedLayers.insert(activeLayer);
            cancelTool();
        }
    }
    if(editingPrefab){
        text(TextFormat("Editing custom #%d",editingPrefab));
        if(button("Finish part editing")){int id=editingPrefab;editingPrefab=0;selectPrefab(id);return;}
    }
    if(!selectionEditable()){text("Selection has hidden/locked parts");return;}
    if(button(showBarriers?"Barriers: visible":"Barriers: hidden"))showBarriers=!showBarriers;
    if(mode==Mode::Barrier){text("BARRIER LAYER");text(TextFormat("%d merged rectangles",int(map.barriers().size())),14);if(button(TextFormat("Grid block: %d px",barrierSize))){finishBarrierStroke();barrierSize=barrierSize==64?8:barrierSize*2;}text("Left: place | Right: erase");return;}
    if(selectedPrefab){
        const auto parts=map.prefabParts(selectedPrefab);
        text(TextFormat("CUSTOM OBJECT #%d",selectedPrefab),18);
        text(TextFormat("%d objects / %d tiles",int(parts.objects.size()),int(parts.terrain.size())));
        text(TextFormat("%d barrier blocks",int(parts.barriers.size())));
        text(parts.terrain.empty()?"Drag to move as one":"Drag: tile grid (64 px)");
        if(button("Move custom object"))beginMove();
        if(button("Rotate group +90")){transformSelection(1,1.f);return;}
        if(button("Scale group +25%",parts.terrain.empty())){transformSelection(0,1.25f);return;}
        if(button("Scale group -20%",parts.terrain.empty())){transformSelection(0,.8f);return;}
        if(!parts.terrain.empty())text("Terrain remains 64px; scale parts.",13);
        if(button("Edit individual parts")){
            editingPrefab=selectedPrefab;selectedPrefab=0;selection.clear();syncSelection();mode=Mode::Select;return;
        }
        if(button("Ungroup (edit parts)")){remember();map.removePrefab(selectedPrefab,true);cancelTool();dirty=true;message="Custom object ungrouped";return;}
        if(button("Delete custom object")){eraseSelection();return;}
        auto scenery=[](const Cell& c){return !isStructure(c.object)&&!isCombatUnit(c.object)&&!isLootCrate(c.object);};
        auto owned=[](const Cell& c){return supportsTeamOwnership(c.object);};
        auto firstMatching=[&](auto predicate)->std::optional<Cell>{for(auto [a,b]:parts.objects){const auto& c=map.at(a,b);if(predicate(c))return c;}return {};};
        auto change=[&](auto predicate,auto apply){remember();for(auto [a,b]:parts.objects){auto c=map.at(a,b);if(predicate(c)){apply(c);map.setCell(a,b,c);}}dirty=true;};
        auto any=[](const Cell&){return true;};
        if(!parts.objects.empty()){
            text("COMPONENT VISIBILITY",16);
            auto firstPart=map.at(parts.objects.front().first,parts.objects.front().second);
            if(button("Raise part layers")){auto canRaise=std::all_of(parts.objects.begin(),parts.objects.end(),[&](Coord p){int z=map.at(p.first,p.second).drawOrder;return z<maxDrawOrder&&!hiddenLayers.count(z+1)&&!lockedLayers.count(z+1);});if(canRaise)change(any,[](Cell& c){++c.drawOrder;});}
            if(button("Lower part layers")){auto canLower=std::all_of(parts.objects.begin(),parts.objects.end(),[&](Coord p){int z=map.at(p.first,p.second).drawOrder;return z>0&&!hiddenLayers.count(z-1)&&!lockedLayers.count(z-1);});if(canLower)change(any,[](Cell& c){--c.drawOrder;});}
            if(button(TextFormat("Opacity %d%% (+10)",firstPart.opacity)))change(any,[&](Cell& c){c.opacity=std::min(100,firstPart.opacity+10);});
            if(button("Opacity -10"))change(any,[&](Cell& c){c.opacity=std::max(10,firstPart.opacity-10);});
            text("COMPONENT TRANSFORMS",16);if(button("Rotate parts +90"))change(any,[](Cell& c){c.rotation=(c.rotation+1)%4;});if(button("Part size +25%"))change(any,[](Cell& c){c.sizePercent=std::min(200,c.sizePercent+25);});if(button("Part size -25%"))change(any,[](Cell& c){c.sizePercent=std::max(50,c.sizePercent-25);});}
        auto first=firstMatching(owned);
        if(first){text("TEAM OBJECTS",16);if(button(first->team==neutralTeam?"Owner: N":TextFormat("Owner: T%d",first->team+1))){auto team=first->team==neutralTeam?0:first->team>=maxTeams-1?neutralTeam:first->team+1;change(owned,[&](Cell& c){c.team=team==neutralTeam&&isFunctionalStructure(c.object)?0:team;});}}
        auto prop=firstMatching(scenery);
        if(prop){text("SCENERY PARTS",16);auto movement=prop->movementMode();
            if(button(movement==WalkMode::Under?"Walk under":movement==WalkMode::OnTop?"Walk on top":"Block"))change(scenery,[&](Cell& c){c.walkMode=movement==WalkMode::Block?WalkMode::Under:movement==WalkMode::Under?WalkMode::OnTop:WalkMode::Block;c.solid=c.walkMode==WalkMode::Block;});
            if(movement==WalkMode::Under&&button(prop->seeThrough?"See through: on":"See through: off"))change(scenery,[&](Cell& c){c.seeThrough=!prop->seeThrough;});
            if(movement==WalkMode::OnTop){if(button(prop->slippery?"Slippery: on":"Slippery: off"))change(scenery,[&](Cell& c){c.slippery=!prop->slippery;});if(button(prop->sticky?"Sticky: on":"Sticky: off"))change(scenery,[&](Cell& c){c.sticky=!prop->sticky;});}
            if(movement==WalkMode::Block){
                if(button(prop->canExplode?"Explodes: yes":"Explodes: no"))change(scenery,[&](Cell& c){c.canExplode=!prop->canExplode;});
                if(button(prop->indestructible?"Indestructible: yes":"Indestructible: no"))change(scenery,[&](Cell& c){c.indestructible=!prop->indestructible;});
                if(button(prop->lootAmount?"Has loot: yes":"Has loot: no"))change(scenery,[&](Cell& c){c.lootAmount=prop->lootAmount?0:20;});
                if(prop->lootAmount){const char* names[]={"Credits","Metal","Electronics","Oil"};if(button(names[prop->lootType]))change(scenery,[&](Cell& c){c.lootType=(prop->lootType+1)%4;});if(button(TextFormat("Loot: %d (+10)",prop->lootAmount)))change(scenery,[&](Cell& c){c.lootAmount=prop->lootAmount>=100?10:prop->lootAmount+10;});}
            }
        }
        auto tank=[](const Cell& c){return isTank(c.object);};auto t=firstMatching(tank);
        if(t&&button(t->unmanned?"Tanks: unmanned":"Tanks: AI"))change(tank,[&](Cell& c){c.unmanned=!t->unmanned;});
        if(button("Link all object parts",selection.size()>1))linkSelection(false);
        if(button("Unlink object parts",!selection.empty()))linkSelection(true);
        text("Grouping is not a destruction link",13);return;
    }
if(selection.empty()){text("Select an object",16);text("Ctrl: add / remove");text("Alt: cycle overlap");text("Shift + drag: box select");text("Drag: move selection");text("Right click: delete");text("Esc: exit build tool");if(mode==Mode::Object){text(objectCatalog[int(brush.object)].name);if(!creator&&isLootCrate(brush.object))lootControls(brush,[&](auto apply){apply(brush);});if(supportsTeamOwnership(brush.object)&&button(brush.team==neutralTeam?"Owner: N":TextFormat("Owner: T%d",brush.team+1))){brush.team=brush.team==neutralTeam?0:brush.team>=maxTeams-1?(isFunctionalStructure(brush.object)?0:neutralTeam):brush.team+1;activeTeam=brush.team;}if(button("Rotate brush"))brush.rotation=(brush.rotation+1)%4;if(!creator){if(button(TextFormat("Opacity %d%% +10",brush.opacity)))brush.opacity=std::min(100,brush.opacity+10);if(button("Opacity -10"))brush.opacity=std::max(10,brush.opacity-10);}if(button("Size +25%"))brush.sizePercent=std::min(200,brush.sizePercent+25);if(button("Size -25%"))brush.sizePercent=std::max(50,brush.sizePercent-25);}return;}
    text(TextFormat("%d selected",int(selection.size())),18);auto first=map.at(selectedX,selectedY);text(terrainSelection?terrainCatalog[int(first.terrain)].name:objectCatalog[int(first.object)].name);
    if(terrainSelection){if(button("Rotate tiles +90"))transformSelection(1,1.f);if(button("Reset tiles"))eraseSelection();return;}
    if(selection.size()==1){text(TextFormat("Size: %d%% | %d deg",first.sizePercent,first.rotation*90));text(TextFormat("X: %d  Y: %d",selectedX*tile+first.offsetX,map.physicalY(selectedY)*tile+first.offsetY));}
    auto all=[&](auto predicate){return std::all_of(selection.begin(),selection.end(),[&](Coord p){return predicate(map.at(p.first,p.second));});};
    auto change=[&](auto apply){remember();for(auto [a,b]:selection){auto c=map.at(a,b);apply(c);map.setCell(a,b,c);}dirty=true;};
    const bool crates=all([](const Cell& c){return isLootCrate(c.object);});
    if(crates&&!creator)lootControls(first,change);
    if(crates&&creator&&!map.creatorLayers().at(activeLayer).interactive)text("New loot: place in interactive layer.",13);
    if(button("Group selected objects",selection.size()>1&&!editingPrefab&&!creator)){MapData next=map;int id=next.groupObjects(selection);if(id){remember();map=std::move(next);selectPrefab(id);dirty=true;message="Custom object group created";return;}}
    if(button("Rotate +90")){transformSelection(1,1.f);return;}
    if(all([](const Cell& c){return supportsTeamOwnership(c.object);})&&button(first.team==neutralTeam?"Owner: N":TextFormat("Owner: T%d",first.team+1))){auto team=first.team==neutralTeam?0:first.team>=maxTeams-1?neutralTeam:first.team+1;change([&](Cell& c){c.team=team==neutralTeam&&isFunctionalStructure(c.object)?0:team;});}
    if(button("Scale +25%")){transformSelection(0,1.25f);return;}
    if(button("Scale -20%")){transformSelection(0,.8f);return;}
    text(TextFormat("Layer %d | Opacity %d%%",first.drawOrder,first.opacity));
    if(!creator){
    if(button("Use object's layer")){activeLayer=first.drawOrder;autoLayer=false;}
    if(button("Set selected layer",!hiddenLayers.count(activeLayer)&&!lockedLayers.count(activeLayer)))change([&](Cell& c){c.drawOrder=activeLayer;});
    if(button("Raise layer",all([&](const Cell& c){return c.drawOrder<maxDrawOrder&&!hiddenLayers.count(c.drawOrder+1)&&!lockedLayers.count(c.drawOrder+1);})))change([](Cell& c){++c.drawOrder;});
    if(button("Lower layer",all([&](const Cell& c){return c.drawOrder>0&&!hiddenLayers.count(c.drawOrder-1)&&!lockedLayers.count(c.drawOrder-1);})))change([](Cell& c){--c.drawOrder;});
    if(button("Opacity +10"))change([&](Cell& c){c.opacity=std::min(100,first.opacity+10);});
    if(button("Opacity -10"))change([&](Cell& c){c.opacity=std::max(10,first.opacity-10);});
    if(all([](const Cell& c){return !isStructure(c.object)&&!isCombatUnit(c.object)&&!isLootCrate(c.object);})){
        auto mode=first.movementMode();
        if(button(mode==WalkMode::Under?"Walk under":mode==WalkMode::OnTop?"Walk on top":"Block"))change([&](Cell& c){c.walkMode=mode==WalkMode::Block?WalkMode::Under:mode==WalkMode::Under?WalkMode::OnTop:WalkMode::Block;c.solid=c.walkMode==WalkMode::Block;});
        if(mode==WalkMode::Under){if(button(first.seeThrough?"See through: on":"See through: off"))change([&](Cell& c){c.seeThrough=!first.seeThrough;});}
        if(mode==WalkMode::OnTop){if(button(first.slippery?"Slippery: on":"Slippery: off"))change([&](Cell& c){c.slippery=!first.slippery;});if(button(first.sticky?"Sticky: on":"Sticky: off"))change([&](Cell& c){c.sticky=!first.sticky;});}
        if(mode==WalkMode::Block){if(button(first.canExplode?"Explodes: yes":"Explodes: no"))change([&](Cell& c){c.walkMode=WalkMode::Block;c.canExplode=!first.canExplode;});if(button(first.indestructible?"Indestructible: yes":"Indestructible: no"))change([&](Cell& c){c.walkMode=WalkMode::Block;c.indestructible=!first.indestructible;});
            if(button(first.lootAmount?"Has loot: yes":"Has loot: no"))change([&](Cell& c){c.walkMode=WalkMode::Block;c.lootAmount=first.lootAmount?0:20;});
            if(first.lootAmount){const char* names[]={"Credits","Metal","Electronics","Oil"};if(button(names[first.lootType]))change([&](Cell& c){c.lootType=(first.lootType+1)%4;});if(button(TextFormat("Loot: %d (+10)",first.lootAmount)))change([&](Cell& c){c.lootAmount=first.lootAmount>=100?10:first.lootAmount+10;});}
        }
    }
    }
    if(all([](const Cell& c){return isTank(c.object);})&&button(first.unmanned?"Control: unmanned":"Control: AI"))change([&](Cell& c){c.unmanned=!first.unmanned;});
    text(TextFormat("Link group: %d",first.linkGroup));if(button("Link selection",selection.size()>1&&!crates))linkSelection(false);if(button("Unlink selection"))linkSelection(true);
    if(first.linkGroup&&button("Select linked group")){selection.clear();for(int b=0;b<map.objectRows();++b)for(int a=0;a<map.width();++a)if(map.at(a,b).linkGroup==first.linkGroup&&layerEditable(map.at(a,b))&&(editingPrefab?map.at(a,b).prefabId==editingPrefab:!map.at(a,b).prefabId))selection.emplace_back(a,b);syncSelection();}
    if(button("Delete selection"))eraseSelection();
}
}



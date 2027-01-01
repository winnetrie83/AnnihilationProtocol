#include "map_editor.hpp"
#include "map_paths.hpp"
#include <map>
namespace MapEditor {
using namespace Battlefield;
void Editor::refreshPrefabs(){prefabs=MapFile(customMapDirectory().parent_path()/"objects").list();}
void Editor::switchCreator(){
    cancelTool();editingName=false;editingSearch=false;confirmNew=confirmLoad=confirmSave=false;
    if(!creator){savedMap=map;savedUndo.swap(undoStack);savedRedo.swap(redoStack);savedName=name;savedDirty=dirty;map=creatorMap;undoStack.swap(creatorUndo);redoStack.swap(creatorRedo);name=creatorName;dirty=creatorDirty;}
    else{creatorMap=map;creatorUndo.swap(undoStack);creatorRedo.swap(redoStack);creatorName=name;creatorDirty=dirty;map=savedMap;undoStack.swap(savedUndo);redoStack.swap(savedRedo);name=savedName;dirty=savedDirty;}
    creator=!creator;
    hiddenLayers.clear();lockedLayers.clear();activeLayer=0;autoLayer=!creator;
    if(creator){map.prepareCreator();activeLayer=std::min(1,int(map.creatorLayers().size())-1);}
    paletteTab=1;category=0;categoryOpen=false;page=0;editorZoom=1;pan={};refreshPrefabs();message=creator?"Choose a layer, add tiles and props, then Save object.":"Map draft restored.";
}
bool Editor::prefabBounds(int& x0,int& y0,int& x1,int& y1) const{
    return prefabBrush && prefabBrush->prefabBounds(x0,y0,x1,y1);
}
void Editor::chooseCreatorLayer(int layer){
    if(layer<0||layer>=int(map.creatorLayers().size()))return;
    finishBarrierStroke();tileStroke.reset();painting=false;activeLayer=layer;autoLayer=false;
    selection.clear();selectedPrefab=0;syncSelection();dragging=marquee=false;
    if(mode==Mode::Barrier||mode==Mode::Move)mode=Mode::Select;
}
bool Editor::stamp(int x,int y,bool apply,int offsetX,int offsetY){
    if(!prefabBrush)return false;
    // Source layer numbers are local to the prefab, not target layer locks.
    // In the creator a copied selection is pasted into the selected layer.
    if(creator&&!creatorLayerEditable()){if(apply)message="Selected layer hidden or locked";return false;}
    if(!apply)return map.canStampPrefab(*prefabBrush,x,y,offsetX,offsetY);
    MapData next=map;int id=next.stampPrefab(*prefabBrush,x,y,offsetX,offsetY);
    if(!id){message="Cannot place: map edge, layer capacity or empty custom object";return false;}
    if(creator){
        const auto parts=next.prefabParts(id);
        const auto style=next.creatorLayers().at(activeLayer);
        for(auto [a,b]:parts.objects){auto c=next.at(a,b);c.drawOrder=activeLayer;applyCreatorLayer(c,style);next.setCell(a,b,c);}
        next.removePrefab(id,true);
    }
    remember();map=std::move(next);mode=Mode::Select;dirty=true;
    if(!creator)selectPrefab(id);else {selection.clear();syncSelection();}
    message="Custom object placed";return true;
}
}


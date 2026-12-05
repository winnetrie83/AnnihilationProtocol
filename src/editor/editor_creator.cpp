#include "map_editor.hpp"
#include "map_paths.hpp"
#include <map>
namespace MapEditor {
using namespace Battlefield;
void Editor::refreshPrefabs(){prefabs=MapFile(customMapDirectory().parent_path()/"objects").list();}
void Editor::switchCreator(){
    cancelTool();editingName=false;confirmNew=confirmLoad=confirmSave=false;
    if(!creator){savedMap=map;savedUndo.swap(undoStack);savedRedo.swap(redoStack);savedName=name;savedDirty=dirty;map=creatorMap;undoStack.swap(creatorUndo);redoStack.swap(creatorRedo);name=creatorName;dirty=creatorDirty;}
    else{creatorMap=map;creatorUndo.swap(undoStack);creatorRedo.swap(redoStack);creatorName=name;creatorDirty=dirty;map=savedMap;undoStack.swap(savedUndo);redoStack.swap(savedRedo);name=savedName;dirty=savedDirty;}
    creator=!creator;paletteTab=1;page=0;editorZoom=1;pan={};refreshPrefabs();message=creator?"Compose tiles and objects, then Save object.":"Map draft restored.";
}
bool Editor::prefabBounds(int& x0,int& y0,int& x1,int& y1) const{
    return prefabBrush && prefabBrush->prefabBounds(x0,y0,x1,y1);
}
bool Editor::stamp(int x,int y,bool apply,int offsetX,int offsetY){
    if(!prefabBrush)return false;
    MapData next=map;int id=next.stampPrefab(*prefabBrush,x,y,offsetX,offsetY);
    if(!id){if(apply)message="Cannot place custom object here";return false;}
    if(!apply)return true;
    remember();map=std::move(next);mode=Mode::Select;selectPrefab(id);dirty=true;message="Custom object placed";return true;
}
}

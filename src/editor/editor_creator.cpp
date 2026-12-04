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
    if(!prefabBrush)return false;
    const auto& source=*prefabBrush;
    x0=source.width();y0=source.height();x1=y1=-1;
    for(int b=0;b<source.height();++b)for(int a=0;a<source.width();++a){auto c=source.at(a,b);if(c.occupied()||c.prefabTerrain||c.terrain!=Terrain::Grass){x0=std::min(x0,a);y0=std::min(y0,b);x1=std::max(x1,a);y1=std::max(y1,b);}}
    return x1>=0;
}
bool Editor::stamp(int x,int y,bool apply){
    int x0,y0,x1,y1;if(!prefabBounds(x0,y0,x1,y1)){if(apply)message="Empty custom object";return false;}
    const auto& source=*prefabBrush;
    if(x+x1-x0>=map.width()||y+y1-y0>=map.height()){if(apply)message="Empty object or outside map";return false;}
    for(int b=y0;b<=y1;++b)for(int a=x0;a<=x1;++a)if(source.at(a,b).occupied()&&map.at(x+a-x0,y+b-y0).occupied()){if(apply)message="Object footprint occupied";return false;}
    if(!apply)return true;
    remember();std::map<int,int> groups;selection.clear();terrainSelection=false;
    for(int b=y0;b<=y1;++b)for(int a=x0;a<=x1;++a){auto c=source.at(a,b);int xx=x+a-x0,yy=y+b-y0;auto dest=map.at(xx,yy);if(c.prefabTerrain||c.terrain!=Terrain::Grass){dest.terrain=c.terrain;dest.prefabTerrain=false;}if(c.occupied()){auto t=dest.terrain;dest=c;dest.terrain=t;dest.prefabTerrain=false;if(c.linkGroup){auto it=groups.find(c.linkGroup);if(it==groups.end())it=groups.emplace(c.linkGroup,freeGroup()).first;dest.linkGroup=it->second;}selection.emplace_back(xx,yy);}map.setCell(xx,yy,dest);}
    mode=Mode::Select;syncSelection();dirty=true;message="Object placed as editable parts";return true;
}
}

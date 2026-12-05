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
    if(!prefabBrush)return false;const auto& source=*prefabBrush;
    x0=source.width();y0=source.height();x1=y1=-1;
    for(int b=0;b<source.objectRows();++b)for(int a=0;a<source.width();++a){auto c=source.at(a,b);int py=source.physicalY(b);if(c.occupied()||c.prefabTerrain||c.terrain!=Terrain::Grass){x0=std::min(x0,a);y0=std::min(y0,py);x1=std::max(x1,a);y1=std::max(y1,py);}}
    for(auto b:source.barriers()){x0=std::min(x0,b.x/tile);y0=std::min(y0,b.y/tile);x1=std::max(x1,(b.x+b.w-1)/tile);y1=std::max(y1,(b.y+b.h-1)/tile);}
    return x1>=0;
}
bool Editor::stamp(int x,int y,bool apply,int offsetX,int offsetY){
    int x0,y0,x1,y1;if(!prefabBounds(x0,y0,x1,y1))return false;
    const auto& source=*prefabBrush;MapData next=map;std::map<int,int> groups;std::vector<Coord> selected;
    if(x+x1-x0>=map.width()||y+y1-y0>=map.height())return false;
    for(int b=0;b<source.objectRows();++b)for(int a=0;a<source.width();++a){auto c=source.at(a,b);int py=source.physicalY(b);if(!c.occupied()&&!c.prefabTerrain&&c.terrain==Terrain::Grass)continue;
        int xx=x+a-x0,yy=y+py-y0;
        if(b<source.height()&&(c.prefabTerrain||c.terrain!=Terrain::Grass)){auto dest=next.at(xx,yy);dest.terrain=c.terrain;dest.prefabTerrain=creator;next.setCell(xx,yy,dest);}
        if(c.occupied()){int wx=xx*tile+c.offsetX+offsetX,wy=yy*tile+c.offsetY+offsetY;if(wx<0||wy<0||wx>=map.width()*tile||wy>=map.height()*tile)return false;
            if(c.linkGroup){auto it=groups.find(c.linkGroup);if(it==groups.end()){int id=1;for(;id<=maxMapSize*maxMapSize;++id){bool used=false;for(int sy=0;sy<next.objectRows()&&!used;++sy)for(int sx=0;sx<next.width();++sx)if(next.at(sx,sy).linkGroup==id){used=true;break;}if(!used)break;}if(id>maxMapSize*maxMapSize)return false;it=groups.emplace(c.linkGroup,id).first;}c.linkGroup=it->second;}
            c.offsetX=wx%tile;c.offsetY=wy%tile;int row=next.placeObject(wx/tile,wy/tile,c);if(row<0)return false;selected.emplace_back(wx/tile,row);
        }
    }
    try{for(auto b:source.barriers()){b.x+=(x-x0)*tile+offsetX;b.y+=(y-y0)*tile+offsetY;next.addBarrier(b);}}catch(const std::exception&){return false;}
    if(!apply)return true;remember();map=std::move(next);selection=std::move(selected);terrainSelection=false;mode=Mode::Select;syncSelection();dirty=true;message="Custom object placed";return true;
}
}

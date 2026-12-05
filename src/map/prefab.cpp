#include "map_data.hpp"
#include <map>
#include <stdexcept>
namespace Battlefield {
PrefabParts MapData::prefabParts(int id) const {
    PrefabParts parts;if(id<=0)return parts;
    for(int y=0;y<objectRows();++y)for(int x=0;x<width();++x){const auto& c=at(x,y);
        if(c.occupied()&&c.prefabId==id)parts.objects.emplace_back(x,y);
        if(y<height()&&c.terrainPrefabId==id)parts.terrain.emplace_back(x,y);
    }
    for(auto b:barrierBlocks)if(b.prefabId==id)parts.barriers.push_back(b);
    return parts;
}
int MapData::freePrefabId() const {
    std::vector<bool> used(maxPrefabId+1);
    for(const auto& c:cells){used.at(c.prefabId)=true;used.at(c.terrainPrefabId)=true;}
    for(auto b:barrierBlocks)used.at(b.prefabId)=true;
    int id=1;while(id<=maxPrefabId&&used[id])++id;return id<=maxPrefabId?id:0;
}
int MapData::groupObjects(const std::vector<std::pair<int,int>>& objects){
    if(objects.empty())return 0;
    for(auto [x,y]:objects){const auto& c=at(x,y);if(!c.occupied()||c.prefabId)return 0;}
    int id=freePrefabId();if(!id)return 0;
    for(auto [x,y]:objects){auto c=at(x,y);c.prefabId=id;setCell(x,y,c);}return id;
}
MapData MapData::copyPrefab(int id) const {
    MapData result(width(),height());const auto parts=prefabParts(id);
    for(auto [x,y]:parts.terrain){auto c=result.at(x,y);c.terrain=at(x,y).terrain;c.prefabTerrain=true;result.setCell(x,y,c);}
    for(auto [x,y]:parts.objects){auto c=at(x,y);c.prefabId=0;result.placeObject(x,physicalY(y),c);}
    for(auto b:parts.barriers){b.prefabId=0;result.addBarrier(b);}return result;
}
bool MapData::prefabBounds(int& x0,int& y0,int& x1,int& y1) const {
    x0=width();y0=height();x1=y1=-1;
    auto include=[&](int x,int y){x0=std::min(x0,x);y0=std::min(y0,y);x1=std::max(x1,x);y1=std::max(y1,y);};
    for(int y=0;y<objectRows();++y)for(int x=0;x<width();++x){const auto& c=at(x,y);if(c.occupied()||c.prefabTerrain||c.terrainPrefabId||c.terrain!=Terrain::Grass)include(x,physicalY(y));}
    for(auto b:barrierBlocks){include(b.x/tile,b.y/tile);include((b.x+b.w-1)/tile,(b.y+b.h-1)/tile);}
    return x1>=0;
}
int MapData::stampPrefab(const MapData& source,int x,int y,int dx,int dy){
    int x0,y0,x1,y1;if(!source.prefabBounds(x0,y0,x1,y1))return 0;
    if(x<0||y<0||x+x1-x0>=width()||y+y1-y0>=height())return 0;
    int id=freePrefabId();if(!id)return 0;
    std::vector<bool> links(maxMapSize*maxMapSize+1);for(const auto& c:cells)links.at(c.linkGroup)=true;
    // Terrain tiles always stay on the original tile grid, together with their other parts.
    for(int b=0;b<source.height();++b)for(int a=0;a<source.width();++a){const auto& c=source.at(a,b);if(c.prefabTerrain||c.terrainPrefabId||c.terrain!=Terrain::Grass)dx=dy=0;}
    MapData next=*this;std::map<int,int> remapped;
    for(int b=0;b<source.objectRows();++b)for(int a=0;a<source.width();++a){auto c=source.at(a,b);int xx=x+a-x0,yy=y+source.physicalY(b)-y0;
        if(b<source.height()&&(c.prefabTerrain||c.terrainPrefabId||c.terrain!=Terrain::Grass)){
            auto dest=next.at(xx,yy);if(dest.terrainPrefabId)return 0;dest.terrain=c.terrain;dest.prefabTerrain=true;dest.terrainPrefabId=id;next.setCell(xx,yy,dest);
        }
        if(!c.occupied())continue;
        int wx=xx*tile+c.offsetX+dx,wy=yy*tile+c.offsetY+dy;
        if(wx<0||wy<0||wx>=width()*tile||wy>=height()*tile)return 0;
        if(c.linkGroup){auto it=remapped.find(c.linkGroup);if(it==remapped.end()){int n=1;while(n<int(links.size())&&links[n])++n;if(n==int(links.size()))return 0;links[n]=true;it=remapped.emplace(c.linkGroup,n).first;}c.linkGroup=it->second;}
        c.prefabId=id;c.offsetX=wx%tile;c.offsetY=wy%tile;if(next.placeObject(wx/tile,wy/tile,c)<0)return 0;
    }
    try{for(auto b:source.barriers()){b.x+=(x-x0)*tile+dx;b.y+=(y-y0)*tile+dy;b.prefabId=id;next.addBarrier(b);}}catch(const std::exception&){return 0;}
    *this=std::move(next);return id;
}
void MapData::removePrefab(int id,bool ungroup){
    if(id<=0)return;
    const auto parts=prefabParts(id);
    for(auto [x,y]:parts.objects){auto c=at(x,y);if(ungroup)c.prefabId=0;else c.clearObject();setCell(x,y,c);}
    for(auto [x,y]:parts.terrain){auto c=at(x,y);c.terrainPrefabId=0;if(!ungroup){c.terrain=Terrain::Grass;c.prefabTerrain=false;}setCell(x,y,c);}
    if(ungroup){for(auto& b:barrierBlocks)if(b.prefabId==id)b.prefabId=0;}
    else barrierBlocks.erase(std::remove_if(barrierBlocks.begin(),barrierBlocks.end(),[&](auto b){return b.prefabId==id;}),barrierBlocks.end());
}
bool MapData::movePrefab(int id,int dx,int dy){
    const auto parts=prefabParts(id);if(parts.empty()||(!dx&&!dy))return false;
    if(!parts.terrain.empty()&&(dx%tile||dy%tile))return false;
    MapData next=*this;next.removePrefab(id);
    for(auto [x,y]:parts.terrain){int xx=x+dx/tile,yy=y+dy/tile;if(xx<0||yy<0||xx>=width()||yy>=height())return false;
        auto dest=next.at(xx,yy);if(dest.terrainPrefabId)return false;const auto& src=at(x,y);dest.terrain=src.terrain;dest.prefabTerrain=src.prefabTerrain;dest.terrainPrefabId=id;next.setCell(xx,yy,dest);}
    for(auto [x,y]:parts.objects){auto c=at(x,y);int wx=x*tile+c.offsetX+dx,wy=physicalY(y)*tile+c.offsetY+dy;
        if(wx<0||wy<0||wx>=width()*tile||wy>=height()*tile)return false;
        c.offsetX=wx%tile;c.offsetY=wy%tile;if(next.placeObject(wx/tile,wy/tile,c)<0)return false;}
    try{for(auto b:parts.barriers){b.x+=dx;b.y+=dy;next.addBarrier(b);}}catch(const std::exception&){return false;}
    *this=std::move(next);return true;
}
}

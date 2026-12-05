#include "map_data.hpp"
#include <stdexcept>
#include <algorithm>
#include <string>
#include <cmath>

namespace Battlefield {
namespace {
std::size_t cellCount(int width, int height) {
    if (width < minMapSize || width > maxMapSize || height < minMapSize || height > maxMapSize)
        throw std::invalid_argument("Map dimensions must be 8..128 tiles");
    return static_cast<std::size_t>(width * height);
}
}
std::size_t MapData::index(int x, int y) const {
    if (x < 0 || x >= columns || y < 0 || y >= objectRows())
        throw std::out_of_range("Map coordinates outside world");
    return static_cast<std::size_t>(y * columns + x);
}
// Vereiste 26: 26. constructor forwarding
// De standaardkaart gebruikt dezelfde constructor als een kaart met gekozen afmetingen.
MapData::MapData() : MapData(defaultCols, defaultRows) {}
MapData::MapData(int width, int height)
    : columns(width), rows(height), cells(cellCount(width,height)) {}
MapData::MapData(int width, int height, const std::vector<Cell>& cells)
    : columns(width), rows(height), cells(cells) {
    if (cells.size()<cellCount(width,height)||cells.size()%cellCount(width,height)||cells.size()>cellCount(width,height)*maxObjectLayers) throw std::invalid_argument("Incorrect map size");
    for(auto& cell:this->cells) if(!supportsTeamOwnership(cell.object)) cell.team=neutralTeam;
}
const Cell& MapData::at(int x, int y) const { return cells.at(index(x, y)); }
void MapData::setCell(int x, int y, Cell cell) {
    if(!supportsTeamOwnership(cell.object)) cell.team=neutralTeam;
    if(y>=rows){cell.terrain=Terrain::Grass;cell.prefabTerrain=false;cell.terrainPrefabId=0;}
    if(!cell.occupied())cell.prefabId=0;
    cells.at(index(x, y)) = cell;
}

void MapData::ensureLayers(int count){if(count<1||count>maxObjectLayers)throw std::runtime_error("Object layer limit");if(count>layers())cells.resize(std::size_t(columns)*rows*count);}
int MapData::freeObjectRow(int x,int y) const {int top=-1;for(int layer=0;layer<layers();++layer)if(at(x,y+layer*rows).occupied())top=layer;if(top+1<maxObjectLayers)return y+(top+1)*rows;for(int layer=0;layer<layers();++layer)if(!at(x,y+layer*rows).occupied())return y+layer*rows;return -1;}
int MapData::placeObject(int x,int y,Cell c){int slot=freeObjectRow(x,y);if(slot<0)return -1;ensureLayers(slot/rows+1);const auto old=at(x,slot);c.terrain=old.terrain;c.prefabTerrain=old.prefabTerrain;c.terrainPrefabId=old.terrainPrefabId;setCell(x,slot,c);return slot;}
void MapData::addBarrier(BarrierBlock b){
    if(b.prefabId<0||b.prefabId>maxPrefabId||b.x<0||b.y<0||b.w<1||b.h<1||b.w>128||b.h>128||b.x>columns*tile-b.w||b.y>rows*tile-b.h)throw std::runtime_error("Invalid barrier");
    if(!barrierBlocks.empty()){const auto& a=barrierBlocks.back();if(a.x==b.x&&a.y==b.y&&a.w==b.w&&a.h==b.h&&a.prefabId==b.prefabId)return;}
    if(barrierBlocks.size()>=maxBarrierBlocks)throw std::runtime_error("Barrier limit reached");
    barrierBlocks.push_back(b);
}
void MapData::eraseBarrier(BarrierBlock b){
    // Cut out only the brush area; keep the unaffected portions of each rectangle.
    std::vector<BarrierBlock> result;result.reserve(barrierBlocks.size());
    for(auto a:barrierBlocks){int l=std::max(a.x,b.x),r=std::min(a.x+a.w,b.x+b.w),t=std::max(a.y,b.y),d=std::min(a.y+a.h,b.y+b.h);
        if(l>=r||t>=d){result.push_back(a);continue;}
        auto keep=[&](int x,int y,int w,int h){if(w>0&&h>0)result.push_back({x,y,w,h,a.prefabId});};
        keep(a.x,a.y,a.w,t-a.y);keep(a.x,d,a.w,a.y+a.h-d);keep(a.x,t,l-a.x,d-t);keep(r,t,a.x+a.w-r,d-t);
    }if(result.size()>maxBarrierBlocks)throw std::runtime_error("Barrier limit reached");barrierBlocks.swap(result);
}
void MapData::resize(int width, int height) {
    MapData resized(width,height);
    resized.ensureLayers(layers());
    for (int y=0; y<objectRows(); ++y)
        for (int x=0; x<columns; ++x) {
            const Cell& cell=at(x,y);
            if (x<width && physicalY(y)<height) resized.setCell(x,physicalY(y)+(y/rows)*height,cell);
            else if (cell.object!=Object::None || cell.spawn || cell.terrain!=Terrain::Grass || cell.terrainPrefabId || cell.prefabTerrain)
                throw std::runtime_error("Resize would remove edited tiles or objects");
        }
    for(auto b:barrierBlocks)resized.addBarrier(b);
    *this=resized;
}
std::vector<std::uint8_t> MapData::spawnTeams() const {
    std::vector<std::uint8_t> teams;
    for(const auto& c:cells) if(c.object==Object::MainBuilding && c.team<neutralTeam && std::find(teams.begin(),teams.end(),c.team)==teams.end()) teams.push_back(c.team);
    std::sort(teams.begin(),teams.end()); return teams;
}
bool MapData::hasSpawn(int player) const {return player>=1 && player<=playerCapacity();}
int MapData::playerCapacity() const {return spawnTeams().empty()?0:maxPlayers;}
void MapData::validate() const {
    for(const auto& c:cells){
        if(int(c.terrain)>=int(terrainCatalog.size())||int(c.object)>=int(objectCatalog.size())||c.rotation<0||c.rotation>3||c.offsetX<0||c.offsetX>=tile||c.offsetY<0||c.offsetY>=tile||c.sizePercent<50||c.sizePercent>200||c.team>neutralTeam||(c.team==neutralTeam&&isFunctionalStructure(c.object))) throw std::runtime_error("Invalid map object or owner");
        if(int(c.walkMode)>3||c.lootType<0||c.lootType>3||c.lootAmount<0||c.lootAmount>1000)throw std::runtime_error("Invalid object properties");
        if(c.linkGroup<0||c.linkGroup>maxMapSize*maxMapSize||(c.object==Object::None&&c.linkGroup))throw std::runtime_error("Invalid link group");
        if(c.prefabId<0||c.prefabId>maxPrefabId||c.terrainPrefabId<0||c.terrainPrefabId>maxPrefabId)throw std::runtime_error("Invalid prefab ID");
        if(c.unmanned&&!isTank(c.object))throw std::runtime_error("Only tanks can be unmanned");
    }
    auto teams=spawnTeams();
    if(teams.empty())throw std::runtime_error("Place at least one team-owned Main Building");
    if(teams.size()>maxTeams)throw std::runtime_error("Too many spawn teams");
}
std::uint8_t MapData::spawnTeam(int player) const {
    auto teams=spawnTeams();if(player<1||player>maxPlayers||teams.empty())throw std::runtime_error("Missing Main Building");
    return teams[(player-1)%teams.size()];
}
void MapData::validateMatch() const {
    validate();const auto teams=spawnTeams();
    if(teams.size()<2)throw std::runtime_error("Match requires Main Buildings for at least two teams");
    for(const auto& c:cells)if(c.team<neutralTeam&&supportsTeamOwnership(c.object)&&std::find(teams.begin(),teams.end(),c.team)==teams.end())throw std::runtime_error("Every participating team needs a Main Building");
}
MapData MapData::teamScenario(){
    MapData result(48,32);
    for(int t=0;t<2;++t){Cell c;c.object=Object::MainBuilding;c.team=t;result.setCell(7+t*33,16,c);}
    return result;
}
AnnihilationProtocol::Vec MapData::spawnPosition(int player) const {
    validate();auto team=spawnTeam(player);
    for(int y=0;y<objectRows();++y)for(int x=0;x<columns;++x){const auto& c=at(x,y);if(c.object==Object::MainBuilding&&c.team==team)return position(x,y,c);}
    throw std::runtime_error("Missing Main Building");
}
MapData MapData::training() {
    MapData map;
    for (int y = 0; y < map.height(); ++y) {
        for (int x = 0; x < map.width(); ++x) {
            Cell cell;
            if (x == 12 && y == 7) cell.terrain = Terrain::Crossing;
            else if (x == 12) cell.terrain = Terrain::RoadY;
            else if (y == 7) cell.terrain = Terrain::RoadX;
            else if (x > 18 && y < 5) cell.terrain = Terrain::Sand;
            if ((y == 5 && x >= 4 && x < 9) || (y == 10 && x >= 15 && x < 20))
                cell.object = Object::Sandbag;
            map.setCell(x,y,cell);
        }
    }
    for (auto p : std::vector<AnnihilationProtocol::Vec>{{2,2},{5,12},{20,12},{18,3},{9,2},{3,10},{21,6}}) {
        Cell cell = map.at(int(p.x),int(p.y));
        cell.object = Object::Tree;
        map.setCell(int(p.x),int(p.y),cell);
    }
    // Destructible targets: separate from spawn and its four neighbours.
    for (int i=0; i<6; ++i) {
        Cell target = map.at(8+i*2,8);
        target.object = static_cast<Object>(static_cast<int>(Object::WoodCrate)+i);
        map.setCell(8+i*2,8,target);
    }
    // Friendly parked tanks are reachable from the infantry spawn.
    const Object tanks[]{Object::LightTank,Object::MediumTank,Object::HeavyTank,Object::MammothTank};
    for (int i=0;i<4;++i) {
        const int x=10+4*(i%2), y=10+2*(i/2);
        Cell parked=map.at(x,y); parked.object=tanks[i]; parked.team=0; parked.unmanned=true;
        map.setCell(x,y,parked);
    }
    Cell spawn = map.at(12,13);
    spawn.object=Object::MainBuilding; spawn.team=0;
    map.setCell(12,13,spawn);
    return map;
}
}

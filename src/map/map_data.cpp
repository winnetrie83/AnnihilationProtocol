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
    if (x < 0 || x >= columns || y < 0 || y >= rows)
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
    if (cells.size() != cellCount(width,height)) throw std::invalid_argument("Incorrect map size");
    for(auto& cell:this->cells) if(!supportsTeamOwnership(cell.object)) cell.team=neutralTeam;
}
const Cell& MapData::at(int x, int y) const { return cells.at(index(x, y)); }
void MapData::setCell(int x, int y, Cell cell) {
    if(!supportsTeamOwnership(cell.object)) cell.team=neutralTeam;
    cells.at(index(x, y)) = cell;
}

void MapData::resize(int width, int height) {
    MapData resized(width,height);
    for (int y=0; y<rows; ++y)
        for (int x=0; x<columns; ++x) {
            const Cell& cell=at(x,y);
            if (x<width && y<height) resized.setCell(x,y,cell);
            else if (cell.object!=Object::None || cell.spawn || cell.terrain!=Terrain::Grass)
                throw std::runtime_error("Resize would remove edited tiles or objects");
        }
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
        if(c.linkGroup<0||c.linkGroup>maxMapSize*maxMapSize||(c.object==Object::None&&c.linkGroup))throw std::runtime_error("Invalid link group");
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
    for(int y=0;y<rows;++y)for(int x=0;x<columns;++x){const auto& c=at(x,y);if(c.object==Object::MainBuilding&&c.team==team)return {float(x*tile+c.offsetX),float(y*tile+c.offsetY)};}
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

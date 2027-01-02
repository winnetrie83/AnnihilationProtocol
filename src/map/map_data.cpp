#include "map_data.hpp"
#include <stdexcept>
#include <algorithm>
#include <string>
#include <cmath>
#include <map>
#include <tuple>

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
    for(int y=0;y<objectRows();++y)for(int x=0;x<columns;++x)
        setCell(x,y,at(x,y));
}
const Cell& MapData::at(int x, int y) const { return cells.at(index(x, y)); }
void MapData::setCell(int x, int y, Cell cell) {
    if(!supportsTeamOwnership(cell.object)) cell.team=neutralTeam;
    if(isEntranceMarker(cell.object)){cell.solid=false;cell.walkMode=WalkMode::OnTop;cell.indestructible=true;cell.seeThrough=false;cell.linkGroup=0;cell.slippery=cell.sticky=cell.canExplode=false;}
    if(y>=rows){cell.terrain=Terrain::Grass;cell.prefabTerrain=false;cell.terrainPrefabId=0;cell.terrainUnderlay=Terrain::Grass;cell.terrainRotation=cell.terrainUnderlayRotation=0;}
    if(!cell.occupied()){cell.prefabId=0;cell.drawOrder=-1;}
    else if(cell.drawOrder<0)cell.drawOrder=y/rows;
    cells.at(index(x, y)) = cell;
}

void MapData::ensureLayers(int count){if(count<1||count>maxObjectLayers)throw std::runtime_error("Object layer limit");if(count>layers())cells.resize(std::size_t(columns)*rows*count);}
int MapData::freeObjectRow(int x,int y) const {int top=-1;for(int layer=0;layer<layers();++layer)if(at(x,y+layer*rows).occupied())top=layer;if(top+1<maxObjectLayers)return y+(top+1)*rows;for(int layer=0;layer<layers();++layer)if(!at(x,y+layer*rows).occupied())return y+layer*rows;return -1;}
int MapData::topDrawOrder(int x,int y) const {
    int order=-1;
    for(int layer=0;layer<layers();++layer)
        for(int py=std::max(0,y-objectSearchPadding);py<=std::min(rows-1,y+objectSearchPadding);++py)
            for(int px=std::max(0,x-objectSearchPadding);px<=std::min(columns-1,x+objectSearchPadding);++px){
                const auto& cell=at(px,py+layer*rows);if(cell.occupied())order=std::max(order,cell.drawOrder);
            }
    return order;
}
int MapData::placeObject(int x,int y,Cell c){
    int slot=freeObjectRow(x,y);if(slot<0)return -1;
    if(c.drawOrder<0){
        int top=topDrawOrder(x,y);
        if(top==maxDrawOrder)return -1; // Explicitly lower a layer before adding more.
        c.drawOrder=top+1;
    }
    ensureLayers(slot/rows+1);
    const auto old=at(x,slot);
    c.terrain=old.terrain;c.prefabTerrain=old.prefabTerrain;c.terrainPrefabId=old.terrainPrefabId;c.terrainUnderlay=old.terrainUnderlay;c.terrainRotation=old.terrainRotation;c.terrainUnderlayRotation=old.terrainUnderlayRotation;
    setCell(x,slot,c);return slot;
}
void MapData::addBarrier(BarrierBlock b){
    if(b.prefabId<0||b.prefabId>maxPrefabId||b.x<0||b.y<0||b.w<1||b.h<1||b.w>maxBarrierSpan||b.h>maxBarrierSpan||b.x>columns*tile-b.w||b.y>rows*tile-b.h)throw std::runtime_error("Invalid barrier");
    if(!barrierBlocks.empty()){const auto& a=barrierBlocks.back();if(a.x==b.x&&a.y==b.y&&a.w==b.w&&a.h==b.h&&a.prefabId==b.prefabId)return;}
    if(barrierBlocks.size()>=maxBarrierBlocks)throw std::runtime_error("Barrier limit reached");
    barrierBlocks.push_back(b);
}
void MapData::eraseBarrier(BarrierBlock b,int prefabFilter){
    // Cut out only the brush area; keep the unaffected portions of each rectangle.
    std::vector<BarrierBlock> result;result.reserve(barrierBlocks.size());
    for(auto a:barrierBlocks){if(prefabFilter>=0&&a.prefabId!=prefabFilter){result.push_back(a);continue;}int l=std::max(a.x,b.x),r=std::min(a.x+a.w,b.x+b.w),t=std::max(a.y,b.y),d=std::min(a.y+a.h,b.y+b.h);
        if(l>=r||t>=d){result.push_back(a);continue;}
        auto keep=[&](int x,int y,int w,int h){if(w>0&&h>0)result.push_back({x,y,w,h,a.prefabId});};
        keep(a.x,a.y,a.w,t-a.y);keep(a.x,d,a.w,a.y+a.h-d);keep(a.x,t,l-a.x,d-t);keep(r,t,a.x+a.w-r,d-t);
    }if(result.size()>maxBarrierBlocks)throw std::runtime_error("Barrier limit reached");barrierBlocks.swap(result);
}
// A single logical barrier layer is stored as the exact union of rectangular runs.
// Adjacent/overlapping blocks merge; holes and door openings are never filled.
void MapData::mergeBarriers(int prefabFilter){
    struct Event {int y,x0,x1,delta;};
    std::map<int,std::vector<Event>> groups;
    std::vector<BarrierBlock> merged;
    for(auto b:barrierBlocks){
        if(prefabFilter>=0&&b.prefabId!=prefabFilter){merged.push_back(b);continue;}
        auto& events=groups[b.prefabId];
        events.push_back({b.y,b.x,b.x+b.w,1});
        events.push_back({b.y+b.h,b.x,b.x+b.w,-1});
    }
    for(auto& [id,events]:groups){
        std::sort(events.begin(),events.end(),[](auto a,auto b){return a.y<b.y;});
        using Span=std::pair<int,int>;
        std::map<Span,int> active;
        std::map<Span,std::size_t> previous;
        std::size_t i=0;
        while(i<events.size()){
            int y=events[i].y;
            while(i<events.size()&&events[i].y==y){
                auto e=events[i++];Span span{e.x0,e.x1};
                if((active[span]+=e.delta)==0)active.erase(span);
            }
            if(i==events.size())break;
            int h=events[i].y-y;
            std::vector<Span> spans;
            for(const auto& [span,count]:active){
                if(count<=0)continue;
                if(!spans.empty()&&span.first<=spans.back().second)spans.back().second=std::max(spans.back().second,span.second);
                else spans.push_back(span);
            }
            std::map<Span,std::size_t> current;
            for(auto span:spans){
                auto old=previous.find(span);
                if(old!=previous.end()&&merged[old->second].y+merged[old->second].h==y){
                    merged[old->second].h+=h;current.emplace(span,old->second);
                }else{current.emplace(span,merged.size());merged.push_back({span.first,y,span.second-span.first,h,id});}
            }
            previous=std::move(current);
        }
    }
    if(merged.size()>maxBarrierBlocks)throw std::runtime_error("Barrier layer too complex");
    barrierBlocks.swap(merged);
}
void MapData::paintBarrierBlock(int x,int y,int step,bool erase,int prefabId){
    if(step<1||step>64||tile%step||x<0||y<0||x>=width()*tile||y>=height()*tile)
        throw std::runtime_error("Invalid barrier grid position");
    BarrierBlock b{x/step*step,y/step*step,step,step,prefabId};
    if(erase){eraseBarrier(b,prefabId);return;}
    for(auto a:barrierBlocks)if(a.prefabId==prefabId&&a.x<=b.x&&a.y<=b.y&&a.x+a.w>=b.x+b.w&&a.y+a.h>=b.y+b.h)return;
    addBarrier(b);
}
int MapData::highestDrawOrder() const {
    int result=-1;for(const auto& c:cells)if(c.occupied())result=std::max(result,c.drawOrder);return result;
}
void MapData::setCreatorLayers(std::vector<CreatorLayer> styles){
    if(styles.size()>maxCreatorLayers)throw std::runtime_error("Too many creator layers");
    for(auto s:styles)if(s.mode==WalkMode::Legacy||int(s.mode)>3||s.opacity<1||s.opacity>100)throw std::runtime_error("Invalid creator layer");
    objectLayers=std::move(styles);
}
void MapData::setCreatorLayer(int layer,CreatorLayer style){
    if(layer<0||layer>=int(objectLayers.size())||style.mode==WalkMode::Legacy||int(style.mode)>3||style.opacity<1||style.opacity>100)
        throw std::runtime_error("Invalid creator layer");
    objectLayers[layer]=style;
    for(auto& c:cells)if(c.occupied()&&c.drawOrder==layer)applyCreatorLayer(c,style);
}
int MapData::addCreatorLayer(bool interactive){
    if(objectLayers.size()>=maxCreatorLayers)return -1;
    objectLayers.push_back({WalkMode::Block,true,100,interactive});
    return int(objectLayers.size())-1;
}
bool MapData::deleteCreatorLayer(int layer){
    if(layer<0||layer>=int(objectLayers.size())||objectLayers.size()==1)return false;
    for(auto& c:cells)if(c.occupied()&&c.drawOrder==layer)c.clearObject();
    else if(c.occupied()&&c.drawOrder>layer)--c.drawOrder;
    objectLayers.erase(objectLayers.begin()+layer);
    return true;
}
bool MapData::swapCreatorLayers(int first,int second){
    if(first<0||second<0||first>=int(objectLayers.size())||second>=int(objectLayers.size())||first==second)return false;
    std::swap(objectLayers[first],objectLayers[second]);
    for(auto& c:cells)if(c.occupied()){
        if(c.drawOrder==first)c.drawOrder=second;
        else if(c.drawOrder==second)c.drawOrder=first;
    }
    return true;
}
bool MapData::paintCreatorTile(int x,int y,Terrain terrain,int layer){
    if(layer<0||layer>=int(objectLayers.size()))return false;
    if(objectLayers[layer].interactive)return false;
    Cell c;c.object=tileObject(terrain);c.drawOrder=layer;c.indestructible=true;
    applyCreatorLayer(c,objectLayers[layer]);
    for(int l=0;l<layers();++l){
        int row=y+l*height();const auto& old=at(x,row);
        if(old.occupied()&&old.drawOrder==layer&&isTileObject(old.object)&&old.offsetX==32&&old.offsetY==32&&old.sizePercent==100){
            if(old.object==c.object&&old.rotation==0)return false;
            c=old;c.object=tileObject(terrain);c.rotation=0;applyCreatorLayer(c,objectLayers[layer]);setCell(x,row,c);return true;
        }
    }
    return placeObject(x,y,c)>=0;
}
namespace {
Cell terrainPart(const Cell& source,int order){
    Cell c;c.object=tileObject(source.terrain);c.rotation=source.terrainRotation;c.drawOrder=order;
    c.solid=false;c.walkMode=WalkMode::OnTop;c.indestructible=true;c.prefabId=source.terrainPrefabId;return c;
}
}
void MapData::migratePlacedTerrain(){
    // Old maps stored prefab floors in the base terrain cell. Convert them to
    // independent floor sprites, preserving their group and original underlay.
    bool hasConvertible=false;
    for(int y=0;y<height();++y)for(int x=0;x<width();++x)
        if(at(x,y).terrainPrefabId&&freeObjectRow(x,y)>=0)hasConvertible=true;
    if(!hasConvertible)return;
    for(auto& c:cells)if(c.occupied()&&c.drawOrder<maxDrawOrder)++c.drawOrder;
    for(int y=0;y<height();++y)for(int x=0;x<width();++x){
        auto old=at(x,y);if(!old.terrainPrefabId||freeObjectRow(x,y)<0)continue;
        auto c=terrainPart(old,0);
        old.terrain=old.terrainUnderlay;old.terrainRotation=old.terrainUnderlayRotation;
        old.terrainPrefabId=0;old.prefabTerrain=false;old.terrainUnderlay=Terrain::Grass;old.terrainUnderlayRotation=0;
        setCell(x,y,old);placeObject(x,y,c);
    }
}
void MapData::prepareCreator(){
    if(!objectLayers.empty())return;
    MapData next=*this;
    // Infer distinct layers from old draw orders and movement settings.
    std::map<std::tuple<int,int,bool,int,bool>,int> oldStyles;
    for(const auto& c:next.cells)if(c.occupied())oldStyles.emplace(std::make_tuple(c.drawOrder,int(c.movementMode()),c.seeThrough,c.opacity,c.configuredLoot()),0);
    next.objectLayers.push_back({WalkMode::OnTop,false,100});
    for(auto& [key,layer]:oldStyles){
        if(next.objectLayers.size()>=maxCreatorLayers)throw std::runtime_error("Legacy object has too many distinct layers");
        layer=int(next.objectLayers.size());next.objectLayers.push_back({WalkMode(std::get<1>(key)),std::get<2>(key),std::get<3>(key),std::get<4>(key)});
    }
    for(auto& c:next.cells)if(c.occupied()){
        c.drawOrder=oldStyles.at(std::make_tuple(c.drawOrder,int(c.movementMode()),c.seeThrough,c.opacity,c.configuredLoot()));c.prefabId=0;
    }
    for(int y=0;y<next.height();++y)for(int x=0;x<next.width();++x){
        auto old=next.at(x,y);if(!old.prefabTerrain&&!old.terrainPrefabId&&old.terrain==Terrain::Grass)continue;
        auto c=terrainPart(old,0);c.prefabId=0;
        old.terrain=Terrain::Grass;old.terrainRotation=0;old.prefabTerrain=false;old.terrainPrefabId=0;
        old.terrainUnderlay=Terrain::Grass;old.terrainUnderlayRotation=0;next.setCell(x,y,old);
        if(next.placeObject(x,y,c)<0)throw std::runtime_error("Legacy object exceeds layer capacity");
    }
    if(next.objectLayers.size()==1)next.objectLayers.push_back({WalkMode::Block,true,100});
    if(next.objectLayers.size()==2)next.objectLayers.push_back({WalkMode::Under,true,100});
    if(next.objectLayers.size()==3)next.objectLayers.push_back({WalkMode::Block,true,100,true});
    for(auto& b:next.barrierBlocks)b.prefabId=0;
    next.mergeBarriers();
    *this=std::move(next);
}
void MapData::resize(int width, int height) {
    MapData resized(width,height);
    resized.objectLayers=objectLayers;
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
void MapData::validateDraft() const {
    if(objectLayers.size()>maxCreatorLayers)throw std::runtime_error("Too many creator layers");
    for(auto style:objectLayers)if(style.mode==WalkMode::Legacy||int(style.mode)>3||style.opacity<1||style.opacity>100)
        throw std::runtime_error("Invalid creator layer");

    for(const auto& c:cells){
        if(int(c.terrain)>=int(terrainCatalog.size())||int(c.object)>=int(objectCatalog.size())||c.rotation<0||c.rotation>3||c.offsetX<0||c.offsetX>=tile||c.offsetY<0||c.offsetY>=tile||c.sizePercent<50||c.sizePercent>200||c.team>neutralTeam||(c.team==neutralTeam&&isFunctionalStructure(c.object))) throw std::runtime_error("Invalid map object or owner");
        if(int(c.walkMode)>3||c.lootType<0||c.lootType>3||c.lootAmount<0||c.lootAmount>1000||int(c.lootMode)>2||c.lootMin<0||c.lootMin>c.lootAmount||c.lootRespawn<0||c.lootRespawn>600||(!isLootCrate(c.object)&&(c.lootMin||c.lootRespawn||c.lootMode!=LootMode::Break)))throw std::runtime_error("Invalid object properties");
        if(c.linkGroup<0||c.linkGroup>maxMapSize*maxMapSize||(c.object==Object::None&&c.linkGroup))throw std::runtime_error("Invalid link group");
        if(c.prefabId<0||c.prefabId>maxPrefabId||c.terrainPrefabId<0||c.terrainPrefabId>maxPrefabId)throw std::runtime_error("Invalid prefab ID");
        if(c.unmanned&&!isTank(c.object))throw std::runtime_error("Only tanks can be unmanned");
        if(int(c.terrainUnderlay)>=int(terrainCatalog.size())||c.terrainRotation<0||c.terrainRotation>3||c.terrainUnderlayRotation<0||c.terrainUnderlayRotation>3||c.opacity<1||c.opacity>100||
           (c.occupied()&&(c.drawOrder<0||c.drawOrder>maxDrawOrder)))throw std::runtime_error("Invalid visual layer or terrain underlay");
    }
 }
void MapData::validate() const {
    validateDraft();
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
MapData MapData::combatArena(){
    MapData result(48,32);
    Cell h;h.object=Object::MainBuilding;h.team=0;result.setCell(7,16,h);
    Cell radar;radar.object=Object::RadarStation;radar.team=0;result.setCell(7,9,radar);
    const Object tanks[]={Object::LightTank,Object::MediumTank,Object::HeavyTank,Object::MammothTank,Object::FlamethrowerTank,Object::MicrowaveTank};
    for(int i=0;i<6;++i){Cell c;c.object=tanks[i];c.team=0;c.unmanned=true;result.setCell(13+(i%3)*3,8+(i/3)*4,c);}
    const Object targets[]={Object::RifleSoldier,Object::HeavyTank,Object::LightTank,Object::Hospital,Object::MetalCrate,Object::RedBarrel};
    for(int i=0;i<6;++i){Cell c;c.object=targets[i];c.team=isLootCrate(c.object)||isBarrel(c.object)?neutralTeam:1;c.unmanned=isTank(c.object);result.setCell(26+(i%3)*6,10+(i/3)*10,c);}
    // Separate open and obstructed firing lanes; no modifications to bundled maps.
    result.addBarrier({22*tile,18*tile,16,5*tile});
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


#include "map_data.hpp"
#include "bundled_maps.hpp"
#include "asset_categories.hpp"
#include "map_file.hpp"
#include "world.hpp"
#include "render_queue.hpp"
#include "lan.hpp"
#include "particles.hpp"
#include "tactical_intel.hpp"
#include <algorithm>
#include <iostream>
#include <memory>
#include <filesystem>
#include <fstream>
#include <chrono>
#include <thread>
#include <cmath>
#include <stdexcept>
using namespace Battlefield;

namespace {
using Engine::EventType;
auto eventCount(const World& world,EventType type,int team=-1,int player=-1){
    return std::count_if(world.events().begin(),world.events().end(),[&](const auto& event){
        return event.type==type&&(team<0||int(event.team)==team)&&(player<0||int(event.player)==player);
    });
}
void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
template<class F> void rejected(F fn,const char* message){
    bool failed=false;try{fn();}catch(const std::exception&){failed=true;}require(failed,message);
}
void checkBundledMapSeed(const std::filesystem::path& root){
    namespace fs = std::filesystem;
    const auto source = root / "bundled maps";
    const auto destination = root / "user maps";
    fs::create_directories(source / "nested");
    fs::create_directories(destination);
    std::ofstream(source / "default.json") << "bundled";
    std::ofstream(source / "existing.json") << "default";
    std::ofstream(source / "readme.txt") << "not a map";
    std::ofstream(source / "nested" / "ignored.json") << "nested";
    std::ofstream(destination / "existing.json") << "user edit";
    require(seedBundledMaps(source, destination), "seed bundled maps into writable user directory");
    auto read = [](const fs::path& p) {
        std::ifstream in(p);
        std::string contents;
        std::getline(in, contents);
        return contents;
    };
    require(read(destination / "default.json") == "bundled", "default map copied");
    require(read(destination / "existing.json") == "user edit", "existing map not overwritten");
    require(!fs::exists(destination / "readme.txt") && !fs::exists(destination / "nested"), "only top-level JSON files copied");
    std::ofstream(source / "default.json") << "new bundle";
    std::ofstream(source / "new.json") << "new map";
    require(seedBundledMaps(source, destination), "seed newly bundled maps on later launch");
    require(read(destination / "default.json") == "bundled" && read(destination / "new.json") == "new map", "preserve all existing user files on update");
    require(seedBundledMaps(root / "absent bundle", destination), "missing bundle is harmless");
    require(seedBundledMaps(source, source), "same source and destination is harmless");
    std::ofstream(root / "blocked destination") << "file";
    require(!seedBundledMaps(source, root / "blocked destination"), "invalid destination reported");
    std::cout << "PASS portable bundled maps, preserve user edits, new defaults and safe failure\n";
}
void checkMaps(const std::filesystem::path& root){
    MapData map(8,8), prefab(8,8);
    Cell p{};p.terrain=Terrain::RoadX;p.prefabTerrain=true;prefab.setCell(0,0,p);
    Cell s{};s.terrain=Terrain::Sand;s.terrainRotation=2;map.setCell(2,2,s);
    const int id=map.stampPrefab(prefab,2,2);
    require(id>0,"stamp terrain");
    require(map.movePrefab(id,tile,0),"move terrain prefab");
    require(map.at(2,2).terrain==Terrain::Sand&&map.at(2,2).terrainRotation==2,"restore original terrain");
    map.removePrefab(id);
    require(map.at(3,2).terrain==Terrain::Grass,"restore destination terrain");

    MapData layers(8,8);Cell ob{};ob.object=Object::Sandbag;
    layers.ensureLayers(16);for(int i=1;i<16;++i)layers.setCell(2,2+i*layers.height(),ob);
    const int objectRow=layers.placeObject(2,2,ob);
    require(objectRow==2&&layers.at(2,objectRow).drawOrder==16,"new object uses top draw order even when low storage slot reused");
    require(layers.placeObject(2,2,ob)==-1,"16 object limit");

    MapData composed(24,24);Cell part{};part.object=Object::Sandbag;part.drawOrder=5;part.opacity=60;
    const int row1=composed.placeObject(10,10,part),row2=composed.placeObject(12,10,part);
    const auto copy=composed.copySelection({{10,row1},{12,row2}});
    require(copy.width()==8&&copy.height()==8,"compact multi-selection clipboard");
    const int group=composed.groupObjects({{10,row1},{12,row2}});
    require(group>0&&composed.transformPrefab(group,1,1.f),"rotate whole group");
    auto parts=composed.prefabParts(group);require(parts.objects.size()==2,"group preserves members");
    require(parts.objects[0].first==parts.objects[1].first&&std::abs(parts.objects[0].second-parts.objects[1].second)==2,"relative locations rotate together");
    for(auto [x,y]:parts.objects){const auto& cell=composed.at(x,y);require(cell.rotation==1&&cell.opacity==60&&cell.drawOrder==5,"rotation/layer/opacity");}
    require(composed.transformPrefab(group,0,1.25f),"scale whole group");
    auto scaled=composed.prefabParts(group);
    for(auto [x,y]:scaled.objects)require(composed.at(x,y).sizePercent==125,"scale members");
    require(composed.movePrefab(group,32,32),"move free group");
    auto prefabCopy=composed.copyPrefab(group);
    require(composed.canStampPrefab(prefabCopy,0,0),"non-mutating preview accepted");
    int copied=composed.stampPrefab(prefabCopy,0,0);
    require(copied>0&&copied!=group&&composed.prefabParts(copied).objects.size()==2,"duplicate group");
    require(!composed.canStampPrefab(prefabCopy,23,23),"preview rejects map edge");
    MapData pieces(8,8);pieces.addBarrier({32,32,16,32});
    const int b=pieces.stampPrefab(prefab,2,2);require(b>0,"terrain stamp");
    require(pieces.transformPrefab(b,1,1.f),"rotate tile group");
    auto tileParts=pieces.prefabParts(b).objects;
    require(tileParts.size()==1&&pieces.at(tileParts[0].first,tileParts[0].second).rotation==1,"floor sprite rotates with group");
    require(pieces.transformPrefab(b,0,1.25f),"layered floor can scale as normal object");
    pieces.addBarrier({32,32,16,32,b});pieces.eraseBarrier({32,32,16,32},0);
    require(pieces.barriers().size()==1&&pieces.barriers().front().prefabId==b,"barrier erase respects prefab");

    MapFile files(root);
    files.save("tiles",pieces);
    auto restoredTiles=files.load("tiles");auto tp=restoredTiles.prefabParts(b).objects;
    require(tp.size()==1&&restoredTiles.at(tp[0].first,tp[0].second).rotation==1,"terrain sprite rotation roundtrip");
    files.save("roundtrip",composed);
    auto loaded=files.load("roundtrip");
    require(loaded.prefabParts(group).objects.size()==2,"group roundtrip");
    for(auto [x,y]:loaded.prefabParts(group).objects){const auto& c=loaded.at(x,y);require(c.opacity==60&&c.drawOrder==5&&c.sizePercent==125,"new fields roundtrip");}
    auto invalid=loaded;auto bad=invalid.at(0,0);bad.sizePercent=0;invalid.setCell(0,0,bad);
    rejected([&]{files.save("roundtrip",invalid);},"reject invalid save");
    require(files.load("roundtrip").width()==24,"original map preserved after rejected save");
    // Make a malformed file by editing just one size in a valid JSON.
    MapData tiny(8,8);files.save("invalid_size",tiny);
    const auto file=root/"invalid_size.json";
    std::ifstream in(file);std::string bytes((std::istreambuf_iterator<char>(in)),{});in.close();
    auto pos=bytes.find(",32,32,100,");require(pos!=std::string::npos,"test fixture");
    bytes.replace(pos,11,",32,32,0,");std::ofstream out(file);out<<bytes;out.close();
    rejected([&]{files.load("invalid_size");},"reject malformed scale when reading");
    std::cout<<"PASS map, layers, prefab copy/move/rotate/scale, filtered barriers, v20 save/load and validation\n";
}
void checkLayeredCreator(const std::filesystem::path& root){
    MapData draft(8,8);draft.prepareCreator();
    require(draft.creatorLayers().size()==4&&draft.creatorLayers()[3].interactive,"default floor, solid, overhead and interactive layers");
    require(draft.paintCreatorTile(1,1,Terrain::Sand,0),"paint floor");
    require(draft.paintCreatorTile(1,1,Terrain::RoadX,1),"paint solid over floor");
    require(draft.paintCreatorTile(1,1,Terrain::Grass2,2),"paint roof over solid");
    require(!draft.paintCreatorTile(1,1,Terrain::Grass2,2),"repeat tile not duplicated");
    auto style=draft.creatorLayers()[2];style.seeThrough=false;style.opacity=80;draft.setCreatorLayer(2,style);
    int floorCount=0,solidCount=0,roofCount=0;
    for(int y=1;y<draft.objectRows();y+=draft.height()){
        const auto& c=draft.at(1,y);if(!c.occupied())continue;
        if(c.drawOrder==0){require(c.movementMode()==WalkMode::OnTop&&!c.blocks(),"floor under player");++floorCount;}
        if(c.drawOrder==1){require(c.blocks(),"solid layer blocks");++solidCount;}
        if(c.drawOrder==2){require(c.overhead()&&!c.blocks()&&!c.seeThrough&&c.opacity==80,"roof layer settings apply");++roofCount;}
    }
    require(floorCount==1&&solidCount==1&&roofCount==1,"three actual overlapping parts");
    auto old=draft;draft.setCreatorLayer(1,{WalkMode::Under,true,65});
    require(draft.at(1,1+draft.height()).overhead()&&old.at(1,1+old.height()).blocks(),"layer-wide style and undo copy");
    int extra=draft.addCreatorLayer();require(extra==4,"add empty layer");
    MapFile files(root);files.save("layered",draft);auto saved=files.load("layered");
    require(saved.creatorLayers().size()==5&&saved.creatorLayers()[3].interactive&&saved.creatorLayers()[2].opacity==80&&saved.creatorLayers()[1].mode==WalkMode::Under,"layer styles including empty layer persist");
    require(saved.swapCreatorLayers(1,2)&&saved.creatorLayers()[1].opacity==80&&saved.creatorLayers()[2].opacity==65,"layer reorder keeps shared styles");
    require(saved.swapCreatorLayers(1,2),"restore order");
    saved.resize(16,16);require(saved.creatorLayers().size()==5,"resize retains creator layer metadata");
    require(saved.deleteCreatorLayer(1)&&saved.creatorLayers().size()==4,"delete layer");
    int parts=0;for(int l=0;l<saved.layers();++l)if(saved.at(1,1+l*saved.height()).occupied())++parts;require(parts==2,"delete only chosen layer");

    MapData field(16,16);Cell ground;ground.terrain=Terrain::RoadY;ground.terrainRotation=2;field.setCell(4,4,ground);
    int first=field.stampPrefab(draft,4,4);require(first>0&&field.canStampPrefab(draft,4,4),"second prefab over existing terrain/objects");
    int second=field.stampPrefab(draft,4,4);require(second>0&&second!=first,"stamp exact same anchor");
    auto p1=field.prefabParts(first),p2=field.prefabParts(second);
    require(p1.objects.size()==3&&p2.objects.size()==3,"both instances retain parts");
    require(field.at(4,4).terrain==Terrain::RoadY&&field.at(4,4).terrainRotation==2,"base terrain untouched");
    int top1=-1,low2=maxDrawOrder;for(auto [x,y]:p1.objects)top1=std::max(top1,field.at(x,y).drawOrder);
    for(auto [x,y]:p2.objects)low2=std::min(low2,field.at(x,y).drawOrder);
    require(low2>top1,"second group has top draw order");
    field.removePrefab(second);require(field.prefabParts(first).objects.size()==3,"delete top reveals lower prefab");
    require(field.movePrefab(first,64,0),"move lower prefab");
    require(field.at(4,4).terrain==Terrain::RoadY,"move retains ground");

    MapData legacy(8,8);Cell legacyFloor;legacyFloor.terrain=Terrain::Sand;legacyFloor.prefabTerrain=true;legacyFloor.terrainPrefabId=3;legacyFloor.terrainUnderlay=Terrain::RoadX;legacy.setCell(2,2,legacyFloor);
    legacy.migratePlacedTerrain();require(legacy.at(2,2).terrain==Terrain::RoadX&&legacy.prefabParts(3).objects.size()==1,"legacy placed floor converted");
    legacy.removePrefab(3);require(legacy.at(2,2).terrain==Terrain::RoadX,"legacy floor removal restores base");
    legacyFloor.terrainPrefabId=0;legacy.setCell(2,2,legacyFloor);legacy.prepareCreator();
    require(legacy.at(2,2).terrain==Terrain::Grass&&legacy.at(2,2).occupied(),"old creator floor migrated");
    int legacyA=field.stampPrefab(legacy,4,4),legacyB=field.stampPrefab(legacy,4,4);
    require(legacyA>0&&legacyB>0,"legacy custom object overlap");
    std::cout<<"PASS actual creator layers, shared style, overlap, legacy migration and v20 persistence\n";
}
void checkBarrierLayer(const std::filesystem::path& root){
    MapData map(24,16);
    for(int x=0;x<512;x+=16)if(x<224||x>=288)map.paintBarrierBlock(320+x,512,16,false);
    map.paintBarrierBlock(324,512,16,false); // duplicate grid block ignored
    map.mergeBarriers();
    require(map.barriers().size()==2,"long straight wall merged into two runs with doorway");
    require(map.barriers()[0].w==224&&map.barriers()[1].w==224,"run lengths preserve gap");
    map.paintBarrierBlock(320,512,16,true);map.mergeBarriers();
    require(map.barriers()[0].x==336,"erase removes exactly one block");
    MapFile files(root);files.save("barrier_runs",map);auto loaded=files.load("barrier_runs");
    require(loaded.barriers().size()==2&&loaded.barriers()[0].w==208,"large merged barriers roundtrip");
    MapData scenario=MapData::teamScenario();
    for(auto b:loaded.barriers())scenario.addBarrier(b);
    World w;w.loadMap(scenario);
    require(w.blocked({400,520},2)&&!w.clearShot({400,450},{400,570}),"merged wall blocks movement and rays");
    require(!w.blocked({576,520},2)&&w.clearShot({576,450},{576,570}),"door remains open");
    // Disjoint groups stay independent even when their barriers overlap.
    MapData g(8,8);g.paintBarrierBlock(16,16,16,false,1);g.paintBarrierBlock(16,16,16,false,2);g.mergeBarriers();
    g.removePrefab(2);require(g.barriers().size()==1&&g.barriers()[0].prefabId==1,"barrier ownership preserved");
    std::cout<<"PASS grid barriers, exact union, large rectangle save/load, movement and doorway raycast\n";
}
void checkLayerFade(){
    using Rendering::Layer;
    Rendering::RenderQueue queue;
    std::vector<Layer> drawnLayers;
    for(auto layer:{Layer::Entrances,Layer::Effects,Layer::Canopy,Layer::Units,Layer::Weapons,Layer::Capture})
        queue.add(layer,0,[&drawnLayers,layer]{drawnLayers.push_back(layer);});
    queue.flush();
    require(drawnLayers==std::vector<Layer>{Layer::Capture,Layer::Units,Layer::Weapons,Layer::Effects,Layer::Canopy,Layer::Entrances},
            "capture zone under infantry, weapon effects under roofs and entrance markers");
    World w;MapData map=MapData::teamScenario();w.loadMap(map);auto spawn=w.playerPosition();
    MapData roof(8,8);roof.prepareCreator();roof.paintCreatorTile(0,0,Terrain::Grass2,2);roof.paintCreatorTile(1,0,Terrain::Grass2,2);
    int x=int(spawn.x/tile),y=int(spawn.y/tile);
    int id=map.stampPrefab(roof,x,y);require(id>0,"place roof over player spawn");
    int other=map.stampPrefab(roof,x+3,y);require(other>0,"independent roof");
    w.loadMap(map);
    auto parts=map.prefabParts(id);int order=map.at(parts.objects[0].first,parts.objects[0].second).drawOrder;
    auto faded=w.fadedPrefabLayers(w.team());
    require(faded.count({id,order})==1,"whole friendly overhead layer fades");
    for(auto entry:faded)require(entry.first!=other,"other prefab does not fade");
    require(w.concealed(w.playerPosition()),"existing walk-under concealment reused");
    std::cout<<"PASS whole-layer friendly-unit fade and independent prefab instances\n";
}
void checkSightMask(){
    MapData map(24,24);Cell hq;hq.object=Object::MainBuilding;hq.team=0;map.setCell(16,16,hq);
    Cell wall;wall.object=tileObject(Terrain::Grass2);wall.walkMode=WalkMode::Block;
    wall.offsetX=51;wall.offsetY=19;wall.sizePercent=150;
    // A one-texel wall with a doorway left of centre, rotated with the sprite.
    std::vector<unsigned char> alpha(8*8);
    for(int x=0;x<8;++x)if(x<2||x>=4)alpha[2*8+x]=255;
    auto mask=std::make_shared<Physics::SpriteMask>();mask->build(8,8,alpha);
    Physics::MaskCatalog masks;masks.objects.at(int(wall.object))=mask;
    World w(masks);
    for(int turn=0;turn<4;++turn){
        wall.rotation=turn;map.setCell(5,5,wall);w.loadMap(map);
        const auto centre=map.position(5,5,wall);
        auto point=[&](Vec p){
            for(int i=0;i<turn;++i)p={-p.y,p.x};
            return Vec{centre.x+p.x,centre.y+p.y};
        };
        for(float x:{-12.f,38.f}){
            const auto from=point({x,-64}),to=point({x,64});
            require(w.sight().clear(from,to)==(x<0)&&w.clearShot(from,to)==(x<0),
                    "scaled, offset and rotated doorway mask matches physical fire");
        }
    }
}
void checkIndoorSight(){
    World w;MapData map(24,24);
    Cell hq;hq.object=Object::MainBuilding;hq.team=0;map.setCell(12,12,hq);
    auto deploy=[&](){
        w.loadMap(map);w.setInitialResources(Economy::sandboxStock);
        require(!w.deployPlayer(1,Object::ShotgunSoldier),"deploy sight observer");
    };
    auto place=[&](Cell c,int px,int py){
        c.offsetX=px%tile;c.offsetY=py%tile;
        const int row=map.placeObject(px/tile,py/tile,c);
        require(row>=0,"place sight fixture");return row;
    };
    deploy();
    const auto spawn=w.playerPosition();
    const int x=int(spawn.x),y=int(spawn.y);
    const Vec open{float(x),float(y-128)},hidden{float(x+128),float(y-128)};
    // A 40 px door in a 2 px wall, with a walkable floor and a fading roof.
    map.addBarrier({0,y-64,x-20,2});
    map.addBarrier({x+20,y-64,map.width()*tile-x-20,2});
    Cell floor;floor.object=tileObject(Terrain::Grass2);floor.walkMode=WalkMode::OnTop;floor.solid=false;
    place(floor,x,y-64);
    Cell roof;roof.object=Object(roofObjectStart);roof.walkMode=WalkMode::Under;roof.solid=false;roof.seeThrough=true;
    place(roof,x,y-128);place(roof,x+128,y-128);
    Cell soldier;soldier.object=Object::RifleSoldier;soldier.team=1;place(soldier,x,y-128);
    soldier.team=neutralTeam;place(soldier,x+192,y-128);
    Cell crate;crate.object=Object::WoodCrate;crate.walkMode=WalkMode::OnTop;crate.solid=false;
    // This tile's centre is visible through the door, but the offset crate is not.
    const int cx=(x+84)/tile,cy=place(crate,x+84,y-204);
    deploy();
    require(w.concealed(open)&&w.concealed(hidden)&&w.clearShot(spawn,open)&&!w.clearShot(spawn,hidden),
            "roof covers both positions, only the door admits shots");
    require(w.sight().clear(spawn,open)&&!w.sight().clear(spawn,hidden),"thin wall casts a shadow beside the door");
    UI::TacticalIntel intel;intel.update(w);
    auto opacity=[&](Vec p){
        constexpr int step=UI::TacticalIntel::fogSpacing;
        return intel.fogAlpha().at(int(p.y/step)*intel.fogWidth()+int(p.x/step));
    };
    // Change only the observations between snapshots. No simulation steps until reload.
    auto soldierFor=[&](unsigned team)->CombatUnit&{
        for(auto& u:w.units())if(u.team==team&&u.type==Object::RifleSoldier)return const_cast<CombatUnit&>(u);
        throw std::runtime_error("missing sight test soldier");
    };
    auto& foe=soldierFor(1);auto& scout=soldierFor(neutralTeam);
    require(intel.detects(foe)&&opacity(open)==0&&!intel.sees(hidden)&&opacity(hidden)==255,"doorway fog matches detection");
    foe.camouflaged=true;require(!intel.detects(foe),"door does not cancel camouflage");foe.camouflaged=false;
    CommanderAI bot;
    require(bot.decide(w,1,5,1).input.fire,"bot fires through an open doorway");
    foe.pos=hidden;intel.update(w);
    require(!intel.detects(foe)&&!bot.decide(w,1,5,2).input.fire,"loss of sight stops fire before the next plan");
    intel.cycleFog();
    require(opacity(hidden)<255&&!intel.detects(foe),"explored map mode keeps enemies hidden");
    intel.cycleFog();intel.update(w);
    require(intel.detects(foe)&&!intel.actuallySees(hidden),"debug reveal bypasses display only");
    intel.setFogEnabled(true);
    require(opacity(hidden)==255&&intel.sees(map.position(cx,cy,Cell{}))&&intel.remembered(cx,cy).object==Object::None,
            "debug reveal and a partly visible tile do not expose hidden objects");
    scout.team=0;foe.camouflaged=true;intel.update(w);
    require(intel.detects(foe)&&opacity(hidden)==0&&intel.remembered(cx,cy).object==Object::WoodCrate,
            "nearby ally shares detection and object memory");
    scout.team=neutralTeam;foe.health=0;
    const_cast<Cell&>(w.at(cx,cy)).clearObject();intel.update(w);
    require(!intel.sees(hidden)&&opacity(hidden)>0&&opacity(hidden)<255&&!intel.rememberedWrecks().count(foe.id)&&
            intel.remembered(cx,cy).object==Object::WoodCrate,"old intelligence hides unseen wrecks and object changes");
    scout.team=0;intel.update(w);
    require(intel.rememberedWrecks().count(foe.id)&&intel.remembered(cx,cy).object==Object::None,
            "renewed sight updates wrecks and object memory");

    // Same tile as the floor above, now a destructible solid wall.
    map=MapData(24,24);map.setCell(12,12,hq);
    Cell wall=floor;wall.walkMode=WalkMode::Block;wall.solid=true;
    const int wx=x/tile,wy=place(wall,x,y-96);
    Cell station;station.object=Object::RadarStation;station.team=1;
    const int sy=place(station,x,y-320),site=sy*map.width()+wx;
    const Vec behind{float(x),float(y-180)},radar{float(x),float(y-320)};
    deploy();intel.reset();intel.update(w);
    require(!intel.sees(behind)&&opacity(behind)==255&&!intel.seesSite(radar,site),
            "solid tile hides the ground and building behind it");
    const auto before=intel.fogRevision();intel.update(w);
    require(intel.fogRevision()==before,"unchanged sight reuses fog");
    for(int i=0;i<95;++i)w.step({0,0,0,true},1.f/60.f);
    intel.update(w);
    require(w.at(wx,wy).object==Object::None&&intel.sees(behind)&&opacity(behind)==0&&intel.fogRevision()>before,
            "destroying cover reveals the room without observer movement");
    require(intel.seesSite(radar,site)&&!intel.sees(radar)&&intel.remembered(wx,sy).object==Object::RadarStation,
            "a building is visible without revealing units inside its footprint");
    // Two distant observers, then remove one without touching the map.
    // Upload the abandoned region once and leave only dim terrain behind.
    MapData field(32,32);
    std::vector<CombatUnit> scouts{{Object::RifleSoldier,{200,200},0},{Object::RifleSoldier,{1800,1800},0}};
    for(auto& u:scouts)u.health=100;
    intel.update(field,scouts,0,0);
    const auto old=scouts.back().pos;
    require(opacity(old)==0,"distant scout reveals its surroundings");
    scouts.pop_back();
    intel.update(field,scouts,0,0);
    require(intel.fogChanges().size()==2&&opacity(old)==160&&!intel.sees(old)&&opacity({200,200})==0,
            "separate fog updates clear lost sight, keep exploration and preserve the other scout");
    intel.update(MapData(8,8),{},1,0);
    require(opacity({200,200})==255&&!intel.sees({200,200}),"resizing and switching teams resets fog memory");
    std::cout<<"PASS rotated masks, doorway sight, thin walls, team scouting, camouflage, fog memory, AI and destroyed cover\n";
}
void checkExistingMaps(){
    unsigned count=0;
    for(const auto& folder:{"maps/custom","maps/objects"}){
        MapFile files(folder);
        for(const auto& name:files.list()){auto map=files.load(name);map.validateDraft();++count;std::cout<<"PASS legacy "<<folder<<"/"<<name<<"\n";
            if(std::string(folder)=="maps/objects"){
                map.prepareCreator();MapData field(128,128);
                int first=field.stampPrefab(map,1,1),second=field.stampPrefab(map,1,1);
                require(first>0&&second>0,"real existing custom object can overlap itself");
                require(!field.prefabParts(first).empty()&&!field.prefabParts(second).empty(),"both real prefab instances retained");
                std::cout<<"PASS existing custom object overlap "<<name<<"\n";
            }}
    }
    std::cout<<"Legacy map files tested: "<<count<<"\n";
}
void checkWorld(){
    World w;const auto initial=w.controlled().id;
    MapData blocked(8,8);Cell h{};h.object=Object::MainBuilding;h.team=0;blocked.setCell(2,2,h);h.team=1;blocked.setCell(5,5,h);
    for(int y=0;y<512;y+=128)for(int x=0;x<512;x+=128)blocked.addBarrier({x,y,128,128});
    blocked.validateMatch();
    rejected([&]{w.loadMatch(blocked,1);},"blocked HQ must reject");
    require(w.playerCount()==1&&w.controlled().id==initial,"failed playtest preserves old world");
    MapData shooting(24,24);h.team=0;shooting.setCell(12,12,h);w.loadMap(shooting);
    auto start=w.playerPosition();int wx=int(start.x+120),wy=int(start.y),x=wx/64,y=wy/64;
    Cell barrel{};barrel.object=Object::RedBarrel;barrel.offsetX=wx%64;barrel.offsetY=wy%64;barrel.rotation=1;barrel.sizePercent=150;barrel.opacity=80;barrel.drawOrder=4;
    Vehicles::Input input{};input.aim=90;input.fire=true;
    for(Object type:{Object::RedBarrel,Object::GreenBarrel,Object::BlackBarrel,Object::RustBarrel}){
        barrel.object=type;shooting.setCell(x,y,barrel);w.loadMap(shooting);
        for(int i=0;i<180;++i)w.step(input,1.f/60.f);
        require(w.at(x,y).object==Object::None,"barrel is gone, no destroyed sprite");
        require(!w.salvage().empty(),"barrel salvage preserved");
        require(std::any_of(w.events().begin(),w.events().end(),[&](const auto& e){return e.type==Engine::EventType::BarrelDestroyed&&e.variant>>2==unsigned(type)&&e.heading==90&&e.scale==1.5f;}),"barrel event retains color and transform");
    }
    // Link the target barrel to the opposing team's only HQ for a short match.
    h.team=1;h.linkGroup=barrel.linkGroup=1;
    shooting.setCell(20,20,h);shooting.setCell(x,y,barrel);w.loadMatch(shooting);
    for(int i=0;i<180;++i)w.step(input,1.f/60.f);
    require(eventCount(w,EventType::HQDestroyed,1)==1&&eventCount(w,EventType::TeamEliminated,1)==1,"one HQ loss and elimination for team 1");
    require(eventCount(w,EventType::MatchEnded)==1&&eventCount(w,EventType::MatchEnded,0)==1,"single result with team 0 as winner");
    MapData barriers=MapData::teamScenario();barriers.addBarrier({512,512,128,128});w.loadMap(barriers);
    require(w.blocked({550,550},5)&&!w.clearShot({400,550},{700,550})&&w.clearShot({400,700},{700,700}),"indexed barriers preserve collision and ray tests");
    std::cout<<"PASS failed spawn rollback, barrel destruction transforms, indexed movement/projectile barriers\n";
}
void checkLoot(const std::filesystem::path& root){
    require(terrainCatalog.size()==609&&objectCatalog.size()==679,"all 45 roof IDs appended");
    for(int i=0;i<roofTileCount;++i){
        auto t=Terrain(roofTerrainStart+i);auto o=tileObject(t);
        require(int(o)==roofObjectStart+i&&terrainCategory(int(t))==AssetCategory::Roofs&&objectCategory(int(o))==AssetCategory::Roofs,"stable roof ID aliases");
        require(std::string(terrainCatalog[int(t)].sprite)==objectCatalog[int(o)].sprite,"roof sprite alias");
        require(std::filesystem::exists(std::string("assets/RoofTiles/")+terrainCatalog[int(t)].sprite+".png"),"roof asset included");
    }
    require(terrainCategory(shooterTerrainStart)==AssetCategory::Nature&&objectCategory(int(Object::WoodCrate))==AssetCategory::Loot,"asset categories");
    MapData draft(8,8);draft.prepareCreator();
    require(draft.paintCreatorTile(1,1,Terrain(roofTerrainStart),2),"roof tile painting");
    require(!draft.paintCreatorTile(1,1,Terrain::Grass,3),"interactive layer rejects painting");
    Cell crate;crate.object=Object::WoodCrate;crate.walkMode=WalkMode::OnTop;crate.solid=false;crate.lootAmount=30;crate.lootMin=10;crate.lootType=2;crate.lootRespawn=1;crate.lootMode=LootMode::Both;crate.drawOrder=3;
    applyCreatorLayer(crate,draft.creatorLayers()[3]);
    require(!crate.blocks()&&crate.canOpenLoot()&&crate.canBreakLoot(),"interactive layer keeps independent collision");
    draft.placeObject(1,1,crate);
    MapFile files(root);files.save("loot",draft);auto saved=files.load("loot");
    // v19 has the same field layout, but must reject the new marker ID.
    std::ifstream v20(root/"loot.json");
    std::string v19((std::istreambuf_iterator<char>(v20)),{});
    const auto versionOffset=v19.find("\"version\": 20");
    require(versionOffset!=std::string::npos,"map writer uses version 20");
    v19.replace(versionOffset,13,"\"version\": 19");
    {std::ofstream old(root/"loot_v19.json");old<<v19;}
    auto old=files.load("loot_v19");
    require(old.at(1,1+old.height()).lootMin==10,"version 19 loot map remains readable");
    auto restored=saved.at(1,1+saved.height());require(restored.lootMode==LootMode::Both&&restored.lootMin==10&&restored.lootRespawn==1&&restored.lootType==2&&saved.creatorLayers()[3].interactive,"loot serialization");
    MapData instance(16,16);int prefabId=instance.stampPrefab(saved,2,2);require(prefabId>0,"stamp roof and loot prefab");
    bool foundCrate=false;for(auto [a,b]:instance.prefabParts(prefabId).objects){const auto& c=instance.at(a,b);if(isLootCrate(c.object)){foundCrate=true;require(c.lootMin==10&&c.lootMode==LootMode::Both&&!c.blocks(),"loot configuration survives prefab stamp");}}require(foundCrate,"stamped loot component");
    MapData field(24,24);Cell h;h.object=Object::MainBuilding;h.team=0;field.setCell(12,12,h);
    World w;w.loadMap(field);auto p=w.playerPosition();
    int wx=int(p.x+38),wy=int(p.y),x=wx/tile,y=wy/tile;
    crate.offsetX=wx%tile;crate.offsetY=wy%tile;crate.drawOrder=4;field.placeObject(x,y,crate);
    w.loadMap(field);
    auto initial=w.resources(w.team(),Economy::ResourceType::Electronics);
    require(w.nearbyLoot(),"nearby openable crate");
    require(!w.blocked({float(wx),float(wy)},3,w.controlled().id),"non-solid crate does not block movement");
    require(std::string(w.interact())=="Loot collected","interact opens loot");
    int gain=w.resources(w.team(),Economy::ResourceType::Electronics)-initial;
    require(gain>=10&&gain<=30&&w.at(x,y).object==Object::None&&w.at(x,y).lootRemaining>0,"bounded resource roll and invisible respawning crate");
    require(!w.nearbyLoot(),"no duplicate loot");
    require(std::any_of(w.events().begin(),w.events().end(),[](const auto& e){return e.type==Engine::EventType::CrateOpened;}),"opening emits lid event");
    for(int i=0;i<65;++i)w.step({},1.f/60.f);
    require(w.at(x,y).object==Object::WoodCrate&&w.at(x,y).lootCycle==1&&w.nearbyLoot(),"respawn restores configuration");
    // Interact cannot reach through a wall.
    auto blocked=field;blocked.addBarrier({int(p.x+18),int(p.y-30),4,60});w.loadMap(blocked);require(!w.nearbyLoot(),"wall blocks loot interaction");
    // Non-solid crates can be shot, while open-only crates do not take projectile damage.
    MapData shooting(24,24);shooting.setCell(12,12,h);w.loadMap(shooting);p=w.playerPosition();
    wx=int(p.x+120);wy=int(p.y);x=wx/tile;y=wy/tile;
    crate.offsetX=wx%tile;crate.offsetY=wy%tile;crate.lootRespawn=0;crate.lootMin=0;crate.lootMode=LootMode::Open;
    shooting.setCell(x,y,crate);w.loadMap(shooting);
    Vehicles::Input input{};input.aim=90;input.fire=true;
    for(int i=0;i<180;++i)w.step(input,1.f/60.f);
    require(w.at(x,y).object==Object::WoodCrate,"open-only crate is not destroyed");
    crate.lootMode=LootMode::Both;shooting.setCell(x,y,crate);w.loadMap(shooting);
    for(int i=0;i<180;++i)w.step(input,1.f/60.f);
    require(w.at(x,y).object==Object::None&&!w.salvage().empty(),"non-solid crate shooting drops salvage");
    require(std::any_of(w.events().begin(),w.events().end(),[](const auto& e){return e.type==Engine::EventType::CrateDestroyed;}),"shooting emits fragments");
    crate=Cell{};crate.object=Object::MetalCrate;crate.offsetX=wx%tile;crate.offsetY=wy%tile;
    shooting.setCell(x,y,crate);w.loadMap(shooting);
    for(int i=0;i<240;++i)w.step(input,1.f/60.f);
    require(w.at(x,y).object==Object::None&&!w.salvage().empty(),"legacy metal crate vanishes and drops loot");
    require(std::any_of(w.events().begin(),w.events().end(),[](const auto& e){return e.type==Engine::EventType::CrateDestroyed&&(e.variant&1u);}),"metal crate event");
    std::cout<<"PASS 45 roof assets, categories, independent loot layer, save/load, interact, random roll, respawn, wall cover and shooting\n";
}
void checkExplosiveLoot(){
    MapData field(24,24);Cell h;h.object=Object::MainBuilding;h.team=0;field.setCell(12,12,h);
    World w;w.loadMap(field);const auto p=w.playerPosition();
    const int wx=int(p.x+120),wy=int(p.y),x=wx/tile,y=wy/tile;
    Cell crate;crate.object=Object::MetalCrate;crate.walkMode=WalkMode::OnTop;crate.solid=false;
    crate.lootAmount=30;crate.lootType=2;crate.lootMode=LootMode::Both;crate.canExplode=true;crate.lootRespawn=1;
    crate.offsetX=wx%tile;crate.offsetY=wy%tile;
    field.setCell(x,y,crate);w.loadMap(field);
    const int before=w.resources(0,Economy::ResourceType::Electronics);
    Vehicles::Input input{};input.aim=90;input.fire=true;
    for(int i=0;i<360&&w.at(x,y).object!=Object::None;++i)w.step(input,1.f/60.f);
    require(w.at(x,y).object==Object::None&&w.at(x,y).lootRemaining>0,"explosive crate destroyed and respawn scheduled");
    require(w.salvage().empty()&&w.resources(0,Economy::ResourceType::Electronics)==before,"explosive crate contents completely lost");
    require(eventCount(w,EventType::SalvageCollected)==0,"exploding loot gives no collection cue");
    require(std::any_of(w.events().begin(),w.events().end(),[](const auto& e){return e.type==Engine::EventType::CrateDestroyed&&(e.variant&2u);}),"explosion event emitted");
    for(int i=0;i<65;++i)w.step({},1.f/60.f);
    require(w.at(x,y).object==Object::MetalCrate&&w.at(x,y).lootCycle==1&&w.at(x,y).canExplode,"explosive crate respawns with settings");

    // The very same configuration is safe and pays out when opened normally.
    field.setCell(x,y,Cell{});
    const int nearX=int(p.x+38),nearY=int(p.y);
    crate.offsetX=nearX%tile;crate.offsetY=nearY%tile;
    field.setCell(nearX/tile,nearY/tile,crate);w.loadMap(field);
    const int stock=w.resources(0,Economy::ResourceType::Electronics);
    require(w.nearbyLoot()&&std::string(w.interact())=="Loot collected","explosive crate safely opened");
    require(w.resources(0,Economy::ResourceType::Electronics)==stock+30&&w.salvage().empty(),"safe opening pays full resource amount");
    require(eventCount(w,EventType::CrateOpened,0,1)==1&&eventCount(w,EventType::SalvageCollected,0,1)==1,"opener gets one lid and one collection cue");
    require(std::none_of(w.events().begin(),w.events().end(),[](const auto& e){return e.type==Engine::EventType::CrateDestroyed;}),"no explosion from opening");

    // Legacy explosive crates must not emit their generic credits/metal.
    field.setCell(nearX/tile,nearY/tile,Cell{});
    Cell legacy;legacy.object=Object::WoodCrate;legacy.canExplode=true;legacy.offsetX=wx%tile;legacy.offsetY=wy%tile;
    field.setCell(x,y,legacy);w.loadMap(field);
    for(int i=0;i<180&&w.at(x,y).object!=Object::None;++i)w.step(input,1.f/60.f);
    require(w.at(x,y).object==Object::None&&w.salvage().empty(),"legacy explosive crate also loses contents");
    std::cout<<"PASS explosive loot lost, safe opening payout and configured respawn\n";
}
void checkWeaponFeedback(){
    World w;
    const auto map=MapData::teamScenario();
    // Fire real magazines to exhaustion. Reloading and firing the very last
    // round must not trigger the personal warning for an empty weapon.
    for(const auto vehicle:{Object::None,Object::LightTank}){
        w.loadMap(map);w.setInitialResources(Economy::sandboxStock);
        require(!w.deployPlayer(1,Object::PistolSoldier,vehicle),"deploy finite weapon");
        for(int i=0;i<2400&&!w.playerAmmo().empty();++i)w.step({0,0,0,true},1.f/60.f);
        require(w.playerAmmo().empty()&&eventCount(w,EventType::WeaponReloaded)>0,"magazines reloaded and exhausted");
        require(!eventCount(w,EventType::OutOfAmmo),"no empty warning during reload or on last shot");
        const auto shots=w.shotCount();
        for(int i=0;i<60;++i)w.step({},1.f/60.f);
        require(!eventCount(w,EventType::OutOfAmmo),"empty weapon stays silent until trigger pressed");
        for(int i=0;i<120;++i)w.step({0,0,0,true},1.f/60.f);
        require(w.shotCount()==shots&&eventCount(w,EventType::OutOfAmmo)==1&&
                eventCount(w,EventType::OutOfAmmo,-1,1)==1,"one warning for the shooter while holding an empty weapon");
        w.command(1,Action::Reload);
        w.step({0,0,0,true},1.f/60.f);
        require(w.shotCount()==shots+1&&eventCount(w,EventType::HQResupplied)==1,"finite weapon resupply still works");
    }
    std::cout<<"PASS personal out-of-ammo warning for infantry and vehicle, no warnings on reload\n";
}
void checkMicrowave(){
    World w;w.loadMap(MapData::teamScenario());w.setInitialResources(Economy::sandboxStock);
    require(!w.deployPlayer(1,Object::PistolSoldier,Object::MicrowaveTank),"deploy microwave tank");
    const auto tank=w.controlled().id;
    const auto& beam=w.controlled().microwave;
    require(w.mainTankAmmo().unlimited()&&w.mainTankAmmo().capacity()==0&&beam.heat==0&&!beam.overheated,"unlimited microwave starts cold without a magazine");
    auto fire=[&](int ticks){for(int i=0;i<ticks;++i)w.step({0,0,0,true},1.f/60.f);};
    fire(120);
    const float warm=beam.heat;
    for(int i=0;i<60;++i)w.step({},1.f/60.f);
    require(beam.heat<warm&&!beam.overheated,"releasing the trigger prevents heat buildup");
    for(int i=0;i<240;++i)w.step({},1.f/60.f);
    require(beam.heat==0&&!eventCount(w,EventType::WeaponReady),"normal idle cooling ends silently");
    fire(180);
    require(!beam.overheated&&beam.heat>.4f&&beam.heat<.6f,"about half heat after three seconds");
    fire(179);
    require(!beam.overheated&&eventCount(w,EventType::HeatCritical,-1,1)==1,"one warning before reaching full heat");
    fire(1);
    require(beam.overheated&&beam.heat==1.f&&beam.secondsToReady()==4.f&&
            eventCount(w,EventType::Overheated,-1,1)==1,"personal overheat alert after six seconds");
    const auto shots=w.shotCount();
    const int credits=w.resources(0);
    w.command(1,Action::Reload);
    require(w.resources(0)==credits&&beam.heat==1.f&&beam.overheated,"HQ reload cannot reset heat or charge credits");
    fire(239);
    require(w.projectiles().empty(),"overheated emitter stops generating beams");
    require(eventCount(w,EventType::Overheated)==1,"no repeated overheat warning while holding fire");
    require(beam.overheated&&beam.heat>0&&beam.heat<.01f&&w.shotCount()==shots,"lock holds through the last cooling tick");
    fire(1);
    require(!beam.overheated&&beam.heat==0&&eventCount(w,EventType::WeaponReady,-1,1)==1,"fully cool and ready after four seconds");
    fire(1);
    require(w.shotCount()==shots+1,"beam resumes only after full cooling");
    fire(359);
    require(beam.overheated,"beam can overheat again");
    const auto beforeExit=w.shotCount();
    w.interact();
    require(!w.inTank(),"leave overheated tank");
    for(int i=0;i<60;++i)w.step({},1.f/60.f);
    w.interact();
    require(w.inTank()&&w.controlled().id==tank&&beam.overheated&&beam.heat>.6f&&beam.heat<.9f,"tank cools while parked, re-entry does not reset lock");
    fire(60);
    require(beam.overheated&&w.shotCount()==beforeExit,"re-entered tank still locked");
    // Run past the former limit of 40 charges plus 120 in reserve.
    fire(2400);
    require(w.shotCount()>160&&!w.mainTankAmmo().empty()&&!w.mainTankAmmo().reloading()&&
            !eventCount(w,EventType::WeaponReloaded)&&!eventCount(w,EventType::OutOfAmmo)&&
            !eventCount(w,EventType::HQResupplied),"microwave cycles without ammo, reload or HQ resupply");
    std::cout<<"PASS microwave heat, full cooldown, parked tank, driver alerts and unlimited firing\n";
}
void checkMovingBeams(){
    constexpr float dt=1.f/60.f;
    World w;MapData map(48,48);
    Cell hq;hq.object=Object::MainBuilding;hq.team=0;map.setCell(24,24,hq);
    for(auto type:{Object::MicrowaveTank,Object::FlamethrowerTank}){
        auto deploy=[&](const MapData& field){
            w.loadMap(field);w.setInitialResources(Economy::sandboxStock);
            require(!w.deployPlayer(1,Object::PistolSoldier,type),"deploy beam tank");
            for(int i=0;i<36;++i)w.step({0,0,90,false},dt);
        };
        deploy(map);
        const auto start=w.playerPosition();
        const auto layout=Vehicles::turretLayout(tankTypeFor(type));
        const auto& spec=unitSpec(type);
        const bool microwave=type==Object::MicrowaveTank;
        const unsigned pulses=microwave?10:13; // 100 fixed steps at the existing fire rates
        for(int i=0;i<100;++i){
            // Drive across the line of fire while swivelling both hull and turret.
            w.step({.6f,.17f,90.f-35.f*std::sin(i*.1f),true},dt);
            require(w.projectiles().size()==1,"one connected stream per firing tank");
            const auto& shot=w.projectiles().front();
            const auto& tank=w.controlled();
            const auto muzzle=Vehicles::muzzlePosition(w.playerAimOrigin(),tank.aim,tank.size,layout);
            require(shot.source==tank.id&&shot.type==spec.projectile&&Weapons::beamTail(shot)==0,
                    "beam starts at the emitter throughout continuous fire");
            require(std::hypot(shot.beamStart.x-muzzle.x,shot.beamStart.y-muzzle.y)<.01f&&
                    std::abs(std::remainder(shot.heading-tank.aim,360.f))<.01f,"beam follows the current muzzle and aim");
            const float front=std::min(spec.range,(i+1)*dt*spec.shotSpeed);
            for(const auto& ray:shot.rays)
                require(std::abs(ray.length-front)<.05f,"moving stream advances continuously without range resets");
        }
        require(w.playerPosition().y<start.y-100&&w.shotCount()==pulses,"moving stream retains firing cadence");
        if(!microwave)require(w.mainTankAmmo().loaded()==37,"flame spends one charge per pulse");
        for(int i=0;i<60;++i)w.step({},dt);
        require(w.projectiles().empty(),"released beam clears after the tail passes");

        // Drive past a short wall. Previously clear rays must stop immediately
        // on reaching cover, then extend again when the tank clears the wall.
        auto covered=map;
        const int wallX=int(start.x+140);
        covered.addBarrier({wallX,int(start.y-190),4,116});
        deploy(covered);
        for(int i=1;i<=180;++i){
            w.step({.6f,0,90,true},dt);
            require(w.projectiles().size()==1,"continuous stream beside cover");
            const auto& shot=w.projectiles().front();
            const auto& mid=shot.rays[Weapons::beamRays/2];
            const float tip=shot.beamStart.x+mid.length;
            if(i==32||i==180)require(tip>wallX+30,"open lane before and after cover");
            if(i>=70&&i<=90)require(mid.stopped&&std::abs(tip-wallX)<.05f,"moving stream stops at wall");
        }

        // All nine lanes overlap this stationary tank. Each original pulse
        // must damage it only once, including pulses in flight at release.
        auto target=map;Cell enemy;enemy.object=Object::HeavyTank;enemy.team=1;enemy.unmanned=true;
        const int x=int(start.x+138),y=int(start.y);
        enemy.offsetX=x%tile;enemy.offsetY=y%tile;target.setCell(x/tile,y/tile,enemy);
        deploy(target);
        for(int i=0;i<160;++i)w.step({0,0,90,i<100},dt);
        const unsigned damage=microwave?16:3; // Original falloff and armour at this distance
        require(w.shotCount()==pulses&&w.playerState(1).stats.damage==pulses*damage,"one damage tick per pulse");
    }
    // The released tail must not keep damaging a driver who has left the beam.
    hq.team=1;map.setCell(30,24,hq);
    w.startLanMatch(map,{0,1},1);w.setInitialResources(Economy::sandboxStock);
    require(!w.deployPlayer(1,Object::PistolSoldier,Object::MicrowaveTank)&&
            !w.deployPlayer(2,Object::PistolSoldier,Object::LightTank),"deploy shooter and moving target");
    const auto& target=w.entity(w.playerState(2).vehicle);
    for(int i=0;i<36;++i)w.stepPlayers({{1,{0,0,90,false}}},dt);
    for(int i=0;i<40;++i)w.stepPlayers({{1,{0,0,90,true}}},dt);
    for(int i=0;i<10;++i)w.stepPlayers({{2,{1,0,0,false}}},dt);
    const int health=target.health;
    require(health<unitSpec(target.type).health&&!w.projectiles().empty(),"released tail crossed the target");
    for(int i=0;i<40;++i)w.stepPlayers({{2,{1,0,0,false}}},dt);
    require(target.pos.y<w.playerPosition().y-90.f&&target.health==health,"detached tail does not hit a departed target");
    std::cout<<"PASS moving microwave and flame streams, wall clipping, ammo and damage cadence\n";
}
void checkWeaponOrigins(){
    constexpr float dt=1.f/60.f;
    auto near=[](Vec a,Vec b){return std::hypot(a.x-b.x,a.y-b.y)<.01f;};
    MapData field(32,32);Cell h;h.object=Object::MainBuilding;h.team=0;field.setCell(12,12,h);
    World w;
    auto deploy=[&](Object role){
        w.loadMap(field);w.setInitialResources(Economy::sandboxStock);
        require(!w.deployPlayer(1,role),"deploy for muzzle test");
    };
    // At 90 degrees the source texture faces right. Values measured from
    // the opaque weapon tips, independent of the simulation's transform.
    struct Tip { Object role; float forward,side; };
    for(auto tip:{Tip{Object::PistolSoldier,17.17f,5.5f},Tip{Object::ShotgunSoldier,15.62f,4.75f},
                  Tip{Object::RifleSoldier,15.62f,4.75f},Tip{Object::BazookaSoldier,15.f,6.25f},
                  Tip{Object::PhantomSoldier,17.17f,4.75f}}){
        deploy(tip.role);
        w.step({0,0,90,true},dt);
        const auto pos=w.playerPosition();
        const Vec muzzle{pos.x+tip.forward,pos.y+tip.side};
        require(std::any_of(w.events().begin(),w.events().end(),[&](const auto& e){
            return e.type==EventType::WeaponFired&&!e.variant&&near(e.position,muzzle);
        }),"muzzle flash at the weapon tip");
        require(int(w.projectiles().size())==unitSpec(tip.role).pellets,"all pellets released");
        for(const auto& shot:w.projectiles()){
            const auto dir=AnnihilationProtocol::forward(shot.heading);
            require(near({shot.pos.x-dir.x*dt*shot.speed,shot.pos.y-dir.y*dt*shot.speed},muzzle),
                    "all pellets start at the flash");
        }
    }
    // The Mammoth's mirrored barrel sprites are slightly asymmetric. From
    // the turret centre each tip sits 9 - 4 * .62 px to the left or right.
    w.loadMap(field);w.setInitialResources(Economy::sandboxStock);
    require(!w.deployPlayer(1,Object::PistolSoldier,Object::MammothTank),"deploy twin barrels");
    const auto center=w.playerAimOrigin();
    for(int i=0;i<45;++i)w.step({0,0,0,true},dt);
    int fired=0;
    for(const auto& e:w.events())if(e.type==EventType::WeaponFired){
        const Vec expected{center.x+(fired==0?-6.52f:6.52f),center.y-72.f*.8f*.62f};
        require(!e.variant&&near(e.position,expected),"Mammoth flash at mirrored barrel tip");
        ++fired;
    }
    require(fired==2,"both Mammoth barrels fired");

    deploy(Object::ShotgunSoldier);
    w.command(1,Action::SecondaryTurret);
    const auto pos=w.playerPosition();
    for(float a:{-80.f,0.f,37.f,90.f}){
        const auto f=AnnihilationProtocol::forward(a);
        const Vec cursor{pos.x+f.x*95.f,pos.y+f.y*95.f};
        w.step({0,0,infantryAim(w.controlled(),cursor),true},dt);
        require(w.repairBeams().size()==1,"repair beam present");
        const auto& beam=w.repairBeams().front();
        const auto dir=AnnihilationProtocol::forward(w.controlled().aim);
        require(near(beam.from,{pos.x+dir.x*15.62f-dir.y*4.75f,pos.y+dir.y*15.62f+dir.x*4.75f}),
                "rotated repair muzzle");
        require(std::abs((cursor.x-beam.from.x)*dir.y-(cursor.y-beam.from.y)*dir.x)<.01f&&
                std::abs(std::hypot(beam.to.x-pos.x,beam.to.y-pos.y)-Players::repairRange)<.01f,
                "repair ray passes through reticle and retains original reach");
    }
    require(std::isfinite(infantryAim(w.controlled(),pos))&&
            std::isfinite(infantryAim(w.controlled(),{pos.x+1,pos.y})),"safe aim inside weapon");

    // Walk into a 2 px wall until its edge lies between the pivot and muzzle.
    const int wall=int(pos.x)+32;
    field.addBarrier({wall,int(pos.y)-32,2,64});
    deploy(Object::ShotgunSoldier);
    for(int i=0;i<12;++i)w.step({1,0,90,false},dt);
    require(infantryMuzzle(w.controlled()).x>wall+1,"muzzle overlaps test wall");
    w.step({0,0,90,true},dt);
    require(w.projectiles().empty()&&std::any_of(w.events().begin(),w.events().end(),[&](const auto& e){
        return e.type==EventType::WeaponFired&&e.variant==1&&std::abs(e.position.x-wall)<.01f;
    }),"no bullet or muzzle flash through thin cover");
    w.command(1,Action::SecondaryTurret);
    w.step({0,0,90,true},dt);
    require(w.repairBeams().size()==1&&w.repairBeams().front().from.x<=wall+.01f&&
            w.repairBeams().front().to.x<=wall+.01f,"no repair beam beyond point-blank cover");
    std::cout<<"PASS weapon tips, rotated repair ray, reticle alignment and point-blank cover\n";
}
void checkCombatEffects(){
    using K=Rendering::ParticleKind;
    using P=Weapons::ProjectileType;
    using M=Engine::ImpactMaterial;
    Rendering::ParticleSystem effects;
    auto count=[&](K kind){
        return std::count_if(effects.all().begin(),effects.all().end(),[&](const auto& p){return p.kind==kind;});
    };
    Engine::Event e{EventType::WeaponFired};
    e.variant=1;
    effects.onEvent(e);
    require(effects.all().empty(),"no muzzle flash through cover");
    e.variant=0;
    for(P type:{P::Microwave,P::Flame}){
        e.projectile=type;
        effects.onEvent(e);
        require(effects.all().empty(),"continuous beam has no extra flash");
    }
    e.type=EventType::ProjectileImpact;
    for(P type:{P::Pistol,P::BazookaRocket,P::TurretRocket,P::CannonShell}){
        for(M surface:{M::Metal,M::Wood,M::Stone,M::Flesh,M::Other}){
            e.projectile=type;
            e.variant=unsigned(surface);
            effects.onEvent(e);
            require((count(K::Shockwave)==1)==Weapons::explosive(type),"blast wave only on explosive impact");
            require((count(K::Ricochet)>0)==(surface==M::Metal),"sparks only on metal");
            require((count(K::Chip)>0)==(surface!=M::Metal&&surface!=M::Flesh),"surface debris");
            effects.update(2.f);
            require(effects.all().empty(),"impact effects expire");
        }
    }
    for(P type:{P::TurretRocket,P::BazookaRocket}){
        const auto launcher=type==P::TurretRocket?Object::RocketTurret:Object::BazookaSoldier;
        const auto& spec=unitSpec(launcher);
        std::vector<Shot> shots(1);
        auto& shot=shots.front();
        shot.type=type;
        shot.speed=spec.shotSpeed;
        shot.heading=90.f;
        for(int hz:{20,60,144}){
            const float dt=1.f/hz;
            for(int frame=1;frame<=hz/2;++frame){
                shot.pos.x=shot.speed*dt*frame;
                shot.life=(spec.range-shot.pos.x)/shot.speed;
                effects.observeRockets(shots,dt);
            }
            const auto puffs=count(K::Exhaust);
            require(std::abs(puffs-int(shot.pos.x/6.f)+1)<=1,"consistent smoke spacing");
            effects.observeRockets(shots,0);
            require(count(K::Exhaust)==puffs,"pause does not add smoke");
            effects.update(.6f);
            require(effects.all().empty(),"rocket trail dissipates");
        }
    }
    std::cout<<"PASS blocked flashes, impact materials, shockwaves and rocket trails\n";
}
void checkEngineerRepair(){
    MapData field(32,32);Cell h;h.object=Object::MainBuilding;h.team=0;field.setCell(12,12,h);
    World w;
    auto deploy=[&](){
        w.loadMap(field);w.setInitialResources({500,0,100,0});
        require(!w.deployPlayer(1,Object::ShotgunSoldier),"deploy engineer");
        w.command(1,Action::SecondaryTurret);require(w.repairSelected(),"select repair tool");
    };
    deploy();
    const auto spawn=w.playerPosition();
    const auto& p=w.playerState(1);
    // Seed existing damage without other weapons or passive repair changing the expected tick count.
    auto& hq=const_cast<Cell&>(w.at(12,12));
    hq.structureHealth=2500;
    const auto aim=std::atan2(12*tile+h.offsetX-spawn.x,spawn.y-(12*tile+h.offsetY))*180.f/AnnihilationProtocol::pi;
    auto fire=[&](float a,int n){for(int i=0;i<n;++i)w.step({0,0,a,true},1.f/60.f);};
    fire(aim,11);require(hq.structureHealth==2500&&p.repairEnergy==100,"repair requires one full tick");
    fire(aim,1);require(hq.structureHealth==2510&&p.repairEnergy==99,"one HQ repair tick with no metal");
    fire(aim,1188);
    require(hq.structureHealth==3500&&!p.repairReady()&&p.repairEnergy==0,"one charge repairs 1000 HP in 20s");
    require(eventCount(w,EventType::EnergyDepleted,-1,1)==1,"personal repair energy warning at zero");
    fire(aim,180);require(w.repairBeams().empty()&&p.repairEnergy<.01f,"depleted tool waits before recharge");
    require(eventCount(w,EventType::EnergyDepleted)==1&&!eventCount(w,EventType::OutOfAmmo),"holding empty tool does not repeat warnings or report ammo");
    fire(aim,297);require(!p.repairReady()&&p.repairEnergy>4.9f&&hq.structureHealth==3500,"depleted tool waits for buffer");
    fire(aim,5);require(p.repairReady(),"automatic recharge even while holding fire");
    const auto energy=p.repairEnergy;
    w.command(1,Action::MainTurret);w.command(1,Action::SecondaryTurret);
    require(!w.deployPlayer(1,Object::ShotgunSoldier)&&p.repairEnergy==energy,"no free refill via selection or redeployment");

    Cell tank;tank.object=Object::LightTank;tank.team=0;
    const int tx=int(spawn.x+100),ty=int(spawn.y);
    tank.offsetX=tx%tile;tank.offsetY=ty%tile;field.setCell(tx/tile,ty/tile,tank);
    auto vehicle=[&]()->CombatUnit&{
        for(auto& u:w.units())if(u.type==Object::LightTank)return const_cast<CombatUnit&>(u);
        throw std::runtime_error("missing test tank");
    };
    deploy();auto& ally=vehicle();const int maximum=unitSpec(ally.type).health;ally.health=maximum-4;
    fire(90,30);require(ally.health==maximum&&w.playerState(1).repairEnergy==99,"tank repair clamps to max, full health is free");
    field.addBarrier({tx-65,ty-32,2,64});deploy();auto& blocked=vehicle();blocked.health=maximum-40;
    fire(90,30);require(blocked.health==maximum-40&&w.playerState(1).repairEnergy==100,"thin barrier blocks repair without cost");
    std::cout<<"PASS energy, 100 ticks of HQ repair, recharge, tank health limit and wall obstruction\n";
}

void checkInfantryHealth(){
    MapData field(32,32);Cell h;h.object=Object::MainBuilding;h.team=0;field.setCell(12,12,h);
    World w;
    const std::pair<Object,int> roles[]={{Object::PistolSoldier,200},{Object::ShotgunSoldier,230},
        {Object::RifleSoldier,240},{Object::BazookaSoldier,210},{Object::PhantomSoldier,180}};
    for(auto role:roles){
        w.loadMap(field);w.setInitialResources(Economy::sandboxStock);
        require(!w.deployPlayer(1,role.first),"infantry deployed");
        require(w.playerHealth()==role.second&&w.maxPlayerHealth()==role.second,"doubled health for deployed infantry");
    }
    std::cout<<"PASS five infantry roles with doubled starting and maximum health\n";
}
void checkEngineerCapture(){
    require(structureSpec(Object::ElectronicsPlatform).captureSeconds==36.f&&
            structureSpec(Object::EnergyPlantPlatform).captureSeconds==42.f&&
            structureSpec(Object::MainBuildingPlatform).captureSeconds==60.f,"platform capture times");
    MapData field(32,32);Cell h;h.object=Object::MainBuilding;h.team=0;field.setCell(12,12,h);
    World w;w.loadMap(field);
    const auto spawn=w.playerPosition();
    Cell site;site.object=Object::ElectronicsPlatform;site.team=neutralTeam;site.sizePercent=50;
    const int sx=int(spawn.x+100),sy=int(spawn.y),x=sx/tile,y=sy/tile;
    site.offsetX=sx%tile;site.offsetY=sy%tile;field.setCell(x,y,site);
    Cell defense;defense.object=Object::SentryGun;defense.team=neutralTeam;defense.sizePercent=50;
    const int dx=int(spawn.x-100),dy=int(spawn.y);
    defense.offsetX=dx%tile;defense.offsetY=dy%tile;field.setCell(dx/tile,dy/tile,defense);
    w.loadMap(field);
    auto sentryId=[&](){for(const auto& u:w.units())if(u.type==Object::SentryGun)return u.id;return EntityId(0);};
    auto sentry=sentryId();require(sentry!=0,"neutral sentry exists");
    require(std::hypot(w.playerPosition().x-sx,w.playerPosition().y-sy)<captureRange&&
            std::hypot(w.playerPosition().x-dx,w.playerPosition().y-dy)<captureRange,"capture targets in range");
    for(int i=0;i<600;++i)w.step({},.05f);
    require(w.at(x,y).team==neutralTeam&&w.at(x,y).captureProgress==0&&w.entity(sentry).team==neutralTeam&&w.entity(sentry).captureProgress==0,"ordinary infantry cannot capture structures or fixed defenses");
    const auto oldCredits=w.resources(0),oldEL=w.resources(0,Economy::ResourceType::Electronics);
    require(!w.deployPlayer(1,Object::ShotgunSoldier),"engineer redeployment");
    require(w.resources(0)==oldCredits-50&&w.resources(0,Economy::ResourceType::Electronics)==oldEL-10,"ordinary engineer cost unchanged");
    require(std::hypot(w.playerPosition().x-sx,w.playerPosition().y-sy)<captureRange&&
            std::hypot(w.playerPosition().x-dx,w.playerPosition().y-dy)<captureRange,"engineer in range");
    for(int i=0;i<120;++i)w.step({},.05f); // 6 seconds, former full capture time
    require(w.at(x,y).team==neutralTeam&&w.entity(sentry).team==neutralTeam,"six seconds no longer sufficient");
    require(std::abs(w.at(x,y).captureProgress-1.f/6.f)<.001f&&std::abs(w.entity(sentry).captureProgress-1.f/6.f)<.001f,"exactly one-sixth captured after six seconds");
    for(int i=0;i<599;++i)w.step({},.05f);
    require(w.at(x,y).team==neutralTeam&&w.entity(sentry).team==neutralTeam,"not captured before 36 seconds");
    w.step({},.05f);
    require(w.at(x,y).team==0&&w.entity(sentry).team==0,"engineer captures both after 36 seconds");
    require(eventCount(w,EventType::CaptureStarted,0)==2&&eventCount(w,EventType::CaptureCompleted,0)==2,"one start and finish per capture");
    require(!w.startConstruction(1,y*field.width()+x),"captured platform is buildable");
    require(eventCount(w,EventType::ConstructionStarted,0,1)==1,"construction order identifies team and builder");

    // Check both longer timers at the actual 60 Hz simulation rate.
    for(const auto type:{Object::EnergyPlantPlatform,Object::MainBuildingPlatform}){
        auto longer=field;Cell testSite=site;testSite.object=type;
        longer.setCell(x,y,testSite);
        w.loadMap(longer);w.setInitialResources(Economy::sandboxStock);
        require(!w.deployPlayer(1,Object::ShotgunSoldier),"long capture deployment");
        const int steps=type==Object::EnergyPlantPlatform?42*60:60*60;
        for(int i=1;i<steps;++i)w.step({},1.f/60.f);
        require(w.at(x,y).team==neutralTeam,"long capture not complete one tick early");
        w.step({},1.f/60.f);
        require(w.at(x,y).team==0,"long capture complete exactly on time");
    }

    // A mounted engineer cannot capture: it must leave the vehicle.
    w.loadMap(field);w.beginDeployment(1);w.setInitialResources(Economy::sandboxStock);
    require(!w.deployPlayer(1,Object::ShotgunSoldier,Object::LightTank)&&w.inTank(),"mounted engineer");
    for(int i=0;i<400;++i)w.step({},.05f);
    require(w.at(x,y).team==neutralTeam&&w.at(x,y).captureProgress==0&&w.entity(sentryId()).team==neutralTeam,"mounted engineer cannot capture");

    // A friendly rifleman does not add capture speed to an engineer.
    MapData allies(32,32);h.team=0;allies.setCell(10,12,h);h.team=1;allies.setCell(27,27,h);
    auto deployAllies=[&](const MapData& map,Object second=Object::RifleSoldier){
        w.startLanMatch(map,{0,0,1},1);w.setInitialResources(Economy::sandboxStock);
        require(!w.deployPlayer(1,Object::ShotgunSoldier)&&!w.deployPlayer(2,second),"friendly capture group deployed");
    };
    deployAllies(allies);
    const auto a1=w.entity(w.playerState(1).infantry).pos,a2=w.entity(w.playerState(2).infantry).pos;
    int ax=int((a1.x+a2.x)*.5f+90),ay=int((a1.y+a2.y)*.5f);
    site.offsetX=ax%tile;site.offsetY=ay%tile;allies.setCell(ax/tile,ay/tile,site);
    deployAllies(allies);
    const auto a3=w.entity(w.playerState(1).infantry).pos,a4=w.entity(w.playerState(2).infantry).pos;
    require(std::hypot(a3.x-ax,a3.y-ay)<captureRange&&std::hypot(a4.x-ax,a4.y-ay)<captureRange,"mixed friendly group in range");
    for(int i=0;i<120;++i)w.stepPlayers({},.05f);
    require(std::abs(w.at(ax/tile,ay/tile).captureProgress-1.f/6.f)<.001f,"friendly non-engineer adds no capture speed");

    deployAllies(allies,Object::ShotgunSoldier);
    for(PlayerId id:{1,2}){
        const auto pos=w.entity(w.playerState(id).infantry).pos;
        require(std::hypot(pos.x-ax,pos.y-ay)<captureRange,"both engineers in range");
    }
    for(int i=0;i<360;++i)w.stepPlayers({},.05f);
    require(std::abs(w.at(ax/tile,ay/tile).captureProgress-.5f)<.001f,"two engineers are only halfway after 18 s");
    for(int i=0;i<360;++i)w.stepPlayers({},.05f);
    require(w.at(ax/tile,ay/tile).team==0,"two engineers also finish at 36 s");

    // Enemies of any infantry role still contest a capture.
    MapData contest(32,32);h.team=0;contest.setCell(10,12,h);h.team=1;contest.setCell(13,12,h);
    auto deployContest=[&](const MapData& map){
        w.startLanMatch(map,{0,1},1);w.setInitialResources(Economy::sandboxStock);
        require(!w.deployPlayer(1,Object::ShotgunSoldier)&&!w.deployPlayer(2,Object::RifleSoldier),"contest players deployed");
    };
    deployContest(contest);
    const auto a=w.entity(w.playerState(1).infantry).pos,b=w.entity(w.playerState(2).infantry).pos;
    const int cx=int((a.x+b.x)*.5f),cy=int((a.y+b.y)*.5f);
    site.offsetX=cx%tile;site.offsetY=cy%tile;contest.setCell(cx/tile,cy/tile,site);
    deployContest(contest);
    const auto aa=w.entity(w.playerState(1).infantry).pos,bb=w.entity(w.playerState(2).infantry).pos;
    require(std::hypot(aa.x-cx,aa.y-cy)<captureRange&&std::hypot(bb.x-cx,bb.y-cy)<captureRange,"both sides contest range");
    for(int i=0;i<140;++i)w.stepPlayers({},.05f);
    require(w.at(cx/tile,cy/tile).team==neutralTeam&&w.at(cx/tile,cy/tile).captureProgress==0,"enemy non-engineer contests without capturing");
    require(eventCount(w,EventType::CaptureContested,0)==1&&eventCount(w,EventType::CaptureContested,1)==0,"single warning for the capturing team only");
    std::cout<<"PASS engineer-only on-foot capture, 36/42/60 s, no stacking, mounted allowance denied and enemy contest\n";
}
void checkHQElectronics(){
    MapData field(24,24);Cell h;h.object=Object::MainBuilding;h.team=0;field.setCell(12,12,h);field.setCell(4,4,h);
    World w;w.loadMap(field);w.setInitialResources({0,0,0,0});
    const auto electronics=Economy::ResourceType::Electronics;
    require(Players::classCost(Object::ShotgunSoldier)==Economy::ResourceCost{50,0,10,0},"engineer retains full original cost");
    require(w.deployPlayer(1,Object::ShotgunSoldier)!=nullptr,"no free engineer without resources");
    require(eventCount(w,EventType::InsufficientResources,0,1)==1&&eventCount(w,EventType::PlayerDeployed)==0,"failed purchase only warns the requesting player");
    for(int i=0;i<80;++i)w.step({},.05f);
    require(w.resources(0,electronics)==0,"no emergency electronics before 5 seconds");
    for(int i=0;i<25;++i)w.step({},.05f);
    require(w.resources(0,electronics)==1,"one electronics per 5 seconds even with two HQs");
    for(int i=0;i<1100;++i)w.step({},.05f);
    require(w.resources(0,electronics)==10&&w.resources(1,electronics)==0,"reserve capped at engineer cost and no income without HQ");
    require(w.canAfford(0,Players::classCost(Object::ShotgunSoldier)),"team can recover engineer from zero starting resources");
    const int credits=w.resources(0);
    require(!w.deployPlayer(1,Object::ShotgunSoldier)&&w.resources(0,electronics)==0&&w.resources(0)==credits-50,"recovered engineer is normally paid");
    for(int i=0;i<105;++i)w.step({},.05f);
    require(w.resources(0,electronics)==1,"reserve replenishes after spending");

    Cell plant;plant.object=Object::ElectronicsPlant;plant.team=0;field.setCell(18,18,plant);
    w.loadMap(field);w.setInitialResources({0,0,0,0});
    for(int i=0;i<125;++i)w.step({},.05f);
    require(w.resources(0,electronics)==12,"electronics plant keeps normal 2 per second, no emergency bonus/cap");

    // A bot with no team engineer chooses one when affordable (also armor AI).
    MapData match(32,32);h.team=0;match.setCell(5,5,h);h.team=1;match.setCell(26,26,h);
    w.startLanMatch(match,{0,1},1);
    CommanderAI ai;
    auto first=ai.decide(w,1,2,1);
    require(first.deploy==Object::ShotgunSoldier&&first.vehicle==Object::None,"AI prioritizes a missing engineer");
    w.setInitialResources({0,0,0,0});ai.reset();
    first=ai.decide(w,1,2,1);
    require(first.deploy==Object::RifleSoldier&&!w.deployPlayer(1,first.deploy),"AI can use a free class while reserve recovers");
    for(int i=0;i<1100;++i)w.stepPlayers({},.05f);
    auto recovered=ai.decide(w,1,2,1111); // tick mod 30 = 1
    require(recovered.deploy==Object::ShotgunSoldier,"AI buys engineer once emergency resources recover");
    std::cout<<"PASS HQ emergency electronics cap, restart after spending, unchanged plant income and AI engineer selection\n";
}
void checkPolish(const std::filesystem::path& root){
    require(objectCategory(int(Object::EntranceMarker))==AssetCategory::Entrances&&!isTileObject(Object::EntranceMarker),"entrance marker category");
    for(const char* name:{"credits","metal","electronics","oil","entrance_marker"})
        require(std::filesystem::exists(std::string("assets/Gameplay/")+name+".png"),"new gameplay texture included");
    MapData draft(8,8);draft.prepareCreator();
    require(draft.paintCreatorTile(1,1,Terrain(roofTerrainStart),2),"roof for marker overlap");
    Cell m;m.object=Object::EntranceMarker;m.walkMode=WalkMode::Block;m.solid=true;m.indestructible=false;m.rotation=1;m.sizePercent=125;m.linkGroup=5;
    int row=draft.placeObject(1,1,m);require(row>=0,"marker on roof");
    require(!draft.at(1,row).blocks()&&draft.at(1,row).indestructible&&draft.at(1,row).linkGroup==0,"marker canonical non-solid");
    MapFile files(root);files.save("entrance",draft);auto saved=files.load("entrance");
    auto cell=saved.at(1,row);require(cell.object==Object::EntranceMarker&&cell.rotation==1&&cell.sizePercent==125,"marker saved with transform");
    MapData map(16,16);int id=map.stampPrefab(saved,2,2);require(id>0,"stamp marker prefab");
    bool found=false;for(auto [x,y]:map.prefabParts(id).objects){if(map.at(x,y).object==Object::EntranceMarker){found=true;require(!map.at(x,y).blocks(),"stamped marker non-solid");}}
    require(found,"marker included in group");

    World w;w.startLanMatch(MapData::teamScenario(),{0,1},1);
    for(unsigned i=1;i<=2;++i){
        const auto& player=w.playerState(i);const auto& unit=w.entity(player.infantry);
        require(w.needsDeployment(i)&&player.deathRemaining==0&&player.respawnRemaining==0&&player.stats.deaths==0&&!unit.present()&&unit.wreckOpacity()==0,"initial player is waiting, not dead");
    }
    UI::TacticalIntel intel;intel.update(w.mapData(),w.units(),w.team(),w.controlled().id);
    require(intel.rememberedWrecks().empty()&&w.events().empty(),"no initial wreck intel or deaths");
    require(!w.deployPlayer(1,Object::PistolSoldier)&&w.controlled().present()&&w.controlled().alive(),"first deployment is immediate");

    MapData field(24,24);Cell h;h.object=Object::MainBuilding;h.team=0;field.setCell(12,12,h);
    w.loadMap(field);w.beginDeployment(1);require(!w.deployPlayer(1,Object::PistolSoldier),"probe infantry spawn");
    auto p=w.playerPosition();int wx=int(p.x+120),wy=int(p.y);Cell enemy;enemy.object=Object::BazookaSoldier;enemy.team=1;enemy.offsetX=wx%tile;enemy.offsetY=wy%tile;enemy.rotation=3;
    field.setCell(wx/tile,wy/tile,enemy);
    w.loadMap(field);w.beginDeployment(1);require(!w.deployPlayer(1,Object::PistolSoldier),"infantry deployed");
    for(int i=0;i<1200&&!w.needsDeployment(1);++i)w.step({},1.f/60.f);
    require(w.needsDeployment(1)&&w.localPlayer().stats.deaths==1,"actual combat death");
    require(w.localPlayer().deathRemaining>2.45f&&w.localPlayer().respawnRemaining>2.99f,"death screen before respawn countdown");
    require(w.deployPlayer(1,Object::PistolSoldier)!=nullptr,"no deployment during death screen");
    require(std::any_of(w.events().begin(),w.events().end(),[](const auto& e){return e.type==Engine::EventType::InfantryKilled;}),"infantry death event");
    for(int i=0;i<151;++i)w.step({},1.f/60.f);
    require(w.localPlayer().deathRemaining==0&&w.localPlayer().respawnRemaining>2.9f,"respawn starts after death screen");
    for(int i=0;i<181;++i)w.step({},1.f/60.f);
    require(w.localPlayer().respawnRemaining==0&&!w.deployPlayer(1,Object::PistolSoldier)&&w.controlled().alive(),"respawn allowed after both timers");

    Rendering::ParticleSystem effects;
    using Engine::EventType;using Rendering::ParticleKind;
    auto has=[&](ParticleKind kind){return std::any_of(effects.all().begin(),effects.all().end(),[&](const auto& p){return p.kind==kind;});};
    effects.onEvent({EventType::CrateOpened});require(has(ParticleKind::CrateLid)&&!has(ParticleKind::Burst),"manual crate only lid effect");effects.clear();
    effects.onEvent({EventType::CrateDestroyed});require(has(ParticleKind::CrateFragment)&&!has(ParticleKind::BloodDrop),"wood crate fragments");effects.clear();
    Engine::Event ev{EventType::InfantryKilled};ev.variant=1;effects.onEvent(ev);
    require(has(ParticleKind::BloodStain)&&has(ParticleKind::BloodDrop)&&has(ParticleKind::GearFragment),"heavy infantry effect");
    effects.update(20.f);require(effects.all().empty(),"particles and stains expire");
    effects.onEvent({EventType::RobotDestroyed});require(has(ParticleKind::Spark)&&!has(ParticleKind::BloodDrop),"robots use sparks");
    std::cout<<"PASS entrances, initial deployment, combat death, delayed respawn and cosmetic particle events\n";
}
void checkDestruction(){
    using namespace Weapons;
    // All three permanent defenses retain the original reload duration and
    // cycle their magazines even beyond their previous finite reserve.
    for(Object type:{Object::GatlingTurret,Object::CannonTurret,Object::RocketTurret}){
        auto ammo=unitAmmo(type);const auto spec=ammoSpec(unitSpec(type).projectile);
        require(ammo.unlimited()&&ammo.capacity()==spec.capacity,"installed turret infinite reserve");
        for(int i=0;i<spec.capacity+spec.spare+100;++i){
            require(ammo.consume(),"turret keeps firing beyond old reserve");
            if(ammo.reloading()){require(!ammo.canFire(),"turret still reloads");ammo.update(spec.reloadSeconds*.5f);require(ammo.reloading(),"reload duration preserved");ammo.update(spec.reloadSeconds);}
        }
    }
    auto sentry=unitAmmo(Object::SentryGun);require(!sentry.unlimited()&&sentry.loaded()+sentry.remaining()==600,"portable sentry ammo");
    for(int i=0;i<600;++i){require(sentry.consume(),"sentry ammo consumption");if(sentry.reloading())sentry.update(3.f);}
    require(sentry.empty()&&!sentry.startReload()&&!sentry.consume(),"sentry permanently runs dry");

    MapData field(24,24);Cell h;h.object=Object::MainBuilding;h.team=0;field.setCell(12,12,h);
    World w;w.loadMap(field);w.beginDeployment(1);w.setInitialResources(Economy::sandboxStock);
    require(!w.deployPlayer(1,Object::ShotgunSoldier),"probe engineer");
    const auto position=w.playerPosition();const int x=int(position.x+39),y=int(position.y);
    Cell gun;gun.object=Object::SentryGun;gun.team=0;gun.offsetX=x%tile;gun.offsetY=y%tile;field.setCell(x/tile,y/tile,gun);
    w.loadMap(field);w.beginDeployment(1);w.setInitialResources(Economy::sandboxStock);require(!w.deployPlayer(1,Object::ShotgunSoldier),"engineer near gun");
    require(w.nearbySentry(),"engineer finds friendly sentry");
    auto id=w.nearbySentry()->id;
    const auto metal=w.resources(0,Economy::ResourceType::Metal),electronics=w.resources(0,Economy::ResourceType::Electronics);
    require(std::string(w.interact()).find("dismantled")!=std::string::npos,"manual dismantle");
    require(!w.entity(id).alive()&&!w.nearbySentry()&&w.resources(0,Economy::ResourceType::Metal)==metal+12&&w.resources(0,Economy::ResourceType::Electronics)==electronics+5,"sentry disappears and recovery paid once");
    w.interact();require(w.resources(0,Economy::ResourceType::Metal)==metal+12,"no repeated reward");
    gun.team=1;field.setCell(x/tile,y/tile,gun);w.loadMap(field);w.beginDeployment(1);w.setInitialResources(Economy::sandboxStock);
    require(!w.deployPlayer(1,Object::ShotgunSoldier)&&!w.nearbySentry(),"enemy sentry cannot be dismantled");
    gun.team=0;field.setCell(x/tile,y/tile,gun);w.loadMap(field);w.beginDeployment(1);w.setInitialResources(Economy::sandboxStock);
    require(!w.deployPlayer(1,Object::PistolSoldier)&&!w.nearbySentry(),"other classes cannot dismantle");

    MapData arena(32,32);arena.setCell(12,12,h);
    w.loadMap(arena);w.beginDeployment(1);w.setInitialResources(Economy::sandboxStock);
    require(!w.deployPlayer(1,Object::PistolSoldier,Object::LightTank),"probe tank");
    const auto p=w.playerPosition();
    for(int i=0;i<3;++i){
        Cell enemy;enemy.object=Object::RocketTurret;enemy.team=1;enemy.rotation=3;
        const int wx=int(p.x+210+i*75),wy=int(p.y-40+i*40);
        enemy.offsetX=wx%tile;enemy.offsetY=wy%tile;arena.setCell(wx/tile,wy/tile,enemy);
    }
    w.loadMap(arena);w.beginDeployment(1);w.setInitialResources(Economy::sandboxStock);
    require(!w.deployPlayer(1,Object::PistolSoldier,Object::LightTank),"crew enters tank");
    const auto tank=w.controlled().id;const auto initialHp=w.infantry().health;
    for(int i=0;i<1800&&w.inTank();++i)w.step({},1.f/60.f);
    require(!w.inTank()&&w.infantry().alive()&&!w.needsDeployment(1),"driver survives actual tank destruction");
    require(w.infantry().health==std::max(1,initialHp/4)&&w.localPlayer().stats.deaths==0,"75 percent of current infantry HP lost, no death");
    require(!w.entity(tank).alive()&&w.entity(tank).wreckOpacity()==0&&w.infantry().ejectionTime>0&&!w.blockedUnit(w.infantry(),w.infantry().pos,w.infantry().heading),"tank replaced with effect, safe ejection");
    require(std::any_of(w.events().begin(),w.events().end(),[](const auto& e){return e.type==Engine::EventType::TankDestroyed;}),"tank explosion event");
    require(std::any_of(w.events().begin(),w.events().end(),[](const auto& e){return e.type==Engine::EventType::VehicleEjected;}),"crew ejected event");
    const auto launch=w.playerPosition();w.step({},1.f/60.f);
    require(std::hypot(w.playerPosition().x-launch.x,w.playerPosition().y-launch.y)>0.f,"physical knockback moves crew");

    // A real registered passenger (not the local test seat) must also survive.
    MapData shared(40,40);h.team=0;shared.setCell(12,12,h);h.team=1;shared.setCell(32,32,h);
    auto deployCrew=[&](World& game,const MapData& map){
        game.startLanMatch(map,{0,0,1},1);game.setInitialResources(Economy::sandboxStock);
        require(!game.deployPlayer(1,Object::PistolSoldier,Object::MammothTank),"Mammoth driver");
        require(!game.deployPlayer(2,Object::ShotgunSoldier),"second registered player");
    };
    deployCrew(w,shared);const auto center=w.playerPosition();
    for(int i=0;i<5;++i){
        Cell enemy;enemy.object=Object::RocketTurret;enemy.team=1;enemy.rotation=3;
        const int wx=int(center.x+230+(i%2)*75),wy=int(center.y-125+i*60);
        enemy.offsetX=wx%tile;enemy.offsetY=wy%tile;shared.setCell(wx/tile,wy/tile,enemy);
    }
    deployCrew(w,shared);
    for(int i=0;i<150&&!w.playerState(2).vehicle;++i){
        w.command(2,Action::Interact);
        if(w.playerState(2).vehicle)break;
        const auto q=w.entity(w.playerState(2).infantry).pos,t=w.playerPosition();
        Vehicles::Input move{};move.aim=std::atan2(t.x-q.x,-(t.y-q.y))*180.f/AnnihilationProtocol::pi;move.throttle=1.f;
        w.stepPlayers({{2,move}},1.f/60.f);
    }
    require(w.playerState(2).passenger&&w.playerState(2).vehicle==w.localPlayer().vehicle,"registered Mammoth passenger boards");
    const auto driverHp=w.entity(w.localPlayer().infantry).health,passengerHp=w.entity(w.playerState(2).infantry).health;
    for(int i=0;i<2400&&w.inTank();++i)w.stepPlayers({},1.f/60.f);
    require(!w.inTank()&&!w.playerState(2).vehicle&&!w.playerState(2).passenger,"both crew exit destroyed Mammoth");
    const auto& driver=w.entity(w.localPlayer().infantry);const auto& rider=w.entity(w.playerState(2).infantry);
    require(driver.alive()&&rider.alive()&&driver.health==std::max(1,driverHp/4)&&rider.health==std::max(1,passengerHp/4),"driver and passenger each keep quarter of own HP");
    require(w.localPlayer().stats.deaths==0&&w.playerState(2).stats.deaths==0&&!w.needsDeployment(1)&&!w.needsDeployment(2),"no crew death or deployment screen");
    require(!Physics::overlaps(w.collider(driver),w.collider(rider))&&!w.blockedUnit(driver,driver.pos,driver.heading)&&!w.blockedUnit(rider,rider.pos,rider.heading),"separate safe crew launch points");

    // A voluntary HQ redeployment cannot create free infinite dismantle income.
    h.team=0;MapData kit(24,24);kit.setCell(12,12,h);w.loadMap(kit);w.beginDeployment(1);
    require(!w.deployPlayer(1,Object::RifleSoldier),"assault deployment");
    require(std::string(w.deploySentry(90.f))=="Sentry deployed"&&!w.hasSentry(),"one sentry used");
    require(!w.deployPlayer(1,Object::RifleSoldier)&&!w.hasSentry(),"voluntary redeploy does not refill sentry kit");

    Rendering::ParticleSystem effects;using Engine::EventType;using Rendering::ParticleKind;
    auto has=[&](ParticleKind kind){return std::any_of(effects.all().begin(),effects.all().end(),[&](const auto& p){return p.kind==kind;});};
    Engine::Event barrel{EventType::BarrelDestroyed};barrel.variant=(unsigned(Object::RedBarrel)<<2)|1u;effects.onEvent(barrel);
    require(has(ParticleKind::BarrelFragment)&&!has(ParticleKind::TankExplosion),"ordinary barrel flakes without explosive blast");effects.clear();
    barrel.variant|=2u;effects.onEvent(barrel);require(has(ParticleKind::TankExplosion),"explosive barrels have blast");effects.clear();
    Engine::Event e{EventType::TankDestroyed};e.variant=unsigned(Object::LightTank);effects.onEvent(e);
    const auto maxBlast=[&]{float max=0;for(auto& part:effects.all())if(part.kind==ParticleKind::TankExplosion)max=std::max(max,part.radius);return max;};
    const float small=maxBlast();require(small>0&&has(ParticleKind::TankFragment),"light tank fragments and blast");effects.clear();
    e.variant=unsigned(Object::MammothTank);effects.onEvent(e);require(maxBlast()>small,"Mammoth blast scales with size");
    for(int i=0;i<180;++i)effects.update(1.f/60.f);
    require(has(ParticleKind::TankFragment)&&has(ParticleKind::Fire)&&has(ParticleKind::Smoke)&&!has(ParticleKind::TankExplosion),"debris burns after blast");
    for(int i=0;i<700;++i)effects.update(1.f/60.f);
    require(has(ParticleKind::TankFragment)&&!has(ParticleKind::Fire)&&!has(ParticleKind::Smoke),"debris extinguishes before fade");
    for(int i=0;i<700;++i)effects.update(1.f/60.f);
    require(effects.all().empty(),"all destruction particles expire");
    std::cout<<"PASS infinite fixed turret ammo, finite sentry, dismantle, actual tank destruction, safe ejection, scalable burning debris\n";
}
void checkLan(const std::filesystem::path& root){
    using namespace Network;
    World a,b;Lan host,client;
    MapData map=MapData::teamScenario();Cell prop{};prop.object=Object::Sandbag;prop.drawOrder=9;prop.opacity=70;map.placeObject(20,15,prop);auto ground=map.at(20,15);ground.terrainRotation=3;map.setCell(20,15,ground);map.addBarrier({900,900,300,16});Cell loot;loot.object=Object::MetalCrate;loot.walkMode=WalkMode::Block;loot.lootAmount=55;loot.lootMin=15;loot.lootMode=LootMode::Both;loot.lootRespawn=30;map.placeObject(18,15,loot);map.setCreatorLayers({{WalkMode::Block,true,100,true}});Cell marker;marker.object=Object::EntranceMarker;map.placeObject(19,15,marker);
    // Find the deterministic host deployment point, then place an openable crate
    // there without introducing a spawn collision.
    World probe;probe.startLanMatch(map,{0,1},1);require(!probe.deployPlayer(1,Object::PistolSoldier),"probe deploy");
    auto spawn=probe.playerPosition();int lx=int(spawn.x)/tile,ly=int(spawn.y)/tile;
    Cell near=loot;near.walkMode=WalkMode::OnTop;near.solid=false;near.offsetX=int(spawn.x)%tile;near.offsetY=int(spawn.y)%tile;near.lootRespawn=1;near.lootType=2;
    near.lootMin=40; // Enough Electronics for the engineer and the subsequent microwave tank.
    int lr=map.placeObject(lx,ly,near);require(lr>=0,"LAN crate placed");

    require(host.host(map,28749)&&!host.singleplayer(),"host TCP");
    auto settings=host.settings();settings.randomSpawn=false;settings.stock={300,100,0,20};host.setSettings(settings);
    host.setName("Host");client.setName("Peer");client.setMapDirectory(root/"client");
    auto pump=[&]{host.poll(a,.01f);client.poll(b,.01f);std::this_thread::sleep_for(std::chrono::milliseconds(2));};
    for(int i=0;i<100&&client.hosts().empty();++i){client.browse();pump();}
    require(!client.hosts().empty(),"local UDP discovery");
    require(client.join("127.0.0.1",28749),"TCP join");
    for(int i=0;i<400&&client.state()!=Lan::State::ClientLobby;++i)pump();
    require(client.state()==Lan::State::ClientLobby,"client lobby");
    require(!client.preview(),"map not installed before download");
    client.downloadMap();
    for(int i=0;i<2000&&client.downloadingMap();++i)pump();
    require(client.preview()&&client.preview()->at(20,15).opacity==70&&client.preview()->at(20,15).drawOrder==9&&client.preview()->at(20,15).terrainRotation==3&&client.preview()->barriers().back().w==300&&client.preview()->at(18,15).lootMin==15&&client.preview()->at(18,15).lootRespawn==30&&client.preview()->at(18,15).lootMode==LootMode::Both&&client.preview()->creatorLayers()[0].interactive&&client.preview()->at(19,15).object==Object::EntranceMarker,"v20 LAN map transfer");
    host.setReady(true);client.setReady(true);
    for(int i=0;i<400&&!host.canStart();++i)pump();
    require(host.canStart()&&host.start(a),"both ready start");
    for(int i=0;i<400&&!client.inMatch();++i)pump();
    require(client.inMatch(),"client match start");
    host.request({Request::Deploy,int(Object::PistolSoldier),int(Object::None),0});
    client.request({Request::Deploy,int(Object::PistolSoldier),int(Object::None),0});
    for(int i=0;i<20;++i){pump();host.advance(a,1.f/60.f);client.advance(b,0.f);}
    require(a.nearbyLoot(),"host deploys beside LAN loot crate");
    host.request({Request::Action,int(Action::Interact),0,0});
    for(int i=0;i<325;++i){host.advance(a,1.f/60.f);pump();client.advance(b,0.f);}

    for(int i=0;i<50;++i){pump();client.advance(b,0.f);if(a.metrics().ticks==b.metrics().ticks)break;}
    require(client.inMatch()&&a.metrics().ticks==b.metrics().ticks&&a.metrics().ticks>=340,"340+ synchronized ticks/checksums");
    require(a.at(lx,lr).lootCycle==1&&b.at(lx,lr).lootCycle==1&&a.resources(a.team(),Economy::ResourceType::Electronics)==b.resources(a.team(),Economy::ResourceType::Electronics),"LAN loot collected and respawned identically");
    require(a.resources(b.team(),Economy::ResourceType::Electronics)==1&&b.resources(b.team(),Economy::ResourceType::Electronics)==1,"HQ reserve synchronized across LAN");
    // The host can buy an engineer with the collected Electronics. Seed the
    // same HQ damage on both peers. Run the beam across a network checksum.
    host.request({Request::Deploy,int(Object::ShotgunSoldier),int(Object::None),0});
    host.request({Request::Action,int(Action::SecondaryTurret),0,0});
    for(int i=0;i<5;++i){host.advance(a,1.f/60.f);pump();client.advance(b,0.f);}
    require(a.repairSelected(),"host engineer selected");
    const auto& hq=a.at(7,16);
    const auto pos=a.playerPosition();
    const float aim=std::atan2(7*tile+hq.offsetX-pos.x,pos.y-(16*tile+hq.offsetY))*180.f/AnnihilationProtocol::pi;
    for(auto peer:{&a,&b})const_cast<Cell&>(peer->at(7,16)).structureHealth=3000;
    host.updateInput({0,0,aim,true});
    for(int i=0;i<72;++i){host.advance(a,1.f/60.f);pump();client.advance(b,0.f);}
    for(int i=0;i<50&&a.metrics().ticks!=b.metrics().ticks;++i){pump();client.advance(b,0.f);}
    require(client.inMatch()&&a.metrics().ticks==b.metrics().ticks,"repair checksums match");
    require(a.at(7,16).structureHealth==3060&&a.at(7,16).structureHealth==b.at(7,16).structureHealth&&
            a.playerState(1).repairEnergy==94&&a.playerState(1).repairEnergy==b.playerState(1).repairEnergy,
            "LAN building repairs and engineer energy synchronized");
    // Move and turn across the line of fire. The host and client must agree
    // on every beam checksum and the final overheat state.
    host.request({Request::Deploy,int(Object::PistolSoldier),int(Object::MicrowaveTank),0});
    host.updateInput({.45f,.24f,90,true});
    for(int i=0;i<390;++i){host.advance(a,1.f/60.f);pump();client.advance(b,0.f);}
    for(int i=0;i<50&&a.metrics().ticks!=b.metrics().ticks;++i){pump();client.advance(b,0.f);}
    require(client.inMatch()&&a.metrics().ticks==b.metrics().ticks&&a.inTank(),"LAN heat checksums match");
    require(b.playerState(1).vehicle==a.controlled().id,"same microwave tank on both peers");
    const auto& remote=b.entity(b.playerState(1).vehicle);
    require(a.controlled().microwave.overheated&&remote.microwave.overheated&&
            remote.microwave.heat==a.controlled().microwave.heat,"microwave lock and heat synchronized");
    std::cout<<"PASS UDP discovery, TCP lobby, protocol "<<Network::lanProtocol<<" map download and synchronized match\n";
}
}
int main(){
    const auto root=std::filesystem::temp_directory_path()/("ap_regression_"+std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    try{
        std::filesystem::create_directories(root);
        checkBundledMapSeed(root);checkMaps(root);checkLayeredCreator(root);checkBarrierLayer(root);checkLayerFade();checkSightMask();checkIndoorSight();checkExistingMaps();checkWorld();checkLoot(root);checkExplosiveLoot();checkInfantryHealth();checkWeaponFeedback();checkMicrowave();checkMovingBeams();checkWeaponOrigins();checkCombatEffects();checkEngineerRepair();checkEngineerCapture();checkHQElectronics();checkPolish(root);checkDestruction();checkLan(root);
        std::filesystem::remove_all(root);std::cout<<"ALL HEADLESS REGRESSIONS PASSED\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<"\n";std::filesystem::remove_all(root);return 1;}
}


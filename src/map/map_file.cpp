#include "map_file.hpp"
#include <fstream>
#include <stdexcept>
#include <iomanip>
#include <algorithm>
#include <chrono>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

namespace Battlefield {
MapFile::MapFile(const std::filesystem::path& directory) : directory(directory) {}
std::filesystem::path MapFile::path(const std::string& name) const {
    if (name.empty() || name.size() > 32 ||
        name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-") != std::string::npos)
        throw std::runtime_error("Use 1-32 letters, digits, _ or - for map name");
    return directory / (name + ".json");
}
// Vereiste 47: 47. useful usage of (modern) file-I/O
// Schrijf alle kaartlagen eerst naar een tijdelijk JSON-bestand. Pas na controle van de gesloten stream volgt de hernoeming.
void MapFile::save(const std::string& name, const MapData& map) const {
    map.validateDraft();
    const auto file = path(name);
    std::filesystem::create_directories(directory);
    auto temporary=file;
    temporary += ".tmp-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count());
    struct Cleanup {std::filesystem::path path;~Cleanup(){std::error_code ec;std::filesystem::remove(path,ec);}} cleanup{temporary};
    std::ofstream out(temporary);
    if (!out) throw std::runtime_error("Cannot open map for writing");
    out << "{\n  \"version\": 20,\n  \"width\": " << map.width() << ",\n  \"height\": " << map.height() << ",\n  \"layers\": " << map.layers() << ",\n  \"cells\": [\n";
    for (int y = 0; y < map.objectRows(); ++y) {
        for (int x = 0; x < map.width(); ++x) {
            const Cell& cell = map.at(x,y);
            out << "    [" << int(cell.terrain) << ',' << int(cell.object) << ',' << 0 << ',' << cell.rotation << ',' << int(cell.solid) << ',' << cell.offsetX << ',' << cell.offsetY << ',' << cell.sizePercent << ',' << (cell.team==neutralTeam?0:int(cell.team)+1) << ',' << int(cell.unmanned) << ',' << cell.linkGroup << ',' << int(cell.prefabTerrain) << ',' << int(cell.walkMode) << ',' << int(cell.seeThrough) << ',' << int(cell.slippery) << ',' << int(cell.sticky) << ',' << int(cell.canExplode) << ',' << int(cell.indestructible) << ',' << cell.lootType << ',' << cell.lootAmount << ',' << cell.prefabId << ',' << cell.terrainPrefabId << ',' << std::max(0,cell.drawOrder) << ',' << cell.opacity << ',' << int(cell.terrainUnderlay) << ',' << cell.terrainRotation << ',' << cell.terrainUnderlayRotation << ',' << int(cell.lootMode) << ',' << cell.lootMin << ',' << cell.lootRespawn << ']'  ;
            if (x != map.width()-1 || y != map.objectRows()-1) out << ',';
            out << '\n';
        }
    }
    out << "  ],\n  \"barriers\": [";
    bool first=true;for(auto b:map.barriers()){if(!first)out<<',';first=false;out<<'['<<b.x<<','<<b.y<<','<<b.w<<','<<b.h<<','<<b.prefabId<<']';}out<<"],\n  \"creatorLayers\": [";
    bool firstLayer=true;for(auto style:map.creatorLayers()){if(!firstLayer)out<<',';firstLayer=false;out<<'['<<int(style.mode)<<','<<int(style.seeThrough)<<','<<style.opacity<<','<<int(style.interactive)<<']';}
    out<<"]\n}\n";
    out.close();
    if (!out) throw std::runtime_error("Map write failed");
#ifdef _WIN32
    if(!MoveFileExW(temporary.c_str(),file.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH))
        throw std::runtime_error("Cannot replace map; original preserved");
#else
    std::error_code ec;std::filesystem::rename(temporary,file,ec);
    if(ec)throw std::runtime_error("Cannot replace map; original preserved: "+ec.message());
#endif
}
std::vector<std::string> MapFile::list() const {
    std::vector<std::string> names;
    if (!std::filesystem::exists(directory)) return names;
    for (const auto& entry : std::filesystem::directory_iterator(directory)) {
        if (!entry.is_regular_file() || entry.path().extension() != ".json") continue;
        const auto name = entry.path().stem().string();
        try { path(name); names.push_back(name); } catch (const std::runtime_error&) {}
    }
    std::sort(names.begin(), names.end());
    return names;
}
namespace {
void expect(std::istream& in, char wanted) {
    char actual;
    if (!(in >> actual) || actual != wanted) throw std::runtime_error("Invalid map JSON");
}
void key(std::istream& in, const std::string& wanted) {
    std::string actual;
    in >> std::ws;
    if (in.peek() != '"' || !(in >> std::quoted(actual)) || actual != wanted)
        throw std::runtime_error("Invalid map key");
    expect(in, ':');
}
int number(std::istream& in, int maximum) {
    in >> std::ws;
    int value = 0, digits = 0;
    while (in.peek() >= '0' && in.peek() <= '9') {
        value = value * 10 + in.get() - '0';
        if (++digits > 5 || value > maximum || (digits > 1 && value < 10)) throw std::runtime_error("Invalid map value");
    }
    if (!digits || value > maximum) throw std::runtime_error("Invalid map value");
    return value;
}
}
MapData MapFile::load(const std::string& name) const {
    std::ifstream in(path(name));
    if (!in) throw std::runtime_error("Map file not found");
    expect(in,'{'); key(in,"version");
    const int version = number(in,20);
    if (version == 0) throw std::runtime_error("Unsupported map version");
    int width=defaultCols, height=defaultRows, legacyPlayer=0;
    if (version>=3) {
        expect(in,','); key(in,"width"); width=number(in,maxMapSize);
        expect(in,','); key(in,"height"); height=number(in,maxMapSize);
        if (width<minMapSize || height<minMapSize) throw std::runtime_error("Map too small");
    }
    int layers=1;if(version>=14){expect(in,',');key(in,"layers");layers=number(in,maxObjectLayers);if(!layers)throw std::runtime_error("Invalid layers");}
    expect(in,','); key(in,"cells"); expect(in,'[');
    std::vector<Cell> cells;
    for (int i = 0; i < width*height*layers; ++i) {
        if (i != 0) expect(in,',');
        expect(in,'['); int terrain = number(in,version == 1 ? 4 : int(terrainCatalog.size())-1);
        expect(in,','); int object = number(in,version == 1 ? 2 : version<7 ? 46 : version<9 ? 56 : version==9 ? 60 : version==10 ? 47 : version==11 ? 63 : version<15 ? 590 : version<20 ? 677 : int(objectCatalog.size())-1);
        expect(in,','); int spawn = number(in,version>=3 ? maxPlayers : 1);
        if (version<3 && spawn) {
            spawn=++legacyPlayer;
            if (spawn>maxPlayers) throw std::runtime_error("Legacy map has too many spawns");
        }
        int rotation = 0; bool solid = true;
        if (version >= 2) { expect(in,','); rotation = number(in,3); expect(in,','); solid = number(in,1) != 0; }
        if (version==5 && object==41) object=int(Object::CombatRobot);
        // Map versions 7–9 used IDs 48–60 for removed objects. Preserve all earlier IDs.
        const bool removed = version < 10 && object >= int(Object::RadarPlatform);
        Cell cell{Terrain(terrain),removed?Object::None:Object(object),static_cast<std::uint8_t>(spawn),rotation,solid};
        if (version>=4) {
            expect(in,','); cell.offsetX=number(in,tile-1);
            expect(in,','); cell.offsetY=number(in,tile-1);
            expect(in,','); cell.sizePercent=number(in,200);
        }
        if (version>=5) { expect(in,','); const int owner=number(in,version>=11?14:13); cell.team=static_cast<std::uint8_t>(version>=12?(owner==0?neutralTeam:owner-1):owner); }
        else cell.team=1; // old maps used the red default
        if (version>=6) { expect(in,','); cell.unmanned=number(in,1)!=0; }
        if(version>=13){expect(in,','); cell.linkGroup=number(in,maxMapSize*maxMapSize);expect(in,',');cell.prefabTerrain=number(in,1)!=0;}
        if(version>=14){expect(in,',');cell.walkMode=WalkMode(number(in,3));expect(in,',');cell.seeThrough=number(in,1);expect(in,',');cell.slippery=number(in,1);expect(in,',');cell.sticky=number(in,1);expect(in,',');cell.canExplode=number(in,1);expect(in,',');cell.indestructible=number(in,1);expect(in,',');cell.lootType=number(in,3);expect(in,',');cell.lootAmount=number(in,1000);}
        if(version>=16){expect(in,',');cell.prefabId=number(in,maxPrefabId);expect(in,',');cell.terrainPrefabId=number(in,maxPrefabId);}
        if(version>=17){expect(in,',');cell.drawOrder=number(in,maxDrawOrder);expect(in,',');cell.opacity=number(in,100);expect(in,',');cell.terrainUnderlay=Terrain(number(in,int(terrainCatalog.size())-1));expect(in,',');cell.terrainRotation=number(in,3);expect(in,',');cell.terrainUnderlayRotation=number(in,3);}
        if(version>=19){expect(in,',');cell.lootMode=LootMode(number(in,2));expect(in,',');cell.lootMin=number(in,1000);expect(in,',');cell.lootRespawn=number(in,600);}
        if(version==8||version==9){expect(in,','); number(in,1);}
        if(removed){
            const auto background=cell.terrain; const auto slot=cell.spawn; const auto team=cell.team;
            cell=Cell{}; cell.terrain=background; cell.spawn=slot; if(slot)cell.team=team;
        }
        cell.spawn=0; // old spawn markers are retired; place team Main Buildings in the editor.
        if(isStructure(cell.object))cell.solid=true;
        if(cell.team==neutralTeam&&isFunctionalStructure(cell.object))throw std::runtime_error("Invalid neutral owner");
        expect(in,']');
        cells.push_back(cell);
    }
    expect(in,']'); MapData map(width,height,cells);
    if(version>=14){expect(in,',');key(in,"barriers");expect(in,'[');in>>std::ws;while(in.peek()!=']'){expect(in,'[');BarrierBlock b;b.x=number(in,width*tile-1);expect(in,',');b.y=number(in,height*tile-1);expect(in,',');b.w=number(in,version>=18?maxBarrierSpan:128);expect(in,',');b.h=number(in,version>=18?maxBarrierSpan:128);if(version>=16){expect(in,',');b.prefabId=number(in,maxPrefabId);}expect(in,']');map.addBarrier(b);in>>std::ws;if(in.peek()==']')break;expect(in,',');}expect(in,']');}
    if(version>=18){
        expect(in,',');key(in,"creatorLayers");expect(in,'[');in>>std::ws;std::vector<CreatorLayer> styles;
        while(in.peek()!=']'){
            if(styles.size()>=maxCreatorLayers)throw std::runtime_error("Too many creator layers");
            expect(in,'[');CreatorLayer style;style.mode=WalkMode(number(in,3));expect(in,',');style.seeThrough=number(in,1)!=0;
            expect(in,',');style.opacity=number(in,100);if(version>=19){expect(in,',');style.interactive=number(in,1)!=0;}expect(in,']');styles.push_back(style);
            in>>std::ws;if(in.peek()==']')break;expect(in,',');
        }
        expect(in,']');map.setCreatorLayers(std::move(styles));
    }
    expect(in,'}');
    in >> std::ws;
    if (in.peek() != std::char_traits<char>::eof()) throw std::runtime_error("Extra map data");
    map.validateDraft();
    return map;
}
}


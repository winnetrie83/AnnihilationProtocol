#include "map_file.hpp"
#include <fstream>
#include <stdexcept>
#include <iomanip>
#include <algorithm>

namespace Battlefield {
MapFile::MapFile(const std::filesystem::path& directory) : directory(directory) {}
std::filesystem::path MapFile::path(const std::string& name) const {
    if (name.empty() || name.size() > 32 ||
        name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-") != std::string::npos)
        throw std::runtime_error("Use 1-32 letters, digits, _ or - for map name");
    return directory / (name + ".json");
}
// Vereiste 47: 47. useful usage of (modern) file-I/O
// Slaat de twee kaartlagen en spawnpunten op in een JSON-bestand voor later gebruik.
void MapFile::save(const std::string& name, const MapData& map) const {
    const auto file = path(name);
    std::filesystem::create_directories(directory);
    std::ofstream out(file);
    if (!out) throw std::runtime_error("Cannot open map for writing");
    out << "{\n  \"version\": 13,\n  \"width\": " << map.width() << ",\n  \"height\": " << map.height() << ",\n  \"cells\": [\n";
    for (int y = 0; y < map.height(); ++y) {
        for (int x = 0; x < map.width(); ++x) {
            const Cell& cell = map.at(x,y);
            out << "    [" << int(cell.terrain) << ',' << int(cell.object) << ',' << 0 << ',' << cell.rotation << ',' << int(cell.solid) << ',' << cell.offsetX << ',' << cell.offsetY << ',' << cell.sizePercent << ',' << (cell.team==neutralTeam?0:int(cell.team)+1) << ',' << int(cell.unmanned) << ',' << cell.linkGroup << ',' << int(cell.prefabTerrain) << ']'  ;
            if (x != map.width()-1 || y != map.height()-1) out << ',';
            out << '\n';
        }
    }
    out << "  ]\n}\n";
    out.close();
    if (!out) throw std::runtime_error("Map write failed");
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
    const int version = number(in,13);
    if (version == 0) throw std::runtime_error("Unsupported map version");
    int width=defaultCols, height=defaultRows, legacyPlayer=0;
    if (version>=3) {
        expect(in,','); key(in,"width"); width=number(in,maxMapSize);
        expect(in,','); key(in,"height"); height=number(in,maxMapSize);
        if (width<minMapSize || height<minMapSize) throw std::runtime_error("Map too small");
    }
    expect(in,','); key(in,"cells"); expect(in,'[');
    std::vector<Cell> cells;
    for (int i = 0; i < width*height; ++i) {
        if (i != 0) expect(in,',');
        expect(in,'['); int terrain = number(in,version == 1 ? 4 : int(terrainCatalog.size())-1);
        expect(in,','); int object = number(in,version == 1 ? 2 : version<7 ? 46 : version<9 ? 56 : version==9 ? 60 : version==10 ? 47 : version==11 ? 63 : int(objectCatalog.size())-1);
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
    expect(in,']'); expect(in,'}');
    in >> std::ws;
    if (in.peek() != std::char_traits<char>::eof()) throw std::runtime_error("Extra map data");
    MapData map(width,height,cells);
    return map;
}
}

// Vereiste 13: 13. correct protections (for header files)
// Voorkomt dubbele verwerking van dit headerbestand.
#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include "math.hpp"
#include "map_catalog.hpp"

namespace Battlefield {
constexpr int defaultCols = 24, defaultRows = 16, tile = 64;
constexpr int minMapSize = 8, maxMapSize = 128, maxPlayers = 8;
// Vereiste 37: 37. 2 useful unsigned chars or other better usage of memory efficient type
// Terrein en obstakel hebben elk maar een byte nodig per kaartcel.
enum class Terrain : std::uint8_t { Grass, RoadX, RoadY, Crossing, Sand, Grass2, Sand2, GrassCornerUL, GrassCornerUR,
    GrassCornerLL, GrassCornerLR, GrassSplitN, GrassSplitE, GrassSplitS, GrassSplitW,
    SandRoadX, SandRoadY, SandCrossing, SandCornerUL, SandCornerUR, SandCornerLL, SandCornerLR,
    GrassRoundCross, GrassRoadEndE, GrassRoadEndN, GrassRoadEndS, GrassRoadEndW, GrassDirtRoadE, GrassDirtRoadN, GrassDirtRoadS, GrassDirtRoadW, GrassTransitionE, GrassTransitionN, GrassTransitionS, GrassTransitionW, SandRoundCross, SandSplitN, SandSplitE, SandSplitS, SandSplitW };
enum class Object : std::uint8_t { None, Sandbag, Tree, BeigeSandbag, OpenSandbag, GreenTreeSmall, BrownTreeLarge,
    BrownTreeSmall, WoodCrate, MetalCrate, RedBarrel, GreenBarrel, BlackBarrel, RustBarrel,
    MetalBarricade, WoodBarricade, RedFence, YellowFence, LargeOilSpill, SmallOilSpill, GreenTwigs, BrownTwigs,
    BeigeOpenSandbag, CrookedWire, StraightWire, GreenLeaf, BrownLeaf, WoodCrateWreck, MetalCrateWreck, RedBarrelWreck, GreenBarrelWreck, BlackBarrelWreck, RustBarrelWreck, LightTank, MediumTank, HeavyTank, MammothTank, PistolSoldier, ShotgunSoldier, RifleSoldier, BazookaSoldier, PhantomSoldier, HeavyRobot, GatlingTurret, CannonTurret, RocketTurret, SentryGun, CombatRobot, VehiclePlant, AndroidBarracks, RadarStation, CommandCenter, PowerPlant, Helipad, RepairFacility, Hospital, ResourceNode };
inline constexpr bool isBuilding(Object o) { return o>=Object::VehiclePlant && o<=Object::Hospital; }
inline constexpr int buildingIndex(Object o) { return int(o)-int(Object::VehiclePlant); }
// Runtime state only; map files store the initial, intact building.
struct Building {
    int health=-1;
    float gate=0;
    float capture=0;
    int capturingTeam=-1;
    float constructionRemaining=0;
    float wreckAge=30.f;
    int nodeOwner=-1;
    bool ruinedConstruction=false;
    static constexpr float constructionSeconds=12.f;
    static constexpr int maxHealth(Object o) { return o==Object::VehiclePlant?1500:o==Object::AndroidBarracks?700:900; }
    int stage(Object o) const { return health<0?0:health==0?3:health*3<=maxHealth(o)?2:health*3<=maxHealth(o)*2?1:0; }
};
inline constexpr int objectSearchPadding=6;
inline constexpr bool isCombatUnit(Object object) { return object >= Object::LightTank && object <= Object::CombatRobot; }
inline constexpr bool isTank(Object object) { return object >= Object::LightTank && object <= Object::MammothTank; }
inline constexpr int unitIndex(Object object) { return int(object)-int(Object::LightTank); }
// Default placement collision; the editor can still override it.
inline constexpr bool defaultSolid(Object object) {
    return (object != Object::None && object < Object::LargeOilSpill) ||
           object == Object::BeigeOpenSandbag || object == Object::CrookedWire ||
           object == Object::StraightWire || isCombatUnit(object) || isBuilding(object);
}
// Background and object data are separate layers, even when stored in one grid cell.
struct Cell {
    Terrain terrain = Terrain::Grass;
    Object object = Object::None;
    std::uint8_t spawn = 0; // 0 = none, 1..8 = player slot
    int rotation = 0; // quarter turns, 0..3
    bool solid = true;
    int offsetX = 32, offsetY = 32; // object centre within its cell
    int sizePercent = 100;
    std::uint8_t team = 1; // red by default for local enemy placement (0 = blue)
    bool unmanned = false; // only tanks: no AI, available for friendly drivers
    Building building{};
    bool buildSite=false; // fixed building type and owner, persisted in map files
    // Native sprite proportions are shared by rendering, selection and collision.
    AnnihilationProtocol::Vec objectSize() const {
        const auto& asset = objectCatalog.at(static_cast<std::size_t>(object));
        const float scale = objectBaseScale * sizePercent / 100.f;
        return {asset.width * scale, asset.height * scale};
    }
    AnnihilationProtocol::Vec objectHalfExtents() const {
        const auto size = objectSize();
        if (rotation % 2 != 0) return {size.y / 2, size.x / 2};
        return {size.x / 2, size.y / 2};
    }
    bool occupied() const { return object != Object::None || spawn != 0; }
    void clearObject() { const auto background = terrain; *this = Cell{}; terrain = background; }
    bool blocks() const { return object != Object::None && solid; }
};

class MapData {
public:
    MapData();
    // Vereiste 22: 22. at least 2 parameterized constructors
    // De editor kiest breedte en hoogte; de loader geeft ook de ingelezen cellen mee.
    MapData(int width, int height);
    MapData(int width, int height, const std::vector<Cell>& cells);
    int width() const { return columns; }
    int height() const { return rows; }
    void resize(int width, int height);
    bool hasSpawn(int player) const;
    // Aantal unieke beschikbare spelersslots, ook voor toekomstige LAN-lobby.
    int playerCapacity() const;
    int nextSpawnPlayer() const;
    // Vereiste 23: 23. at least 2 copy constructors
    // Een speeltest krijgt een onafhankelijke kopie van de kaart in de editor.
    MapData(const MapData& other) = default;
    MapData& operator=(const MapData& other) = default;
    const Cell& at(int x, int y) const;
    // Vereiste 32: 32. useful getters and setters for member variables
    // at leest een cel; setCell wijzigt alleen een geldige cel binnen de kaart.
    void setCell(int x, int y, Cell cell);
    void validate() const;
    void validateMatch() const;
    float teamEfficiency(unsigned team) const;
    std::uint8_t spawnTeam(int player) const;
    static MapData baseScenario();
    AnnihilationProtocol::Vec spawnPosition(int player = 1) const;
    static MapData training();
private:
    std::size_t index(int x, int y) const;
    int columns, rows;
    std::vector<Cell> cells;
};
}

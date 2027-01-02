// Vereiste 13: 13. correct protections (for header files)
// #pragma once voorkomt dubbele definities wanneer meerdere include-paden deze header in hetzelfde bronbestand bereiken.
#pragma once
#include <cstdint>
#include <algorithm>
#include <vector>
#include <utility>
#include "math.hpp"
#include "map_catalog.hpp"

namespace Battlefield {
constexpr int defaultCols = 24, defaultRows = 16, tile = 64;
constexpr int minMapSize = 8, maxMapSize = 128, maxPlayers = 12, maxTeams = 4;
// Vereiste 37: 37. 2 useful unsigned chars or other better usage of memory efficient type
// Terrein en obstakel gebruiken compacte 16-bit catalogus-ID’s voor meer dan 256 assets.
enum class Terrain : std::uint16_t { Grass, RoadX, RoadY, Crossing, Sand, Grass2, Sand2, GrassCornerUL, GrassCornerUR,
    GrassCornerLL, GrassCornerLR, GrassSplitN, GrassSplitE, GrassSplitS, GrassSplitW,
    SandRoadX, SandRoadY, SandCrossing, SandCornerUL, SandCornerUR, SandCornerLL, SandCornerLR,
    GrassRoundCross, GrassRoadEndE, GrassRoadEndN, GrassRoadEndS, GrassRoadEndW, GrassDirtRoadE, GrassDirtRoadN, GrassDirtRoadS, GrassDirtRoadW, GrassTransitionE, GrassTransitionN, GrassTransitionS, GrassTransitionW, SandRoundCross, SandSplitN, SandSplitE, SandSplitS, SandSplitW };
enum class Object : std::uint16_t { None, Sandbag, Tree, BeigeSandbag, OpenSandbag, GreenTreeSmall, BrownTreeLarge,
    BrownTreeSmall, WoodCrate, MetalCrate, RedBarrel, GreenBarrel, BlackBarrel, RustBarrel,
    MetalBarricade, WoodBarricade, RedFence, YellowFence, LargeOilSpill, SmallOilSpill, GreenTwigs, BrownTwigs,
    BeigeOpenSandbag, CrookedWire, StraightWire, GreenLeaf, BrownLeaf, WoodCrateWreck, MetalCrateWreck, RedBarrelWreck, GreenBarrelWreck, BlackBarrelWreck, RustBarrelWreck, LightTank, MediumTank, HeavyTank, MammothTank, PistolSoldier, ShotgunSoldier, RifleSoldier, BazookaSoldier, PhantomSoldier, HeavyRobot, GatlingTurret, CannonTurret, RocketTurret, SentryGun, CombatRobot,
    RadarPlatform, OilRefineryPlatform, VehicleRepairPlatform, HospitalPlatform, ElectronicsPlatform, MetalPlantPlatform, MainBuildingPlatform, EnergyPlantPlatform,
    RadarStation, OilRefinery, VehicleRepairCenter, Hospital, ElectronicsPlant, MetalProcessingPlant, MainBuilding, EnergyPlant, GatlingPlatform, CannonPlatform, RocketPlatform, FlamethrowerTank=591, MicrowaveTank=592, EntranceMarker=678 };
inline constexpr int objectSearchPadding=6, maxObjectLayers=16, maxBarrierBlocks=65535, maxBarrierSpan=maxMapSize*tile;
inline constexpr int maxCreatorLayers=64;
enum class WalkMode : std::uint8_t { Legacy, Under, OnTop, Block };
// Creator layers define a shared behavior for scenery. Empty layers are saved too.
struct CreatorLayer { WalkMode mode=WalkMode::Block; bool seeThrough=true; int opacity=100; bool interactive=false; };
enum class LootMode : std::uint8_t { Break, Open, Both };
inline constexpr bool isEntranceMarker(Object o){return o==Object::EntranceMarker;}
inline constexpr bool isBarrel(Object o){return o==Object::RedBarrel||o==Object::GreenBarrel||o==Object::BlackBarrel||o==Object::RustBarrel;}
inline constexpr bool isLootCrate(Object o){return o==Object::WoodCrate||o==Object::MetalCrate;}
inline constexpr Object tileObject(Terrain terrain) {
    return Object(int(terrain)>=roofTerrainStart?roofObjectStart+int(terrain)-roofTerrainStart:int(terrain)<shooterTerrainStart?baseTileObjectStart+int(terrain):shooterObjectStart+int(terrain)-shooterTerrainStart);
}
inline constexpr bool isTileObject(Object object) {
    return (int(object)>=shooterObjectStart&&int(object)<int(Object::FlamethrowerTank))||(int(object)>=baseTileObjectStart&&int(object)<roofObjectStart+roofTileCount);
}

inline constexpr int maxPrefabId=65535, maxDrawOrder=65535;
struct BarrierBlock { int x=0,y=0,w=1,h=1; int prefabId=0; };
struct PrefabParts {
    std::vector<std::pair<int,int>> objects, terrain;
    std::vector<BarrierBlock> barriers;
    bool empty() const { return objects.empty() && terrain.empty() && barriers.empty(); }
};
inline constexpr std::uint8_t neutralTeam=14;
inline constexpr float spawnRadius=300.f;

inline constexpr bool isCombatUnit(Object object) { return (object >= Object::LightTank && object <= Object::CombatRobot)||object==Object::FlamethrowerTank||object==Object::MicrowaveTank; }
inline constexpr bool isTank(Object object) { return (object >= Object::LightTank && object <= Object::MammothTank)||object==Object::FlamethrowerTank||object==Object::MicrowaveTank; }
inline constexpr int unitIndex(Object object) { return object==Object::FlamethrowerTank?15:object==Object::MicrowaveTank?16:int(object)-int(Object::LightTank); }
inline constexpr bool isDefenseTurret(Object object) { return object==Object::GatlingTurret || object==Object::CannonTurret || object==Object::RocketTurret || object==Object::SentryGun; }
inline constexpr bool isTurret(Object o){return o>=Object::GatlingTurret&&o<=Object::RocketTurret;}
inline constexpr bool isTurretPlatform(Object o){return o>=Object::GatlingPlatform&&o<=Object::RocketPlatform;}
inline constexpr bool isStructurePlatform(Object object) { return (object >= Object::RadarPlatform && object <= Object::EnergyPlantPlatform)||isTurretPlatform(object); }
inline constexpr bool isMobileUnit(Object o){return isCombatUnit(o)&&!isDefenseTurret(o);}
inline constexpr bool isFunctionalStructure(Object object) { return object >= Object::RadarStation && object <= Object::EnergyPlant; }
inline constexpr bool isStructure(Object object) { return isStructurePlatform(object) || isFunctionalStructure(object); }
// Only gameplay objects can belong to a team; scenery has no owner.
inline constexpr bool supportsTeamOwnership(Object object) { return isCombatUnit(object) || isStructure(object); }
inline constexpr Object baseStructure(Object object) {
    switch(object){
    case Object::RadarPlatform: return Object::RadarStation;
    case Object::OilRefineryPlatform: return Object::OilRefinery;
    case Object::VehicleRepairPlatform: return Object::VehicleRepairCenter;
    case Object::HospitalPlatform: return Object::Hospital;
    case Object::ElectronicsPlatform: return Object::ElectronicsPlant;
    case Object::MetalPlantPlatform: return Object::MetalProcessingPlant;
    case Object::MainBuildingPlatform: return Object::MainBuilding;
    case Object::EnergyPlantPlatform: return Object::EnergyPlant;
    case Object::GatlingPlatform: return Object::GatlingTurret;
    case Object::CannonPlatform: return Object::CannonTurret;
    case Object::RocketPlatform: return Object::RocketTurret;
    default: return object;
    }
}
inline constexpr Object platformFor(Object object) {return isTurret(object)?Object(int(Object::GatlingPlatform)+int(object)-int(Object::GatlingTurret)):isFunctionalStructure(object)?Object(int(object)-8):object;}
// Default placement collision; the editor can still override it.
inline constexpr bool defaultSolid(Object object) {
    return !isEntranceMarker(object) && (int(object)>=shooterObjectStart || (object != Object::None && object < Object::LargeOilSpill) ||
           object == Object::BeigeOpenSandbag || object == Object::CrookedWire ||
           object == Object::StraightWire || isCombatUnit(object) || isStructure(object));
}
// Background and object data are separate layers, even when stored in one grid cell.
struct Cell {
    Terrain terrain = Terrain::Grass;
    Object object = Object::None;
    std::uint8_t spawn = 0; // reserved legacy field; always zero on new maps
    int rotation = 0; // quarter turns, 0..3
    bool solid = true;
    int offsetX = 32, offsetY = 32; // object centre within its cell
    int sizePercent = 100;
    std::uint8_t team = neutralTeam; // Stable team ID 0..13 = T1..T14; 14 = N (or unused for scenery), not a color.
    bool unmanned = false; // only tanks: no AI, available for friendly drivers
    int linkGroup=0; // 0 = independent; positive IDs are local to the map
    bool prefabTerrain=false; // Explicit terrain component in an Object Creator draft.
    WalkMode walkMode=WalkMode::Legacy; // Legacy maps retain their original collision.
    bool seeThrough=true, slippery=false, sticky=false, canExplode=false, indestructible=false;
    int lootType=0, lootAmount=0; // 0 amount = no loot; resource index 0..3.
    LootMode lootMode=LootMode::Break;
    int lootMin=0, lootRespawn=0; // 0 = fixed amount / no respawn
    float lootRemaining=0; unsigned lootCycle=0; // Match-only.
    bool configuredLoot() const { return isLootCrate(object)&&lootAmount>0&&walkMode!=WalkMode::Legacy; }
    bool canOpenLoot() const { return configuredLoot()&&lootMode!=LootMode::Break; }
    bool canBreakLoot() const { return configuredLoot()&&lootMode!=LootMode::Open&&!indestructible; }
    WalkMode movementMode() const { return isEntranceMarker(object)?WalkMode::OnTop:isStructure(object)||isCombatUnit(object)?WalkMode::Block:walkMode==WalkMode::Legacy?(solid?WalkMode::Block:WalkMode::OnTop):walkMode; }
    bool overhead() const { return object!=Object::None && movementMode()==WalkMode::Under; }
    // Match-only state; map files contain initial ownership and object type.
    int structureHealth=0;
    float buildRemaining=0, captureProgress=0;
    std::uint8_t capturingTeam=neutralTeam;
    // Native sprite proportions are shared by rendering, selection and collision.
    AnnihilationProtocol::Vec objectSize() const {
        const auto& asset = objectCatalog.at(static_cast<std::size_t>(object));
        const float scale = objectBaseScale * sizePercent / 100.f * (isStructure(object)&&!isTurretPlatform(object) ? 2.f : 1.f);
        return {asset.width * scale, asset.height * scale};
    }
    AnnihilationProtocol::Vec objectHalfExtents() const {
        const auto size = objectSize();
        if (rotation % 2 != 0) return {size.y / 2, size.x / 2};
        return {size.x / 2, size.y / 2};
    }
    int drawOrder=-1; // Logical draw layer, separate from the storage slot.
    int opacity=100; // Visual only; does not change collision.
    int terrainRotation=0, terrainUnderlayRotation=0; // Quarter turns.
    Terrain terrainUnderlay=Terrain::Grass; // Previous terrain of a placed prefab.
    int prefabId=0, terrainPrefabId=0; // Editor grouping, independent of destruction links.
    bool occupied() const { return object != Object::None || spawn != 0; }
    void clearObject() { const auto background = terrain; const bool painted=prefabTerrain; const int group=terrainPrefabId; const auto underlay=terrainUnderlay; const int angle=terrainRotation, underAngle=terrainUnderlayRotation; *this = Cell{}; terrain = background; prefabTerrain=painted; terrainPrefabId=group; terrainUnderlay=underlay; terrainRotation=angle; terrainUnderlayRotation=underAngle; }
    bool blocks() const { return object != Object::None && movementMode()==WalkMode::Block; }
};

inline void applyCreatorLayer(Cell& c,const CreatorLayer& layer) {
    if(c.object==Object::None||supportsTeamOwnership(c.object))return;
    if(isEntranceMarker(c.object)){c.solid=false;c.walkMode=WalkMode::OnTop;c.seeThrough=false;c.indestructible=true;c.linkGroup=0;c.slippery=c.sticky=c.canExplode=false;return;}
    if(layer.interactive){c.linkGroup=0;if(c.movementMode()==WalkMode::Under)c.walkMode=WalkMode::OnTop;return;}
    c.walkMode=layer.mode;c.solid=layer.mode==WalkMode::Block;
    c.seeThrough=layer.seeThrough;c.opacity=layer.opacity;
}

class MapData {
public:
    // Vereiste 21: 21. at least 2 default constructors
    // MapData() kiest de standaardafmetingen als de editor geen grootte opgeeft. Ook World() is zonder argumenten bruikbaar.
    MapData();
    // Vereiste 22: 22. at least 2 parameterized constructors
    // De editor kiest breedte en hoogte; de loader geeft ook de ingelezen cellen mee.
    MapData(int width, int height);
    MapData(int width, int height, const std::vector<Cell>& cells);
    int width() const { return columns; }
    int height() const { return rows; }
    void resize(int width, int height);
    int layers() const {return int(cells.size())/(columns*rows);}
    int objectRows() const {return rows*layers();}
    int physicalY(int y) const {return y%rows;}
    AnnihilationProtocol::Vec position(int x,int y,const Cell& c) const {return {float(x*tile+c.offsetX),float(physicalY(y)*tile+c.offsetY)};}
    void ensureLayers(int count);
    int freeObjectRow(int x,int y) const;
    int placeObject(int x,int y,Cell cell);
    const std::vector<BarrierBlock>& barriers() const {return barrierBlocks;}
    void addBarrier(BarrierBlock b);
    void eraseBarrier(BarrierBlock b,int prefabFilter=-1);
    void mergeBarriers(int prefabFilter=-1);
    void paintBarrierBlock(int x,int y,int step,bool erase,int prefabId=0);
    const std::vector<CreatorLayer>& creatorLayers() const { return objectLayers; }
    void prepareCreator();
    void migratePlacedTerrain();
    void setCreatorLayers(std::vector<CreatorLayer> layers);
    void setCreatorLayer(int layer,CreatorLayer style);
    int addCreatorLayer(bool interactive=false);
    bool deleteCreatorLayer(int layer);
    bool swapCreatorLayers(int first,int second);
    bool paintCreatorTile(int x,int y,Terrain terrain,int layer);
    int highestDrawOrder() const;

    PrefabParts prefabParts(int id) const;
    int groupObjects(const std::vector<std::pair<int,int>>& objects);
    MapData copyPrefab(int id) const;
    MapData copySelection(const std::vector<std::pair<int,int>>& coordinates, bool terrainOnly=false) const;
    bool canStampPrefab(const MapData& source,int x,int y,int dx=0,int dy=0) const;
    bool transformPrefab(int id,int quarterTurns,float factor);
    int topDrawOrder(int x,int y) const;
    std::size_t memoryBytes() const { return cells.size()*sizeof(Cell)+barrierBlocks.size()*sizeof(BarrierBlock)+objectLayers.size()*sizeof(CreatorLayer); }
    int stampPrefab(const MapData& source,int x,int y,int dx=0,int dy=0);
    bool movePrefab(int id,int dx,int dy);
    void removePrefab(int id,bool ungroup=false);
    bool prefabBounds(int& x0,int& y0,int& x1,int& y1) const;

    bool hasSpawn(int player) const;
    // Aantal unieke beschikbare spelersslots, ook voor toekomstige LAN-lobby.
    int playerCapacity() const;
    std::vector<std::uint8_t> spawnTeams() const;
    // Vereiste 23: 23. at least 2 copy constructors
    // movePrefab kopieert de kaart inclusief de vectoren voor een veilige proefplaatsing. Zie ook Registry in entity_registry.hpp.
    MapData(const MapData& other) = default;
    MapData& operator=(const MapData& other) = default;
    MapData(MapData&&) noexcept = default;
    MapData& operator=(MapData&&) noexcept = default;
    const Cell& at(int x, int y) const;
    // Vereiste 32: 32. useful getters and setters for member variables
    // at leest een cel; setCell wijzigt alleen een geldige cel binnen de kaart.
    void setCell(int x, int y, Cell cell);
    void validateDraft() const;
    void validate() const;
    void validateMatch() const;
    std::uint8_t spawnTeam(int player) const;
    static MapData teamScenario();
    static MapData combatArena();
    AnnihilationProtocol::Vec spawnPosition(int player = 1) const;
    static MapData training();
private:
    int freePrefabId() const;
    std::size_t index(int x, int y) const;
    int columns, rows;
    std::vector<Cell> cells;
    std::vector<BarrierBlock> barrierBlocks;
    std::vector<CreatorLayer> objectLayers;
};
}


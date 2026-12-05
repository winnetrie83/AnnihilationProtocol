// Vereiste 13: 13. correct protections (for header files)
// Voorkomt dubbele verwerking van dit headerbestand.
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
    RadarStation, OilRefinery, VehicleRepairCenter, Hospital, ElectronicsPlant, MetalProcessingPlant, MainBuilding, EnergyPlant, GatlingPlatform, CannonPlatform, RocketPlatform, FlamethrowerTank=591, MicrowaveTank=592 };
inline constexpr int objectSearchPadding=6, maxObjectLayers=16, maxBarrierBlocks=65535;
enum class WalkMode : std::uint8_t { Legacy, Under, OnTop, Block };
inline constexpr int maxPrefabId=65535;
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
    return int(object)>=shooterObjectStart || (object != Object::None && object < Object::LargeOilSpill) ||
           object == Object::BeigeOpenSandbag || object == Object::CrookedWire ||
           object == Object::StraightWire || isCombatUnit(object) || isStructure(object);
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
    WalkMode movementMode() const { return isStructure(object)||isCombatUnit(object)?WalkMode::Block:walkMode==WalkMode::Legacy?(solid?WalkMode::Block:WalkMode::OnTop):walkMode; }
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
    int prefabId=0, terrainPrefabId=0; // Editor grouping, independent of destruction links.
    bool occupied() const { return object != Object::None || spawn != 0; }
    void clearObject() { const auto background = terrain; const bool painted=prefabTerrain; const int group=terrainPrefabId; *this = Cell{}; terrain = background; prefabTerrain=painted; terrainPrefabId=group; }
    bool blocks() const { return object != Object::None && movementMode()==WalkMode::Block; }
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
    int layers() const {return int(cells.size())/(columns*rows);}
    int objectRows() const {return rows*layers();}
    int physicalY(int y) const {return y%rows;}
    AnnihilationProtocol::Vec position(int x,int y,const Cell& c) const {return {float(x*tile+c.offsetX),float(physicalY(y)*tile+c.offsetY)};}
    void ensureLayers(int count);
    int freeObjectRow(int x,int y) const;
    int placeObject(int x,int y,Cell cell);
    const std::vector<BarrierBlock>& barriers() const {return barrierBlocks;}
    void addBarrier(BarrierBlock b);
    void eraseBarrier(BarrierBlock b);
    PrefabParts prefabParts(int id) const;
    int groupObjects(const std::vector<std::pair<int,int>>& objects);
    MapData copyPrefab(int id) const;
    int stampPrefab(const MapData& source,int x,int y,int dx=0,int dy=0);
    bool movePrefab(int id,int dx,int dy);
    void removePrefab(int id,bool ungroup=false);
    bool prefabBounds(int& x0,int& y0,int& x1,int& y1) const;

    bool hasSpawn(int player) const;
    // Aantal unieke beschikbare spelersslots, ook voor toekomstige LAN-lobby.
    int playerCapacity() const;
    std::vector<std::uint8_t> spawnTeams() const;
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
    std::uint8_t spawnTeam(int player) const;
    static MapData teamScenario();
    AnnihilationProtocol::Vec spawnPosition(int player = 1) const;
    static MapData training();
private:
    int freePrefabId() const;
    std::size_t index(int x, int y) const;
    int columns, rows;
    std::vector<Cell> cells;
    std::vector<BarrierBlock> barrierBlocks;
};
}

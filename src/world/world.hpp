#pragma once
#include "tank.hpp"
#include "structure_specs.hpp"
#include "map_data.hpp"
#include "entity_registry.hpp"
#include "player_roster.hpp"
#include "game_events.hpp"
#include "collision.hpp"
#include "mask_catalog.hpp"
#include "spatial_grid.hpp"
#include <vector>
#include <set>
namespace Battlefield {
using AnnihilationProtocol::Vec;
using Vehicles::Input; using Vehicles::TankType; using Weapons::Shot;
using Entities::EntityId; using Entities::PlayerId;
struct PassengerInput { float aim=0; bool aimChanged=false, fire=false; };
struct PlayerInput { PlayerId player=0; Input input; };
struct Salvage { Vec pos; int amount; Economy::ResourceType type=Economy::ResourceType::Credits; };
struct RepairBeam { Vec from,to; bool repairing=false; EntityId source=0; };
struct CombatSignal { Vec pos; std::uint8_t team; float radius; unsigned tick; bool distress; bool headquarters=false; };
struct PlantedCharge {
    int site;
    Vec pos;
    std::uint8_t team;
    PlayerId owner;
    double remaining=5.0;
};
struct Grenade {Vec from,to; std::uint8_t team; PlayerId owner; bool smoke; float elapsed=0.f;};
struct SmokeZone {Vec pos; float remaining=5.f;};
struct ScorchMark {Vec pos;float remaining=6.f;};
struct FireZone {Vec pos; std::uint8_t team; PlayerId owner; float remaining=3.f;};
enum class TeamOrderType { Attack, Defend, Repair, Reinforce, Capture, Spotted, Retreat, Count };
inline const char* teamOrderName(TeamOrderType type){
    constexpr const char* names[]={"Attack here","Defend here","Need repairs","Need reinforcements","Capture objective","Enemy spotted","Retreat"};
    return unsigned(type)<unsigned(TeamOrderType::Count)?names[unsigned(type)]:"Unknown";
}
struct TeamOrder { Vec pos; std::uint8_t team; PlayerId issuer; TeamOrderType type; unsigned tick; };
struct Impact { Vec position; float age=0.f; };
enum class Action { Interact, Reload, Sentry, Mine, CycleClass, MainTurret, SecondaryTurret, Passenger, PassengerReload, Grenade };
// Vereiste 3: 3. useful and correct encapsulation (explain why)
// World houdt de kaart, eenheden, spelers en projectielen private.
// Andere onderdelen lezen de toestand via const-referenties, bijvoorbeeld units(),
// of vragen een wijziging via publieke functies zoals command() en deployPlayer().
// Zo kunnen de spelregels op een centrale plaats worden toegepast en kan de UI
// de interne toestand niet rechtstreeks aanpassen.
// Vereiste 6: 6. useful and correct object composition (explain why)
// World bevat de kaart, Registry, Roster en SpatialGrid als memberobjecten.
// Deze onderdelen worden samen met World aangemaakt en vernietigd.
// Elk onderdeel heeft een eigen taak; World gebruikt ze samen voor de simulatie.
// spriteMasks verwijst daarentegen naar de MaskCatalog in GameAssets;
// World is geen eigenaar van dat object.
// Vereiste 36: 36. everything in one or more self-made useful namespace(s)
// Battlefield groepeert World en MapData. Vehicles levert de tankmodellen en UI leest de simulatie via de publieke interface.
class World {
public:
    // Vereiste 21: 21. at least 2 default constructors
    // World() start met een trainingskaart zonder externe maskers. Het tweede voorbeeld is MapData() in map_data.hpp.
    World();
    explicit World(const Physics::MaskCatalog& masks);
    const Cell& at(int x,int y) const {return map.at(x,y);}
    const MapData& mapData() const{return map;}
    void loadMap(const MapData& newMap,int playerNumber=1);
    int playerCapacity() const{return originalMap.playerCapacity();}
    void loadMatch(const MapData& newMap,int playerNumber=1);
    void loadTraining(); void loadArena(); void resetBattlefield();
    bool blocked(Vec p,float r,EntityId ignore=0,EntityId ignore2=0) const;
    bool blockedUnit(const CombatUnit& unit,Vec p,float angle,EntityId ignore=0) const;
    Physics::Collider collider(const CombatUnit& unit,Vec p,float angle) const;
    Physics::Collider objectCollider(const Cell& c,int x,int y) const;
    Physics::Collider collider(const CombatUnit& unit) const {
        return collider(unit,unit.pos,isTank(unit.type)?unit.heading:unit.aim);
    }
    void step(Input input,float dt,PassengerInput passenger={});
    void stepPlayers(const std::vector<PlayerInput>& inputs,float dt,PassengerInput testPassenger={});
    bool addPlayer(PlayerId id,int spawnSlot,std::uint8_t team,Object infantryClass=Object::RifleSoldier);
    const Players::PlayerState& playerState(PlayerId id) const {return players.at(id);}
    unsigned playerCount() const;
    void setCallsign(PlayerId id,const std::string& value){if(players.contains(id))players.at(id).callsign=value;}
    bool hasPlayer(PlayerId id) const{return players.contains(id);}
    void beginDeployment(PlayerId id);
    bool needsDeployment(PlayerId id) const;
    const char* deployPlayer(PlayerId id,Object type,Object vehicle=Object::None);
    bool canRedeploy(PlayerId id) const;
    bool hasHQ(std::uint8_t team) const {return teamHasStructure(team,Object::MainBuilding);}
    void startLanMatch(const MapData& newMap,const std::vector<std::uint8_t>& teams,PlayerId localId);
    PlayerId localId() const{return localPlayerId;}
    void setInitialResources(const Economy::ResourceCost& stock){for(auto& pile:teamResources)pile.resetTo(stock);for(auto& income:passiveIncome)income.fill(0.f);}
    int resources(std::uint8_t team,Economy::ResourceType type=Economy::ResourceType::Credits) const {return team<teamResources.size()?teamResources[team].amount(type):0;}
    float incomeRate(std::uint8_t team,Economy::ResourceType type) const;
    bool canAfford(std::uint8_t team,const Economy::ResourceCost& cost) const {return team<teamResources.size()&&teamResources[team].canAfford(cost); }
    bool repairSelected() const { return !inTank() && isEngineer(controlled().type) && localPlayer().repairSelected; }
    const std::vector<RepairBeam>& repairBeams() const {return beams;}
    const std::vector<Salvage>& salvage() const {return pickups;}

    const char* command(PlayerId player,Action action,float aim=0);
    const Players::PlayerState& localPlayer() const{return players.at(localPlayerId);}
    bool nearFriendlyHQ() const{return structuresInRange(team(),Object::MainBuilding,playerPosition(),spawnRadius)>0;}
    bool inTank() const{return localPlayer().vehicle!=0;}
    const CombatUnit& infantry() const{return registry.at(localPlayer().infantry);}
    const CombatUnit& controlled() const{return registry.at(localPlayer().controlled());}
    const CombatUnit& entity(EntityId id) const{return registry.at(id);}
    Vec playerPosition() const{return controlled().pos;}
    float playerRadius() const{return controlled().radius();}
    const char* playerName() const;
    const CombatUnit* nearbyTank() const;
    const CombatUnit* nearbySentry() const{return nearbySentry(localPlayer());}
    bool nearbyLoot() const { return nearbyLoot(localPlayer())>=0; }
    int interactionLoot(PlayerId id) const {return players.contains(id)?nearbyLoot(players.at(id)):-1;}
    EntityId interactionSentry(PlayerId id) const {const auto* u=players.contains(id)?nearbySentry(players.at(id)):nullptr;return u?u->id:0;}
    EntityId interactionTank(PlayerId id) const {const auto* u=players.contains(id)?nearbyTank(players.at(id),true):nullptr;return u?u->id:0;}
    const char* interact();
    const char* deploySentry(float aim);
    const char* deployMine(float aim);
    bool inMammoth() const{return inTank()&&controlled().type==Object::MammothTank;}
    bool secondarySelected() const{return inMammoth()&&(localPlayer().passenger||controlled().crew.driverSlot()==Vehicles::TurretSlot::Secondary);}
    bool hasPassenger() const{return inMammoth()&&controlled().crew.passenger()!=0;}
    const char* selectTurret(Vehicles::TurretSlot slot);
    bool enterPassenger(unsigned playerId);
    bool leavePassenger(unsigned playerId);
    const char* toggleLocalPassenger();
    void reloadPassenger();
    Vec playerAimOrigin() const;
    const Weapons::Ammunition& passengerAmmo() const{return controlled().secondary.ammo;}
    const Weapons::Ammunition& mainTankAmmo() const{return controlled().nextMainAmmo();}
    const Weapons::Ammunition& playerAmmo() const{return secondarySelected()?passengerAmmo():controlled().usableMainAmmo();}
    const char* reloadWeapon();
    bool hasSentry() const{return localPlayer().sentry;}
    int mineCount() const{return localPlayer().mines;}
    std::uint8_t team() const{return localPlayer().team;}
    const std::vector<Shot>& projectiles() const{return shots;}
    const std::vector<CombatUnit>& units() const{return registry.all();}
    const std::vector<Mine>& mines() const{return minesPlaced;}
    int playerHealth() const{return controlled().health;}
    int maxPlayerHealth() const{return unitSpec(controlled().type).health;}
    int structureAt(Vec position) const;
    const char* startConstruction(PlayerId player,int index);
    const Cell* structureCell(int index) const;
    // Vereiste 32: 32. useful getters and setters for member variables
    // De AI kan de bestaande lijst lezen zonder de index van de simulatie te wijzigen.
    const std::vector<int>& structureIndices() const { return structureCells; }
    const std::vector<PlantedCharge>& charges() const { return plantedCharges; }
    int structureStacks(std::uint8_t team,Object type) const;
    float energyMultiplier(std::uint8_t team) const;
    bool radarOnline(std::uint8_t team) const;
    bool matchFinished() const{return matchEnded;}
    int winningTeam() const{return winner;}
    bool teamEliminated(std::uint8_t team) const{return team<neutralTeam&&eliminated[team];}
    float vehicleSpeedMultiplier(std::uint8_t team) const;
    void setPlayerTeam(std::uint8_t team);
    unsigned shotCount() const{return fired;}
    unsigned destroyedCount() const{return destroyed;}
    const std::vector<Impact>& impacts() const{return activeImpacts;}
    const Engine::Metrics& metrics() const{return lastMetrics;}
    const std::vector<Engine::Event>& events() const{return pendingEvents;}
    const std::vector<CombatSignal>& combatSignals() const {return signals;}
    const std::vector<Grenade>& grenades() const{return thrownGrenades;}
    const std::vector<SmokeZone>& smokeZones() const{return smokeFields;}
    bool inSmoke(Vec pos) const;
    const std::vector<ScorchMark>& scorchMarks() const{return scorches;}
    const std::vector<FireZone>& fireZones() const{return groundFires;}
    const std::vector<TeamOrder>& teamOrders() const{return orders;}
    const char* issueTeamOrder(PlayerId id,TeamOrderType type,Vec pos);
    unsigned simulationTicks()const{return lastMetrics.ticks;}
    bool clearShot(Vec from,Vec to,int targetSite=-1) const;
    bool concealed(Vec p) const;
    std::set<std::pair<int,int>> fadedPrefabLayers(std::uint8_t team) const;
    float surfaceSpeed(Vec p) const;
    bool slipperySurface(Vec p) const;
    Vec surfaceMotion(CombatUnit& u,Vec desired,float dt) const;
    static Physics::Collider barrierCollider(const BarrierBlock& b){return Physics::rectangle({b.x+b.w*.5f,b.y+b.h*.5f},{b.w*.5f,b.h*.5f},0);}

    void clearEvents(){pendingEvents.clear();}
private:
    const Physics::MaskCatalog* spriteMasks=nullptr; // GameAssets outlives World.
    MapData map,originalMap; int localSpawnSlot=1;
    PlayerId localPlayerId=1;
    Entities::Registry registry; Physics::SpatialGrid grid; Players::Roster players;
    // Static barriers are indexed once per match; each query visits only intersecting buckets.
    static constexpr int barrierBucketSize=128;
    int barrierColumns=1,barrierRows=1;
    std::vector<std::vector<std::size_t>> barrierBuckets;
    void indexBarriers();
    template<class Visitor> void visitBarriers(Vec from,Vec to,float padding,Visitor visit) const {
        if(barrierBuckets.empty())return;
        auto coord=[](float p,int count){return std::clamp(int(p/barrierBucketSize),0,count-1);};
        const int x0=coord(std::min(from.x,to.x)-padding,barrierColumns);
        const int x1=coord(std::max(from.x,to.x)+padding,barrierColumns);
        const int y0=coord(std::min(from.y,to.y)-padding,barrierRows);
        const int y1=coord(std::max(from.y,to.y)+padding,barrierRows);
        for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x)
            for(auto index:barrierBuckets[y*barrierColumns+x]){
                const auto& b=map.barriers()[index];
                // A merged rectangle may occupy multiple buckets; test it only once.
                if(x==std::max(x0,b.x/barrierBucketSize)&&y==std::max(y0,b.y/barrierBucketSize))visit(b);
            }
    }
    std::vector<unsigned char> objectHits;
    std::vector<int> respawningLoot;
    int collisionPadding=3; // 256 px structure canvas at 200% plus cell offset
    std::vector<Impact> activeImpacts;
    std::array<Economy::ResourceStockpile,14> teamResources{};
    std::array<std::array<float,Economy::resourceCount>,14> passiveIncome{};
    std::vector<Salvage> pickups;
    void stepResources(float dt);
    std::vector<Shot> shots; std::vector<Mine> minesPlaced;
    std::vector<Engine::Event> pendingEvents;
    // Presentation only. Suppress repeated alerts, never change simulation decisions.
    std::array<unsigned,neutralTeam> hqAlertTick{};
    std::set<std::pair<std::int64_t,unsigned>> contestedSites;
    void notify(Engine::EventType type,Vec position,unsigned team,PlayerId player=0,unsigned variant=0);
    void collectResource(PlayerId player,Vec position,Economy::ResourceType type,int amount);
    std::vector<CombatSignal> signals;
    std::vector<FireZone> groundFires;
    std::vector<ScorchMark> scorches;
    std::vector<PlantedCharge> plantedCharges;
    const char* plantCharge(Players::PlayerState& player, float aim);
    void stepCharges(float dt);
    std::vector<Grenade> thrownGrenades;
    std::vector<SmokeZone> smokeFields;
    const char* throwGrenade(Players::PlayerState& player,float aim);
    void stepGrenades(float dt);
    std::vector<TeamOrder> orders;
    float fireDamageClock=0.f;
    void igniteGround(Vec pos,std::uint8_t team,PlayerId owner);
    void stepGroundFire(float dt);
    void signal(Vec p,std::uint8_t team,float radius,bool distress,bool headquarters=false);
    mutable Engine::Metrics counters{}; Engine::Metrics lastMetrics{};
    unsigned fired=0,destroyed=0;
    Players::PlayerState& local(){return players.at(localPlayerId);}
    CombatUnit& soldier(const Players::PlayerState& player){return registry.at(player.infantry);}
    CombatUnit& active(const Players::PlayerState& player) {
        return registry.at(player.controlled());
    }
    const CombatUnit& soldier(const Players::PlayerState& player) const{return registry.at(player.infantry);}
    const CombatUnit& active(const Players::PlayerState& player) const{return registry.at(player.controlled());}
    bool secondarySelected(const Players::PlayerState& player) const;
    int teamStructureCount(std::uint8_t team,Object type) const;
    bool teamHasStructure(std::uint8_t team,Object type) const { return teamStructureCount(team,type)>0; }
    int structuresInRange(std::uint8_t team,Object type,Vec position,float range) const;
    bool findSpawn(std::uint8_t team,CombatUnit& unit,const Vec* nearbyHQ=nullptr) const;
    void stepStructures(float dt);
    void checkMatchResult();
    bool competitive=false,matchEnded=false;
    int winner=-1;
    std::array<bool,14> eliminated{};
    std::vector<int> structureCells;
    std::array<std::array<int,8>,14> structureCounts{};
    void refreshStructureCounts();
    const CombatUnit* nearbyTank(const Players::PlayerState& player,bool allowPassenger) const;
    const CombatUnit* nearbySentry(const Players::PlayerState& player) const;
    void ejectDestroyedCrews();
    const char* interact(Players::PlayerState& player);
    bool exitTank(Players::PlayerState& player);
    const char* reloadWeapon(Players::PlayerState& player);
    const char* deploySentry(Players::PlayerState& player,float aim);
    const char* deployMine(Players::PlayerState& player,float aim);
    const char* selectTurret(Players::PlayerState& player,Vehicles::TurretSlot slot);
    EntityId addUnit(CombatUnit unit);
    void emit(Engine::EventType type,Vec p,EntityId id=0,PlayerId player=0,Weapons::ProjectileType projectile=Weapons::ProjectileType::Pistol,float heading=0.f,unsigned variant=0,float scale=1.f,unsigned team=neutralTeam);
    void damageUnit(CombatUnit& unit,int damage,PlayerId attacker=0,Weapons::ProjectileType cause=Weapons::ProjectileType::Pistol,float heading=0.f);
    void damageObject(int index,int damage,std::uint8_t attackerTeam,PlayerId attacker=0);
    int nearbyLoot(const Players::PlayerState& player) const;
    void finishLoot(int index,bool opened,std::uint8_t team,PlayerId opener=0);
    void stepLoot(float dt);
    void explodeProp(Vec p);
    void destroyLinked(int group);
    void repair(Players::PlayerState& player,float dt);
    std::vector<RepairBeam> beams;
    bool outside(const Physics::Collider& shape) const;
    int blockingObject(Vec p,float r) const;
    int blockingObject(const Physics::Collider& shape) const;
    bool unitBlocked(const Physics::Collider& shape,EntityId ignore=0,EntityId ignore2=0) const;
    bool unitPathClear(const CombatUnit& unit,Vec from,Vec to,float angle,EntityId ignore=0) const;
    struct ShotHit { float fraction; EntityId target; int object; };
    ShotHit traceShot(const Shot& shot,Vec from,Vec to);
    void damageHit(const Shot& shot,EntityId target,int object,float strength);
    bool advanceShot(Shot& shot,Vec from,Vec to);
    void fireAreaBeam(Shot shot,float range,float width);
    void stepAreaBeam(Shot& shot,float dt);
    bool launchShot(Shot& shot,Vec origin);
    void stepShots(float dt); void stepMines(float dt); void stepUnits(float dt);
    void checkEmptyTrigger(Players::PlayerState& player,bool fire);
    void stepMicrowaveHeat(float dt);
    void stepCombatStatus(float dt);
    void stepInfantry(Players::PlayerState& player,Input input,float dt);
    void stepMounted(Players::PlayerState& player,Input input,PassengerInput passenger,float dt);
    bool fireTankWeapon(CombatUnit& unit,Vehicles::TurretSlot slot,float interval,float speed,float range,int damage);
    bool fireInfantry(CombatUnit& unit,const Vec* target=nullptr);
    void spawnUnits();
};
}


#pragma once
#include "tank.hpp"
#include "map_data.hpp"
#include "entity_registry.hpp"
#include "player_roster.hpp"
#include "game_events.hpp"
#include "collision.hpp"
#include "mask_catalog.hpp"
#include "spatial_grid.hpp"
#include <vector>
namespace Battlefield {
using AnnihilationProtocol::Vec;
using Vehicles::Input; using Vehicles::TankType; using Weapons::Shot;
using Entities::EntityId; using Entities::PlayerId;
struct PassengerInput { float aim=0; bool aimChanged=false, fire=false; };
struct PlayerInput { PlayerId player=0; Input input; };
struct Salvage { Vec pos; int amount; Economy::ResourceType type=Economy::ResourceType::Credits; };
struct RepairBeam { Vec from,to; bool repairing=false; EntityId source=0; };
struct ProductionOrder { int x,y; Object type; std::uint8_t team; float remaining; };
struct Impact { Vec position; float age=0.f; };
enum class Action { Interact, Reload, Sentry, Mine, CycleClass, MainTurret, SecondaryTurret, Passenger, PassengerReload };
// Vereiste 3: 3. useful and correct encapsulation (explain why)
// Only World mutates simulation state. Callers receive const views or validated commands.
// Vereiste 6: 6. useful and correct object composition (explain why)
// World owns the entity registry, player roster and spatial grid.
// Vereiste 36: 36. everything in one or more self-made useful namespace(s)
class World {
public:
    World();
    explicit World(const Physics::MaskCatalog& masks);
    const Cell& at(int x,int y) const {return map.at(x,y);}
    const MapData& mapData() const{return map;}
    void loadMap(const MapData& newMap,int playerNumber=1);
    int playerCapacity() const{return map.playerCapacity();}
    void loadMatch(const MapData& newMap,int playerNumber=1);
    float efficiency(unsigned team) const;
    int constructionSiteAt(PlayerId id,Vec point) const;
    bool siteInRange(PlayerId id,int index) const;
    void loadTraining(); void resetBattlefield();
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
    bool hasPlayer(PlayerId id) const{return players.contains(id);}
    void beginDeployment(PlayerId id);
    bool needsDeployment(PlayerId id) const;
    const char* deployPlayer(PlayerId id,Object type);
    int resources(std::uint8_t team,Economy::ResourceType type=Economy::ResourceType::Credits) const {return team<teamResources.size()?teamResources[team].amount(type):0;}
    bool canAfford(std::uint8_t team,const Economy::ResourceCost& cost) const {return team<teamResources.size()&&teamResources[team].canAfford(cost); }
    bool repairSelected() const { return !inTank() && isEngineer(controlled().type) && localPlayer().repairSelected; }
    const std::vector<RepairBeam>& repairBeams() const {return beams;}
    const std::vector<ProductionOrder>& production() const {return orders;}
    int nearbyProducer(PlayerId id) const;
    const char* orderUnit(PlayerId id,Object type);
    const char* cancelOrder(PlayerId id);
    static Economy::ResourceCost productionCost(Object type);
    static Economy::ResourceCost constructionCost(Object type);
    const char* constructionError(PlayerId id,Object type,int x,int y,int rotation) const;
    const char* construct(PlayerId id,Object type,int x,int y,int rotation);
    const std::vector<Salvage>& salvage() const {return pickups;}

    const char* command(PlayerId player,Action action,float aim=0);
    const Players::PlayerState& localPlayer() const{return players.at(1);}
    bool inTank() const{return localPlayer().vehicle!=0;}
    const CombatUnit& infantry() const{return registry.at(localPlayer().infantry);}
    const CombatUnit& controlled() const{return registry.at(localPlayer().controlled());}
    const CombatUnit& entity(EntityId id) const{return registry.at(id);}
    Vec playerPosition() const{return controlled().pos;}
    float playerRadius() const{return controlled().radius();}
    const char* playerName() const;
    const CombatUnit* nearbyTank() const;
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
    const Weapons::Ammunition& playerAmmo() const{return secondarySelected()?passengerAmmo():controlled().nextMainAmmo();}
    const char* reloadWeapon();
    bool hasSentry() const{return localPlayer().sentry;}
    int mineCount() const{return localPlayer().mines;}
    std::uint8_t team() const{return localPlayer().team;}
    const std::vector<Shot>& projectiles() const{return shots;}
    const std::vector<CombatUnit>& units() const{return registry.all();}
    const std::vector<Mine>& mines() const{return minesPlaced;}
    int playerHealth() const{return controlled().health;}
    int maxPlayerHealth() const{return unitSpec(controlled().type).health;}
    void setPlayerTeam(std::uint8_t team);
    unsigned shotCount() const{return fired;}
    unsigned destroyedCount() const{return destroyed;}
    const std::vector<Impact>& impacts() const{return activeImpacts;}
    const Engine::Metrics& metrics() const{return lastMetrics;}
    const std::vector<Engine::Event>& events() const{return pendingEvents;}
    void clearEvents(){pendingEvents.clear();}
private:
    const Physics::MaskCatalog* spriteMasks=nullptr; // GameAssets outlives World.
    MapData map,originalMap; int localSpawnSlot=1;
    Entities::Registry registry; Physics::SpatialGrid grid; Players::Roster players;
    std::vector<unsigned char> objectHits;
    int collisionPadding=2;
    std::vector<Impact> activeImpacts;
    std::array<Economy::ResourceStockpile,14> teamResources{};
    std::vector<Salvage> pickups;
    void stepResources(float dt);
    std::vector<Shot> shots; std::vector<Mine> minesPlaced;
    std::vector<Engine::Event> pendingEvents;
    mutable Engine::Metrics counters{}; Engine::Metrics lastMetrics{};
    unsigned fired=0,destroyed=0;
    Players::PlayerState& local(){return players.at(1);}
    CombatUnit& soldier(const Players::PlayerState& player){return registry.at(player.infantry);}
    CombatUnit& active(const Players::PlayerState& player) {
        return registry.at(player.controlled());
    }
    const CombatUnit& soldier(const Players::PlayerState& player) const{return registry.at(player.infantry);}
    const CombatUnit& active(const Players::PlayerState& player) const{return registry.at(player.controlled());}
    bool secondarySelected(const Players::PlayerState& player) const;
    const CombatUnit* nearbyTank(const Players::PlayerState& player,bool allowPassenger) const;
    const char* interact(Players::PlayerState& player);
    bool exitTank(Players::PlayerState& player);
    const char* reloadWeapon(Players::PlayerState& player);
    const char* deploySentry(Players::PlayerState& player,float aim);
    const char* deployMine(Players::PlayerState& player,float aim);
    const char* selectTurret(Players::PlayerState& player,Vehicles::TurretSlot slot);
    EntityId addUnit(CombatUnit unit);
    void emit(Engine::EventType type,Vec p,EntityId id=0,PlayerId player=0,Weapons::ProjectileType projectile=Weapons::ProjectileType::Pistol,float heading=0.f);
    void damageUnit(CombatUnit& unit,int damage,PlayerId attacker=0);
    void damageObject(int index,int damage,unsigned attackerTeam);
    void stepBuildings(float dt);
    void repair(Players::PlayerState& player,float dt);
    void stepProduction(float dt);
    void stepCapture(float dt);
    std::vector<RepairBeam> beams;
    // Vereiste 45: 45. useful container class
    // De vector bewaart de wachtrijen in volgorde van bestelling en laat annuleren toe.
    std::vector<ProductionOrder> orders;
    std::array<std::array<float,Economy::resourceCount>,14> incomeRemainder{};
    float incomeTime=0;
    float serviceTime=0;
    bool outside(const Physics::Collider& shape) const;
    int blockingObject(Vec p,float r) const;
    int blockingObject(const Physics::Collider& shape) const;
    bool unitBlocked(const Physics::Collider& shape,EntityId ignore=0,EntityId ignore2=0) const;
    bool unitPathClear(const CombatUnit& unit,Vec from,Vec to,float angle,EntityId ignore=0) const;
    bool advanceShot(Shot& shot,Vec from,Vec to);
    void launchShot(Shot shot,Vec origin);
    void stepShots(float dt); void stepMines(float dt); void stepUnits(float dt);
    void stepInfantry(Players::PlayerState& player,Input input,float dt);
    void stepMounted(Players::PlayerState& player,Input input,PassengerInput passenger,float dt);
    bool fireTankWeapon(CombatUnit& unit,Vehicles::TurretSlot slot,float interval,float speed,float range,int damage);
    bool fireInfantry(CombatUnit& unit);
    void spawnUnits();
};
}

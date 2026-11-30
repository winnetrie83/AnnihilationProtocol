#pragma once
#include "tank.hpp"
#include "map_data.hpp"
#include "combat_units.hpp"
#include <memory>
#include <cstdint>
#include <vector>

namespace Battlefield {
using AnnihilationProtocol::Vec;
using Vehicles::Input;
using Vehicles::TankType;
using Vehicles::Tank;
using Weapons::Shot;
struct PassengerInput { float aim=0; bool aimChanged=false, fire=false; };
struct Impact { Vec position; float age = 0.f; };
class World {
public:
    World();
    const Cell& at(int x, int y) const { return map.at(x,y); }
    const MapData& mapData() const { return map; }
    void loadMap(const MapData& newMap, int playerNumber = 1);
    int playerCapacity() const { return map.playerCapacity(); }
    void loadTraining();
    bool blocked(Vec position, float radius) const;
    void step(Input input, float dt, PassengerInput passenger={});
    void resetBattlefield();
    bool inTank() const { return driving; }
    const Tank& player() const { return *tank; }
    const CombatUnit& infantry() const { return soldier; }
    Vec playerPosition() const;
    float playerRadius() const;
    const char* playerName() const;
    const CombatUnit* nearbyTank() const;
    const char* interact();
    const char* deploySentry(float aim);
    const char* deployMine(float aim);
    void cycleWeapon();
    bool inMammoth() const { return driving && tank->type()==TankType::Mammoth; }
    bool secondarySelected() const { return inMammoth() && crew.driverSlot()==Vehicles::TurretSlot::Secondary; }
    bool hasPassenger() const { return inMammoth() && crew.passenger()!=0; }
    const char* selectTurret(Vehicles::TurretSlot slot);
    bool enterPassenger(unsigned playerId);
    bool leavePassenger(unsigned playerId);
    const char* toggleLocalPassenger();
    void reloadPassenger();
    Vec playerAimOrigin() const;
    CombatUnit mountedUnit() const;
    const Weapons::Ammunition& passengerAmmo() const { return secondary.ammo; }
    const Weapons::Ammunition& mainTankAmmo() const { return tankAmmo; }
    const Weapons::Ammunition& playerAmmo() const { return driving ? (secondarySelected()?secondary.ammo:tankAmmo) : soldier.ammo; }
    const char* reloadWeapon();
    bool hasSentry() const { return sentryAvailable; }
    int mineCount() const { return engineerMines; }
    std::uint8_t team() const { return playerTeam; }
    const std::vector<Shot>& projectiles() const { return shots; }
    const std::vector<CombatUnit>& units() const { return combatants; }
    const std::vector<Mine>& mines() const { return minesPlaced; }
    int playerHealth() const { return driving ? tankHealth : soldier.health; }
    int maxPlayerHealth() const;
    void setPlayerTeam(std::uint8_t team) { if (!driving && soldier.alive()) { playerTeam=team%14; soldier.team=playerTeam; } }
    unsigned shotCount() const { return fired; }
    const std::vector<Impact>& impacts() const { return activeImpacts; }
    unsigned destroyedCount() const { return destroyed; }
private:
    MapData map;
    MapData originalMap;
    std::vector<unsigned char> objectHits;
    std::vector<Impact> activeImpacts;
    unsigned destroyed = 0;
    int blockingObject(Vec position, float radius) const;
    void damageObject(int index);
    std::vector<CombatUnit> combatants;
    std::vector<Mine> minesPlaced;
    std::uint8_t playerTeam=0;
    int tankHealth=110;
    CombatUnit soldier{Object::RifleSoldier,{},0};
    Weapons::Ammunition tankAmmo{Weapons::ProjectileType::CannonShell};
    Vehicles::SecondaryTurret secondary;
    Vehicles::MammothCrew crew;
    std::array<Weapons::Ammunition,5> infantryAmmo{{
        Weapons::Ammunition(Weapons::ProjectileType::Pistol),
        Weapons::Ammunition(Weapons::ProjectileType::ShotgunPellet),
        Weapons::Ammunition(Weapons::ProjectileType::Rifle),
        Weapons::Ammunition(Weapons::ProjectileType::BazookaRocket),
        Weapons::Ammunition(Weapons::ProjectileType::Pistol)
    }};
    bool driving=false, sentryAvailable=true;
    int engineerMines=3;
    void stepInfantry(Input input,float dt);
    void stepMounted(Input input,PassengerInput passenger,float dt);
    bool fireTankWeapon(TankType type,Vehicles::TurretSlot slot,Vec pos,float heading,float aim,float size,
                        std::uint8_t team,bool playerShot,Weapons::Ammunition& ammo,float& cooldown,
                        float interval,float speed,float range,int damage);
    bool exitTank();
    void selectTank(TankType type);
    void spawnUnits();
    void stepUnits(float dt);
    bool hitUnit(const Shot& shot);
    bool unitBlocked(Vec position, float radius, const CombatUnit* ignore=nullptr) const;
    void stepMines(float dt);
    void detonateMine(std::size_t index, Vec position);
    Vec spawn{};
    std::unique_ptr<Tank> tank;
    std::vector<Shot> shots;
    unsigned fired = 0;
};
} // namespace Battlefield

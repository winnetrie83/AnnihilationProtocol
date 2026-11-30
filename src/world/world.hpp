// Vereiste 13: 13. correct protections (for header files)
// Voorkomt dubbele definities bij herhaalde includes.
#pragma once
#include "tank.hpp"
#include "map_data.hpp"
#include "combat_units.hpp"
#include <memory>
#include <cstdint>
#include <vector>

// Vereiste 36: 36. everything in one or more self-made useful namespace(s)
// Battlefield groepeert kaart en simulatie; Vehicles groepeert tanks, Weapons
// projectielen, Rendering de weergave en UI de menu's. Zo blijven namen gescheiden.
namespace Battlefield {
using AnnihilationProtocol::Vec;
using Vehicles::Input;
using Vehicles::TankType;
using Vehicles::Tank;
using Weapons::Shot;
struct PassengerInput { float aim=0; bool aimChanged=false, fire=false; };
struct Impact { Vec position; float age = 0.f; };
// Vereiste 3: 3. useful and correct encapsulation (explain why)
// Alleen World kan de tank, projectielen en schotenteller wijzigen; de renderer
// krijgt read-only toegang zodat hij de simulatieregels niet kan omzeilen.
class World {
public:
    // Vereiste 21: 21. at least 2 default constructors
    // World maakt de trainingskaart; GameAssets laadt de standaardspeltextures.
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
    const Tank& player() const { return *tank; } // only for mounted rendering
    const CombatUnit& infantry() const { return soldier; }
    Vec playerPosition() const;
    float playerRadius() const;
    const char* playerName() const;
    const CombatUnit* nearbyTank() const;
    const char* interact();
    const char* deploySentry(float aim);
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
    std::uint8_t team() const { return playerTeam; }
    const std::vector<Shot>& projectiles() const { return shots; }
    const std::vector<CombatUnit>& units() const { return combatants; }
    int playerHealth() const { return driving ? tankHealth : soldier.health; }
    int maxPlayerHealth() const;
    void setPlayerTeam(std::uint8_t team) { if (!driving && soldier.alive()) { playerTeam=team%14; soldier.team=playerTeam; } }
    unsigned shotCount() const { return fired; }
    const std::vector<Impact>& impacts() const { return activeImpacts; }
    unsigned destroyedCount() const { return destroyed; }
private:
    MapData map;
    MapData originalMap; // Unmodified copy for training reset.
    std::vector<unsigned char> objectHits;
    std::vector<Impact> activeImpacts;
    unsigned destroyed = 0;
    int blockingObject(Vec position, float radius) const;
    void damageObject(int index);
    std::vector<CombatUnit> combatants;
    std::uint8_t playerTeam=0;
    int tankHealth=110; // current vehicle health, separate from infantry health
    CombatUnit soldier{Object::RifleSoldier,{},0};
    Weapons::Ammunition tankAmmo{Weapons::ProjectileType::CannonShell};
    Vehicles::SecondaryTurret secondary;
    Vehicles::MammothCrew crew;
    // F3 is a test weapon selector: each weapon keeps its own ammunition.
    std::array<Weapons::Ammunition,4> infantryAmmo{{
        Weapons::Ammunition(Weapons::ProjectileType::Pistol),
        Weapons::Ammunition(Weapons::ProjectileType::ShotgunPellet),
        Weapons::Ammunition(Weapons::ProjectileType::Rifle),
        Weapons::Ammunition(Weapons::ProjectileType::BazookaRocket)
    }};
    bool driving=false, sentryAvailable=true;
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
    Vec spawn{};
    // Vereiste 6: 6. useful and correct object composition (explain why)
    // World bezit de tank, projectielen en cellen; hun levensduur volgt de wereld.
    // De unieke eigenaar van de actieve tank ruimt deze bij een wissel automatisch op.
    // unique_ptr beheert de enige actieve tank; een tweede toepassing volgt later.
    std::unique_ptr<Tank> tank;
    // Vereiste 45: 45. useful container class
    // De vector shots bewaart alle actieve projectielen en groeit bij nieuwe schoten.
    std::vector<Shot> shots;
    unsigned fired = 0;
};
} // namespace Battlefield

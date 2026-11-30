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
    void step(Input input, float dt);
    void resetTank();
    void selectTank(TankType type);
    const Tank& player() const { return *tank; }
    const std::vector<Shot>& projectiles() const { return shots; }
    const std::vector<CombatUnit>& units() const { return combatants; }
    int playerHealth() const { return health; }
    int maxPlayerHealth() const;
    void setPlayerTeam(std::uint8_t team) { playerTeam=team%14; }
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
    int health=110;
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

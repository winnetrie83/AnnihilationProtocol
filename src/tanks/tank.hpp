// Vereiste 13: 13. correct protections (for header files)
// Voorkomt dat dit headerbestand meermaals wordt verwerkt.
#pragma once
#include "math.hpp"
#include "projectile.hpp"
#include <cstdint>
#include <optional>
namespace Battlefield { class World; struct CombatUnit; }

namespace Vehicles {
using AnnihilationProtocol::Vec;
struct Input { float throttle = 0, turn = 0, aim = 0; bool fire = false; bool aimChanged = true; };
enum class TankType : std::uint8_t { Medium, Heavy, Light, Mammoth, Flamethrower, Microwave };
struct TankStats {
    float speed, turnSpeed, fireInterval, range;
    const char* name;
};
// Vereiste 7: 7. useful and correct base class
// Tank bevat gedeelde bewegingslogica; CombatUnit bezit positie, rotatie en munitie.
// Vereiste 8: 8. useful and correct abstract base class
// Een generieke Tank heeft geen concrete voertuigstatistieken en kan niet worden aangemaakt.
class Tank {
public:
    virtual ~Tank() = default;
    // Vereiste 9: 9. useful and correct virtual function
    // Elke concrete tank levert eigen parameters aan dezelfde bewegings- en schietlogica.
    virtual const TankStats& stats() const = 0;
    virtual TankType type() const = 0;
    void step(const Battlefield::World& world, Battlefield::CombatUnit& unit, Input input,float dt) const;
};
const Tank& model(TankType type);
} // namespace Vehicles

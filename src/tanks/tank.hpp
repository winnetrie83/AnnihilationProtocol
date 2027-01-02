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
struct Input { float throttle = 0, turn = 0, aim = 0; bool fire = false; bool aimChanged = true; bool sprint = false; };
enum class TankType : std::uint8_t { Medium, Heavy, Light, Mammoth, Flamethrower, Microwave };
struct TankStats {
    float speed, turnSpeed, fireInterval, range;
    const char* name;
};
// Vereiste 7: 7. useful and correct base class
// Tank is de gemeenschappelijke basisklasse van de zes tankmodellen.
// De functie step() bevat de gedeelde bewegingslogica, zoals draaien,
// verplaatsen en botsingen controleren. Die code hoeft dus maar eenmaal te bestaan.
// De toestand van elke afzonderlijke tank wordt bewaard in CombatUnit.
// Vereiste 8: 8. useful and correct abstract base class
// Tank heeft twee puur virtuele functies (stats() en type(), beide met = 0).
// Een algemene Tank heeft geen eigen modelgegevens en kan niet worden aangemaakt.
// Elke concrete afgeleide tank moet deze functies implementeren.
class Tank {
public:
    // Een virtuele destructor zorgt voor correcte vernietiging via de basisklasse.
    virtual ~Tank() = default;
    // Vereiste 9: 9. useful and correct virtual function
    // stats() is virtueel zodat elk tankmodel zijn eigen snelheid, draaisnelheid
// en andere eigenschappen teruggeeft. Tank::step() gebruikt stats() om de
// beweging te berekenen zonder zelf te moeten weten welk tankmodel actief is.
// type() geeft op dezelfde manier het concrete tanktype terug.
    virtual const TankStats& stats() const = 0;
    virtual TankType type() const = 0;
    void step(const Battlefield::World& world, Battlefield::CombatUnit& unit, Input input,float dt) const;
};
const Tank& model(TankType type);
} // namespace Vehicles

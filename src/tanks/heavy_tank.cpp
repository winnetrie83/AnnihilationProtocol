#include "heavy_tank.hpp"
#include "combat_units.hpp"
namespace Vehicles {
const TankStats& HeavyTank::stats() const {
    return Battlefield::unitSpec(Battlefield::Object::HeavyTank).driver;
}
} // namespace Vehicles

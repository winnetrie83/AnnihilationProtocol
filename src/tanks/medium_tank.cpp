#include "medium_tank.hpp"
#include "combat_units.hpp"
namespace Vehicles {
const TankStats& MediumTank::stats() const {
    return Battlefield::unitSpec(Battlefield::Object::MediumTank).driver;
}
} // namespace Vehicles

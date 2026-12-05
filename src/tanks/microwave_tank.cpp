#include "microwave_tank.hpp"
#include "combat_units.hpp"
namespace Vehicles {
const TankStats& MicrowaveTank::stats() const { return Battlefield::unitSpec(Battlefield::Object::MicrowaveTank).driver; }
}

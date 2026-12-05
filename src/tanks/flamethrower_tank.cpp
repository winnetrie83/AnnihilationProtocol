#include "flamethrower_tank.hpp"
#include "combat_units.hpp"
namespace Vehicles {
const TankStats& FlamethrowerTank::stats() const { return Battlefield::unitSpec(Battlefield::Object::FlamethrowerTank).driver; }
}

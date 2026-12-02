#include "light_tank.hpp"
#include "combat_units.hpp"
namespace Vehicles {
const TankStats& LightTank::stats() const {
    return Battlefield::unitSpec(Battlefield::Object::LightTank).driver;
}
}

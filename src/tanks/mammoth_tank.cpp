#include "mammoth_tank.hpp"
#include "combat_units.hpp"
namespace Vehicles {
const TankStats& MammothTank::stats() const {
    return Battlefield::unitSpec(Battlefield::Object::MammothTank).driver;
}
}

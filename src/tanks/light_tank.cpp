#include "light_tank.hpp"
namespace Vehicles {
const TankStats& LightTank::stats() const {
    static constexpr TankStats values{245,185,18,.38f,530,.48f,.80f,23.f,"Light tank"};
    return values;
}
}

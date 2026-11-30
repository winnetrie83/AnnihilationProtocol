#include "mammoth_tank.hpp"
namespace Vehicles {
const TankStats& MammothTank::stats() const {
    static constexpr TankStats values{95,75,36,1.1f,440,.62f,.80f,34.f,"Mammoth tank"};
    return values;
}
}

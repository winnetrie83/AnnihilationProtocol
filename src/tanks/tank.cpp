#include "tank.hpp"
#include "world.hpp"
#include "light_tank.hpp"
#include "medium_tank.hpp"
#include "heavy_tank.hpp"
#include "mammoth_tank.hpp"
#include "flamethrower_tank.hpp"
#include "microwave_tank.hpp"
#include <algorithm>
namespace Vehicles {
// Vereiste 5: 5. useful and correct polymorphism (explain why)
// model() geeft een const-referentie naar de basisklasse Tank terug, maar
// verwijst naar een concreet tankmodel. De aanroeper kan daardoor alle modellen
// op dezelfde manier gebruiken. De virtuele functie stats() kiest tijdens de
// uitvoering de juiste eigenschappen van het concrete model.
// Vereiste 27: 27. useful proven (dynamic) polymorphism
// In Tank::step() hieronder wordt stats() daadwerkelijk virtueel aangeroepen.
// Zo gebruikt dezelfde bewegingsfunctie bijvoorbeeld de snelheid van een
// LightTank of een HeavyTank, afhankelijk van het gekozen model.
const Tank& model(TankType type) {
    static const LightTank l;
    static const MediumTank m;
    static const HeavyTank h;
    static const MammothTank mm;
    static const FlamethrowerTank flame;
    static const MicrowaveTank microwave;
    switch(type) {
        case TankType::Light:return l;
        case TankType::Heavy:return h;
        case TankType::Mammoth:return mm;
        case TankType::Flamethrower:return flame;
        case TankType::Microwave:return microwave;
        default:return m;
    }
}
// Vereiste 39: 39. at least 4 useful const references for functions
// World wordt enkel geraadpleegd voor botsingen en ondergrond. Drie andere voorbeelden staan in drawWorld in world_renderer.cpp.
void Tank::step(const Battlefield::World& world,Battlefield::CombatUnit& unit,Input input,float dt) const {
    // Vereiste 38: 38. at least 4 useful const references for variables
    // s verwijst naar de eigenschappen van het gekozen model. Zie ook cell, viewer en c in drawWorld in world_renderer.cpp.
    // De concrete implementatie van stats() wordt tijdens de uitvoering gekozen.
    const auto& s=stats();
    float heading=std::remainder(unit.heading+std::clamp(input.turn,-1.f,1.f)*s.turnSpeed*dt,360.f);
    const bool turned=!world.blockedUnit(unit,unit.pos,heading);
    if(turned)unit.heading=heading;
    auto dir=AnnihilationProtocol::forward(unit.heading);
    float speed=std::clamp(input.throttle,-1.f,1.f)*s.speed*world.vehicleSpeedMultiplier(unit.team)*unit.movementMultiplier();
    auto movement=world.surfaceMotion(unit,{dir.x*speed,dir.y*speed},dt);
    Vec p{unit.pos.x+movement.x,unit.pos.y};if(!world.blockedUnit(unit,p,unit.heading))unit.pos.x=p.x;else unit.surfaceVelocity.x=0;
    p={unit.pos.x,unit.pos.y+movement.y};if(!world.blockedUnit(unit,p,unit.heading))unit.pos.y=p.y;else unit.surfaceVelocity.y=0;
    // A turn that was blocked before translating may now fit at the new position.
    if(!turned&&!world.blockedUnit(unit,unit.pos,heading))unit.heading=heading;
    unit.cooldown=std::max(0.f,unit.cooldown-dt);
}
}

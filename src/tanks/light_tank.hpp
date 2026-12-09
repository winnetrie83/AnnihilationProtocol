#pragma once
#include "tank.hpp"
namespace Vehicles {
// Vereiste 4: 4. useful and correct inheritance (explain why)
// LightTank is een Tank en erft de gedeelde bewegingsfunctie step().
// Met override geeft dit model zijn eigen eigenschappen en type terug.
// Daardoor hoeven we de bewegingslogica niet opnieuw te schrijven.
class LightTank final : public Tank {
public:
    const TankStats& stats() const override;
    TankType type() const override { return TankType::Light; }
};
}

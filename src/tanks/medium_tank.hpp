// Vereiste 13: 13. correct protections (for header files)
// Voorkomt dat dit headerbestand meermaals wordt verwerkt.
#pragma once
#include "tank.hpp"
namespace Vehicles {
// Vereiste 4: 4. useful and correct inheritance (explain why)
// MediumTank is een Tank en erft de gedeelde bewegingsfunctie step().
// Met override geeft dit model zijn eigen eigenschappen en type terug.
// Daardoor hoeven we de bewegingslogica niet opnieuw te schrijven.
class MediumTank final : public Tank {
public:
    const TankStats& stats() const override;
    TankType type() const override { return TankType::Medium; }
};
} // namespace Vehicles

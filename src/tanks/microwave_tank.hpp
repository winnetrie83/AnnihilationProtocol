#pragma once
#include "tank.hpp"
namespace Vehicles {
class MicrowaveTank final : public Tank {
public:
    const TankStats& stats() const override;
    TankType type() const override { return TankType::Microwave; }
};
}

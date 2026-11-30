#pragma once
#include "tank.hpp"
namespace Vehicles {
class MammothTank final : public Tank {
public:
    const TankStats& stats() const override;
    TankType type() const override { return TankType::Mammoth; }
};
}

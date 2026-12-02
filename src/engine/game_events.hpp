#pragma once
#include "entity_id.hpp"
#include "math.hpp"
#include "projectile.hpp"
namespace Engine {
enum class EventType { WeaponFired, UnitDestroyed, VehicleEntered, VehicleExited, MineExploded, PlayerDied, UnitCaptured, ObjectDestroyed, SentryDeployed, ProjectileImpact, WeaponReloaded, MuzzleFlash };
struct Event {
    EventType type;
    Entities::EntityId entity=0;
    Entities::PlayerId player=0;
    AnnihilationProtocol::Vec position{};
    Weapons::ProjectileType projectile=Weapons::ProjectileType::Pistol;
    float heading=0.f;
};
struct Metrics { unsigned ticks=0, collisionChecks=0, targetChecks=0, raycasts=0; };
}

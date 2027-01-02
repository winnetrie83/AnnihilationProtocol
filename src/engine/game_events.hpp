#pragma once
#include "entity_id.hpp"
#include "math.hpp"
#include "projectile.hpp"
namespace Engine {
enum class EventType {
    WeaponFired, UnitDestroyed, VehicleEntered, VehicleExited, MineExploded, PlayerDied,
    UnitCaptured, ObjectDestroyed, SentryDeployed, ProjectileImpact, WeaponReloaded,
    MuzzleFlash, CrateDestroyed, CrateOpened, InfantryHit, InfantryKilled, RobotDestroyed,
    BarrelDestroyed, TankDestroyed, VehicleEjected, SentryDismantled,
    // Team notifications. variant carries the site or unit's Object ID.
    CaptureStarted, CaptureContested, CaptureCompleted, CaptureLost,
    ConstructionStarted, ConstructionReady, HQAttacked, HQDestroyed, StructureLost,
    // Global results. team is the winner (14 for a draw) or the eliminated team.
    MatchEnded, TeamEliminated,
    // Personal feedback. Only play for the recipient identified by player.
    MinePlaced, MineArmed, SalvageCollected, PlayerDeployed, RespawnReady,
    StealthOn, StealthOff, InsufficientResources, HQResupplied,
    OutOfAmmo, HeatCritical, Overheated, WeaponReady, EnergyDepleted
};
// WeaponFired.variant is 1 when cover blocks the space inside the barrel.
// ProjectileImpact.variant describes the surface hit. SalvageCollected.variant
// is the resource type. Neither requires looking up a now destroyed object.
enum class ImpactMaterial { Other, Metal, Wood, Stone, Flesh };
struct Event {
    EventType type;
    Entities::EntityId entity=0;
    Entities::PlayerId player=0;
    AnnihilationProtocol::Vec position{};
    Weapons::ProjectileType projectile=Weapons::ProjectileType::Pistol;
    float heading=0.f;
    unsigned variant=0; // Crate/barrel flags: bits 0/1 metal/explosive; tank: object ID in low 16, team in high 16; infantry: bit 0 dispersed.
    float scale=1.f;
    unsigned team=14;
};
struct Metrics { unsigned ticks=0, collisionChecks=0, targetChecks=0, raycasts=0; };
}


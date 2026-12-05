// Vereiste 13: 13. correct protections (for header files)
// Voorkomt dat dit headerbestand meermaals wordt verwerkt.
#pragma once
#include "math.hpp"
#include "entity_id.hpp"
#include <cstdint>

namespace Weapons {
// Visual and gameplay weapon categories; no magic numeric IDs in the renderer.
enum class ProjectileType : std::uint8_t { Pistol, ShotgunPellet, Rifle, Gatling, CannonShell, TurretRocket, BazookaRocket, Mag, Flame, Microwave, Count };
struct Shot {
    AnnihilationProtocol::Vec pos;
    float heading;
    float life = 1.8f;
    float speed = 520.f;
    std::uint8_t team = 0;
    int damage = 15;
    bool playerShot = true;
    ProjectileType type = ProjectileType::Pistol;
    Entities::EntityId source=0;
    Entities::PlayerId owner=0;
    AnnihilationProtocol::Vec beamStart{}; // visual-only trace for area weapons
};
}

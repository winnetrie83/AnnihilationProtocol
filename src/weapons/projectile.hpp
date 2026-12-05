// Vereiste 13: 13. correct protections (for header files)
// Voorkomt dat dit headerbestand meermaals wordt verwerkt.
#pragma once
#include "math.hpp"
#include "entity_id.hpp"
#include <cstdint>
#include <array>
#include <vector>

namespace Weapons {
// Visual and gameplay weapon categories; no magic numeric IDs in the renderer.
enum class ProjectileType : std::uint8_t { Pistol, ShotgunPellet, Rifle, Gatling, CannonShell, TurretRocket, BazookaRocket, Mag, Flame, Microwave, Count };
inline constexpr int beamRays=9;
struct BeamRay { float length=0; bool stopped=false; };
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
    AnnihilationProtocol::Vec beamStart{};
    // One travelling pulse owns all its lanes and their shared hit history.
    float beamRange=0, beamWidth=0, beamAge=0, beamDuration=0;
    std::array<BeamRay,beamRays> rays{};
    std::vector<Entities::EntityId> hitUnits{};
    std::vector<int> hitObjects{};
};
}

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
// One visible beam per continuous burst. The individual pulses only
// determine when energy arrives and which targets have already been hit.
struct BeamContact {
    Entities::EntityId unit=0;
    int object=-1; // -1: no object, -2: solid barrier, otherwise map index
    bool blocked() const { return unit||object!=-1; }
};
struct BeamRay {
    float length=0;
    bool stopped=false;
    BeamContact contact{};
};
struct BeamPulse {
    float front=0;
    bool creditedHit=false;
    std::array<BeamContact,beamRays> hits{};
};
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
    // The tail starts to move when the last emission ends.
    float beamRange=0, beamWidth=0, beamAge=0, beamDuration=0;
    std::array<BeamRay,beamRays> rays{};
    std::vector<BeamPulse> pulses{};
    // Bewaar het wapen bij het afvuren. Een klassewissel onderweg verandert de treffer niet.
    bool phantomPistol=false;
};
}

#pragma once
#include <filesystem>
#include <memory>

namespace Battlefield { class World; }
namespace Settings { class GameSettings; }
namespace UI { class TacticalIntel; }

namespace Resources {
// Client-side audio only. The caller owns the raylib audio device.
class BattlefieldLoops {
public:
    explicit BattlefieldLoops(const std::filesystem::path& assets);
    ~BattlefieldLoops();
    BattlefieldLoops(const BattlefieldLoops&)=delete;
    BattlefieldLoops& operator=(const BattlefieldLoops&)=delete;

    void update(const Battlefield::World&,const Settings::GameSettings&,
                const UI::TacticalIntel&,bool active,float dt);
private:
    struct Mixer;
    std::unique_ptr<Mixer> mixer;
};
}

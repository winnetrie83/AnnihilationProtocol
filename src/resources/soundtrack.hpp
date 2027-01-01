#pragma once
#include "raylib.h"
#include <array>
#include <filesystem>

namespace Settings { class GameSettings; }

namespace Resources {
enum class MusicScene { Menu, Editor, Match };

// The music follows the local screen. It has no connection to simulation time or LAN input.
class Soundtrack {
public:
    explicit Soundtrack(const std::filesystem::path& assets);
    ~Soundtrack();
    Soundtrack(const Soundtrack&)=delete;
    Soundtrack& operator=(const Soundtrack&)=delete;

    void update(MusicScene scene,const Settings::GameSettings& settings,
                bool voice,bool subdued,bool skip,float dt);
    const char* title() const;
private:
    enum Track { IronDawn, RedlineConvoy, ColdFront, BreachVector, RelayZero, Count };
    struct Song {const char* title;const char* file;};
    static constexpr std::array<Song,Count> songs{{
        {"Iron Dawn","iron_dawn.ogg"},
        {"Redline Convoy","redline_convoy.ogg"},
        {"Cold Front","cold_front.ogg"},
        {"Breach Vector","breach_vector.ogg"},
        {"Relay Zero","relay_zero.ogg"}
    }};
    struct Channel {
        Music stream{};
        Track track=Count;
        float length=0;
        bool open() const {return track!=Count;}
    };
    const std::filesystem::path folder;
    std::array<bool,Count> unavailable{};
    Channel current,previous;
    MusicScene scene=MusicScene::Menu;
    bool paused=false,pendingSkip=false;
    float progress=0,fadeTime=1.f,level=1.f;
    Track first(MusicScene target) const;
    Track next() const;
    bool start(Track preferred,float seconds);
    static void release(Channel& channel);
    static void pump(Channel& channel);
};
}

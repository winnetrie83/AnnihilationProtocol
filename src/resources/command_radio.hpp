#pragma once
#include "audio_cache.hpp"
#include "game_events.hpp"
#include "game_settings.hpp"
#include <array>
#include <filesystem>

namespace Resources {
// Radio messages address a team or one player, regardless of camera position.
// Only the most recent request of each kind can wait for the speaker.
class CommandRadio {
public:
    explicit CommandRadio(const std::filesystem::path& assets);
    void event(const Engine::Event& e, unsigned team, Entities::PlayerId player,
               const Settings::GameSettings& settings);
    void insufficient(const Settings::GameSettings& settings);
    void update(unsigned team, bool radar, bool inMatch, bool paused,
                const Settings::GameSettings& settings, float dt);
    void preview(const Settings::GameSettings& settings,bool onAudioPage,bool requested);
    void result(int winner,unsigned team);
    // Also lower the music during the user-initiated test in Audio settings.
    bool talking() const {return speaking!=Count||previewing;}
    void reset();
private:
    enum Cue { Online, HQAttack, HQLost, Capturing, Contested, Secured, Lost,
               Building, Ready, StructureLost, RadarOnline, RadarOffline,
               Insufficient, Sentry, Hacked, Respawn, Eliminated, Victory, Defeat,
               OutOfAmmo, HeatCritical, Overheated, WeaponReady, EnergyDepleted,
               Ejection, Replenished, MineArmed, SentryRecovered, Count };
    struct Message {
        Sound sound{};
        float delay=0, remaining=0;
        int priority=0;
    };
    AudioCache cache;
    std::array<Message,Count> lines{};
    Sound accepted{},denied{},activate{},deactivate{},pickup{},armed{};
    Cue speaking=Count;
    unsigned currentTeam=14;
    bool started=false,radarActive=false,finished=false,previewing=false;
    float feedbackDelay=0, gap=0;
    AnnihilationProtocol::Vec armedAt{};
    void request(Cue cue,int priority=1,float cooldown=4.f,float lifetime=0.f);
    void cancel(Cue cue);
    void feedback(Sound sound,const Settings::GameSettings& settings);
    void clearEquipmentMessages();
    void silence();
};
}

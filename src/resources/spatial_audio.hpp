#pragma once
#include "audio_cache.hpp"
#include "game_events.hpp"
#include "combat_units.hpp"
#include "game_settings.hpp"
#include <array>
#include <filesystem>
#include <cmath>
namespace Resources {
inline constexpr float enginePitch(Battlefield::Object type,bool moving){
    using Battlefield::Object;
    const float base=type==Object::LightTank?1.32f:type==Object::HeavyTank?.78f:type==Object::MammothTank?.54f:1.f;
    return base*(moving?1.12f:.82f);
}
// Sound objects share the original Kenney samples; positional gain is separate
// from the persisted master and category volume settings.
class SpatialAudio {
public:
    explicit SpatialAudio(const std::filesystem::path& assets):enabled(IsAudioDeviceReady()){
        if(!enabled)return;
        auto load=[&](const char* name){return cache.load((assets/"Sci-Fi Sounds/Audio"/name).string());};
        weapon={load("laserSmall_000.ogg"),load("laserLarge_001.ogg"),load("laserSmall_002.ogg"),load("laserRetro_001.ogg"),load("laserLarge_000.ogg"),load("laserLarge_003.ogg"),load("laserLarge_004.ogg"),load("laserRetro_003.ogg")};
        impact=load("impactMetal_000.ogg");explosion=load("explosionCrunch_000.ogg");
        heavyExplosion=load("explosionCrunch_003.ogg");enter=load("doorOpen_000.ogg");leave=load("doorClose_000.ogg");reload=load("computerNoise_000.ogg");
        engine=load("engineCircular_000.ogg");
    }
    void updateSettings(const Settings::GameSettings& settings){if(enabled)SetMasterVolume(settings.muted?0.f:settings.master);}
    void event(const Engine::Event& e,AnnihilationProtocol::Vec listener,const Settings::GameSettings& settings){
        if(!enabled)return;
        using Engine::EventType;
        Sound sound{};float gain=settings.effects;
        switch(e.type){
        case EventType::WeaponFired:sound=weapon.at(std::size_t(e.projectile));gain=settings.weapons;break;
        case EventType::ProjectileImpact:sound=impact;break;
        case EventType::UnitDestroyed:case EventType::MineExploded:sound=heavyExplosion;break;
        case EventType::ObjectDestroyed:sound=explosion;break;
        case EventType::VehicleEntered:sound=enter;break;
        case EventType::VehicleExited:sound=leave;break;
        case EventType::WeaponReloaded:sound=reload;gain*=.45f;break;
        default:return;
        }
        if(position(sound,e.position,listener,gain,640.f))PlaySound(sound);
    }
    void movement(const std::vector<Battlefield::CombatUnit>& units,AnnihilationProtocol::Vec listener,const Settings::GameSettings& settings,bool active){
        if(!enabled||!engine.frameCount)return;
        const Battlefield::CombatUnit* nearest=nullptr;float closest=480.f;
        if(active)for(const auto& u:units){
            if(!u.present()||!u.alive()||u.unmanned||!Battlefield::isTank(u.type))continue;
            const float distance=std::hypot(u.pos.x-listener.x,u.pos.y-listener.y);
            if(distance<closest){closest=distance;nearest=&u;}
        }
        if(!nearest||!position(engine,nearest->pos,listener,settings.engines*(nearest->moving?.45f:.20f),480.f)){
            if(IsSoundPlaying(engine))StopSound(engine);
            return;
        }
        SetSoundPitch(engine,enginePitch(nearest->type,nearest->moving));
        if(!IsSoundPlaying(engine))PlaySound(engine);
    }
private:
    // raylib pan is 0 = right, 1 = left (same convention as its audio API).
    static bool position(Sound sound,AnnihilationProtocol::Vec source,AnnihilationProtocol::Vec listener,float volume,float range){
        if(!sound.frameCount)return false;
        const float dx=source.x-listener.x,dy=source.y-listener.y;
        const float gain=std::clamp(1.f-std::hypot(dx,dy)/range,0.f,1.f);
        if(gain<=0||volume<=0)return false;
        SetSoundVolume(sound,volume*gain*gain);
        SetSoundPan(sound,std::clamp(.5f-dx/(2.f*range),0.f,1.f));
        return true;
    }
    bool enabled=false;
    AudioCache cache;
    std::array<Sound,static_cast<std::size_t>(Weapons::ProjectileType::Count)> weapon{};
    Sound impact{},explosion{},heavyExplosion{},enter{},leave{},reload{},engine{};
};
}

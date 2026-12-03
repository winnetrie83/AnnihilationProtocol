#pragma once
#include "audio_cache.hpp"
#include "game_events.hpp"
#include "weapon_audio.hpp"
#include "game_settings.hpp"
#include <algorithm>
#include <array>
#include <filesystem>
#include <cmath>
#include <random>
#include <vector>
namespace Resources {
inline constexpr float enginePitch(Battlefield::Object type,bool moving){
    using Battlefield::Object;
    const float base=type==Object::LightTank?1.32f:type==Object::HeavyTank?.78f:type==Object::MammothTank?.54f:1.f;
    return base*(moving?1.12f:.82f);
}
// All samples live in AudioCache. Aliases own playback state, not the sample
// data, so rapid fire and simultaneous units can have independent pan/gain.
class SpatialAudio {
public:
    explicit SpatialAudio(const std::filesystem::path& assets):enabled(IsAudioDeviceReady()){
        if(!enabled)return;
        auto load=[&](const char* name){return cache.load((assets/"Sci-Fi Sounds/Audio"/name).string());};
        fallback={load("laserSmall_000.ogg"),load("laserLarge_001.ogg"),load("laserSmall_002.ogg"),load("laserRetro_001.ogg"),load("laserLarge_000.ogg"),load("laserLarge_003.ogg"),load("laserLarge_004.ogg"),load("laserRetro_003.ogg")};
        impact=load("impactMetal_000.ogg");explosion=load("explosionCrunch_000.ogg");
        heavyExplosion=load("explosionCrunch_003.ogg");enter=load("doorOpen_000.ogg");leave=load("doorClose_000.ogg");reloadFallback=load("computerNoise_000.ogg");
        engine=load("engineCircular_000.ogg");
        const auto root=assets/"Annihilation Protocol Sounds";
        for(std::size_t i=0;i<weaponNames.size();++i){
            for(std::size_t j=0;j<shots[i].size();++j)
                shots[i][j]=custom(root/"Weapons"/weaponNames[i]/("fire_0"+std::to_string(j+1)+".wav"));
            for(std::size_t j=0;j<reloads[i].size();++j)
                reloads[i][j]=custom(root/"Reload"/weaponNames[i]/("reload_0"+std::to_string(j+1)+".wav"));
        }
        for(std::size_t i=0;i<turretNames.size();++i){
            const auto dir=root/"Turrets"/turretNames[i];
            turrets[i].start=custom(dir/"rotate_start.wav");
            turrets[i].stop=custom(dir/"rotate_stop.wav");
            turrets[i].loop=(dir/"rotate_loop.wav").string();
            if(!std::filesystem::is_regular_file(turrets[i].loop)){
                TraceLog(LOG_WARNING,"Missing custom turret sound: %s",turrets[i].loop.c_str());
                turrets[i].loop.clear();
            }
        }
        voices.reserve(maxVoices); rotating.reserve(maxTurrets);
    }
    ~SpatialAudio(){
        for(auto& channel:rotating)release(channel);
        for(auto voice:voices){StopSound(voice.sound);UnloadSoundAlias(voice.sound);}
        if(engine.frameCount)StopSound(engine);
    }
    void updateSettings(const Settings::GameSettings& settings){
        if(!enabled)return;
        SetMasterVolume(settings.muted?0.f:settings.master);
        pruneVoices();
    }
    void event(const Engine::Event& e,AnnihilationProtocol::Vec listener,const Settings::GameSettings& settings,Battlefield::Object source=Battlefield::Object::None){
        if(!enabled)return;
        using Engine::EventType;
        Sound sound{};float gain=settings.effects;float pitch=1.f;
        switch(e.type){
        case EventType::WeaponFired:{
            // The old Mammoth sample contains two reports; reuse the single heavy cannon sound.
            const auto i=std::size_t(source==Battlefield::Object::MammothTank&&e.projectile==Weapons::ProjectileType::CannonShell?WeaponAudio::Heavy:weaponAudio(source,e.projectile));
            sound=choose(shots[i]);
            if(!sound.frameCount)sound=fallback.at(std::size_t(e.projectile));
            gain=settings.weapons;
            pitch=std::uniform_real_distribution<float>(.97f,1.03f)(random);
            break;}
        case EventType::ProjectileImpact:sound=impact;break;
        case EventType::UnitDestroyed:case EventType::MineExploded:sound=heavyExplosion;break;
        case EventType::ObjectDestroyed:sound=explosion;break;
        case EventType::VehicleEntered:sound=enter;break;
        case EventType::VehicleExited:sound=leave;break;
        case EventType::WeaponReloaded:{
            sound=choose(reloads[std::size_t(weaponAudio(source,e.projectile))]);
            if(!sound.frameCount)sound=reloadFallback;
            gain*=.55f;break;}
        default:return; // MuzzleFlash for the second Mammoth barrel has no audio.
        }
        play(sound,e.position,listener,gain,640.f,pitch,e.type==EventType::WeaponReloaded?e.entity:0,e.projectile==Weapons::ProjectileType::Mag);
    }
    void movement(const std::vector<Battlefield::CombatUnit>& units,AnnihilationProtocol::Vec listener,const Settings::GameSettings& settings,bool active){
        if(!enabled)return;
        // Cancel reload cues when the underlying reload is interrupted (death,
        // entering a vehicle, reset). Other transient sounds may overlap normally.
        for(auto& voice:voices)if(voice.reloadEntity){
            auto u=std::find_if(units.begin(),units.end(),[&](const Battlefield::CombatUnit& unit){return unit.id==voice.reloadEntity;});
            if(u==units.end()||!u->alive()||!u->present()||!(voice.secondary?u->secondary.ammo:u->ammo).reloading())StopSound(voice.sound);
        }
        pruneVoices();
        updateEngine(units,listener,settings,active);
        updateTurrets(units,listener,settings,active);
        if(!active){
            for(auto voice:voices){StopSound(voice.sound);UnloadSoundAlias(voice.sound);}
            voices.clear();
        }
    }
private:
    using Vec=AnnihilationProtocol::Vec;
    struct Voice {Sound sound;Entities::EntityId reloadEntity=0;bool secondary=false;};
    struct TurretSamples {Sound start{},stop{};std::string loop;};
    struct TurretChannel {
        Entities::EntityId id;bool secondary;TurretAudio type;Music loop;
        Vec pos;bool retained=false;
    };
    struct Candidate {Entities::EntityId id;bool secondary;TurretAudio type;Vec pos;float distance;};
    static constexpr std::size_t maxVoices=64,maxTurrets=12;
    static constexpr float turretRange=420.f;
    static float attenuation(Vec source,Vec listener,float range){
        const float gain=std::clamp(1.f-std::hypot(source.x-listener.x,source.y-listener.y)/range,0.f,1.f);
        return gain*gain;
    }
    static float pan(Vec source,Vec listener,float range){return std::clamp(.5f-(source.x-listener.x)/(2.f*range),0.f,1.f);}
    static bool position(Sound sound,Vec source,Vec listener,float volume,float range){
        if(!sound.frameCount)return false;
        const float gain=attenuation(source,listener,range)*volume;
        if(gain<=0)return false;
        SetSoundVolume(sound,gain);SetSoundPan(sound,pan(source,listener,range));return true;
    }
    Sound custom(const std::filesystem::path& path){
        if(!std::filesystem::is_regular_file(path)){
            TraceLog(LOG_WARNING,"Missing custom sound: %s",path.string().c_str());return {};
        }
        return cache.load(path.string());
    }
    template<std::size_t N> Sound choose(const std::array<Sound,N>& variants){
        const auto start=std::uniform_int_distribution<std::size_t>(0,N-1)(random);
        for(std::size_t i=0;i<N;++i)if(variants[(start+i)%N].frameCount)return variants[(start+i)%N];
        return {};
    }
    void pruneVoices(){
        voices.erase(std::remove_if(voices.begin(),voices.end(),[](const Voice& v){
            if(IsSoundPlaying(v.sound))return false;
            UnloadSoundAlias(v.sound);return true;
        }),voices.end());
    }
    void play(Sound sample,Vec source,Vec listener,float gain,float range,float pitch=1.f,Entities::EntityId reloadEntity=0,bool secondary=false){
        if(!sample.frameCount||gain<=0||attenuation(source,listener,range)<=0)return;
        if(voices.size()>=maxVoices){pruneVoices();if(voices.size()>=maxVoices)return;}
        auto sound=LoadSoundAlias(sample);
        if(!IsSoundValid(sound))return;
        if(!position(sound,source,listener,gain,range)){UnloadSoundAlias(sound);return;}
        SetSoundPitch(sound,pitch);voices.push_back({sound,reloadEntity,secondary});PlaySound(sound);
    }
    void updateEngine(const std::vector<Battlefield::CombatUnit>& units,Vec listener,const Settings::GameSettings& settings,bool active){
        if(!engine.frameCount)return;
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
    static void release(TurretChannel& channel){StopMusicStream(channel.loop);UnloadMusicStream(channel.loop);}
    void updateTurrets(const std::vector<Battlefield::CombatUnit>& units,Vec listener,const Settings::GameSettings& settings,bool active){
        std::vector<Candidate> candidates;
        const float volume=settings.effects*.32f;
        if(active&&volume>0)for(const auto& u:units){
            if(!u.present()||!u.alive()||u.unmanned)continue;
            const bool tank=Battlefield::isTank(u.type);
            if(!tank&&Battlefield::unitSpec(u.type).speed!=0)continue;
            for(bool secondary:{false,true}){
                if(secondary&&u.type!=Battlefield::Object::MammothTank)continue;
                if(!(secondary?u.secondaryRotating:u.mainRotating))continue;
                const Vec p=tank?Vehicles::turretPosition(u.pos,u.heading,u.size,Battlefield::tankTypeFor(u.type),secondary?Vehicles::TurretSlot::Secondary:Vehicles::TurretSlot::Main):u.pos;
                const float distance=std::hypot(p.x-listener.x,p.y-listener.y);
                if(distance<turretRange)candidates.push_back({u.id,secondary,turretAudio(u.type,secondary),p,distance});
            }
        }
        std::stable_sort(candidates.begin(),candidates.end(),[](const Candidate& a,const Candidate& b){return a.distance<b.distance;});
        if(candidates.size()>maxTurrets)candidates.resize(maxTurrets);
        for(auto& c:rotating)c.retained=false;
        for(auto& c:rotating){
            auto found=std::find_if(candidates.begin(),candidates.end(),[&](const Candidate& x){return x.id==c.id&&x.secondary==c.secondary;});
            if(found!=candidates.end()){c.retained=true;c.pos=found->pos;}
            else{
                // Only a living, still audible turret produces a mechanical stop cue.
                if(active)for(const auto& u:units)if(u.id==c.id&&u.alive()&&u.present()&&!u.unmanned){
                    if(!(c.secondary?u.secondaryRotating:u.mainRotating))
                        play(turrets[std::size_t(c.type)].stop,u.pos,listener,volume,turretRange);
                    break;
                }
                release(c);
            }
        }
        rotating.erase(std::remove_if(rotating.begin(),rotating.end(),[](const TurretChannel& c){return !c.retained;}),rotating.end());
        for(const auto& x:candidates){
            auto found=std::find_if(rotating.begin(),rotating.end(),[&](const TurretChannel& c){return c.id==x.id&&c.secondary==x.secondary;});
            if(found==rotating.end()){
                const auto& samples=turrets[std::size_t(x.type)];
                if(samples.loop.empty())continue;
                auto music=LoadMusicStream(samples.loop.c_str());
                if(!IsMusicValid(music)){TraceLog(LOG_WARNING,"Could not load turret loop: %s",samples.loop.c_str());continue;}
                music.looping=true;
                SetMusicVolume(music,volume*attenuation(x.pos,listener,turretRange));SetMusicPan(music,pan(x.pos,listener,turretRange));
                rotating.push_back({x.id,x.secondary,x.type,music,x.pos,true});
                play(samples.start,x.pos,listener,volume,turretRange);
                PlayMusicStream(music);
            }
        }
        for(auto& c:rotating){
            SetMusicVolume(c.loop,volume*attenuation(c.pos,listener,turretRange));
            SetMusicPan(c.loop,pan(c.pos,listener,turretRange));
            UpdateMusicStream(c.loop);
        }
    }
    bool enabled=false;
    AudioCache cache;
    std::mt19937 random{std::random_device{}()};
    std::array<std::array<Sound,5>,weaponNames.size()> shots{};
    std::array<std::array<Sound,2>,weaponNames.size()> reloads{};
    std::array<TurretSamples,turretNames.size()> turrets{};
    std::array<Sound,static_cast<std::size_t>(Weapons::ProjectileType::Count)> fallback{};
    Sound impact{},explosion{},heavyExplosion{},enter{},leave{},reloadFallback{},engine{};
    std::vector<Voice> voices;
    std::vector<TurretChannel> rotating;
};
}

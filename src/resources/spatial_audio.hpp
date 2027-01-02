#pragma once
#include "audio_cache.hpp"
#include "game_events.hpp"
#include "weapon_audio.hpp"
#include "weapon_balance.hpp"
#include "world.hpp"
#include "game_settings.hpp"
#include <algorithm>
#include <array>
#include <filesystem>
#include <cmath>
#include <random>
#include <iterator>
#include <vector>
namespace UI { class TacticalIntel; }
namespace Resources {
// All samples live in AudioCache. Aliases own playback state, not the sample
// data, so rapid fire and simultaneous units can have independent pan/gain.
class SpatialAudio {
public:
    explicit SpatialAudio(const std::filesystem::path& assets):enabled(IsAudioDeviceReady()){
        if(!enabled)return;
        auto load=[&](const char* name){return cache.load((assets/"Sci-Fi Sounds/Audio"/name).string());};
        fallback={load("laserSmall_000.ogg"),load("laserLarge_001.ogg"),load("laserSmall_002.ogg"),load("laserRetro_001.ogg"),load("laserLarge_000.ogg"),load("laserLarge_003.ogg"),load("laserLarge_004.ogg"),load("laserRetro_003.ogg"),load("laserLarge_001.ogg"),load("laserRetro_003.ogg")};
        impact=load("impactMetal_000.ogg");explosion=load("explosionCrunch_000.ogg");
        heavyExplosion=load("explosionCrunch_003.ogg");enter=load("doorOpen_000.ogg");leave=load("doorClose_000.ogg");reloadFallback=load("computerNoise_000.ogg");
        loadEffects(assets);
        const auto root=assets/"Annihilation Protocol Sounds";
        for(std::size_t i=0;i<weaponNames.size();++i){
            // Each recorded report is a single discharge, including the Mammoth.
            // Older packs contain a double shot for that tank. In those packs
            // use one Heavy sample per barrel to keep sound and recoil in sync.
            const auto legacy=i==std::size_t(WeaponAudio::Mammoth)?std::size_t(WeaponAudio::Heavy):i;
            for(std::size_t j=0;j<shots[i].size();++j){
                auto& shot=shots[i][j];
                shot=custom(root/"Effects"/"Combat"/(std::string(weaponNames[i])+"_"+std::to_string(j)+".wav"));
                if(!shot.frameCount)
                    shot=custom(root/"Weapons"/weaponNames[legacy]/("fire_0"+std::to_string(j+1)+".wav"));
            }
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
        const auto repairDir=root/"Repair";
        repairStart=custom(repairDir/"repair_start.wav");
        repairStop=custom(repairDir/"repair_stop.wav");
        repairLoop=streamPath(repairDir/"repair_loop.wav");
        repairContact=streamPath(repairDir/"repair_contact.wav");
        voices.reserve(maxVoices); rotating.reserve(maxTurrets);
        repairing.reserve(Players::Roster::capacity);
    }
    ~SpatialAudio(){
        for(auto& channel:repairing)releaseRepair(channel);
        for(auto& channel:rotating)release(channel);
        for(auto voice:voices){StopSound(voice.sound);UnloadSoundAlias(voice.sound);}
    }
    void updateSettings(const Settings::GameSettings& settings){
        if(!enabled)return;
        SetMasterVolume(settings.muted?0.f:settings.master);
        pruneVoices();
    }
    void event(const Engine::Event& e,AnnihilationProtocol::Vec listener,
               const Settings::GameSettings& settings,Battlefield::Object source=Battlefield::Object::None);
    void updateFootstepsAndRockets(const Battlefield::World&,const UI::TacticalIntel&,
                                   const Settings::GameSettings&,bool active,float dt);
    void movement(const Battlefield::World& world,const UI::TacticalIntel& intel,
                  const Settings::GameSettings& settings,bool active,bool keepTails=false){
        if(!enabled)return;
        const auto& units=world.units();
        // Cancel reload cues when the underlying reload is interrupted (death,
        // entering a vehicle, reset). Other transient sounds may overlap normally.
        for(auto& voice:voices)if(voice.reloadEntity){
            auto u=std::find_if(units.begin(),units.end(),[&](const Battlefield::CombatUnit& unit){return unit.id==voice.reloadEntity;});
            if(u==units.end()||!u->alive()||!u->present()||!(voice.secondary?u->secondary.ammo:u->ammo).reloading())StopSound(voice.sound);
        }
        pruneVoices();
        updateTurrets(world,intel,settings,active);
        if(!active&&!keepTails){
            for(auto voice:voices){StopSound(voice.sound);UnloadSoundAlias(voice.sound);}
            voices.clear();
        }
    }
    // A beam is authoritative simulation output, not a new audio event every tick.
    // Vereiste 29: 29. useful member function
    // updateRepairAudio beheert per Engineer de ruimtelijke reparatieklank zolang de straal actief is.
    void updateRepairAudio(const Battlefield::World& world,const UI::TacticalIntel& intel,
                           const Settings::GameSettings& settings,bool active,float dt){
        if(!enabled)return;
        const auto& beams=world.repairBeams();
        const auto& units=world.units();
        const auto listener=world.playerPosition();
        auto valid=[&](const Battlefield::RepairBeam& beam){
            return active&&settings.effects>0&&beam.source&&attenuation(beam.from,listener,repairRange)>0&&
                   std::any_of(units.begin(),units.end(),[&](const auto& u){
                return u.id==beam.source&&Battlefield::isEngineer(u.type)&&audibleUnit(world,intel,u);
            });
        };
        for(auto& channel:repairing){
            auto found=std::find_if(beams.begin(),beams.end(),[&](const auto& b){return b.source==channel.id&&valid(b);});
            channel.retained=found!=beams.end();
            if(!channel.retained){
                // No tail on pause, leaving the match, or reset/deployment.
                if(active&&std::any_of(units.begin(),units.end(),[&](const auto& u){
                    return u.id==channel.id&&audibleUnit(world,intel,u);
                }))play(repairStop,channel.pos,listener,settings.effects*.60f,repairRange);
                releaseRepair(channel);
            }
        }
        repairing.erase(std::remove_if(repairing.begin(),repairing.end(),[](const RepairChannel& c){return !c.retained;}),repairing.end());
        if(!active)return;
        for(const auto& beam:beams){
            if(!valid(beam))continue;
            auto found=std::find_if(repairing.begin(),repairing.end(),[&](const auto& c){return c.id==beam.source;});
            if(found==repairing.end()){
                if(repairing.size()>=Players::Roster::capacity)continue;
                RepairChannel c{};c.id=beam.source;c.pos=beam.from;c.retained=true;
                c.loop=openRepairLoop(repairLoop);c.contact=openRepairLoop(repairContact);
                repairing.push_back(c);found=std::prev(repairing.end());
                play(repairStart,beam.from,listener,settings.effects*.60f,repairRange);
            }
            auto& c=*found;c.pos=beam.from;
            // Fade the contact layer in/out without restarting it at every collision.
            const float target=beam.repairing?1.f:0.f;
            c.contactGain+=(target-c.contactGain)*std::clamp(dt*20.f,0.f,1.f);
            c.loopGain=std::min(1.f,c.loopGain+std::max(0.f,dt)*12.f);
            updateRepairLoop(c.loop,beam.from,listener,settings.effects*.70f*c.loopGain);
            updateRepairLoop(c.contact,beam.to,listener,settings.effects*.65f*c.contactGain);
        }
    }
private:
    using Vec=AnnihilationProtocol::Vec;
    struct Voice {Sound sound;Entities::EntityId reloadEntity=0;bool secondary=false;Entities::EntityId sourceEntity=0;float peakGain=0;};
    struct TurretSamples {Sound start{},stop{};std::string loop;};
    struct TurretChannel {
        Entities::EntityId id;bool secondary;TurretAudio type;Music loop;
        Vec pos;bool retained=false;
    };
    struct RepairChannel {
        Entities::EntityId id=0;
        Music loop{},contact{};
        Vec pos{};
        float contactGain=0,loopGain=0;
        bool retained=false;
    };
    static constexpr float repairRange=480.f;
    static std::string streamPath(const std::filesystem::path& path){
        if(std::filesystem::is_regular_file(path))return path.string();
        TraceLog(LOG_WARNING,"Missing repair stream: %s",path.string().c_str());return {};
    }
    static Music openRepairLoop(const std::string& path){
        if(path.empty())return {};
        auto music=LoadMusicStream(path.c_str());
        if(!IsMusicValid(music)){TraceLog(LOG_WARNING,"Could not load repair loop: %s",path.c_str());return {};}
        music.looping=true;SetMusicVolume(music,0.f);PlayMusicStream(music);return music;
    }
    static void updateRepairLoop(Music music,Vec pos,Vec listener,float gain){
        if(!IsMusicValid(music))return;
        SetMusicVolume(music,gain*attenuation(pos,listener,repairRange));
        SetMusicPan(music,pan(pos,listener,repairRange));UpdateMusicStream(music);
    }
    static void releaseRepair(RepairChannel& c){
        for(auto* music:{&c.loop,&c.contact})if(IsMusicValid(*music)){
            StopMusicStream(*music);UnloadMusicStream(*music);*music={};
        }
    }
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
        balanceVoices();
    }
    void balanceVoices(){
        float peak=0;for(const auto& v:voices)peak+=v.peakGain;
        const float scale=peak>.72f?.72f/peak:1.f;
        for(const auto& v:voices)SetSoundVolume(v.sound,v.peakGain*scale);
    }
    void play(Sound sample,Vec source,Vec listener,float gain,float range,float pitch=1.f,Entities::EntityId reloadEntity=0,bool secondary=false,Entities::EntityId sourceEntity=0){
        if(!sample.frameCount||gain<=0||attenuation(source,listener,range)<=0)return;
        if(voices.size()>=maxVoices){pruneVoices();if(voices.size()>=maxVoices)return;}
        if(sourceEntity&&std::count_if(voices.begin(),voices.end(),[&](const Voice& v){return v.sourceEntity==sourceEntity&&IsSoundPlaying(v.sound);})>=4)return;
        auto sound=LoadSoundAlias(sample);
        if(!IsSoundValid(sound))return;
        if(!position(sound,source,listener,gain,range)){UnloadSoundAlias(sound);return;}
        SetSoundPitch(sound,pitch);voices.push_back({sound,reloadEntity,secondary,sourceEntity,gain*attenuation(source,listener,range)});balanceVoices();PlaySound(sound);
    }
    static void release(TurretChannel& channel){StopMusicStream(channel.loop);UnloadMusicStream(channel.loop);}
    static bool audibleUnit(const Battlefield::World&,const UI::TacticalIntel&,const Battlefield::CombatUnit&);
    void updateTurrets(const Battlefield::World& world,const UI::TacticalIntel& intel,
                       const Settings::GameSettings& settings,bool active){
        const auto& units=world.units();
        const auto listener=world.playerPosition();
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
                if(distance<turretRange&&audibleUnit(world,intel,u))candidates.push_back({u.id,secondary,turretAudio(u.type,secondary),p,distance});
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
                if(active)for(const auto& u:units)if(u.id==c.id&&!u.unmanned&&audibleUnit(world,intel,u)){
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
    std::array<std::array<Sound,3>,weaponNames.size()> shots{};
    std::array<std::array<Sound,2>,weaponNames.size()> reloads{};
    std::array<TurretSamples,turretNames.size()> turrets{};
    std::array<Sound,static_cast<std::size_t>(Weapons::ProjectileType::Count)> fallback{};
    Sound impact{},explosion{},heavyExplosion{},enter{},leave{},reloadFallback{};
    struct Step {Entities::EntityId id;Vec last;float walked=0;bool gear=false,seen=false;};
    std::vector<Step> walkers;
    float flybyDelay=0,hurtDelay=0,impactDelay=0;
    void loadEffects(const std::filesystem::path&);
    std::array<std::array<Sound,3>,5> steps{},hits{};
    std::array<Sound,2> gear{},place{},debris{},latch{},stone{},flyby{};
    Sound tankBlast{},hurt{},fall{},eject{},splinters{},mine{},rocket{},shell{},metalBreak{},woodOpen{},hack{};
    std::vector<Voice> voices;
    std::vector<TurretChannel> rotating;
    Sound repairStart{},repairStop{};
    std::string repairLoop,repairContact;
    std::vector<RepairChannel> repairing;
};
}


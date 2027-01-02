#include "battlefield_loops.hpp"
#include "game_settings.hpp"
#include "raylib.h"
#include "tactical_intel.hpp"
#include "weapon_balance.hpp"
#include "world.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <vector>

namespace Resources {
namespace {
using AnnihilationProtocol::Vec;
using Battlefield::CombatUnit;
using Battlefield::Object;
using Entities::EntityId;
using Settings::GameSettings;

// Each engine has a dedicated sample. Pitch only expresses load and
// small variations between vehicles of the same model.
enum Clip {
    Light, Medium, Heavy, Mammoth, Incendiary, Electric, Tracks, Misfire,
    Flame, FlameHit, Microwave, MicrowaveHit, Debris, Wind,
    Foundry, Pump, Generator, Electronics, Service, Headquarters, Hospital, Radar,
    Start, Stop, Brake, Ignition, Extinguish, Charge, Discharge, Count
};
constexpr const char* names[]={
    "engine_light","engine_medium","engine_heavy","engine_mammoth","engine_flame","engine_microwave",
    "tracks","misfire","flame","flame_contact","microwave","microwave_contact","debris","wind",
    "foundry","pump","generator","electronics","service","headquarters","hospital","radar",
    "start","stop","brake","ignition","extinguish","charge","discharge"
};
static_assert(std::size(names)==Count);
constexpr float engineRange=510.f, weaponRange=640.f, siteRange=330.f;
constexpr std::size_t maxTanks=6, maxVoices=36;

Clip engineFor(Object type){
    switch(type){
        case Object::LightTank:return Light;
        case Object::HeavyTank:return Heavy;
        case Object::MammothTank:return Mammoth;
        case Object::FlamethrowerTank:return Incendiary;
        case Object::MicrowaveTank:return Electric;
        default:return Medium;
    }
}
Clip siteFor(Object type){
    switch(type){
        case Object::RadarStation:return Radar;
        case Object::OilRefinery:return Pump;
        case Object::VehicleRepairCenter:return Service;
        case Object::Hospital:return Hospital;
        case Object::ElectronicsPlant:return Electronics;
        case Object::MetalProcessingPlant:return Foundry;
        case Object::MainBuilding:return Headquarters;
        case Object::EnergyPlant:return Generator;
        default:return Count;
    }
}
float separation(Vec a,Vec b){
    const auto x=a.x-b.x,y=a.y-b.y;
    return std::sqrt(x*x+y*y);
}
struct Voice {
    Clip clip;
    EntityId id;
    Music stream;
    float level=0, target=0;
};
struct Drive {
    EntityId id=0;
    float heading=0,rpm=0,brakeDelay=0,beamHold=0;
    bool running=false, moving=false;
};
}

struct BattlefieldLoops::Mixer {
    // Compressed or PCM source bytes must outlive all raylib decoder contexts.
    // Read each WAV once, outside gameplay, even for many simultaneous tanks.
    std::array<std::vector<unsigned char>,Count> data;
    std::array<bool,Count> failed{};
    std::vector<Voice> voices;
    std::array<Drive,maxTanks> drives{};
    Vec listener{};
    bool resumed=false;

    explicit Mixer(const std::filesystem::path& assets){
        voices.reserve(maxVoices);
        for(int i=0;i<Count;++i){
            auto path=assets/"Annihilation Protocol Sounds"/"Loops"/(std::string(names[i])+".wav");
            std::ifstream file(path,std::ios::binary|std::ios::ate);
            auto length=static_cast<std::streamoff>(file.tellg());
            if(length>44 && length<8*1024*1024){
                data[i].resize(static_cast<std::size_t>(length));
                file.seekg(0);
                if(file.read(reinterpret_cast<char*>(data[i].data()),length))continue;
                data[i].clear();
            }
            TraceLog(LOG_WARNING,"Missing or invalid battlefield audio: %s",names[i]);
        }
    }
    ~Mixer(){clear();}
    static void release(Voice& voice){
        StopMusicStream(voice.stream);
        UnloadMusicStream(voice.stream);
    }
    void clear(){
        for(auto& voice:voices)release(voice);
        voices.clear();
        drives={};
        resumed=false;
    }

    // A loop is identified by its source and clip. Untouched loops fade out at
    // their last known position, without following a target into fog of war.
    void play(Clip clip,EntityId id,Vec source,float range,float gain,float pitch=1.f){
        const float falloff=1.f-separation(source,listener)/range;
        if(falloff<=0 || gain<=0 || failed[clip] || data[clip].empty())return;
        gain*=falloff*falloff;
        if(gain<.002f)return;
        const float pan=std::clamp(.5f-(source.x-listener.x)/(2.f*range),0.f,1.f);
        for(auto& voice:voices)if(voice.clip==clip && voice.id==id){
            if(!voice.stream.looping)return;
            voice.target=gain;
            SetMusicPan(voice.stream,pan);
            SetMusicPitch(voice.stream,pitch);
            return;
        }
        if(voices.size()>=maxVoices)return;
        auto& bytes=data[clip];
        auto stream=LoadMusicStreamFromMemory(".wav",bytes.data(),static_cast<int>(bytes.size()));
        if(!IsMusicValid(stream)){
            TraceLog(LOG_WARNING,"Unable to decode battlefield audio: %s",names[clip]);
            failed[clip]=true;
            return;
        }
        stream.looping=clip<Start;
        const float level=stream.looping?0.f:gain;
        SetMusicVolume(stream,level);
        SetMusicPan(stream,pan);
        SetMusicPitch(stream,pitch);
        PlayMusicStream(stream);
        voices.push_back({clip,id,stream,level,gain});
    }

    void mix(float dt){
        const float blend=1.f-std::exp(-26.f*dt);
        for(auto it=voices.begin();it!=voices.end();){
            auto& voice=*it;
            if(voice.stream.looping){
                voice.level+=(voice.target-voice.level)*blend;
                SetMusicVolume(voice.stream,voice.level);
            }
            UpdateMusicStream(voice.stream);
            if((voice.target==0 && voice.level<.001f)||!IsMusicStreamPlaying(voice.stream)){
                release(voice);
                it=voices.erase(it);
            }else ++it;
        }
    }

    void beam(const Battlefield::World& world,const GameSettings& settings,const UI::TacticalIntel& intel,
              const CombatUnit& unit,Drive& drive,float dt){
        const bool fire=unit.type==Object::FlamethrowerTank;
        const bool wasFiring=drive.beamHold>0;
        // The pulses overlap. Keep the emitter alive across short gaps without
        // making the travelling tip hold the firing sound open after release.
        if(!fire&&unit.microwave.overheated)drive.beamHold=0;
        else drive.beamHold=unit.cooldown>0?.06f:std::max(0.f,drive.beamHold-dt);
        if(drive.beamHold>0){
            if(!wasFiring)play(fire?Ignition:Charge,unit.id,unit.pos,weaponRange,.55f*settings.weapons);
            play(fire?Flame:Microwave,unit.id,unit.pos,weaponRange,.48f*settings.weapons);
        }else if(wasFiring)play(fire?Extinguish:Discharge,unit.id,unit.pos,weaponRange,.44f*settings.weapons);

        // One spatial contact per emitter, even when several rays overlap.
        for(const auto& shot:world.projectiles()){
            if(shot.source!=unit.id || !Weapons::areaBeam(shot.type))continue;
            // Use this tick's visible contact, never a previous, hidden target.
            for(int i=0;i<Weapons::beamRays;++i){
                const auto& lane=shot.rays[i];
                if(lane.length<=Weapons::beamTail(shot)||lane.length>=shot.beamRange)continue;
                if(lane.contact.unit){
                    const auto& target=world.entity(lane.contact.unit);
                    if(target.alive()&&(!intel.detects(target)||world.concealed(target.pos)))continue;
                }else if(lane.contact.object<0)continue;
                const Vec pos=Weapons::lanePoint(shot,i,lane.length);
                if(!intel.sees(pos) || world.concealed(pos))continue;
                play(fire?FlameHit:MicrowaveHit,unit.id,pos,weaponRange,.34f*settings.effects);
                return;
            }
        }
    }

    void driveTank(const Battlefield::World& world,const GameSettings& settings,const UI::TacticalIntel& intel,
                   const CombatUnit& unit,Drive& drive,float dt){
        const bool known=drive.id==unit.id;
        const bool running=!unit.unmanned;
        const float tuning=.976f+.008f*float(unit.id%7);
        const bool local=unit.id==world.controlled().id;
        const float engine=settings.engines*(local?1.f:.74f);
        if(running!=drive.running && (known || (local && resumed)))
            play(running?Start:Stop,unit.id,unit.pos,engineRange,.54f*engine,tuning);
        const bool turning=known && std::abs(std::remainder(unit.heading-drive.heading,360.f))>.01f;
        drive.id=unit.id;
        drive.heading=unit.heading;
        drive.running=running;
        if(!running){
            drive.rpm=drive.beamHold=0;
            drive.moving=false;
            return;
        }

        const float load=unit.moving?1.f:turning?.52f:0.f;
        drive.brakeDelay=std::max(0.f,drive.brakeDelay-dt);
        if(drive.moving && !unit.moving && drive.rpm>.55f && drive.brakeDelay==0){
            play(Brake,unit.id,unit.pos,engineRange,.31f*settings.movement,tuning);
            drive.brakeDelay=.6f;
        }
        drive.moving=unit.moving;
        drive.rpm+=(load-drive.rpm)*(1.f-std::exp(-dt*(load>drive.rpm?4.f:7.f)));
        const float rpm=drive.rpm;
        const float health=float(unit.health)/float(Battlefield::unitSpec(unit.type).health);
        const float pitch=tuning*(.86f+.36f*rpm);
        play(engineFor(unit.type),unit.id,unit.pos,engineRange,engine*(.26f+.18f*rpm),pitch);
        if(load>0)play(Tracks,unit.id,unit.pos,engineRange,settings.movement*(.11f+.13f*rpm),tuning*(.75f+.4f*rpm));
        if(health<.35f)play(Misfire,unit.id,unit.pos,engineRange,engine*(.42f-health*.65f),pitch);
        if(unit.type==Object::FlamethrowerTank || unit.type==Object::MicrowaveTank)
            beam(world,settings,intel,unit,drive,dt);
    }

    void vehicles(const Battlefield::World& world,const GameSettings& settings,const UI::TacticalIntel& intel,float dt){
        struct Candidate { float range; const CombatUnit* unit; };
        std::array<Candidate,maxTanks> nearest{};
        std::size_t n=0;
        const CombatUnit* burning=nullptr;
        float fireRange=siteRange;
        for(const auto& unit:world.units()){
            if(!Battlefield::isTank(unit.type) || !unit.present())continue;
            const float distance=separation(unit.pos,listener);
            if(distance>=weaponRange)continue;
            if(!unit.alive()){
                if(unit.dispersed && unit.wreckAge<9.f && distance<fireRange && intel.sees(unit.pos)
                   && !world.concealed(unit.pos)){
                    burning=&unit;
                    fireRange=distance;
                }
                continue;
            }
            if(!intel.detects(unit) || (unit.team!=world.team() && world.concealed(unit.pos)))continue;
            // Keep the closest occupied tanks, plus nearby parked tanks so we
            // can distinguish a new driver from a new sighting or a resume.
            if(unit.unmanned && distance>160.f)continue;
            const float score=distance+(unit.unmanned?weaponRange:0.f);
            std::size_t k=n;
            while(k>0 && nearest[k-1].range>score){
                if(k<maxTanks)nearest[k]=nearest[k-1];
                --k;
            }
            if(k<maxTanks){
                nearest[k]={score,&unit};
                n=std::min(n+1,maxTanks);
            }
        }
        if(burning)play(Debris,burning->id,burning->pos,siteRange,.26f*settings.effects*(1.f-burning->wreckAge/9.f));
        const auto previous=drives;
        drives={};
        for(std::size_t i=0;i<n;++i){
            const auto& unit=*nearest[i].unit;
            for(const auto& old:previous)if(old.id==unit.id){drives[i]=old;break;}
            driveTank(world,settings,intel,unit,drives[i],dt);
        }
        resumed=true;
    }

    void surroundings(const Battlefield::World& world,const GameSettings& settings,const UI::TacticalIntel& intel){
        if(settings.ambience<=0)return;
        play(Wind,0,listener,siteRange,settings.ambience*(world.concealed(listener)?.032f:.11f));
        const auto& map=world.mapData();
        constexpr int tiles=int(siteRange/Battlefield::tile)+1;
        const int cx=int(listener.x/Battlefield::tile),cy=int(listener.y/Battlefield::tile);
        struct Site { float distance=siteRange; Vec pos{}; EntityId id=0; };
        std::array<Site,Count> nearest{};
        // A bank of identical adjacent buildings should not multiply the level.
        for(int layer=0;layer<map.layers();++layer)
            for(int y=std::max(0,cy-tiles);y<=std::min(map.height()-1,cy+tiles);++y)
                for(int x=std::max(0,cx-tiles);x<=std::min(map.width()-1,cx+tiles);++x){
                    const int row=y+layer*map.height();
                    const auto& cell=map.at(x,row);
                    const bool building=Battlefield::isStructurePlatform(cell.object) && cell.buildRemaining>0;
                    if(!building && (!Battlefield::isFunctionalStructure(cell.object) || cell.structureHealth<=0))continue;
                    const Clip clip=building?Foundry:siteFor(cell.object);
                    if(clip==Count)continue;
                    const auto pos=map.position(x,row,cell);
                    const float distance=separation(pos,listener);
                    if(distance>=nearest[clip].distance || !intel.sees(pos))continue;
                    nearest[clip]={distance,pos,EntityId(1+row*map.width()+x)};
                }
        for(int i=Foundry;i<=Radar;++i){
            const auto& site=nearest[i];
            if(site.id)play(Clip(i),site.id,site.pos,siteRange,.28f*settings.ambience);
        }
    }
};

BattlefieldLoops::BattlefieldLoops(const std::filesystem::path& assets){
    // Vereiste 40: 40. 2 useful and correct smart pointers
    // BattlefieldLoops bezit de optionele mixer exclusief via unique_ptr. Zonder audioapparaat blijft de pointer leeg.
    // Zie ook het gedeelde masker in game_assets.cpp.
    if(IsAudioDeviceReady())mixer=std::make_unique<Mixer>(assets);
}
// Vereiste 42: 42. dynamic memory removing (delete or kill children)
// De standaarddestructor vernietigt de unique_ptr en daarmee een eventueel aangemaakte Mixer. Dit is automatische vrijgave via RAII.
BattlefieldLoops::~BattlefieldLoops()=default;

void BattlefieldLoops::update(const Battlefield::World& world,const Settings::GameSettings& settings,
                              const UI::TacticalIntel& intel,bool active,float dt){
    if(!mixer)return;
    if(!active){mixer->clear();return;}
    dt=std::clamp(dt,0.f,.2f);
    mixer->listener=world.playerPosition();
    for(auto& voice:mixer->voices)if(voice.stream.looping)voice.target=0;
    mixer->vehicles(world,settings,intel,dt);
    mixer->surroundings(world,settings,intel);
    mixer->mix(dt);
}
}

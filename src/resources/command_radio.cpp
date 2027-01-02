#include "command_radio.hpp"
#include "map_data.hpp"
#include <algorithm>
namespace Resources {
CommandRadio::CommandRadio(const std::filesystem::path& assets){
    if(!IsAudioDeviceReady())return;
    const char* names[]={"online","hq_attack","hq_lost","capturing","contested","secured","lost",
        "building","ready","structure_lost","radar_online","radar_offline","insufficient",
        "sentry","hacked","respawn","eliminated","victory","defeat",
        "out_of_ammo","heat_critical","overheated","weapon_ready","energy_depleted",
        "emergency_ejection","ammo_replenished","mine_armed","sentry_recovered"};
    static_assert(sizeof(names)/sizeof(*names)==Count);
    const auto voice=assets/"Annihilation Protocol Sounds"/"Argus";
    for(int i=0;i<Count;++i)lines[i].sound=cache.load((voice/(std::string(names[i])+".wav")).string());
    auto ui=[&](const char* name){return cache.load((assets/"Interface Sounds"/"Audio"/name).string());};
    accepted=ui("confirmation_002.ogg");denied=ui("error_001.ogg");
    activate=ui("maximize_001.ogg");deactivate=ui("minimize_001.ogg");
    pickup=ui("drop_001.ogg");armed=ui("tick_001.ogg");
}
void CommandRadio::silence(){
    if(speaking!=Count)StopSound(lines[speaking].sound);
    speaking=Count;
    for(auto& line:lines)line.remaining=0;
}
void CommandRadio::cancel(Cue cue){
    lines[cue].remaining=0;
    if(speaking==cue){StopSound(lines[cue].sound);speaking=Count;}
}
// Equipment alerts refer to the current loadout and seat.
void CommandRadio::clearEquipmentMessages(){
    for(auto cue:{OutOfAmmo,HeatCritical,Overheated,WeaponReady,EnergyDepleted,
                  Ejection,Replenished,MineArmed,SentryRecovered,Sentry})cancel(cue);
}
void CommandRadio::reset(){
    if(previewing)StopSound(lines[Online].sound);
    previewing=false;
    silence();
    for(auto& line:lines)line.delay=0;
    for(auto s:{accepted,denied,activate,deactivate,pickup,armed})if(s.frameCount)StopSound(s);
    started=finished=false;
    gap=feedbackDelay=0;
}
void CommandRadio::feedback(Sound sample,const Settings::GameSettings& settings){
    if(!sample.frameCount||settings.muted||settings.master<=0||settings.interfaceVolume<=0||feedbackDelay>0)return;
    SetSoundVolume(sample,settings.interfaceVolume*.45f);
    PlaySound(sample);
    feedbackDelay=.16f;
}
void CommandRadio::request(Cue cue,int priority,float cooldown,float lifetime){
    auto& line=lines[cue];
    if(finished||!line.sound.frameCount||line.delay>0||line.remaining>0||speaking==cue)return;
    // Do not queue time-sensitive warnings behind a longer announcement.
    line.remaining=lifetime>0?lifetime:(priority>=3?5.f:2.6f);
    line.priority=priority;
    line.delay=cooldown;
}
void CommandRadio::insufficient(const Settings::GameSettings& settings){
    feedback(denied,settings);
    request(Insufficient,2);
}
// Audition the actual voice with the current sliders, without using match cooldowns.
void CommandRadio::preview(const Settings::GameSettings& settings,bool onAudioPage,bool requested){
    if(!previewing&&(!onAudioPage||!requested))return;
    auto voice=lines[Online].sound;
    if(!voice.frameCount)return;
    if(!onAudioPage||settings.muted||settings.master<=0||!settings.argusEnabled||settings.commanderVolume<=0){
        if(previewing)StopSound(voice);
        previewing=false;
        return;
    }
    SetSoundVolume(voice,settings.commanderVolume);
    if(requested)PlaySound(voice);
    previewing=IsSoundPlaying(voice);
}
void CommandRadio::result(int winner,unsigned team){
    if(finished)return;
    silence();
    gap=0;
    if(winner>=0&&winner<Battlefield::neutralTeam)request(unsigned(winner)==team?Victory:Defeat,5);
    finished=true;
}
void CommandRadio::event(const Engine::Event& e,unsigned team,Entities::PlayerId player,
                         const Settings::GameSettings& settings){
    using E=Engine::EventType;
    if(finished)return;
    if(e.type==E::MatchEnded){result(int(e.team),team);return;}
    if(e.type==E::TeamEliminated&&e.team!=team)request(Eliminated,2);
    if(e.team==team){
        switch(e.type){
        case E::CaptureStarted:request(Capturing);break;
        case E::CaptureContested:lines[Capturing].remaining=0;request(Contested,2,9.f);break;
        case E::CaptureCompleted:lines[Capturing].remaining=lines[Contested].remaining=0;request(Secured,2);break;
        case E::CaptureLost:lines[Contested].remaining=0;request(Lost,3);break;
        case E::ConstructionStarted:request(Building);break;
        case E::ConstructionReady:request(Ready,2);break;
        case E::StructureLost:request(StructureLost,3);break;
        case E::HQAttacked:request(HQAttack,3,14.f);break;
        case E::HQDestroyed:
            cancel(HQAttack);
            request(HQLost,4);break;
        default:break;
        }
    }
    // A mine can trigger on its first armed tick. Explosions carry the
    // exact position but no owner. Only cancel our matching pending cue.
    if(e.type==E::MineExploded&&lines[MineArmed].remaining>0&&
       e.position.x==armedAt.x&&e.position.y==armedAt.y)lines[MineArmed].remaining=0;
    if(!player||e.player!=player)return;
    switch(e.type){
    case E::OutOfAmmo:cancel(Replenished);request(OutOfAmmo,2,3.f);break;
    case E::HeatCritical:
        // There is only 1.5 s between the warning and a fully hot emitter.
        request(HeatCritical,2,9.f,.22f);
        break;
    case E::Overheated:
        lines[HeatCritical].remaining=lines[WeaponReady].remaining=0;
        request(Overheated,3,4.f,1.8f);
        break;
    case E::WeaponReady:
        lines[HeatCritical].remaining=lines[Overheated].remaining=0;
        request(WeaponReady,2,4.f);break;
    case E::EnergyDepleted:request(EnergyDepleted,2,8.f);break;
    case E::WeaponFired:lines[OutOfAmmo].remaining=0;break;
    case E::VehicleEjected:
        clearEquipmentMessages();
        request(Ejection,3,5.f,.8f);
        break;
    case E::VehicleEntered:case E::VehicleExited:case E::PlayerDied:
        clearEquipmentMessages();break;
    case E::InsufficientResources:insufficient(settings);break;
    case E::UnitCaptured:request(Hacked,2);break;
    case E::SentryDeployed:cancel(SentryRecovered);request(Sentry);break;
    case E::RespawnReady:feedback(accepted,settings);request(Respawn,2);break;
    case E::PlayerDeployed:clearEquipmentMessages();lines[Respawn].remaining=0;feedback(activate,settings);break;
    case E::HQResupplied:
        cancel(OutOfAmmo);
        feedback(accepted,settings);
        request(Replenished,1,6.f,1.2f);
        break;
    case E::SentryDismantled:
        cancel(Sentry);
        feedback(accepted,settings);
        request(SentryRecovered,1,5.f,1.2f);
        break;
    case E::SalvageCollected:feedback(pickup,settings);break;
    case E::StealthOn:feedback(activate,settings);break;
    case E::StealthOff:feedback(deactivate,settings);break;
    case E::MineArmed:
        feedback(armed,settings);
        if(lines[MineArmed].remaining<=0)armedAt=e.position;
        request(MineArmed,1,5.f,.45f);
        break;
    default:break;
    }
}
void CommandRadio::update(unsigned team,bool radar,bool inMatch,bool paused,
                          const Settings::GameSettings& settings,float dt){
    if(!inMatch){if(started)reset();return;}
    if(started&&team!=currentTeam)reset();
    if(!started){
        started=true;currentTeam=team;radarActive=radar;
        request(Online);
    }else if(radarActive!=radar){
        radarActive=radar;
        // Report the coverage change once, even when several stations are built.
        lines[radar?RadarOffline:RadarOnline].remaining=0;
        if(radar)lines[Ready].remaining=0;
        request(radar?RadarOnline:RadarOffline,3,2.f);
    }
    feedbackDelay=std::max(0.f,feedbackDelay-dt);
    gap=std::max(0.f,gap-dt);
    for(auto& line:lines)line.delay=std::max(0.f,line.delay-dt);
    if(paused||settings.muted||settings.master<=0||!settings.argusEnabled||settings.commanderVolume<=0){
        silence();
        return;
    }
    if(speaking!=Count){
        auto sound=lines[speaking].sound;
        SetSoundVolume(sound,settings.commanderVolume);
        if(!IsSoundPlaying(sound)){speaking=Count;gap=.16f;}
    }
    Cue next=Count;
    for(int i=0;i<Count;++i){
        auto& line=lines[i];
        if(line.remaining<=0)continue;
        if(next==Count||line.priority>lines[next].priority)next=Cue(i);
        line.remaining=std::max(0.f,line.remaining-dt);
    }
    if(next==Count||gap>0)return;
    if(speaking!=Count){
        if(lines[next].priority<3||lines[next].priority<=lines[speaking].priority)return;
        StopSound(lines[speaking].sound);
    }
    if(next!=Online)lines[Online].remaining=0;
    speaking=next;
    auto& line=lines[next];line.remaining=0;
    SetSoundVolume(line.sound,settings.commanderVolume);
    PlaySound(line.sound);
}
}

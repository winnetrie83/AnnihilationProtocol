#include "soundtrack.hpp"
#include "game_settings.hpp"
#include <algorithm>
#include <cmath>

namespace Resources {
Soundtrack::Soundtrack(const std::filesystem::path& assets)
    :folder(assets/"Annihilation Protocol Sounds"/"Music"){}

Soundtrack::~Soundtrack(){
    release(previous);
    release(current);
}

void Soundtrack::release(Channel& channel){
    if(!channel.open())return;
    StopMusicStream(channel.stream);
    UnloadMusicStream(channel.stream);
    channel={};
}

void Soundtrack::pump(Channel& channel){
    if(!channel.open())return;
    UpdateMusicStream(channel.stream);
    if(!IsMusicStreamPlaying(channel.stream))release(channel);
}

const char* Soundtrack::title() const {
    return current.open()?songs[current.track].title:nullptr;
}

Soundtrack::Track Soundtrack::first(MusicScene target) const {
    if(target==MusicScene::Editor)return ColdFront;
    if(target==MusicScene::Match)return RedlineConvoy;
    return IronDawn;
}

Soundtrack::Track Soundtrack::next() const {
    if(scene==MusicScene::Editor)return current.track==ColdFront?RelayZero:ColdFront;
    // The title theme repeats in the lobby. Next track lets the menu audition
    // the whole album. Matches alternate heavy tracks with quieter ones.
    if(scene==MusicScene::Menu&&current.track==IronDawn&&!pendingSkip)return IronDawn;
    if(current.track==RelayZero)return scene==MusicScene::Match?RedlineConvoy:IronDawn;
    return Track(int(current.track)+1);
}

bool Soundtrack::start(Track preferred,float seconds){
    // Called with at most one live stream. A corrupt file is skipped for this
    // session, so it cannot cause a disk access or warning on every frame.
    // Prefer another track in this scene. A missing battle track should not
    // bring the menu theme into a match while the other tracks still work.
    std::array<Track,Count> order{IronDawn,RedlineConvoy,ColdFront,BreachVector,RelayZero};
    if(scene==MusicScene::Editor)order={ColdFront,RelayZero,IronDawn,RedlineConvoy,BreachVector};
    if(scene==MusicScene::Match)order={RedlineConvoy,ColdFront,BreachVector,RelayZero,IronDawn};
    const int slots=scene==MusicScene::Editor?2:scene==MusicScene::Match?4:Count;
    const auto end=order.begin()+slots;
    std::rotate(order.begin(),std::find(order.begin(),end,preferred),end);
    for(const Track t:order){
        if(unavailable[t])continue;
        const auto path=folder/songs[t].file;
        std::error_code error;
        Music stream{};
        if(std::filesystem::is_regular_file(path,error))stream=LoadMusicStream(path.string().c_str());
        const bool valid=IsMusicValid(stream)&&stream.stream.buffer;
        const float length=valid?GetMusicTimeLength(stream):0.f;
        if(!valid||!std::isfinite(length)||length<=0){
            if(stream.ctxData||stream.stream.buffer)UnloadMusicStream(stream);
            unavailable[t]=true;
            TraceLog(LOG_WARNING,"Music unavailable: %s",path.string().c_str());
            continue;
        }
        stream.looping=false;
        SetMusicVolume(stream,0.f);
        PlayMusicStream(stream);
        previous=current;
        current={stream,t,length};
        progress=0;
        fadeTime=std::min(seconds,length*.4f);
        return true;
    }
    return false;
}

void Soundtrack::update(MusicScene target,const Settings::GameSettings& settings,
                        bool voice,bool subdued,bool skip,float dt){
    if(!IsAudioDeviceReady()||(!current.open()&&std::all_of(unavailable.begin(),unavailable.end(),[](bool b){return b;})))return;
    const bool silent=!settings.musicEnabled||settings.music<=0||settings.muted||settings.master<=0;
    if(silent!=paused){
        for(const auto* c:{&current,&previous})if(c->open()){
            SetMusicVolume(c->stream,0.f);
            if(silent)PauseMusicStream(c->stream);
            else ResumeMusicStream(c->stream);
        }
        paused=silent;
    }
    if(paused)return;
    dt=std::clamp(dt,0.f,.1f);
    pump(previous);
    pump(current);
    if(!current.open()&&previous.open()){
        current=previous;previous={};progress=1.f;
    }
    if(skip)pendingSkip=true;
    const bool changed=scene!=target;
    if(changed)pendingSkip=false;

    // Finish a running fade before accepting another transition. Never use
    // more than two decoders, even when clicking Next repeatedly.
    if(!previous.open()){
        if(changed||!current.open()){
            scene=target;
            const auto track=first(target);
            if(!current.open()||current.track!=track)start(track,changed?1.65f:.85f);
        }else{
            const float remaining=current.length-GetMusicTimePlayed(current.stream);
            const float overlap=std::min(2.7f,current.length*.35f);
            if(pendingSkip||remaining<=overlap){
                start(next(),pendingSkip?.85f:overlap);
                pendingSkip=false;
            }
        }
    }
    if(!current.open())return;
    const float duration=(pendingSkip||scene!=target)?.28f:fadeTime;
    progress=std::min(1.f,progress+dt/duration);
    // ARGUS needs a quick opening in the mix, then a soft recovery. The
    // master level is already applied once to the whole raylib device.
    const float targetLevel=(voice?.26f:1.f)*(subdued?.62f:1.f);
    level+=(targetLevel-level)*(1.f-std::exp(-dt*(targetLevel<level?26.f:3.2f)));
    const float volume=level*settings.music;
    const float angle=progress*1.570796327f;
    SetMusicVolume(current.stream,volume*std::sin(angle));
    if(previous.open()){
        if(progress>=1.f)release(previous);
        else SetMusicVolume(previous.stream,volume*std::cos(angle));
    }
}
}

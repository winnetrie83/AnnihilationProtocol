#pragma once
#include "game_events.hpp"
#include "combat_units.hpp"
#include "weapon_balance.hpp"
#include <vector>
#include <algorithm>
#include <unordered_map>
namespace Rendering {
enum class ParticleKind {
    Flash, Smoke, Dust, Fire, Casing, Track, Spark, Burst, CrateFragment, CrateLid,
    BloodDrop, BloodStain, GearFragment, BarrelFragment, TankFragment, TankExplosion,
    Shockwave, Ricochet, Chip, Exhaust
};
struct Particle {
    AnnihilationProtocol::Vec pos, velocity;
    float age, lifetime, radius;
    ParticleKind kind;
    float heading=0;
    unsigned variant=0;
    Battlefield::Object source=Battlefield::Object::None;
    std::uint8_t team=Battlefield::neutralTeam;
    float spriteScale=1.f;
};
inline bool isRocket(Weapons::ProjectileType type){
    return type==Weapons::ProjectileType::BazookaRocket||type==Weapons::ProjectileType::TurretRocket;
}
inline float rocketTravel(const Weapons::Shot& shot){
    const auto launcher=shot.type==Weapons::ProjectileType::BazookaRocket?
        Battlefield::Object::BazookaSoldier:Battlefield::Object::RocketTurret;
    return std::max(0.f,Battlefield::unitSpec(launcher).range-shot.life*shot.speed);
}
// Kenney paired tread textures have a 16-source-pixel vertical repeat.
struct TrackStyle { unsigned texture; float sourceWidth,bodyWidth; };
inline constexpr TrackStyle trackStyle(Battlefield::Object type){
    using Battlefield::Object;
    switch(type){
    case Object::LightTank:return {0,74.f,84.f};
    case Object::MammothTank:return {2,82.f,124.f};
    default:return {1,82.f,104.f};
    }
}
// Cosmetic only. Does not alter health, collision or authoritative simulation.
class ParticleSystem {
public:
    void clear(){particles.clear();groundTracks.clear();trackOrigins.clear();sampleTime=0;}
    void update(float dt){
        // Emissions from large resting pieces are staged separately so push_back
        // never invalidates a fragment reference during the particle update.
        std::vector<Particle> emissions;
        for(auto& p:particles){
            const float previousAge=p.age;
            const float travel=p.kind==ParticleKind::TankFragment?std::min(dt,std::max(0.f,1.15f-previousAge)):dt;
            p.age+=dt;p.pos.x+=p.velocity.x*travel;p.pos.y+=p.velocity.y*travel;
            if(p.kind==ParticleKind::TankFragment){
                p.heading+=travel*(p.variant%2?70.f:-60.f)*std::max(0.f,1.f-previousAge/1.15f);
                const float drag=std::exp(-travel*4.2f);
                p.velocity.x*=drag;p.velocity.y*=drag;
                if(p.age>=1.15f)p.velocity={};
                // Only selected large pieces burn. Smoke and fire gradually
                // shrink, stop before the piece fades and are purely cosmetic.
                const float burn=8.5f+float(p.variant%3)*1.5f;
                if(p.variant%2==0&&p.age<burn&&int(previousAge*7.f)!=int(p.age*7.f)){
                    const float heat=std::clamp(1.f-p.age/burn,0.f,1.f);
                    const float r=std::max(1.5f,p.radius*.75f*heat);
                    emissions.push_back({p.pos,{3.f,-9.f},0,.85f+heat*.6f,r,ParticleKind::Smoke,p.heading});
                    if(p.age<burn*.72f)emissions.push_back({p.pos,{1.f,-4.f},0,.30f,r*.8f,ParticleKind::Fire,p.heading});
                }
                continue;
            }
            if(p.kind==ParticleKind::Ricochet||p.kind==ParticleKind::Chip||
               p.kind==ParticleKind::CrateFragment||p.kind==ParticleKind::BarrelFragment||p.kind==ParticleKind::CrateLid||p.kind==ParticleKind::GearFragment||p.kind==ParticleKind::BloodDrop){
                const float drag=std::exp(-dt*3.5f);
                p.velocity.x*=drag;p.velocity.y*=drag;
                if(p.kind!=ParticleKind::BloodDrop)p.heading+=dt*(p.variant&1u?180.f:-145.f);
            }
        }
        particles.erase(std::remove_if(particles.begin(),particles.end(),[](const Particle& p){return p.age>=p.lifetime;}),particles.end());
        for(const auto& e:emissions)add(e);
        for(auto& p:groundTracks)p.age+=dt;
        groundTracks.erase(std::remove_if(groundTracks.begin(),groundTracks.end(),[](const Particle& p){return p.age>=p.lifetime;}),groundTracks.end());
    }
    // Place puffs at fixed distances behind the rocket, including when a
    // rendered frame spans several simulation ticks. Stop at the launch point.
    void observeRockets(const std::vector<Weapons::Shot>& shots,float dt){
        if(dt<=0)return;
        for(const auto& shot:shots){
            if(!isRocket(shot.type)||shot.speed<=0.f)continue;
            const auto dir=AnnihilationProtocol::forward(shot.heading);
            const float distance=rocketTravel(shot);
            const float step=6.f;
            const float span=std::min(dt*shot.speed,step*8);
            for(float back=std::fmod(distance,step);back<span&&back+9.f<=distance;back+=step){
                const float angle=std::fmod((distance-back)*22.91f,360.f);
                const auto drift=AnnihilationProtocol::forward(angle);
                auto p=shot.pos;
                p.x-=dir.x*(back+9.f);p.y-=dir.y*(back+9.f);
                add({p,{drift.x*9,drift.y*9-6},back/shot.speed,.47f,6.f,ParticleKind::Exhaust,angle});
            }
        }
    }
    void onEvent(const Engine::Event& e,Battlefield::Object source=Battlefield::Object::None){
        using Engine::EventType;
        if(e.type==EventType::WeaponFired||e.type==EventType::MuzzleFlash){
            muzzle(e,source);
        }else if(e.type==EventType::ProjectileImpact){
            impact(e);
        }else if(e.type==EventType::CrateDestroyed){
            const float s=std::clamp(e.scale,.5f,2.f);
            const bool metal=(e.variant&1u)!=0,explosive=(e.variant&2u)!=0;
            const int count=metal?11:14;
            for(int i=0;i<count;++i){
                const float angle=e.heading+360.f*i/count+float((i*17)%19)-9.f;
                const auto dir=AnnihilationProtocol::forward(angle);
                const float speed=(47.f+float((i*31)%65))*(explosive?1.4f:1.f)*s;
                add({{e.position.x+dir.x*3*s,e.position.y+dir.y*3*s},{dir.x*speed,dir.y*speed},0,.53f+.04f*(i%6),(metal?2.8f:4.7f)*s,ParticleKind::CrateFragment,angle,e.variant});
                if(metal&&i%2==0)add({e.position,{dir.x*speed,dir.y*speed},0,.22f,3.8f*s,ParticleKind::Spark,angle});
            }
            add({e.position,{},0,.42f,14.f*s,ParticleKind::Dust});
            if(explosive){
                add({e.position,{},0,.26f,17.f*s,ParticleKind::Burst});
                wave(e.position,36.f*s);
            }
        }else if(e.type==EventType::BarrelDestroyed){
            const float s=std::clamp(e.scale,.5f,3.f);
            const bool explosive=(e.variant&2u)!=0;
            const int count=explosive?16:12;
            for(int i=0;i<count;++i){
                const float angle=e.heading+360.f*i/count+float((i*17)%19)-9.f;
                const auto d=AnnihilationProtocol::forward(angle);
                const float speed=(55.f+float((i*31)%65))*(explosive?1.4f:1.f)*s;
                add({e.position,{d.x*speed,d.y*speed},0,.62f+.05f*(i%6),(3.8f+float(i%3))*s,ParticleKind::BarrelFragment,angle,e.variant});
                if(i%2==0)add({e.position,{d.x*speed,d.y*speed},0,.22f,3.8f*s,ParticleKind::Spark,angle});
            }
            add({e.position,{},0,.5f,15.f*s,ParticleKind::Dust});
            if(explosive){
                wave(e.position,51.f*s);
                add({e.position,{},0,.42f,27.f*s,ParticleKind::TankExplosion});
                add({e.position,{3,-9},0,1.25f,13.f*s,ParticleKind::Smoke});
            }
        }else if(e.type==EventType::TankDestroyed){
            using Battlefield::Object;
            const auto type=Object(e.variant&0xffffu);
            const auto team=static_cast<std::uint8_t>(e.variant>>16);
            if(!Battlefield::isTank(type))return;
            const float size=std::clamp(e.scale,.5f,3.f);
            const float bodyRadius=Battlefield::unitSpec(type).radius*size;
            // Original body, turret and barrel textures become separate pieces.
            // Six body panels + turret + barrel; Mammoth also ejects its MAG.
            const int count=type==Object::MammothTank?10:8;
            wave(e.position,bodyRadius*2.7f+22.f);
            add({e.position,{},0,.50f,bodyRadius*1.65f+12.f,ParticleKind::TankExplosion,e.heading});
            add({e.position,{},0,.34f,bodyRadius*1.20f,ParticleKind::Burst,e.heading});
            add({e.position,{},0,.70f,bodyRadius*1.15f,ParticleKind::Dust,e.heading});
            for(int i=0;i<count;++i){
                const float heading=e.heading+360.f*i/count+float((i*17)%23)-11.f;
                const auto dir=AnnihilationProtocol::forward(heading);
                const float speed=(70.f+float((i*31)%45))*std::clamp(bodyRadius/27.f,.65f,3.f);
                const float r=bodyRadius*(i<6?.44f:.36f);
                Particle piece{{e.position.x+dir.x*bodyRadius*.28f,e.position.y+dir.y*bodyRadius*.28f},{dir.x*speed,dir.y*speed},0,17.f+float(i%4)*1.5f,r,ParticleKind::TankFragment,e.heading+180.f+float(i*13),unsigned(i)};
                piece.source=type;piece.team=team;piece.spriteScale=size;add(piece);
            }
            const int sparks=14+int(bodyRadius*.4f);
            for(int i=0;i<sparks;++i){
                const float a=e.heading+360.f*i/sparks;
                const auto d=AnnihilationProtocol::forward(a);
                const float speed=90.f+float((i*37)%85);
                add({e.position,{d.x*speed,d.y*speed},0,.20f+.04f*(i%5),3.2f,ParticleKind::Spark,a});
                if(i%3==0)add({e.position,{d.x*35.f,d.y*35.f},0,1.2f+.1f*(i%5),bodyRadius*.35f,ParticleKind::Smoke,a});
            }
        }else if(e.type==EventType::VehicleEjected){
            auto d=AnnihilationProtocol::forward(e.heading);
            add({e.position,{d.x*12,d.y*12},0,.35f,8.f,ParticleKind::Dust,e.heading});
        }else if(e.type==EventType::SentryDismantled){
            for(int i=0;i<5;++i){
                auto d=AnnihilationProtocol::forward(i*72.f);
                add({e.position,{d.x*22,d.y*22},0,.25f,3.2f,ParticleKind::Spark,i*72.f});
            }
        }else if(e.type==EventType::CrateOpened){
            const float s=std::clamp(e.scale,.5f,2.f);
            auto dir=AnnihilationProtocol::forward(e.heading);
            add({e.position,{dir.x*30*s,dir.y*30*s},0,.38f,10.f*s,ParticleKind::CrateLid,e.heading,e.variant});
        }else if(e.type==EventType::InfantryHit||e.type==EventType::InfantryKilled){
            const bool killed=e.type==EventType::InfantryKilled,dispersed=killed&&(e.variant&1u);
            const float s=std::clamp(e.scale,.5f,2.f);
            const int count=dispersed?17:killed?10:4;
            for(int i=0;i<count;++i){
                const float angle=e.heading+(killed?360.f*i/count:float(i*20-30))+float((i*13)%15)-7.f;
                const auto dir=AnnihilationProtocol::forward(angle);
                const float speed=(26.f+(i*29)%65)*(dispersed?1.6f:1.f)*s;
                add({e.position,{dir.x*speed,dir.y*speed},0,.22f+.035f*(i%4),(1.2f+.45f*(i%3))*s,ParticleKind::BloodDrop,angle,unsigned(i%3)});
                const auto stain=AnnihilationProtocol::Vec{e.position.x+dir.x*speed*.09f,e.position.y+dir.y*speed*.09f};
                if(killed||i==0)add({stain,{},0,killed?17.f:9.f,(killed?2.4f:1.7f)*s,ParticleKind::BloodStain,angle,unsigned(i%3)});
                if(dispersed&&i%3==0)add({e.position,{dir.x*speed,dir.y*speed},0,.60f,3.8f*s,ParticleKind::GearFragment,angle,unsigned(i%2)});
            }
            if(killed)add({e.position,{},0,18.f,(dispersed?8.f:6.f)*s,ParticleKind::BloodStain,e.heading,1});
        }else if(e.type==EventType::RobotDestroyed){
            for(int i=0;i<10;++i){
                auto dir=AnnihilationProtocol::forward(36.f*i);
                add({e.position,{dir.x*62,dir.y*62},0,.6f,3.5f,ParticleKind::GearFragment,36.f*i,1});
                add({e.position,{dir.x*82,dir.y*82},0,.25f,4.f,ParticleKind::Spark,36.f*i});
            }
            add({e.position,{},0,.65f,10.f,ParticleKind::Smoke});
        }else if(e.type==EventType::MineExploded||e.type==EventType::UnitDestroyed||e.type==EventType::ObjectDestroyed){
            wave(e.position,e.type==EventType::MineExploded?55.f:43.f);
            add({e.position,{},0,.25f,e.type==EventType::UnitDestroyed?23.f:16.f,ParticleKind::Burst});
            for(int i=0;i<8;++i){
                auto dir=AnnihilationProtocol::forward(45.f*i);
                add({e.position,{dir.x*25,dir.y*25},0,.85f,9,ParticleKind::Smoke,45.f*i});
            }
        }
    }
    void observe(const std::vector<Battlefield::CombatUnit>& units,float dt){
        if(dt<=0)return;
        // Sample actual displacement, not time or movement input, so fast tanks
        // do not leave gaps and stationary tanks do not stamp the same spot.
        for(const auto& u:units){
            if(!u.present()||!u.alive()||!Battlefield::isTank(u.type)){trackOrigins.erase(u.id);continue;}
            stampTracks(u);
        }
        sampleTime+=dt;if(sampleTime<.10f)return;sampleTime=std::fmod(sampleTime,.10f);
        for(const auto& u:units){
            if(!u.present()||!u.alive()||!Battlefield::isTank(u.type))continue;
            const float hp=float(u.health)/Battlefield::unitSpec(u.type).health;
            if(hp<.65f)add({u.pos,{4,-12},0,.7f+(1-hp),4+(1-hp)*8,ParticleKind::Smoke,u.heading});
            if(hp<.20f)add({u.pos,{0,-6},0,.28f,7,ParticleKind::Fire,u.heading});
            if(!u.moving)continue;
            const auto transform=AnnihilationProtocol::Transform2D{u.pos,u.heading,1.f};
            for(int side:{-1,1}){
                auto p=transform.point({side*u.radius()*.64f,-u.radius()*.65f});
                add({p,{side*5.f,-8},0,.5f,6,ParticleKind::Dust,u.heading});
            }
        }
    }
    const std::vector<Particle>& all() const{return particles;}
    const std::vector<Particle>& tracks() const{return groundTracks;}
private:
    void wave(AnnihilationProtocol::Vec pos,float radius){
        add({pos,{},0,.21f+radius*.001f,radius,ParticleKind::Shockwave});
    }
    void muzzle(const Engine::Event& e,Battlefield::Object source){
        using P=Weapons::ProjectileType;
        using Battlefield::Object;
        // Continuous weapons have their own emitter. If the barrel is blocked,
        // render only the impact to avoid a flash on the far side of the wall.
        if(Weapons::areaBeam(e.projectile)||(e.type==Engine::EventType::WeaponFired&&e.variant==1))return;
        const bool cannon=e.projectile==P::CannonShell;
        const bool rocket=isRocket(e.projectile);
        const bool suppressed=source==Object::PhantomSoldier;
        float size=8.f;
        if(cannon){
            size=source==Object::LightTank?16.f:source==Object::MammothTank?26.f:
                 source==Object::HeavyTank?23.f:20.f;
        }else if(rocket||e.projectile==P::ShotgunPellet)size=12.f;
        else if(e.projectile==P::Mag||e.projectile==P::Gatling)size=10.f;
        else if(e.projectile==P::Pistol)size=suppressed?2.3f:6.f;
        size*=std::clamp(e.scale,.5f,2.f);
        add({e.position,{},0,cannon?.125f:suppressed?.034f:.070f,size,
             ParticleKind::Flash,e.heading,unsigned(e.projectile),source});
        if(!cannon&&!rocket){
            const auto side=AnnihilationProtocol::forward(e.heading+90.f);
            add({e.position,{side.x*22,side.y*22},0,.75f,2.5f,ParticleKind::Casing,e.heading+45.f});
        }else{
            for(int side:{-1,1}){
                const auto d=AnnihilationProtocol::forward(e.heading+side*54.f);
                add({e.position,{d.x*36,d.y*36-7},0,.52f,size*.53f,ParticleKind::Smoke,e.heading+side*77});
            }
        }
    }
    void impact(const Engine::Event& e){
        using M=Engine::ImpactMaterial;
        const auto surface=M(e.variant);
        const bool heavy=Weapons::explosive(e.projectile);
        if(heavy){
            const float blast=Weapons::splashRadius(e.projectile);
            wave(e.position,blast*1.52f);
            add({e.position,{},0,.32f,blast*.88f,ParticleKind::TankExplosion,e.heading});
            add({e.position,{3,-14},0,.83f,blast*.52f,ParticleKind::Smoke,e.heading});
        }
        // InfantryHit already supplies its own effect. Only armour produces
        // glowing streaks; masonry kicks up grit and timber sheds splinters.
        if(surface==M::Flesh)return;
        const bool steel=surface==M::Metal;
        const bool wood=surface==M::Wood;
        if(steel)add({e.position,{},0,.096f,heavy?14.f:7.f,ParticleKind::Spark,e.heading});
        else add({e.position,{2,-6},0,.31f,heavy?11.f:6.f,ParticleKind::Dust,e.heading});
        const int count=heavy?12:e.projectile==Weapons::ProjectileType::ShotgunPellet?2:steel?6:4;
        // Scatter back into the incident half-plane. These never cause a hit.
        const int seed=int(e.position.x*5.f+e.position.y*11.f+e.heading);
        for(int i=0;i<count;++i){
            const int variation=std::abs((seed+73*i)%101);
            const float angle=e.heading+180.f+((i+.5f)/count-.5f)*146.f+(variation-50)*.29f;
            const auto d=AnnihilationProtocol::forward(angle);
            const float speed=(steel?91.f+variation*1.54f:43.f+variation*.58f)*(heavy?1.5f:1.f);
            const float size=steel?4.3f+variation*.047f:wood?3.7f:2.f;
            add({e.position,{d.x*speed,d.y*speed},0,.115f+.018f*(variation%8),size,
                 steel?ParticleKind::Ricochet:ParticleKind::Chip,angle,e.variant});
        }
    }
    struct TrackOrigin {AnnihilationProtocol::Vec pos;float heading=0,carry=0;};
    void stampTracks(const Battlefield::CombatUnit& u){
        auto inserted=trackOrigins.emplace(u.id,TrackOrigin{u.pos,u.heading,0});
        auto& origin=inserted.first->second;
        if(inserted.second)return;
        const float dx=u.pos.x-origin.pos.x,dy=u.pos.y-origin.pos.y,distance=std::hypot(dx,dy);
        const auto style=trackStyle(u.type);
        const float width=style.bodyWidth*Battlefield::unitSpec(u.type).scale*u.size;
        const float spacing=std::max(2.f,width/style.sourceWidth*16.f);
        // A map reset or discontinuous relocation is not a continuous tread path.
        if(distance>150.f||!std::isfinite(distance)){origin={u.pos,u.heading,0};return;}
        if(distance>.001f){
            const float turn=std::remainder(u.heading-origin.heading,360.f);
            for(float d=spacing-origin.carry;d<=distance;d+=spacing){
                const float f=d/distance;
                if(groundTracks.size()>=4096)groundTracks.erase(groundTracks.begin(),groundTracks.begin()+256);
                groundTracks.push_back({{origin.pos.x+dx*f,origin.pos.y+dy*f},{},0,12.f,width*.5f,ParticleKind::Track,origin.heading+turn*f,style.texture});
            }
            origin.carry=std::fmod(origin.carry+distance,spacing);
        }
        origin.pos=u.pos;origin.heading=u.heading;
    }
    void add(Particle p){if(particles.size()<4096)particles.push_back(p);}
    std::vector<Particle> particles,groundTracks;
    std::unordered_map<Entities::EntityId,TrackOrigin> trackOrigins;
    float sampleTime=0;
};
}


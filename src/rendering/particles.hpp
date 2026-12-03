#pragma once
#include "game_events.hpp"
#include "combat_units.hpp"
#include "weapon_balance.hpp"
#include <vector>
#include <algorithm>
#include <unordered_map>
namespace Rendering {
enum class ParticleKind { Flash, Smoke, Dust, Fire, Casing, Track, Spark, Burst };
struct Particle {
    AnnihilationProtocol::Vec pos, velocity;
    float age, lifetime, radius;
    ParticleKind kind;
    float heading=0;
    unsigned variant=0;
};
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
    void clear(){particles.clear();groundTracks.clear();trackOrigins.clear();sampleTime=0;buildingSample=0;}
    void update(float dt){
        for(auto& p:particles){p.age+=dt;p.pos.x+=p.velocity.x*dt;p.pos.y+=p.velocity.y*dt;}
        particles.erase(std::remove_if(particles.begin(),particles.end(),[](const Particle& p){return p.age>=p.lifetime;}),particles.end());
        for(auto& p:groundTracks)p.age+=dt;
        groundTracks.erase(std::remove_if(groundTracks.begin(),groundTracks.end(),[](const Particle& p){return p.age>=p.lifetime;}),groundTracks.end());
    }
    void onEvent(const Engine::Event& e){
        using Engine::EventType;
        const bool heavy=Weapons::explosive(e.projectile);
        if(e.type==EventType::WeaponFired||e.type==EventType::MuzzleFlash){
            add({e.position,{},0,heavy?.12f:.065f,heavy?14.f:7.f,ParticleKind::Flash,e.heading,heavy?1u:0u});
            if(!heavy){auto side=AnnihilationProtocol::forward(e.heading+90.f);add({e.position,{side.x*22,side.y*22},0,.75f,2.5f,ParticleKind::Casing,e.heading+45.f});}
            if(heavy)add({e.position,{4,-7},0,.55f,9,ParticleKind::Smoke,e.heading});
        }else if(e.type==EventType::ProjectileImpact){
            add({e.position,{},0,.15f,heavy?12.f:5.f,ParticleKind::Spark});
            if(heavy)add({e.position,{2,-7},0,.7f,9,ParticleKind::Smoke});
        }else if(e.type==EventType::MineExploded||e.type==EventType::UnitDestroyed||e.type==EventType::ObjectDestroyed){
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
    void observeBuildings(const Battlefield::MapData& map,float dt){
        buildingSample+=dt;if(buildingSample<.35f)return;buildingSample=0;
        const int points[3][2][2]={{{260,103},{364,103}},{{268,120},{356,120}},{{155,130},{468,130}}};
        for(int y=0;y<map.height();++y)for(int x=0;x<map.width();++x){
            const auto& c=map.at(x,y);if(!Battlefield::isBuilding(c.object)||c.building.health<=0||c.building.constructionRemaining>0)continue;
            int b=Battlefield::buildingIndex(c.object),stage=c.building.stage(c.object);
            if(b>=3)continue;
            AnnihilationProtocol::Transform2D t{{float(x*Battlefield::tile+c.offsetX),float(y*Battlefield::tile+c.offsetY)},90.f*c.rotation,c.objectSize().x/627.f};
            for(const auto& p:points[b])add({t.point({p[0]-313.5f,313.5f-p[1]}),{5,-12},0,1.2f,stage?14.f:7.f,ParticleKind::Smoke,0,stage?0u:1u});
        }
    }
    const std::vector<Particle>& all() const{return particles;}
    const std::vector<Particle>& tracks() const{return groundTracks;}
private:
    float buildingSample=0;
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

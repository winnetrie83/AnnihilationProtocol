#pragma once
#include "game_events.hpp"
#include "combat_units.hpp"
#include "weapon_balance.hpp"
#include <vector>
#include <algorithm>
namespace Rendering {
enum class ParticleKind { Flash, Smoke, Dust, Fire, Casing, Track };
struct Particle {
    AnnihilationProtocol::Vec pos, velocity;
    float age, lifetime, radius;
    ParticleKind kind;
    float heading=0;
};
// Cosmetic only. Does not alter health, collision or authoritative simulation.
class ParticleSystem {
public:
    void clear(){particles.clear();sampleTime=0;}
    void update(float dt){
        for(auto& p:particles){p.age+=dt;p.pos.x+=p.velocity.x*dt;p.pos.y+=p.velocity.y*dt;}
        particles.erase(std::remove_if(particles.begin(),particles.end(),[](const Particle& p){return p.age>=p.lifetime;}),particles.end());
    }
    void onEvent(const Engine::Event& e){
        using Engine::EventType;
        const bool heavy=Weapons::explosive(e.projectile);
        if(e.type==EventType::WeaponFired){
            add({e.position,{},0,heavy?.12f:.065f,heavy?10.f:4.f,ParticleKind::Flash});
            if(!heavy)add({e.position,{20,-12},0,.75f,2,ParticleKind::Casing,45});
            if(heavy)add({e.position,{4,-7},0,.55f,7,ParticleKind::Smoke});
        }else if(e.type==EventType::ProjectileImpact){
            add({e.position,{},0,.12f,heavy?9.f:3.f,ParticleKind::Flash});
            if(heavy)add({e.position,{2,-7},0,.7f,9,ParticleKind::Smoke});
        }else if(e.type==EventType::MineExploded||e.type==EventType::UnitDestroyed||e.type==EventType::ObjectDestroyed){
            for(int i=0;i<8;++i){
                auto dir=AnnihilationProtocol::forward(45.f*i);
                add({e.position,{dir.x*25,dir.y*25},0,.85f,6,ParticleKind::Smoke});
            }
        }
    }
    void observe(const std::vector<Battlefield::CombatUnit>& units,float dt){
        sampleTime+=dt;if(sampleTime<.10f)return;sampleTime=0;
        for(const auto& u:units){
            if(!u.present()||!u.alive()||!Battlefield::isTank(u.type))continue;
            const float hp=float(u.health)/Battlefield::unitSpec(u.type).health;
            if(hp<.65f)add({u.pos,{4,-12},0,.7f+(1-hp),4+(1-hp)*8,ParticleKind::Smoke});
            if(hp<.20f)add({u.pos,{0,-6},0,.28f,5,ParticleKind::Fire});
            if(!u.moving)continue;
            const auto transform=AnnihilationProtocol::Transform2D{u.pos,u.heading,1.f};
            for(int side:{-1,1}){
                auto p=transform.point({side*u.radius()*.64f,-u.radius()*.65f});
                add({p,{},0,9.f,std::max(2.f,u.radius()*.13f),ParticleKind::Track,u.heading});
                add({p,{side*5.f,-8},0,.5f,4,ParticleKind::Dust});
            }
        }
    }
    const std::vector<Particle>& all() const{return particles;}
private:
    void add(Particle p){if(particles.size()<4096)particles.push_back(p);}
    std::vector<Particle> particles;
    float sampleTime=0;
};
}

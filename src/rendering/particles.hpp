#pragma once
#include "game_events.hpp"
#include <vector>
#include <algorithm>
namespace Rendering {
struct Particle {
    AnnihilationProtocol::Vec pos, velocity;
    float age, lifetime, radius;
    bool flash;
};
// Cosmetic only. Does not alter health, collision or the authoritative simulation.
class ParticleSystem {
public:
    void clear(){particles.clear();}
    void update(float dt){
        for(auto& p:particles){p.age+=dt;p.pos.x+=p.velocity.x*dt;p.pos.y+=p.velocity.y*dt;}
        particles.erase(std::remove_if(particles.begin(),particles.end(),[](const Particle& p) {
            return p.age>=p.lifetime;
        }),particles.end());
    }
    void onEvent(const Engine::Event& e){
        using Engine::EventType;
        if(e.type==EventType::WeaponFired){
            add({e.position,{},0,.06f,4,true});
        } else if(e.type==EventType::ProjectileImpact){
            add({e.position,{},0,.12f,3,true});
        } else if(e.type==EventType::MineExploded||e.type==EventType::UnitDestroyed||e.type==EventType::ObjectDestroyed) {
            for(int i=0;i<6;++i) {
                auto dir=AnnihilationProtocol::forward(60.f*i);
                add({e.position,{dir.x*20,dir.y*20},0,.45f,4,false});
            }
        }
    }
    const std::vector<Particle>& all() const{return particles;}
private:
    void add(Particle p){if(particles.size()<4096)particles.push_back(p);}
    std::vector<Particle> particles;
};
}

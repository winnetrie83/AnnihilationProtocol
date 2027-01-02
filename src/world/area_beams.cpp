#include "world.hpp"
#include "weapon_balance.hpp"
#include <algorithm>
#include <cmath>

namespace Battlefield {
namespace {
using namespace Weapons;
constexpr int middle=beamRays/2;

// A pulse can touch several different targets, but a wide target can never
// receive nine hits from one pulse. Spent lanes also cannot pierce a wall.
bool firstHit(BeamPulse& pulse,int i,BeamContact hit){
    const bool seen=std::any_of(pulse.hits.begin(),pulse.hits.end(),[&](BeamContact other){
        return other.unit==hit.unit&&other.object==hit.object;
    });
    pulse.hits[i]=hit;
    return !seen;
}

float mapLimit(Vec p,Vec d,const MapData& map,float limit){
    if(d.x>0)limit=std::min(limit,(map.width()*tile-p.x)/d.x);
    if(d.x<0)limit=std::min(limit,-p.x/d.x);
    if(d.y>0)limit=std::min(limit,(map.height()*tile-p.y)/d.y);
    if(d.y<0)limit=std::min(limit,-p.y/d.y);
    return std::max(0.f,limit);
}
}

void World::fireAreaBeam(Shot shot,float range,float width){
    const auto duration=shot.type==Weapons::ProjectileType::Microwave?
        Weapons::microwaveDuration:Weapons::flameDuration;
    // Keep an unbroken burst attached to one muzzle. A detached tail belongs
    // to the old burst and cannot be pulled back by firing again.
    for(auto& beam:shots){
        if(beam.type!=shot.type||beam.source!=shot.source||beam.owner!=shot.owner||
           beam.team!=shot.team||beam.beamAge>beam.beamDuration)continue;
        beam.beamDuration=beam.beamAge+duration;
        beam.life=range/shot.speed+duration;
        beam.pulses.emplace_back();
        return;
    }
    shot.beamStart=shot.pos;
    shot.beamRange=range;
    shot.beamWidth=width;
    shot.beamDuration=duration;
    shot.life=range/shot.speed+duration;
    shot.pulses.emplace_back();
    shots.push_back(std::move(shot));
}

void World::stepAreaBeam(Shot& beam,float dt){
    using namespace Weapons;
    const auto& tank=registry.at(beam.source);
    const bool feeding=beam.beamAge<=beam.beamDuration&&tank.alive()&&tank.present()&&
        tank.team==beam.team&&tank.controller==beam.owner&&!tank.unmanned&&tank.cooldown>0.f;
    Vec barrel{};
    if(feeding){
        const auto type=tankTypeFor(tank.type);
        const auto layout=Vehicles::turretLayout(type);
        const auto center=Vehicles::turretPosition(tank.pos,tank.heading,tank.size,type,Vehicles::TurretSlot::Main);
        barrel=Vehicles::barrelPosition(center,tank.aim,tank.size,layout,0);
        beam.heading=tank.aim;
        beam.beamStart=Vehicles::muzzlePosition(barrel,tank.aim,tank.size,layout);
        beam.beamDuration=std::max(beam.beamDuration,beam.beamAge+dt);
    }else{
        // After release the remaining energy travels in the last direction.
        beam.beamDuration=std::min(beam.beamDuration,beam.beamAge);
    }
    const float previousTail=beamTail(beam);
    beam.beamAge+=dt;
    const float travel=beam.speed*dt;
    float longest=0;
    for(int i=0;i<beamRays;++i){
        auto& lane=beam.rays[i];
        // The released tail can still hit moving targets. Never keep a stale
        // contact, or restart a lane that has already vanished behind cover.
        if(!feeding&&previousTail>=lane.length){
            lane={0.f,true,{}};
            continue;
        }
        // Check the part inside the barrel too. A muzzle protruding through
        // a thin wall must neither draw nor deal damage on the far side.
        const auto start=laneStart(beam,i);
        if(feeding){
            const auto back=traceShot(beam,barrel,start);
            if(std::isfinite(back.fraction)){
                lane={0.f,true,{back.target,back.object}};
                continue;
            }
        }
        // Recheck the entire live line each tick. Newly exposed space fills
        // at the actual propagation speed rather than jumping to max range.
        const auto dir=AnnihilationProtocol::forward(laneHeading(beam,i));
        const float front=lane.length+travel;
        const float end=mapLimit(start,dir,map,std::min(front,beam.beamRange));
        const auto hit=traceShot(beam,lanePoint(beam,i,previousTail),lanePoint(beam,i,end));
        const bool blocked=std::isfinite(hit.fraction);
        lane.length=blocked?previousTail+(end-previousTail)*hit.fraction:end;
        lane.stopped=blocked||end<front||end>=beam.beamRange;
        lane.contact={hit.target,hit.object};
        longest=std::max(longest,lane.length);
    }
    if(feeding&&beam.type==ProjectileType::Flame&&beam.beamAge>=.45f&&beam.rays[middle].length>52.f){
        // Ground cells are refreshed only by sustained fire and stop before cover.
        const float reach=beam.rays[middle].length-24.f;
        for(float d=48.f;d<=reach;d+=40.f)igniteGround(lanePoint(beam,middle,d),beam.team,beam.owner);
    }
    // Rendering, hit sounds and damage use these same clipped ray lengths.
    // Moving the aim onto a nearer target must not dump old pulses on it.
    for(auto& pulse:beam.pulses){
        const float next=pulse.front+travel;
        for(int i=0;i<beamRays;++i){
            const auto& lane=beam.rays[i];
            if(pulse.hits[i].blocked()||!lane.contact.blocked()||next<lane.length)continue;
            if(pulse.front>lane.length){pulse.hits[i].object=-2;continue;}
            if(firstHit(pulse,i,lane.contact)){
                if(!pulse.creditedHit&&beam.owner&&players.contains(beam.owner)&&(lane.contact.unit||(lane.contact.object>=0&&isFunctionalStructure(at(lane.contact.object%map.width(),lane.contact.object/map.width()).object)&&at(lane.contact.object%map.width(),lane.contact.object/map.width()).team!=beam.team))){
                    ++players.at(beam.owner).stats.hits;pulse.creditedHit=true;
                }
                damageHit(beam,lane.contact.unit,lane.contact.object,beamStrength(beam.type,lane.length,beam.beamRange));
            }
        }
        pulse.front=next;
    }
    auto spent=[&](const BeamPulse& p){
        return p.front>=beam.beamRange||std::all_of(p.hits.begin(),p.hits.end(),[](BeamContact h){return h.blocked();});
    };
    beam.pulses.erase(std::remove_if(beam.pulses.begin(),beam.pulses.end(),spent),beam.pulses.end());
    beam.pos=lanePoint(beam,middle,longest);
    beam.life-=dt;
    if(!feeding&&beamTail(beam)>=longest)beam.life=0;
}
}

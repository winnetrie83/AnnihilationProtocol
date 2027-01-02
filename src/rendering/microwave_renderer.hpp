#pragma once
#include "raylib.h"
#include "weapon_balance.hpp"
#include <algorithm>
#include <array>
#include <cmath>

namespace Rendering {
// The beam is one continuous light source. Only its fine filaments scroll.
// Distances use the current muzzle frame, independent of the damage pulses.
inline void drawMicrowave(const Weapons::Shot& shot){
    using namespace Weapons;
    const float tail=beamTail(shot);
    const float radius=shot.beamWidth*.5f;
    if(radius<=0||shot.beamRange<=0)return;
    std::array<float,beamRays> ends{};
    float front=0;
    for(int i=0;i<beamRays;++i){
        const auto& ray=shot.rays[i];
        ends[i]=ray.length;
        // A ray samples the centre of its strip. Allow for the near edge
        // of an oblique surface without shortening the open side of a door.
        if(ray.contact.blocked()){
            for(int j:{i-1,i+1}){
                if(j<0||j>=beamRays)continue;
                const auto& other=shot.rays[j];
                if(other.contact.unit==ray.contact.unit&&other.contact.object==ray.contact.object&&
                   std::abs(ray.length-other.length)<radius)
                    ends[i]=std::min(ends[i],.5f*(ray.length+other.length));
            }
        }
        front=std::max(front,ends[i]);
    }
    if(front<=tail)return;

    const auto dir=AnnihilationProtocol::forward(shot.heading);
    auto point=[&](float d,float side){
        return Vector2{shot.beamStart.x+d*dir.x-side*dir.y,
                       shot.beamStart.y+d*dir.y+side*dir.x};
    };
    const float time=static_cast<float>(std::fmod(GetTime(),3600.0));
    const float phase=time*11.f+static_cast<float>(shot.source%31);
    auto fade=[&](Color color,float distance,float amount=1.f){
        const float t=std::min(1.f,4.f*beamStrength(shot.type,distance,shot.beamRange));
        color.a=static_cast<unsigned char>(color.a*t*std::sqrt(t)*amount);
        return color;
    };

    // Merge neighbouring rays up to the edge of a doorway. Only the part
    // intercepted by geometry stops there. The rest can pass through.
    struct Layer {float width; Color color;};
    constexpr Layer layers[]={
        {1.f,{20,52,244,36}}, {.88f,{16,57,255,52}}, {.75f,{13,87,255,84}},
        {.61f,{4,126,255,120}}, {.47f,{0,174,255,165}}, {.34f,{14,215,255,194}},
        {.24f,{64,245,255,228}}, {.16f,{188,254,255,246}}, {.085f,{255,255,255,255}}
    };
    for(int i=0;i<beamRays;){
        const float end=ends[i];
        const float left=radius*(2.f*i/beamRays-1.f);
        do{++i;}while(i<beamRays&&ends[i]==end);
        const float right=radius*(2.f*i/beamRays-1.f);
        for(auto layer:layers){
            const float lo=std::max(left,-layer.width*radius);
            const float hi=std::min(right,layer.width*radius);
            if(hi<=lo)continue;
            const float side=.5f*(lo+hi);
            // Feather the last quarter of the range, keeping a solid core
            // all the way to a colliding surface.
            for(float a=tail;a<end;){
                const float b=std::min(end,std::max(.75f*shot.beamRange,a+4.f));
                DrawLineEx(point(a,side),point(b,side),hi-lo,fade(layer.color,(a+b)*.5f));
                a=b;
            }
        }
    }

    auto clearance=[&](float low,float high){
        float limit=front;
        for(int i=0;i<beamRays;++i){
            const float center=laneFraction(i)*radius;
            if(center+radius/beamRays>low&&center-radius/beamRays<high)
                limit=std::min(limit,ends[i]);
        }
        return limit;
    };
    // Two travelling waves share the core and stay inside the barrel width.
    const float fine=std::max(.9f,.11f*radius);
    auto wave=[&](float d){
        return radius*(.48f+.12f*std::sin(.037f*d-phase))*
               std::sin(.079f*d-phase)*std::min({1.f,d/25.f,(shot.beamRange-d)/72.f});
    };
    BeginBlendMode(BLEND_ADDITIVE);
    for(float a=tail;a<front;a+=4.f){
        const float b=std::min(front,a+4.f);
        const float u=wave(a),v=wave(b);
        for(float sign:{-1.f,1.f}){
            const float limit=clearance(std::min(u*sign,v*sign)-fine,std::max(u*sign,v*sign)+fine);
            if(b+fine>limit||a<tail+fine)continue;
            const auto from=point(a,u*sign),to=point(b,v*sign);
            DrawLineEx(from,to,2.f*fine,fade({4,72,255,82},a));
            DrawLineEx(from,to,fine,fade({113,250,255,178},a,.78f+.22f*sign*std::cos(.079f*a-phase)));
        }
    }
    // A soft bloom at the emitter and at contact. Keep each disc wholly
    // within lit space, including point-blank shots and narrow openings.
    const auto& center=shot.rays[beamRays/2];
    for(int k=1;k<=8;++k){
        const float r=radius*k*.115f;
        const float stop=clearance(-r,r);
        if(stop-tail<2*r)continue;
        if(tail==0)DrawCircleV(point(r,0),r,{68,163,255,44});
        if(center.contact.blocked()&&stop>=center.length-2.f*r)
            DrawCircleV(point(stop-r,0),r,fade({145,220,255,65},stop));
    }
    EndBlendMode();
}
}

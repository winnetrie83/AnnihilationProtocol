#pragma once
#include "world.hpp"
#include "raylib.h"
#include <algorithm>
#include <cmath>

namespace Rendering {
// Keep the range visible at every zoom. The independent bar over the
// platform or turret already shows progress, so the rim never changes width.
inline void drawCaptureZone(Battlefield::Vec pos,float zoom,bool within){
    constexpr float radius=Battlefield::captureRange;
    constexpr int segments=180;
    const Vector2 center{pos.x,pos.y};
    const Color color=within?Color{90,239,195,255}:Color{255,192,87,255};
    const float pixel=1.f/std::max(.25f,zoom);
    DrawCircleSector(center,radius,0.f,360.f,segments,Fade(color,within?.065f:.032f));
    // A soft keyline separates the mint or amber stroke from bright terrain.
    DrawRing(center,radius-2.8f*pixel,radius+.8f*pixel,0.f,360.f,segments,{13,39,42,84});
    DrawRing(center,radius-2.f*pixel,radius,0.f,360.f,segments,Fade(color,within?.86f:.76f));
}

inline void drawRepairBeam(const Battlefield::RepairBeam& beam){
    const Vector2 a{beam.from.x,beam.from.y},b{beam.to.x,beam.to.y};
    const Color color=beam.repairing?Color{56,255,124,255}:Color{97,222,247,255};
    const float time=float(GetTime());
    const float dx=b.x-a.x,dy=b.y-a.y,len=std::hypot(dx,dy);
    if(len<.1f)return;
    const float pulse=.5f+.5f*std::sin(time*15.f);
    DrawLineEx(a,b,8.f+1.4f*pulse,Fade(color,.15f));
    DrawLineEx(a,b,5.f,Fade(color,.34f));
    DrawLineEx(a,b,3.f,Fade(color,.7f));
    // Keep a continuous core over the travelling light. At short range
    // leave room for the contact spark rather than stacking the packets.
    if(len>6.f){
        Vector2 previous=a;
        for(int i=1;i<=32;++i){
            const float t=i/32.f;
            const float wave=std::sin(t*len*.18f-time*15.f)*std::sin(t*AnnihilationProtocol::pi)*2.1f;
            Vector2 next{a.x+dx*t-dy/len*wave,a.y+dy*t+dx/len*wave};
            DrawLineEx(previous,next,1.05f,Fade(color,.87f));
            previous=next;
        }
        for(float d=std::fmod(time*143.f,24.f);d<len-2.5f;d+=24.f){
            if(d<2.5f)continue;
            const Vector2 point{a.x+dx*d/len,a.y+dy*d/len};
            DrawCircleV(point,2.4f,Fade(color,.67f));
            DrawCircleV(point,1.36f,WHITE);
        }
    }
    DrawLineEx(a,b,1.2f,Fade(WHITE,.92f));
    // Keep the nozzle visible. The small pilot light sits just in front of it.
    const float shift=std::min(1.7f,len*.5f)/len;
    const Vector2 nozzle{a.x+shift*dx,a.y+shift*dy};
    DrawCircleV(nozzle,1.7f,Fade(color,.8f));
    DrawCircleV(nozzle,.85f,WHITE);
    DrawCircleV(b,5.f+2.f*pulse,Fade(color,.28f));
    DrawCircleV(b,2.5f,WHITE);
    if(beam.repairing)for(int i=0;i<7;++i){
        const float t=std::fmod(time*3.f+i/7.f,1.f),angle=i*2.39996f+time*.8f;
        Vector2 spark{b.x+std::cos(angle)*t*12.f,b.y+std::sin(angle)*t*12.f};
        DrawCircleV(spark,1.5f*(1.f-t),Fade(color,1.f-t));
    }
}
}

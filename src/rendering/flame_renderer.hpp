#pragma once
#include "game_assets.hpp"
#include "weapon_balance.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace Rendering {
// Draw the whole jet in the current muzzle frame, including the rolling tips.
// Only the texture field travels. It never keeps old world-space positions.
inline void drawFlame(const Weapons::Shot& shot,const GameAssets& assets){
    using namespace Weapons;
    const float tail=beamTail(shot);
    constexpr float radians=AnnihilationProtocol::pi/180.f;
    float front=0;
    for(const auto& ray:shot.rays)front=std::max(front,ray.length);
    front=std::min(front,shot.beamRange);
    if(front<=tail)return;
    const bool featherFront=front>=shot.beamRange||std::any_of(shot.rays.begin(),shot.rays.end(),
        [front](const BeamRay& ray){return !ray.stopped&&ray.length==front;});

    auto saturate=[](float v){return std::clamp(v,0.f,1.f);};
    auto sprite=[&](Texture2D texture,float angle,float d,float width,float height,Color tint){
        if(!texture.id||!tint.a)return;
        const float start=std::max(tail,d-height*.5f);
        const float end=std::min(front,d+height*.5f);
        if(end<=start)return;
        // Check the whole footprint against the neighbouring collision rays.
        const float spread=std::tan((flameHalfAngle-std::abs(angle))*radians);
        width=std::min(width,2.f*(4.f+start*spread));
        const float radius=width*.5f;
        const float half=std::atan2(radius,start)/radians;
        float limit=front;
        for(int i=0;i<beamRays;++i)
            if(std::abs(laneFraction(i)*flameHalfAngle-angle)<=half+2.f*flameHalfAngle/beamRays)
                limit=std::min(limit,shot.rays[i].length);
        auto reach=[&](float length){
            // Leave a subpixel guard at hard stops for oblique wall edges.
            if(length<shot.beamRange)length=std::max(0.f,length-.65f);
            return std::min(end,std::sqrt(std::max(0.f,length*length-radius*radius)));
        };
        // Feather the advancing wave and the end of a burst over the
        // sprite's own scale. Contacts keep their full intensity.
        const float lead=featherFront?saturate((front-d)/(.37f*height)-.05f):1.f;
        const float trail=tail>0.f?saturate((d-tail)/(.42f*height)-.42f):1.f;
        tint.a=static_cast<unsigned char>(tint.a*trail);
        if(!tint.a)return;
        // Crop UVs too, so flames keep flowing into a wall without squashing.
        const float heading=shot.heading+angle;
        const auto dir=AnnihilationProtocol::forward(heading);
        const bool core=texture.id==assets.muzzleHeavy.id;
        const bool smoke=texture.id==assets.smokeFrames[2].id;
        const float sx=core?.26f:(smoke?0.f:.10f);
        const float sy=core?.22f:(smoke?0.f:.09f);
        const float span=core?.74f:(smoke?1.f:.82f);
        auto slice=[&](float from,float to,float left,float right,float alpha){
            if(to<=from||left>=right||alpha<=0)return;
            const float top=sy+span*(d+.5f*height-to)/height;
            const float scale=(1.f-2.f*sx)*texture.width/width;
            const Rectangle src{sx*texture.width+(left+radius)*scale,top*texture.height,
                                (right-left)*scale,texture.height*span*(to-from)/height};
            const Rectangle dst{shot.beamStart.x+dir.x*from,shot.beamStart.y+dir.y*from,right-left,to-from};
            auto color=tint;
            color.a=static_cast<unsigned char>(color.a*alpha);
            if(!color.a)return;
            DrawTexturePro(texture,src,dst,{-left,to-from},heading,color);
        };
        const float cut=reach(limit);
        slice(start,cut,-radius,radius,limit<front?1.f:lead);

        // At a doorway only the blocked part of a wide sprite should stop.
        // Continue its UVs through each run of unobstructed lanes.
        const float from=std::max(start,cut);
        // Ignore small differences in ray lengths along a single flat wall.
        const float opening=limit+std::max(1.f,.08f*limit);
        if(from>=end||front<opening)return;
        for(int i=0;i<beamRays;){
            if(shot.rays[i].length<opening){++i;continue;}
            const int first=i;
            float clear=front;
            while(i<beamRays&&shot.rays[i].length>=opening)
                clear=std::min(clear,shot.rays[i++].length);
            const float to=reach(clear);
            // Stay between sampled directions on oblique surfaces. A single
            // lane can still carry fire through a distinctly deeper opening.
            const float margin=(i-first==1&&clear>1.35f*limit) ? .6f/beamRays : 0.f;
            const float lo=std::tan(((laneFraction(first)-margin)*flameHalfAngle-angle)*radians);
            const float hi=std::tan(((laneFraction(i-1)+margin)*flameHalfAngle-angle)*radians);
            const float left=std::max(-radius,lo*(lo>0?to:from));
            const float right=std::min(radius,hi*(hi>0?from:to));
            slice(from,to,left,right,clear<front?1.f:lead);
        }
    };
    // Stable birth indices let adjacent billows roll together rather than
    // jittering independently. The middle of the jet outruns its cooler edges.
    const double travel=GetTime()*shot.speed;
    const float phase=1.73f*float(shot.source%197);
    auto scroll=[&](float speed,float spacing,auto draw){
        const double offset=travel*speed/spacing;
        const auto cycle=static_cast<std::int64_t>(offset);
        const float shift=float(offset-cycle)*spacing;
        constexpr float padding=40.f;
        const int first=int(std::floor((tail-shift-padding)/spacing));
        const int last=int(std::ceil((front-shift+padding)/spacing));
        for(int step=first;step<=last;++step){
            const auto i=step-cycle;
            const float d=shift+step*spacing;
            const float t=saturate(d/shot.beamRange);
            const float seed=phase+float(i%997)*2.39996f;
            draw(d,t,seed,i%2?1.f:-1.f);
        }
    };
    scroll(.49f,16.f,[&](float d,float t,float seed,float side){
        const float angle=side*(8.f+3.f*std::sin(seed+4.f*t));
        const float alpha=saturate((t-.3f)*3.f)*saturate((.93f-t)*4.f);
        sprite(assets.smokeFrames[2],angle,d,13.f+43.f*t,25.f+46.f*t,Fade({153,112,97,255},.34f*alpha));
    });
    // Group sprites by texture to avoid per-particle texture switches.
    auto plumes=[&](auto paint){
        scroll(.71f,9.f,[&](float d,float t,float seed,float side){
            const float roll=std::sin(seed*.29f+t*6.f);
            const float angle=side*(3.f+6.6f*t+roll*4.5f);
            const float width=13.f+37.f*t;
            const float height=28.f+(34.f+10.f*std::sin(seed))*t;
            const float alpha=saturate((.94f+.05f*roll-t)*4.9f);
            paint(angle,d,width,height,alpha,roll);
        });
    };
    plumes([&](float a,float d,float w,float h,float alpha,float){
        sprite(assets.flame,a*.76f,d,w,h,Fade({255,61,6,255},.88f*alpha));
    });
    plumes([&](float a,float d,float w,float h,float alpha,float){
        sprite(assets.muzzleHeavy,a*.72f,d,.54f*w,h,Fade({255,68,4,255},.86f*alpha));
    });
    BeginBlendMode(BLEND_ADDITIVE);
    plumes([&](float a,float d,float w,float h,float alpha,float){
        sprite(assets.flameAlt,a,d,.86f*w,h,Fade({255,106,5,255},alpha));
    });
    auto core=[&](auto paint){
        scroll(.95f,9.f,[&](float d,float t,float seed,float){
            const float twist=std::sin(seed*.25f+10.f*t)*5.f*t+std::sin(seed);
            const float alpha=saturate((.91f-t)*4.f);
            paint(twist,d,12.f+36.f*t,alpha,t);
        });
    };
    core([&](float a,float d,float size,float alpha,float){
        sprite(assets.flame,a,d,size,19.f+size,Fade({255,148,19,255},alpha));
    });
    core([&](float a,float d,float size,float alpha,float t){
        sprite(assets.muzzleHeavy,a,d,size*.40f,16.f+size,Fade({255,225,129,255},alpha*(1.f-t)));
    });
    plumes([&](float a,float d,float w,float h,float alpha,float roll){
        sprite(assets.muzzleHeavy,a*.91f,d,w*.26f,h*.83f,Fade({255,129,15,255},alpha*(.52f+.22f*roll)));
    });
    scroll(1.f,7.f,[&](float d,float t,float seed,float side){
        const float alpha=saturate((t-.25f)*4.f)*saturate((1.f-t)*8.f);
        const float angle=side*(14.f+5.9f*std::sin(seed+t*4.f));
        sprite(assets.muzzleHeavy,angle,d,1.9f,7.f+4.f*std::sin(seed),Fade({255,200,65,255},alpha));
    });
    EndBlendMode();
}
}

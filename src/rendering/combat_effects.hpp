#pragma once
#include "game_assets.hpp"
#include "animation.hpp"
#include "particles.hpp"
#include <algorithm>
#include <cmath>

namespace Rendering {
// Anchor a texture on the bore line. A muzzle image faces up and its origin
// is near the bottom, unlike smoke, debris and the radial burst sprites.
inline void effectSprite(Texture2D t,Vector2 p,float width,float height,float angle,Color tint,float pivot=.5f){
    if(!t.id||!tint.a||width<=0||height<=0)return;
    DrawTexturePro(t,{0,0,float(t.width),float(t.height)},{p.x,p.y,width,height},
                   {.5f*width,height*pivot},angle,tint);
}
inline void drawRocketMotor(const Weapons::Shot& shot,const GameAssets& assets){
    const float jet=std::min(17.f,rocketTravel(shot)-8.f);
    if(jet<=0)return;
    const auto dir=AnnihilationProtocol::forward(shot.heading);
    const Vector2 nozzle{shot.pos.x-dir.x*8.f,shot.pos.y-dir.y*8.f};
    const float size=jet*(.89f+.11f*std::sin(shot.life*123.f));
    effectSprite(assets.muzzleHeavy,nozzle,14.f,size*1.1f,shot.heading+180.f,{255,107,21,255},.89f);
    effectSprite(assets.flame,nozzle,13.f,size,shot.heading+180.f,{255,139,23,241},.82f);
    effectSprite(assets.muzzleSmall,nozzle,6.f,size*.73f,shot.heading+180.f,{255,245,172,255},.94f);
    DrawLineEx(nozzle,{nozzle.x-dir.x*size*.35f,nozzle.y-dir.y*size*.35f},1.7f,{255,254,217,248});
}
inline void drawMuzzle(const Particle& p,const GameAssets& assets){
    using P=Weapons::ProjectileType;
    const auto type=P(p.variant);
    const bool cannon=type==P::CannonShell;
    const float t=p.age/p.lifetime;
    const float fade=1.f-t;
    const float size=p.radius*(.55f+fade*.45f);
    const float width=size*(cannon||type==P::ShotgunPellet?1.95f:1.05f);
    const Vector2 pos{p.pos.x,p.pos.y};
    // A short white core decays faster than the orange gas enveloping it.
    effectSprite(assets.muzzleHeavy,pos,width,size*2.35f,p.heading,Fade({255,123,26,255},fade),.89f);
    if(cannon){
        for(int side:{-1,1})
            effectSprite(assets.flame,pos,size,size*1.35f,p.heading+side*64.f,Fade({255,147,51,255},.85f*fade),.8f);
    }
    BeginBlendMode(BLEND_ADDITIVE);
    effectSprite(assets.flame,pos,width*1.25f,size*2.7f,p.heading,Fade({255,121,26,255},fade),.82f);
    effectSprite(assets.muzzleSmall,pos,width*.84f,size*1.85f,p.heading,Fade({255,225,129,255},fade),.92f);
    effectSprite(assets.burst,pos,size*2.35f,size*1.8f,p.heading,Fade({255,253,173,255},fade*fade));
    const auto dir=AnnihilationProtocol::forward(p.heading);
    const float length=size*1.12f*fade;
    for(float f:{.45f,.73f,1.f}){
        const Vector2 tip{pos.x+dir.x*length*f,pos.y+dir.y*length*f};
        DrawLineEx(pos,tip,width*(1.15f-f)*.16f,Fade({255,253,204,255},fade*fade*.76f));
    }
    EndBlendMode();
}
inline void drawDebris(const Particle& p){
    const auto dir=AnnihilationProtocol::forward(p.heading);
    const float fade=1.f-p.age/p.lifetime;
    const bool steel=p.kind==ParticleKind::Ricochet;
    const float length=p.radius*(.43f+fade)*(steel?1.45f:1.f);
    const Vector2 tip{p.pos.x,p.pos.y};
    const Vector2 tail{tip.x-dir.x*length,tip.y-dir.y*length};
    if(steel){
        DrawLineEx(tail,tip,.72f,Fade({255,114,11,255},.74f*fade));
        DrawLineEx({tip.x-dir.x*length*.72f,tip.y-dir.y*length*.72f},tip,
                   1.17f,Fade({255,220,85,255},std::min(1.f,1.5f*fade)));
        DrawCircleV(tip,.84f,Fade({255,255,225,255},std::min(1.f,1.8f*fade)));
    }else{
        const bool wood=p.variant==unsigned(Engine::ImpactMaterial::Wood);
        DrawLineEx(tail,tip,wood?1.5f:2.f,Fade(wood?Color{92,47,19,255}:Color{82,78,72,255},fade));
        DrawLineEx(tail,tip,.8f,Fade(wood?Color{249,184,99,255}:Color{230,218,191,255},fade));
    }
}
inline void drawExhaust(const Particle& p,const GameAssets& assets){
    const float t=p.age/p.lifetime;
    const float fade=1.f-t;
    const Vector2 pos{p.pos.x,p.pos.y};
    const float d=p.radius*(2.5f+2.6f*t);
    const float angle=p.heading+t*36.f;
    effectSprite(assets.smokeFrames[1],pos,d*.67f,d*.62f,angle,Fade(WHITE,.33f*fade));
    effectSprite(assets.flameAlt,pos,d,d,angle,Fade({233,226,196,255},.92f*fade));
    effectSprite(assets.flame,pos,d,d,angle+123.f,Fade({235,228,208,255},.80f*fade));
    if(t<.23f)effectSprite(assets.flame,pos,d*.78f,d*.67f,angle,Fade({255,174,60,255},1.f-t/.23f));
}
// Rapid ignition followed by slower, offset lobes of fire and soot.
// The small original blast sprite supplies the animated incandescent centre.
inline void drawFireball(Vector2 pos,float size,float t,float heading,const GameAssets& assets){
    const float fade=1.f-t;
    const float radius=size*(1.f-.78f*fade*fade*fade*fade);
    const SpriteAnimation animation{assets.explosionFrames.size(),1.f/assets.explosionFrames.size()};
    const auto frame=animation.frame(t);
    const float hot=std::min(1.f,1.8f*fade);
    effectSprite(assets.explosionFrames[frame],pos,radius,radius,heading,Fade({255,166,63,255},.55f*fade));
    for(int i=0;i<8;++i){
        const float angle=heading+45.f*i+11.f*(i%3)+t*(i%2?25.f:-17.f);
        const auto dir=AnnihilationProtocol::forward(angle);
        const float drift=radius*(.37f+.13f*(i%3));
        Vector2 p{pos.x+drift*dir.x,pos.y+drift*dir.y};
        const float d=radius*(1.55f+.26f*(i%3));
        effectSprite(assets.flame,p,d,d,angle,Fade({255,78,11,255},hot));
    }
    BeginBlendMode(BLEND_ADDITIVE);
    for(int i=0;i<7;++i){
        const float angle=heading+51.f*i+t*57.f;
        const auto dir=AnnihilationProtocol::forward(angle);
        const float drift=radius*(.28f+.14f*(i%3));
        Vector2 p{pos.x+drift*dir.x,pos.y+drift*dir.y};
        const float d=radius*(1.86f-.32f*(i%3));
        effectSprite(assets.flameAlt,p,d,d,angle,Fade({255,123,26,255},fade*hot));
    }
    effectSprite(assets.flame,pos,radius*2.f,radius*2.f,-heading,Fade({255,232,137,255},hot*fade));
    effectSprite(assets.burst,pos,radius*3.2f,radius*3.2f,heading,Fade(WHITE,fade*fade));
    EndBlendMode();
}
inline void drawShockwave(const Particle& p,const GameAssets& assets){
    const float t=p.age/p.lifetime;
    const float fade=1.f-t;
    const float radius=p.radius*(1.f-.78f*fade*fade);
    const Vector2 pos{p.pos.x,p.pos.y};
    const float edge=1.1f+radius*.046f*fade;
    // The thin pressure front outruns the denser dust and dies out first.
    DrawRing(pos,radius-edge*2.1f,radius,0,360,72,Fade({252,183,99,255},.27f*fade));
    DrawRing(pos,radius-edge*.78f,radius,0,360,72,Fade({255,244,197,255},.69f*fade*fade));
    effectSprite(assets.dust,pos,2.f*radius,2.f*radius,p.heading,Fade({253,206,132,255},.46f*fade));
    if(t<.42f){
        const float flash=1.f-t/.42f;
        const float d=p.radius*1.62f;
        effectSprite(assets.burst,pos,d,d,p.heading+23.f,Fade({255,229,118,255},flash));
        effectSprite(assets.flame,pos,d,d,p.heading,Fade({255,166,45,255},flash));
    }
}
}

#include "projectile_renderer.hpp"
#include "weapon_balance.hpp"
#include "fixed_step.hpp"

namespace Rendering {
namespace {
struct ProjectileAppearance {
    float width, height;
    Rectangle source{}; // Empty means the entire texture.
};
// Sizes in world pixels. Tower Defense tiles include transparent margins;
// crop those in the source rectangle, keeping the original artwork untouched.
constexpr std::array<ProjectileAppearance,10> appearances{{
    {4,7},                    // Pistol
    {4,4,{48,48,32,32}},      // Shotgun pellet
    {4,12},                   // Rifle
    {3,10},                   // Gatling tracer
    {8,11},                   // Cannon shell
    {10,21,{46,24,38,80}},    // Turret rocket with fins
    {7,19,{52,30,26,69}},     // Bazooka rocket
    {5,14},                   // MAG heavy rifle bullet
    {1,1}, {1,1},             // Flame and microwave are drawn as traces
}};
static_assert(appearances.size()==static_cast<std::size_t>(Weapons::ProjectileType::Count));
// Scroll the same texture field through successive pulses. Distance is
// measured along a tongue; source cropping keeps its motion continuous.
void drawFlame(const Weapons::Shot& shot,const GameAssets& assets){
    using namespace Weapons;
    // Adjacent pulses overlap slightly for damage. Snap the visual duration to
    // whole firing ticks so the same hot strip is never blended twice.
    constexpr float tick=Engine::FixedStep::interval;
    const float duration=std::round(shot.beamDuration/tick)*tick;
    const float tail=std::max(0.f,(shot.beamAge-duration)*shot.speed);
    const float front=std::min(shot.beamAge*shot.speed,shot.beamRange);
    if(front<=tail||std::none_of(shot.rays.begin(),shot.rays.end(),
            [tail](const BeamRay& ray){return ray.length>tail;}))return;
    const double travel=GetTime()*shot.speed*.82;
    const float phase=1.73f*float(shot.source%197);
    auto sprite=[&](Texture2D texture,float angle,float d,float width,float height,Color tint){
        if(!texture.id||!tint.a)return;
        // Limit the full width of a tongue when neighbouring rays stop at a wall.
        const float start=std::max(tail,d-height*.5f);
        float end=std::min(front,d+height*.5f);
        if(end<=start)return;
        const float radius=width*.5f;
        const float half=std::atan2(radius,start)*180.f/AnnihilationProtocol::pi;
        float limit=shot.beamRange;
        for(int lane=0;lane<beamRays;++lane){
            if(!shot.rays[lane].stopped)continue;
            if(std::abs(laneFraction(lane)*flameHalfAngle-angle)<=half+flameHalfAngle/beamRays)
                limit=std::min(limit,shot.rays[lane].length);
        }
        end=std::min(end,std::sqrt(std::max(0.f,limit*limit-radius*radius)));
        if(end<=start)return;
        const float heading=shot.heading+angle;
        const auto dir=AnnihilationProtocol::forward(heading);
        const bool core=texture.id==assets.muzzleHeavy.id;
        const float sx=core?.26f:.13f;
        const float sy=core?.22f:.11f;
        const float syEnd=core?.96f:.89f;
        const float top=sy+(syEnd-sy)*(d+.5f*height-end)/height;
        const Rectangle src{sx*texture.width,top*texture.height,(1.f-2.f*sx)*texture.width,
                            texture.height*(syEnd-sy)*(end-start)/height};
        const Rectangle dst{shot.beamStart.x+dir.x*start,shot.beamStart.y+dir.y*start,width,end-start};
        DrawTexturePro(texture,src,dst,{radius,end-start},heading,tint);
    };
    // Distances are in world pixels. Include sprites whose centres lie
    // beyond the pulse but whose tips may still be visible.
    constexpr float spacing=9.f, padding=32.f;
    const float top=float(std::fmod(travel,spacing));
    const auto cycle=static_cast<std::int64_t>(travel/spacing);
    const int first=int(std::floor((tail-top-padding)/spacing));
    const int last=int(std::ceil((front-top+padding)/spacing));
    for(int layer=0;layer<2;++layer){
        if(layer)BeginBlendMode(BLEND_ADDITIVE);
        for(int step=first;step<=last;++step){
            const auto i=step-cycle;
            const float d=top+step*spacing;
            const float t=std::clamp(d/shot.beamRange,0.f,1.f);
            // A golden-angle phase keeps successive tongues apart.
            const float seed=phase+float(i%997)*2.39996f;
            const float drift=std::sin(seed*1.41f+d*.078f);
            const float side=std::sin(seed);
            const float angle=side*(4.f+12.f*t)+drift*2.f;
            const float taper=std::clamp((.96f-t)*3.45f,0.f,1.f);
            const float size=12.f+32.f*t;
            if(!layer){
                if(t>.54f&&i%2==0)
                    sprite(assets.smokeFrames[2],angle,d,size*.5f,size,Fade({122,92,76,255},.36f*taper*std::clamp((t-.54f)*5.f,0.f,1.f)));
                sprite(assets.flame,angle*.76f,d,size*1.02f,size*1.36f,Fade({246,53,8,255},.68f*taper));
                sprite(assets.muzzleHeavy,angle*.7f,d,size*.49f,size*1.18f,Fade({255,76,5,255},.77f*taper));
            }else{
                const float twist=drift*(1.f+3.8f*t)+side*1.4f;
                sprite(i%2==0?assets.flame:assets.flameAlt,angle,d,size*.75f,size*1.4f,Fade({255,108,5,255},.94f*taper));
                sprite(assets.flame,twist,d,size*.69f,size*1.26f,Fade({255,139,17,255},taper*(1.f-.52f*t)));
                sprite(assets.muzzleHeavy,twist,d,size*.31f,size*1.20f,Fade({255,226,137,255},taper*(1.f-t)));
                if(t>.35f&&i%3==0)
                    sprite(assets.muzzleHeavy,angle*1.11f,d,1.9f,10.f+6.f*side,Fade({255,216,88,255},.94f*taper*std::clamp((t-.35f)*6.f,0.f,1.f)));
            }
        }
        if(layer)EndBlendMode();
    }
}

}
void drawProjectile(const Weapons::Shot& shot, const GameAssets& assets) {
    if(shot.type==Weapons::ProjectileType::Flame){drawFlame(shot,assets);return;}
    if(shot.type==Weapons::ProjectileType::Microwave){
        const float tail=Weapons::beamTail(shot);
        auto point=[&](int lane,float distance){auto p=Weapons::lanePoint(shot,lane,distance);return Vector2{p.x,p.y};};
        for(int i=0;i<Weapons::beamRays;++i){
            const float head=shot.rays[i].length;
            if(head<=tail)continue;
            // Adjacent strips fit within the exact rendered barrel width.
            // Short segments fade according to the same curve as damage.
            const float width=shot.beamWidth/Weapons::beamRays;
            const float edge=1.f-.55f*std::pow(std::abs(Weapons::laneFraction(i)),2.f);
            for(float start=tail;start<head;start+=5.f){
                const float end=std::min(head,start+5.f),mid=(start+end)*.5f;
                const float power=Weapons::beamStrength(shot.type,mid,shot.beamRange);
                const float wave=.87f+.13f*std::sin(mid*.11f-shot.beamAge*35.f+i*.6f);
                const float alpha=power*edge*wave;
                DrawLineEx(point(i,start),point(i,end),width,Fade({75,148,255,255},alpha*.66f));
                DrawLineEx(point(i,start),point(i,end),width,Fade({180,233,255,255},alpha*.85f));
            }
        }
        return;
    }
    const auto index=static_cast<std::size_t>(shot.type);
    const auto& appearance=appearances.at(index);
    const auto texture=assets.projectileTextures.at(index);
    Rectangle source=appearance.source;
    if (source.width==0) source={0,0,float(texture.width),float(texture.height)};
    DrawTexturePro(texture,source,{shot.pos.x,shot.pos.y,appearance.width,appearance.height},
                   {appearance.width/2,appearance.height/2},shot.heading,WHITE);
}
}

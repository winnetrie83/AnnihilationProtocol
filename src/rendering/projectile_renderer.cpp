#include "projectile_renderer.hpp"
#include "weapon_balance.hpp"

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
}
void drawProjectile(const Weapons::Shot& shot, const GameAssets& assets) {
    if(Weapons::areaBeam(shot.type)){
        const float tail=Weapons::beamTail(shot);
        const bool microwave=shot.type==Weapons::ProjectileType::Microwave;
        auto point=[&](int lane,float distance){auto p=Weapons::lanePoint(shot,lane,distance);return Vector2{p.x,p.y};};
        auto puff=[](Texture2D texture,Vector2 p,float width,float height,float angle,Color tint){
            if(texture.id)DrawTexturePro(texture,{0,0,float(texture.width),float(texture.height)},
                {p.x,p.y,width,height},{width*.5f,height*.5f},angle,tint);
        };
        for(int i=0;i<Weapons::beamRays;++i){
            const float head=shot.rays[i].length;
            if(head<=tail)continue;
            if(microwave){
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
            }else{
                // Textured turbulent flame lobes, rather than stationary circles.
                constexpr float spacing=11.f;
                const float phase=std::fmod(i*3.7f,spacing);
                for(float d=std::max(tail,(head-1.f)-phase);d>=tail;d-=spacing){
                    const float t=std::clamp(d/shot.beamRange,0.f,1.f);
                    const float headFade=std::min(1.f,(head-d)/9.f);
                    const float fade=(1.f-t*.85f)*headFade;
                    auto p=point(i,d);
                    const auto side=AnnihilationProtocol::forward(Weapons::laneHeading(shot,i)+90.f);
                    const float swirl=std::sin(d*.13f+shot.beamAge*17.f+i*2.7f)*t*3.f;
                    p.x+=side.x*swirl;p.y+=side.y*swirl;
                    const float size=std::min(13.f+23.f*t,std::max(3.f,(head-d)*2.f));
                    if(t>.42f&&i%2==0){
                        const float smoke=(t-.42f)*.65f*headFade;
                        const auto frame=std::min(assets.smokeFrames.size()-1,std::size_t(t*assets.smokeFrames.size()));
                        puff(assets.smokeFrames[frame],p,size*1.35f,size*1.65f,shot.heading+i*33.f,Fade({115,101,92,255},smoke));
                    }
                    const Color outer=t<.30f?Color{255,176,49,255}:Color{237,75,18,255};
                    puff((i%2&&assets.flameAlt.id)?assets.flameAlt:assets.flame,p,size,size*1.45f,Weapons::laneHeading(shot,i)+std::sin(i+d*.1f)*25.f,Fade(outer,fade*.9f));
                    if(t<.68f)puff(assets.flame,p,size*.54f,size*.85f,Weapons::laneHeading(shot,i),Fade({255,242,164,255},fade*.72f));
                }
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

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
        const Vector2 a{shot.beamStart.x,shot.beamStart.y},b{shot.pos.x,shot.pos.y};
        const float opacity=std::clamp(shot.life/Weapons::beamLifetime,0.f,1.f);
        if(shot.type==Weapons::ProjectileType::Microwave){
            DrawLineEx(a,b,11.f,Fade(Color{80,100,255,255},opacity*.40f));
            DrawLineEx(a,b,6.f,Fade(Color{99,221,255,255},opacity*.75f));
            DrawLineEx(a,b,2.f,Fade(Color{225,249,255,255},opacity));
        }else{
            const float length=std::hypot(b.x-a.x,b.y-a.y);
            const int count=std::max(1,int(length/12));
            for(int i=1;i<=count;++i){const float t=float(i)/count;const Vector2 q{a.x+(b.x-a.x)*t,a.y+(b.y-a.y)*t};
                DrawCircleV(q,4.f+8.f*t,Fade(Color{236,74,15,255},opacity*.60f));
                DrawCircleV(q,2.f+5.f*t,Fade(Color{255,192,48,255},opacity*.85f));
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

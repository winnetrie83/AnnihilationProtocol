#include "projectile_renderer.hpp"
#include "weapon_balance.hpp"
#include "flame_renderer.hpp"
#include "combat_effects.hpp"
#include "microwave_renderer.hpp"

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
void drawProjectile(const Weapons::Shot& shot,const GameAssets& assets){
    if(shot.type==Weapons::ProjectileType::Flame){drawFlame(shot,assets);return;}
    if(shot.type==Weapons::ProjectileType::Microwave){drawMicrowave(shot);return;}
    if(isRocket(shot.type))drawRocketMotor(shot,assets);
    const auto index=static_cast<std::size_t>(shot.type);
    const auto& appearance=appearances.at(index);
    const auto texture=assets.projectileTextures.at(index);
    Rectangle source=appearance.source;
    if (source.width==0) source={0,0,float(texture.width),float(texture.height)};
    DrawTexturePro(texture,source,{shot.pos.x,shot.pos.y,appearance.width,appearance.height},
                   {appearance.width/2,appearance.height/2},shot.heading,WHITE);
}
}

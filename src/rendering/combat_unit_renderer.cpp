#include "world_renderer.hpp"
#include <algorithm>
namespace Rendering {
namespace {
void part(Texture2D t, Battlefield::Vec pos,float scale,float angle,float pivotX,float pivotY,Color tint) {
    if (!t.id) return;
    float w=t.width*scale,h=t.height*scale;
    DrawTexturePro(t,{0,0,float(t.width),float(t.height)},{pos.x,pos.y,w,h},{w*pivotX,h*pivotY},angle,tint);
}
}
void drawCombatUnit(const Battlefield::CombatUnit& unit,const GameAssets& assets,Color tint,bool healthBar) {
    using namespace Battlefield;
    const auto& spec=unitSpec(unit.type);
    const int id=unitIndex(unit.type), team=unit.team;
    // Native Kenney art: tank bodies point down; infantry point right;
    // Tower Defense turret weapons point up except the right-facing sentry.
    if (!unit.alive()) tint={55,55,55,tint.a};
    const bool tank=unit.type<=Object::MammothTank;
    const bool infantry=unit.type>=Object::PistolSoldier && unit.type<=Object::HeavyRobot;
    float angle=tank?unit.heading+180:infantry?unit.aim-90:unit.heading;
    part(assets.unitBodies[id][team],unit.pos,spec.scale*unit.size,angle,infantry?.38f:.5f,.5f,tint);
    if (*spec.weapon) {
        float aim=unit.aim;
        if(unit.type==Object::SentryGun) aim-=90;
        part(assets.unitWeapons[id][team],unit.pos,spec.weaponScale*unit.size,aim,spec.weaponPivotX,spec.weaponPivot,tint);
    }
    if (healthBar && unit.alive() && unit.health<spec.health) {
        float r=unit.radius(),x=unit.pos.x-r,y=unit.pos.y+r+5;
        DrawRectangle(int(x),int(y),int(2*r),4,BLACK);
        DrawRectangle(int(x),int(y),int(2*r*unit.health/spec.health),4,LIME);
    }
}
}

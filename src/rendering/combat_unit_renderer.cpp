#include "ui_text.hpp"
#include "world_renderer.hpp"
#include "tank_renderer.hpp"
#include <algorithm>
namespace Rendering {
namespace {
void part(Texture2D t, Battlefield::Vec pos,float scale,float angle,float pivotX,float pivotY,Color tint) {
    if (!t.id) return;
    float w=t.width*scale,h=t.height*scale;
    DrawTexturePro(t,{0,0,float(t.width),float(t.height)},{pos.x,pos.y,w,h},{w*pivotX,h*pivotY},angle,tint);
}
bool isInfantry(Battlefield::Object type) {
    using Battlefield::Object;
    return (type>=Object::PistolSoldier && type<=Object::HeavyRobot) || type==Object::CombatRobot;
}

}
void drawCombatUnit(const Battlefield::CombatUnit& unit,const GameAssets& assets,Color tint,bool healthBar) {
    using namespace Battlefield;
    const auto& spec=unitSpec(unit.type);
    const auto team=unit.team;
    if (!unit.alive()) tint={55,55,55,tint.a};
    const bool tank=Battlefield::isTank(unit.type);
    const bool infantry=isInfantry(unit.type);
    const float bodyAngle=tank?unit.heading+180:infantry?unit.aim-90:unit.heading;
    if (tank) drawTank(unit,assets,tint);
    else {
        part(assets.unitBody(unit.type,team),unit.pos,spec.scale*unit.size,bodyAngle,infantry?.38f:.5f,.5f,tint);
        if (*spec.weapon) {
            // Only the sentry uses a downward-facing SpecialBarrel here.
            const float rotation=unit.type==Object::SentryGun?Vehicles::specialBarrelRotation:0.f;
            part(assets.unitWeapon(unit.type,team),unit.pos,spec.weaponScale*unit.size,unit.aim+rotation,spec.weaponPivotX,spec.weaponPivot,tint);
        }
    }
    if (unit.unmanned && unit.alive()) {
        const float y=unit.pos.y-unit.radius()-12;
        UI::drawText("Empty",int(unit.pos.x)-UI::measureText("Empty",10)/2,int(y),10,LIGHTGRAY);
    }
    if(healthBar&&unit.alive()&&isDefenseTurret(unit.type)&&unit.team==neutralTeam&&unit.captureProgress>0){
        const float x=unit.pos.x-24,y=unit.pos.y-unit.radius()-14;
        DrawRectangle(int(x),int(y),48,5,BLACK);
        DrawRectangle(int(x),int(y),int(48*std::clamp(unit.captureProgress,0.f,1.f)),5,teamTint(unit.capturingTeam));
    }
    if (healthBar && unit.alive() && unit.health<spec.health) {
        float r=unit.radius(),x=unit.pos.x-r,y=unit.pos.y+r+5;
        DrawRectangle(int(x),int(y),int(2*r),4,BLACK);
        DrawRectangle(int(x),int(y),int(2*r*unit.health/spec.health),4,LIME);
    }
}
}

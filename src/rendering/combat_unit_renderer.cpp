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

// Cosmetic only. Draw inside the owning unit's existing render-queue entry,
// so roofs, unit visibility, camouflage and clipping retain their old rules.
void drawUnitCondition(const Battlefield::CombatUnit& u,Color tint){
    using namespace Battlefield;
    if(!u.alive())return;
    const float r=u.radius(),time=float(GetTime()),alpha=tint.a/255.f;
    if(isTank(u.type)&&u.health*2<unitSpec(u.type).health){
        const auto rear=AnnihilationProtocol::forward(u.heading+180.f);
        const auto p=AnnihilationProtocol::Vec{u.pos.x+rear.x*r*.52f,u.pos.y+rear.y*r*.52f};
        const bool fire=u.criticalDamage();
        for(int i=0;i<4;++i){
            const float phase=std::fmod(time*.8f+i*.25f+u.id*.071f,1.f);
            const float offset=std::sin(time*2.f+i*2.f+u.id)*r*.13f;
            DrawCircleV({p.x+offset,p.y-phase*r*.32f},r*(.15f+phase*.18f),Fade(fire?DARKGRAY:GRAY,alpha*(1.f-phase)*.48f));
        }
        if(fire){
            const float pulse=.65f+.35f*std::sin(time*13.f+u.id);
            DrawCircleV({p.x,p.y},r*.19f*pulse,Fade(ORANGE,alpha*.8f));
            DrawCircleV({p.x,p.y},r*.085f*pulse,Fade(YELLOW,alpha*.9f));
        }
    }
    if(u.burnRemaining>0.f){
        for(int i=0;i<3;++i){
            const float phase=time*8.f+i*2.1f+u.id;
            DrawCircleV({u.pos.x+std::sin(phase)*r*.45f,u.pos.y+std::cos(phase)*r*.45f},r*.24f,Fade(ORANGE,alpha*.72f));
        }
    }
    if(u.disruption>0.f){
        for(int i=0;i<3;++i){
            const float phase=time*12.f+i*2.1f+u.id;
            Vector2 a{u.pos.x+std::cos(phase)*r*.32f,u.pos.y+std::sin(phase)*r*.32f};
            Vector2 b{u.pos.x+std::cos(phase+.3f)*r*.72f,u.pos.y+std::sin(phase+.3f)*r*.72f};
            DrawLineV(a,b,Fade(SKYBLUE,alpha*.9f));
            DrawCircleV(b,1.4f,Fade(RAYWHITE,alpha*.9f));
        }
    }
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
    drawUnitCondition(unit,tint);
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
        DrawRectangle(int(x),int(y),int(2*r*unit.health/spec.health),4,unit.criticalDamage()?RED:unit.health*2<spec.health?ORANGE:LIME);
    }
}
}

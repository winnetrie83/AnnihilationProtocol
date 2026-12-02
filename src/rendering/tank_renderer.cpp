#include "tank_renderer.hpp"
#include "render_queue.hpp"
namespace Rendering {
namespace {
void drawPart(Texture2D t,Vehicles::Vec pos,float scale,float angle,float pivotY,Color tint,bool mirror=false) {
    if (!t.id) return;
    float w=t.width*scale,h=t.height*scale;
    DrawTexturePro(t,{0,0,mirror?-float(t.width):float(t.width),float(t.height)},
                   {pos.x,pos.y,w,h},{w*.5f,h*pivotY},angle,tint);
}
void drawTurret(const Battlefield::CombatUnit& unit,const GameAssets& assets,Vehicles::TurretSlot slot,Color tint) {
    using namespace Vehicles;
    const auto type=Battlefield::tankTypeFor(unit.type);
    const auto layout=turretLayout(type,slot);
    const float aim=slot==TurretSlot::Main?unit.aim:unit.secondary.aim;
    const auto center=turretPosition(unit.pos,unit.heading,unit.size,type,slot);
    const auto barrel=slot==TurretSlot::Main?assets.unitWeapons[Battlefield::unitIndex(unit.type)][unit.team]
                                           :assets.mammothSecondaryBarrels[unit.team];
    drawPart(assets.tankTurretBases[unit.team],center,layout.baseScale*unit.size,aim,.5f,tint);
    for(int i=0;i<layout.barrels;++i)
        drawPart(barrel,barrelPosition(center,aim,unit.size,layout,i),layout.barrelScale*unit.size,
                 aim+specialBarrelRotation,specialBarrelMount,tint,i==1);
}
}
void drawTank(const Battlefield::CombatUnit& unit,const GameAssets& assets,Color tint) {
    const auto& spec=Battlefield::unitSpec(unit.type);
    RenderQueue parts;
    parts.add(Layer::Units,0,[&]{drawPart(assets.unitBodies[Battlefield::unitIndex(unit.type)][unit.team],unit.pos,
             spec.scale*unit.size,unit.heading+180.f,.5f,tint);});
    if(unit.type==Battlefield::Object::MammothTank)
        parts.add(Layer::Weapons,0,[&]{drawTurret(unit,assets,Vehicles::TurretSlot::Secondary,tint);});
    parts.add(Layer::Weapons,1,[&]{drawTurret(unit,assets,Vehicles::TurretSlot::Main,tint);});
    parts.flush();
}
}

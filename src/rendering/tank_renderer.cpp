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
    const auto dir=AnnihilationProtocol::forward(aim);
    for(int i=0;i<layout.barrels;++i){
        const float recoil=slot==TurretSlot::Main?(i==0?unit.recoil:unit.rightRecoil)/.16f:unit.secondary.recoil/.08f;
        const float offset=std::clamp(recoil,0.f,1.f)*unit.size*(slot==TurretSlot::Secondary?2.f:type==TankType::Mammoth?7.f:4.f);
        auto pos=barrelPosition(center,aim,unit.size,layout,i);
        pos.x-=dir.x*offset;pos.y-=dir.y*offset;
        drawPart(barrel,pos,layout.barrelScale*unit.size,aim+specialBarrelRotation,specialBarrelMount,tint,i==1);
    }
}
}
void drawTreads(const Battlefield::CombatUnit& unit,const GameAssets& assets,Color tint){
    const auto t=assets.unitBodies[Battlefield::unitIndex(unit.type)][unit.team];
    const float scale=Battlefield::unitSpec(unit.type).scale*unit.size;
    // The Kenney body already includes tracks. Animate small tread bars inside
    // their straight outer strips; never change the silhouette or collider.
    const float x=t.width*.5f-9.f,half=t.height*.5f-15.f;
    if(x<=0||half<=0)return;
    const auto transform=AnnihilationProtocol::Transform2D{unit.pos,unit.heading,scale};
    for(int side:{-1,1}){
        const float phase=side<0?unit.leftTrack:unit.rightTrack;
        for(float y=-half+std::fmod(phase+8.f,8.f);y<half;y+=8.f){
            if(y<-half||y>half)continue;
            const auto a=transform.point({side*(x-3.f),y}),b=transform.point({side*(x+3.f),y});
            DrawLineV({a.x,a.y},{b.x,b.y},Fade(tint,.16f));
        }
    }
}
void drawTank(const Battlefield::CombatUnit& unit,const GameAssets& assets,Color tint) {
    const auto& spec=Battlefield::unitSpec(unit.type);
    RenderQueue parts;
    parts.add(Layer::Units,0,[&]{drawPart(assets.unitBodies[Battlefield::unitIndex(unit.type)][unit.team],unit.pos,
             spec.scale*unit.size,unit.heading+180.f,.5f,tint);if(unit.alive())drawTreads(unit,assets,tint);});
    if(unit.type==Battlefield::Object::MammothTank)
        parts.add(Layer::Weapons,0,[&]{drawTurret(unit,assets,Vehicles::TurretSlot::Secondary,tint);});
    parts.add(Layer::Weapons,1,[&]{drawTurret(unit,assets,Vehicles::TurretSlot::Main,tint);});
    parts.flush();
}
}

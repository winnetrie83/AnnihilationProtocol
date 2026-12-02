#include "tactical_map.hpp"
#include <cstring>
namespace UI {
namespace {
constexpr Color friendly{100,190,255,255}, hostile{255,105,95,255}, parked{245,211,122,255}, accent{103,220,170,255};
Color terrainColor(Battlefield::Terrain terrain){
    const char* sprite=Battlefield::terrainCatalog.at(static_cast<unsigned>(terrain)).sprite;
    if(std::strstr(sprite,"road"))return {129,134,124,255};
    if(std::strstr(sprite,"Sand")||std::strstr(sprite,"transition"))return {170,147,98,255};
    return {91,123,73,255};
}
Color dim(Color c){return {static_cast<unsigned char>(c.r/2),static_cast<unsigned char>(c.g/2),static_cast<unsigned char>(c.b/2),255};}
void legend(Rectangle r){
    const float w=r.width/4;
    const char* names[]={"Friendly","Hostile","Empty vehicle","You / view"};
    const Color colors[]={friendly,hostile,parked,WHITE};
    for(int i=0;i<4;++i){
        const float x=r.x+i*w;
        DrawRectangleRec({x,r.y+5,9,9},colors[i]);
        Skin::label(names[i],{x+13,r.y,w-15,r.height},15,colors[i]);
    }
}
}
void drawTacticalMap(const Battlefield::World& world,const TacticalIntel& intel,const Skin& skin,
                     Rectangle area,Camera2D camera,Rectangle field,bool large){
    using namespace Battlefield;
    skin.field(area);
    Rectangle inner{area.x+4,area.y+4,area.width-8,area.height-8};
    if(inner.width<=0||inner.height<=0)return;
    const auto& map=world.mapData();
    const auto p=MapProjection::fit(inner,float(map.width()*tile),float(map.height()*tile));
    const auto r=p.bounds;
    // Scissor to the map frame; marker edges and view outline cannot spill into UI.
    BeginScissorMode(int(std::floor(r.x)),int(std::floor(r.y)),
                     int(std::ceil(r.x+r.width))-int(std::floor(r.x)),
                     int(std::ceil(r.y+r.height))-int(std::floor(r.y)));
    DrawRectangleRec(r,{11,17,20,255});
    const float t=tile*p.scale;
    for(int y=0;y<map.height();++y)for(int x=0;x<map.width();++x){
        const auto visibility=intel.at(x,y);
        if(visibility==TacticalIntel::Visibility::Unknown)continue;
        const auto& c=map.at(x,y);
        const bool current=visibility==TacticalIntel::Visibility::Visible;
        const auto color=terrainColor(c.terrain);
        DrawRectangleRec({r.x+x*t,r.y+y*t,t,t},current?color:dim(color));
    }
    // Draw obstacles after all terrain, so wide objects cannot be overwritten by the next tile.
    for(int y=0;y<map.height();++y)for(int x=0;x<map.width();++x){
        if(intel.at(x,y)!=TacticalIntel::Visibility::Visible)continue;
        const auto& c=map.at(x,y);
        // Never leak live obstacle changes outside sensor range.
        if(c.object!=Object::None&&!isCombatUnit(c.object)&&c.blocks()){
            const auto center=p.point({float(x*tile+c.offsetX),float(y*tile+c.offsetY)});
            const auto half=c.objectHalfExtents();
            DrawRectangleRec({center.x-half.x*p.scale,center.y-half.y*p.scale,2*half.x*p.scale,2*half.y*p.scale},{42,59,39,255});
        }
    }
    const auto a=GetScreenToWorld2D({field.x,field.y},camera);
    const auto b=GetScreenToWorld2D({field.x+field.width,field.y+field.height},camera);
    const auto va=p.point({a.x,a.y}),vb=p.point({b.x,b.y});
    const float left=std::max(r.x,va.x),top=std::max(r.y,va.y);
    const float right=std::min(r.x+r.width,vb.x),bottom=std::min(r.y+r.height,vb.y);
    if(right>left&&bottom>top)DrawRectangleLinesEx({left,top,right-left,bottom-top},1,Fade(WHITE,.7f));
    const float radius=large?4.f:2.5f;
    for(const auto& u:world.units()){
        if(u.id==world.controlled().id||!intel.detects(u))continue;
        const auto pos=p.point(u.pos);
        if(u.unmanned&&isTank(u.type)){
            DrawRectangleLinesEx({pos.x-radius-1,pos.y-radius-1,2*radius+2,2*radius+2},1.5f,parked);
            continue;
        }
        const Color color=u.team==world.team()?friendly:hostile;
        if(isTank(u.type)||u.type==Object::GatlingTurret||u.type==Object::CannonTurret||u.type==Object::RocketTurret||u.type==Object::SentryGun)
            DrawRectangleRec({pos.x-radius,pos.y-radius,2*radius,2*radius},color);
        else DrawCircleV(pos,radius,color);
    }
    for(const auto& m:world.mines())if(m.active&&m.team==world.team()){
        const auto pos=p.point(m.pos);DrawCircleLines(int(pos.x),int(pos.y),radius,parked);
    }
    if(world.playerHealth()>0){
        const auto pos=p.point(world.playerPosition());
        const auto f=AnnihilationProtocol::forward(isTank(world.controlled().type)?world.controlled().heading:world.controlled().aim);
        const auto side=AnnihilationProtocol::forward((isTank(world.controlled().type)?world.controlled().heading:world.controlled().aim)+90.f);
        const float s=large?8.f:5.f;
        DrawTriangle({pos.x+f.x*s,pos.y+f.y*s},
                     {pos.x-f.x*s*.6f-side.x*s*.65f,pos.y-f.y*s*.6f-side.y*s*.65f},
                     {pos.x-f.x*s*.6f+side.x*s*.65f,pos.y-f.y*s*.6f+side.y*s*.65f},WHITE);
    }
    EndScissorMode();
    DrawRectangleLinesEx(r,1,{100,119,119,255});
}
bool drawTacticalScreen(const Battlefield::World& world,const TacticalIntel& intel,const Skin& skin,
                        int width,int height,Camera2D camera,Rectangle field){
    const float w=float(width),h=float(height);
    skin.panel({8,8,w-16,h-16});
    Skin::label("TACTICAL MAP",{24,18,w-200,32},28,accent);
    Skin::label("Local simulation paused | M / ESC to return",{24,52,w-48,20},15,LIGHTGRAY);
    const bool close=skin.button("Close (M)",{w-158,20,134,34});
    drawTacticalMap(world,intel,skin,{24,82,w-48,h-153},camera,field,true);
    legend({24,h-61,w-48,20});
    Skin::label("Dark: unexplored  |  Dim: previously explored  |  Detection: 320 world pixels",{24,h-36,w-48,18},14,LIGHTGRAY,true);
    return close;
}
}

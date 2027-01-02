#include "tactical_map.hpp"
#include <cstring>
namespace UI {
namespace {
constexpr Color friendly=Theme::friendly, hostile=Theme::hostile, parked=Theme::parked, accent=Theme::success;
Color terrainColor(Battlefield::Terrain terrain){
    const char* sprite=Battlefield::terrainCatalog.at(static_cast<unsigned>(terrain)).sprite;
    if(std::strstr(sprite,"road"))return {129,134,124,255};
    if(std::strstr(sprite,"Sand")||std::strstr(sprite,"transition"))return {170,147,98,255};
    return {91,123,73,255};
}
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
                     Rectangle area,Camera2D camera,Rectangle field,bool large,TacticalView* view,const Rendering::FogOverlay* fog){
    using namespace Battlefield;
    skin.field(area);
    Rectangle inner{area.x+4,area.y+4,area.width-8,area.height-8};
    if(inner.width<=0||inner.height<=0)return;
    const auto& map=world.mapData();
    const auto p=view?view->projection(inner,float(map.width()*tile),float(map.height()*tile)):MapProjection::fit(inner,float(map.width()*tile),float(map.height()*tile));
    const auto r=p.bounds;
    // Scissor to the map frame; marker edges and view outline cannot spill into UI.
    BeginScissorMode(int(inner.x),int(inner.y),int(inner.width),int(inner.height));
    DrawRectangleRec(r,Theme::background);
    const float t=tile*p.scale;
    const int x0=std::clamp(int(std::floor((inner.x-r.x)/t))-objectSearchPadding,0,map.width()),x1=std::clamp(int(std::ceil((inner.x+inner.width-r.x)/t))+objectSearchPadding,x0,map.width());
    const int y0=std::clamp(int(std::floor((inner.y-r.y)/t))-objectSearchPadding,0,map.height()),y1=std::clamp(int(std::ceil((inner.y+inner.height-r.y)/t))+objectSearchPadding,y0,map.height());
    for(int y=y0;y<y1;++y)for(int x=x0;x<x1;++x){
        const auto color=terrainColor(map.at(x,y).terrain);
        DrawRectangleRec({r.x+x*t,r.y+y*t,t,t},color);
    }
    // Draw obstacles after all terrain, so wide objects cannot be overwritten by the next tile.
    for(int l=0;l<map.layers();++l)for(int py=y0;py<y1;++py)for(int x=x0;x<x1;++x){int y=py+l*map.height();
        const auto& c=intel.fullReveal()?map.at(x,y):intel.remembered(x,y);
        if(intel.at(x,y)==TacticalIntel::Visibility::Unknown)continue;
        // Never leak live obstacle changes outside sensor range.
        if(c.object!=Object::None&&!isCombatUnit(c.object)&&c.blocks()){
            const auto center=p.point({float(x*tile+c.offsetX),float(map.physicalY(y)*tile+c.offsetY)});
            const auto half=c.objectHalfExtents();
            DrawRectangleRec({center.x-half.x*p.scale,center.y-half.y*p.scale,2*half.x*p.scale,2*half.y*p.scale},Color{42,59,39,255});
        }
    }
    // Wreck markers are part of remembered terrain, not live unit intelligence.
    auto drawWreck=[&](const CombatUnit& u){
        if(u.wreckOpacity()<=0.f)return;
        const auto pos=p.point(u.pos);
        const float radius=large?3.f:2.f;
        DrawRectangleRec({pos.x-radius,pos.y-radius,2*radius,2*radius},Fade(GRAY,u.wreckOpacity()));
    };
    if(intel.fullReveal()){
        for(const auto& u:world.units())if(u.present()&&!u.alive())drawWreck(u);
    }else for(const auto& entry:intel.rememberedWrecks())drawWreck(entry.second);
    if(fog)fog->draw(r);
    const auto a=GetScreenToWorld2D({field.x,field.y},camera);
    const auto b=GetScreenToWorld2D({field.x+field.width,field.y+field.height},camera);
    const auto va=p.point({a.x,a.y}),vb=p.point({b.x,b.y});
    const float left=std::max(r.x,va.x),top=std::max(r.y,va.y);
    const float right=std::min(r.x+r.width,vb.x),bottom=std::min(r.y+r.height,vb.y);
    if(right>left&&bottom>top)DrawRectangleLinesEx({left,top,right-left,bottom-top},1,Fade(WHITE,.7f));
    const float radius=large?4.f:2.5f;
    for(const auto& u:world.units()){
        if(u.id==world.controlled().id||(u.team!=world.team()&&world.concealed(u.pos))||!intel.detects(u)||(u.team!=world.team()&&world.inSmoke(u.pos)&&!intel.actuallySees(u.pos,65.f)))continue;
        const auto pos=p.point(u.pos);
        if(u.unmanned&&isTank(u.type)){
            DrawRectangleLinesEx({pos.x-radius-1,pos.y-radius-1,2*radius+2,2*radius+2},1.5f,parked);
            continue;
        }
        const Color color=u.team==neutralTeam?GRAY:u.team==world.team()?friendly:hostile;
        if(isTank(u.type)||TacticalIntel::isStructure(u.type))
            DrawRectangleRec({pos.x-radius,pos.y-radius,2*radius,2*radius},color);
        else DrawCircleV(pos,radius,color);
    }
    for(const auto& m:world.mines())if(m.active&&m.team==world.team()){
        const auto pos=p.point(m.pos);DrawCircleLines(int(pos.x),int(pos.y),radius,parked);
    }
    for(const auto& order:world.teamOrders())if(order.team==world.team()){
        const auto pos=p.point(order.pos);DrawCircleLines(int(pos.x),int(pos.y),large?9:5,SKYBLUE);
        if(large)UI::drawText(teamOrderName(order.type),int(pos.x+10),int(pos.y-7),12,SKYBLUE);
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
    DrawRectangleLinesEx(inner,1,Theme::edge);
}
bool drawTacticalScreen(const Battlefield::World& world,const TacticalIntel& intel,const Skin& skin,
                        int width,int height,Camera2D camera,Rectangle field,TacticalView& view,const char* mapKey,const Rendering::FogOverlay* fog){
    const float w=float(width),h=float(height);
    skin.panel({8,8,w-16,h-16});
    Skin::label("TACTICAL MAP",{24,18,w-200,32},28,accent);
    Skin::label("Drag to pan | Mouse wheel to zoom | Local simulation paused",{24,52,w-48,20},15,LIGHTGRAY);
    const bool close=skin.button(TextFormat("Close (%s)",mapKey),{w-158,20,134,34});
    const Rectangle area{24,82,w-48,h-153}, inner{area.x+4,area.y+4,area.width-8,area.height-8};
    const float mw=world.mapData().width()*Battlefield::tile,mh=world.mapData().height()*Battlefield::tile;
    const auto mouse=GetMousePosition();
    const bool inside=CheckCollisionPointRec(mouse,inner);
    if(!IsMouseButtonDown(MOUSE_BUTTON_LEFT))view.dragging=false;
    else if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){view.dragging=inside;view.lastMouse=mouse;}
    else if(view.dragging){view.pan(inner,mw,mh,{mouse.x-view.lastMouse.x,mouse.y-view.lastMouse.y});view.lastMouse=mouse;}
    if(inside){const float wheel=GetMouseWheelMove();if(wheel!=0)view.zoomAt(inner,mw,mh,mouse,std::pow(1.2f,wheel));}
    const Vector2 mid{inner.x+inner.width/2,inner.y+inner.height/2};
    if(skin.button("-",{w-250,h-63,40,25},view.zoom>1.001f))view.zoomAt(inner,mw,mh,mid,1/1.2f);
    if(skin.button(TextFormat("%d%% / Fit",int(view.zoom*100+.5f)),{w-204,h-63,124,25}))view.reset();
    if(skin.button("+",{w-74,h-63,50,25},view.zoom<7.999f))view.zoomAt(inner,mw,mh,mid,1.2f);
    drawTacticalMap(world,intel,skin,area,camera,field,true,&view,fog);
    legend({24,h-61,w-300,20});
    Skin::label("Dark: unexplored  |  Dim: explored  |  Shared team sight: infantry, vehicles and structures",{24,h-36,w-48,18},14,LIGHTGRAY,true);
    return close;
}
}

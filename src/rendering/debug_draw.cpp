#include "ui_text.hpp"
#include "debug_draw.hpp"
#include <algorithm>
namespace Rendering {
void drawCollider(const Physics::Collider& c,Color color){
    if(c.mask){
        for(const auto& edge:c.mask->edges){
            auto a=Physics::spritePoint(c,edge.a),b=Physics::spritePoint(c,edge.b);
            DrawLineV({a.x,a.y},{b.x,b.y},color);
        }
        return;
    }
    if(!c.box){DrawCircleLines(int(c.center.x),int(c.center.y),c.radius,color);return;}
    auto x=Physics::axis(c.angle+90),y=Physics::axis(c.angle);
    Vector2 p[4];int i=0;
    for(auto signs:{std::pair<int,int>{-1,-1},{1,-1},{1,1},{-1,1}}) {
        p[i++]={c.center.x+x.x*c.half.x*signs.first+y.x*c.half.y*signs.second,c.center.y+x.y*c.half.x*signs.first+y.y*c.half.y*signs.second};
    }
    for(i=0;i<4;++i)DrawLineV(p[i],p[(i+1)%4],color);
}
void drawDebugOverlay(const Battlefield::World& world,const DebugOptions& debug,RenderStats stats,unsigned textures,unsigned ticks,float simMs,float renderMs,float frameMs,Rectangle viewport,const Settings::GameSettings& keys) {
    if(!debug.overlay)return;
    const int w=300,h=212,x=int(viewport.x)+10,y=int(viewport.y)+10;
    BeginScissorMode(int(viewport.x),int(viewport.y),int(viewport.width),int(viewport.height));
    DrawRectangle(x,y,w,h,Fade(BLACK,.86f));DrawRectangleLines(x,y,w,h,DARKGRAY);
    UI::drawText("ENGINE DEBUG",x+10,y+8,17,GOLD);
    const auto& m=world.metrics();
    int row=y+31;
    auto line=[&](const char* text){UI::drawText(text,x+10,row,14,RAYWHITE);row+=18;};
    line(TextFormat("FPS %d | frame %.2f ms",GetFPS(),frameMs));
    line(TextFormat("Simulation %.2f ms | %u ticks",simMs,ticks));
    line(TextFormat("Render CPU %.2f ms | tick %u",renderMs,m.ticks));
    line(TextFormat("Visible / present: %u / %u",stats.visible,stats.total));
    line(TextFormat("Projectiles %u | textures %u",unsigned(world.projectiles().size()),textures));
    line(TextFormat("Last tick: %u collision tests",m.collisionChecks));
    line(TextFormat("%u target tests | %u raycasts",m.targetChecks,m.raycasts));
    line(TextFormat("Players %u | entity %u",world.playerCount(),world.controlled().id));
    using A=Settings::Action;
    const auto hint=keys.label(A::Colliders)+" shapes | "+keys.label(A::IDs)+" IDs | "+keys.label(A::Sectors)+" grid | "+keys.label(A::Debug);
    UI::drawText(hint.c_str(),x+10,y+h-21,13,LIGHTGRAY);
    EndScissorMode();
}
}

#include "world_renderer.hpp"
#include "tank_renderer.hpp"
#include "projectile_renderer.hpp"
#include <algorithm>
#include "render_queue.hpp"
#include "animation.hpp"
namespace Rendering {
static void sprite(Texture2D t,float x,float y,float w,float h,float angle=0,Color tint=WHITE) {
    DrawTexturePro(t,{0,0,float(t.width),float(t.height)},{x,y,w,h},{w*.5f,h*.5f},angle,tint);
}
void drawObject(const Battlefield::Cell& cell,const GameAssets& assets,float x,float y,Color tint) {
    if (cell.object == Battlefield::Object::None) return;
    if (Battlefield::isCombatUnit(cell.object)) {
        Battlefield::CombatUnit unit{cell.object,{x,y},cell.team,90.f*cell.rotation,90.f*cell.rotation,0,cell.sizePercent/100.f,Battlefield::unitSpec(cell.object).health,cell.solid,cell.unmanned};
        drawCombatUnit(unit,assets,tint); return;
    }
    const auto texture = assets.objects.at(int(cell.object));
    const auto size = cell.objectSize();
    const float w = size.x, h = size.y;
    DrawTexturePro(texture,{0,0,float(texture.width),float(texture.height)},
                   {x,y,w,h},{w/2,h/2},90.f*cell.rotation,tint);
}
void drawMap(const Battlefield::MapData& map,const GameAssets& assets,bool grid,bool showSpawns,const Camera2D* camera,const Rectangle* viewport,bool showObjects,bool showUnits) {
    using namespace Battlefield;
    int firstX=0, firstY=0, lastX=map.width(), lastY=map.height();
    if (camera) {
        const Rectangle view=viewport?*viewport:Rectangle{0,0,float(GetScreenWidth()),float(GetScreenHeight())};
        Vector2 a=GetScreenToWorld2D({view.x,view.y},*camera);
        Vector2 b=GetScreenToWorld2D({view.x+view.width,view.y+view.height},*camera);
        firstX=std::clamp(int(a.x/tile)-2,0,lastX);
        firstY=std::clamp(int(a.y/tile)-2,0,lastY);
        lastX=std::clamp(int(b.x/tile)+3,firstX,lastX);
        lastY=std::clamp(int(b.y/tile)+3,firstY,lastY);
    }
    for (int y=firstY; y<lastY; ++y) {
        for (int x=firstX; x<lastX; ++x) {
            const auto& cell=map.at(x,y);
            float px=x*tile+tile/2.f, py=y*tile+tile/2.f;
            sprite(assets.terrain[int(cell.terrain)],px,py,tile,tile);
        }
    }
    for (int y=firstY; y<lastY; ++y) {
        for (int x=firstX; x<lastX; ++x) {
            const auto& cell = map.at(x,y);
            float px=x*tile+tile/2.f, py=y*tile+tile/2.f;
            if(isCombatUnit(cell.object)?showUnits:showObjects)drawObject(cell,assets,x*tile+cell.offsetX,y*tile+cell.offsetY);
            if (showSpawns && cell.spawn) {
                DrawCircleLines(int(px),int(py),20,GREEN);
                DrawText(TextFormat("%d",int(cell.spawn)),int(px)-7,int(py)-10,20,WHITE);
            }
            if (grid) DrawRectangleLines(x*tile,y*tile,tile,tile,Fade(BLACK,.3f));
        }
    }
}
// Vereiste 56: 56. meaningful usage of a GUI
// Vereiste 58: 58. useful (non trivial) usage of an external library (not Qt)
RenderStats drawWorld(const Battlefield::World& world,const GameAssets& assets,Camera2D camera,Rectangle viewport,bool grid,Vehicles::TeamColor teamColor,const DebugOptions& debug,const ParticleSystem* particles,const UI::TacticalIntel* intel,const FogOverlay* fog) {
    using namespace Battlefield;
    (void)teamColor;
    BeginScissorMode(int(viewport.x),int(viewport.y),int(viewport.width),int(viewport.height));
    DrawRectangleRec(viewport,{13,20,22,255});
    BeginMode2D(camera);
    RenderQueue queue;
    RenderStats stats;
    Vector2 a=GetScreenToWorld2D({viewport.x,viewport.y},camera),
            b=GetScreenToWorld2D({viewport.x+viewport.width,viewport.y+viewport.height},camera);
    auto visible=[&](Vec p,float r){return p.x+r>=a.x&&p.x-r<=b.x&&p.y+r>=a.y&&p.y-r<=b.y;};
    int x0=std::clamp(int(a.x/tile)-3,0,world.mapData().width()),x1=std::clamp(int(b.x/tile)+4,x0,world.mapData().width());
    int y0=std::clamp(int(a.y/tile)-3,0,world.mapData().height()),y1=std::clamp(int(b.y/tile)+4,y0,world.mapData().height());
    using Visibility=UI::TacticalIntel::Visibility;
    auto known=[&](int x,int y){return !intel||intel->at(x,y)!=Visibility::Unknown;};
    auto cellAt=[&](int x,int y)->const Cell&{return intel?intel->remembered(x,y):world.at(x,y);};
    auto seen=[&](Vec p){return !intel||intel->sees(p);};
    // Terrain already arrives in layer order; avoid per-tile heap allocations.
    for(int y=y0;y<y1;++y)for(int x=x0;x<x1;++x) {
        // Terrain does not change during a match. The fine fog mask conceals it.
        const auto& cell=world.at(x,y);
        sprite(assets.terrain[int(cell.terrain)],x*tile+tile/2.f,y*tile+tile/2.f,tile,tile);
    }
    for(int y=y0;y<y1;++y)for(int x=x0;x<x1;++x) {
        if(!known(x,y))continue;
        const auto& c=cellAt(x,y);
        if(c.object==Object::None)continue;
        Vec pos{float(x*tile+c.offsetX),float(y*tile+c.offsetY)};
        auto h=c.objectHalfExtents();
        if(!visible(pos,std::hypot(h.x,h.y)))continue;
        bool tree=c.object==Object::Tree||c.object==Object::GreenTreeSmall||c.object==Object::BrownTreeLarge||c.object==Object::BrownTreeSmall;
        Layer layer=tree?Layer::Canopy:c.solid?Layer::Obstacles:Layer::Decals;
        queue.add(layer,0,[&,pos,x,y]{drawObject(cellAt(x,y),assets,pos.x,pos.y);});
        if(debug.colliders&&c.solid&&(!intel||intel->at(x,y)==Visibility::Visible))queue.add(Layer::Debug,0,[&,x,y] {
            drawCollider(world.objectCollider(world.at(x,y),x,y),ORANGE);
        });
    }
    for(const auto& drop:world.salvage())if(visible(drop.pos,14)&&seen(drop.pos))queue.add(Layer::Decals,2,[&drop]{
        DrawRectangle(int(drop.pos.x-6),int(drop.pos.y-6),12,12,GOLD);
        DrawRectangleLines(int(drop.pos.x-6),int(drop.pos.y-6),12,12,DARKGRAY);
        DrawText("R",int(drop.pos.x-3),int(drop.pos.y-5),10,BLACK);
    });
    for(const auto& mine:world.mines())if(visible(mine.pos,12)&&(!intel||mine.team==world.team()))queue.add(Layer::Decals,1,[&mine] {
        DrawCircleV({mine.pos.x,mine.pos.y},8,{55,62,58,255});
        DrawCircleLines(int(mine.pos.x),int(mine.pos.y),8,DARKGRAY);
        DrawCircleV({mine.pos.x,mine.pos.y},3,mine.armTime>0?ORANGE:RED);
    });
    for(const auto& unit:world.units()){
        if(!unit.present())continue;
        ++stats.total;if(!visible(unit.pos,160.f*unit.size))continue;
        if(intel && !intel->friendly(unit) && !seen(unit.pos))continue;
        ++stats.visible;
        const bool enemyHidden=unit.alive()&&unit.camouflaged&&unit.team!=world.team()&&(!intel||!intel->detects(unit));
        if(!enemyHidden&&unit.alive())queue.add(Layer::Shadows,0,[&unit] {
            DrawEllipse(int(unit.pos.x+3),int(unit.pos.y+4),unit.radius()*.95f,unit.radius()*.65f,Fade(BLACK,.16f));
        });
        queue.add(unit.alive()?Layer::Units:Layer::Decals,0,[&,ptr=&unit,enemyHidden] {
            const auto& u=*ptr;
            if(enemyHidden) {
                sprite(assets.objects[int(Object::GreenTwigs)],u.pos.x,u.pos.y,52,44);
                return;
            }
            Color tint=u.camouflaged?Fade(WHITE,.45f):WHITE;
            drawCombatUnit(u,assets,tint,u.id!=world.controlled().id);
        });
        if(debug.colliders&&unit.alive()&&!enemyHidden)queue.add(Layer::Debug,0,[&world,&unit] {
            drawCollider(world.collider(unit),LIME);
        });
        if(debug.ids&&!enemyHidden)queue.add(Layer::Debug,1,[&unit] {
            DrawText(TextFormat("#%u P%u",unit.id,unit.controller),int(unit.pos.x),int(unit.pos.y-unit.radius()-25),12,GOLD);
        });
    }
    if(const auto* near=world.nearbyTank();near&&seen(near->pos))queue.add(Layer::Debug,0,[&world,near] {
        DrawCircleLines(int(near->pos.x),int(near->pos.y),Physics::anchorExtent(world.collider(*near))+5,GOLD);
    });
    for(const auto& shot:world.projectiles())if(visible(shot.pos,24)&&seen(shot.pos))queue.add(Layer::Effects,0,[&assets,&shot] {
        drawProjectile(shot,assets);
    });
    const SpriteAnimation explosion{assets.explosionFrames.size(),.07f};
    for(const auto& impact:world.impacts())if(visible(impact.position,32)&&seen(impact.position))queue.add(Layer::Effects,1,[&assets,&impact,explosion] {
        sprite(assets.explosionFrames[explosion.frame(impact.age)],impact.position.x,impact.position.y,48,48);
    });
    if(particles)for(const auto& particle:particles->all())if(visible(particle.pos,24)&&seen(particle.pos)){
        const bool decal=particle.kind==ParticleKind::Track||particle.kind==ParticleKind::Casing;
        queue.add(decal?Layer::Decals:Layer::Effects,2,[&particle]{
            const float fraction=particle.age/particle.lifetime,fade=1.f-fraction;
            const Vector2 p{particle.pos.x,particle.pos.y};
            switch(particle.kind){
            case ParticleKind::Track:
            case ParticleKind::Casing:{
                const auto d=AnnihilationProtocol::forward(particle.heading);
                const float length=particle.kind==ParticleKind::Track?particle.radius*2.5f:particle.radius;
                DrawLineV({p.x-d.x*length,p.y-d.y*length},{p.x+d.x*length,p.y+d.y*length},Fade(particle.kind==ParticleKind::Track?BLACK:GOLD,fade*.5f));
                break;
            }
            case ParticleKind::Flash:DrawCircleV(p,particle.radius,Fade(GOLD,fade));break;
            case ParticleKind::Fire:DrawCircleV(p,particle.radius,Fade(ORANGE,fade*.9f));break;
            case ParticleKind::Dust:DrawCircleV(p,particle.radius*(1.f+fraction),Fade({160,130,91,255},fade*.28f));break;
            case ParticleKind::Smoke:DrawCircleV(p,particle.radius*(1.f+fraction),Fade(DARKGRAY,fade*.45f));break;
            }
        });
    }
    queue.flush();
    if(grid)for(int y=y0;y<y1;++y)for(int x=x0;x<x1;++x)DrawRectangleLines(x*tile,y*tile,tile,tile,Fade(BLACK,.3f));
    if(debug.sectors) {
        constexpr int size=Physics::SpatialGrid::cellSize;
        for(int y=std::max(0,int(a.y/size));y<=std::min(world.mapData().height()*tile/size,int(b.y/size)+1);++y)for(int x=std::max(0,int(a.x/size));x<=std::min(world.mapData().width()*tile/size,int(b.x/size)+1);++x)DrawRectangleLines(x*size,y*size,size,size,Fade(GOLD,.65f));
    }
    // Blend a single world-aligned, bilinearly filtered texture over every layer.
    if(intel&&fog)fog->draw({0,0,float(world.mapData().width()*tile),float(world.mapData().height()*tile)});
    EndMode2D();
    EndScissorMode();
    return stats;
}
}

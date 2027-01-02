#include "ui_text.hpp"
#include "world_renderer.hpp"
#include "tank_renderer.hpp"
#include "projectile_renderer.hpp"
#include "weapon_balance.hpp"
#include <algorithm>
#include "render_queue.hpp"
#include "effect_cover.hpp"
#include "combat_effects.hpp"
#include "engineer_effects.hpp"
namespace Rendering {
Color teamTint(unsigned team){
    const Color colors[]={{54,146,255,255},{232,71,71,255},{62,190,102,255},{88,98,110,255},{201,178,126,255},{245,140,58,255},{235,213,83,255},{166,100,218,255},{71,197,219,255},{232,125,194,255},{235,235,235,255},{126,151,65,255},{151,102,68,255},{48,52,58,255},GRAY};
    return colors[Vehicles::colorForTeam(team)];
}
// Vereiste 30: 30. default values in function definition
// Zonder extra argumenten blijft de sprite ongedraaid en behoudt hij zijn kleuren. Terreintegels geven alleen hun rotatie mee.
static void sprite(Texture2D t,float x,float y,float w,float h,float angle=0,Color tint=WHITE) {
    DrawTexturePro(t,{0,0,float(t.width),float(t.height)},{x,y,w,h},{w*.5f,h*.5f},angle,tint);
}
void drawObject(const Battlefield::Cell& cell,const GameAssets& assets,float x,float y,Color tint) {
    if (cell.object == Battlefield::Object::None) return;
    tint.a=static_cast<unsigned char>(int(tint.a)*cell.opacity/100);
    if (Battlefield::isCombatUnit(cell.object)) {
        Battlefield::CombatUnit unit{cell.object,{x,y},cell.team,90.f*cell.rotation,90.f*cell.rotation,0,cell.sizePercent/100.f,Battlefield::unitSpec(cell.object).health,cell.solid,cell.unmanned};
        drawCombatUnit(unit,assets,tint); return;
    }
    const auto texture = assets.objectTexture(cell.object,cell.team);
    const auto size = cell.objectSize();
    const float w = size.x, h = size.y;
    DrawTexturePro(texture,{0,0,float(texture.width),float(texture.height)},
                   {x,y,w,h},{w/2,h/2},90.f*cell.rotation,tint);
}
void drawObjectOverlay(const Battlefield::Cell& cell,const GameAssets& assets,float x,float y,Color tint) {
    if(cell.object!=Battlefield::Object::RadarStation) return;
    tint.a=static_cast<unsigned char>(int(tint.a)*cell.opacity/100);
    const auto overlay=assets.overlayTexture(cell.object,cell.team);
    if(!overlay.id) return;
    const auto size=cell.objectSize();
    // Original 128px sprites: roof mount centre (64,32); antenna base centre (64,92).
    // Fit the 48x40 antenna base inside the 40x24 white roof mount without distortion.
    const float scale=size.x/128.f*.6f;
    const float w=overlay.width*scale,h=overlay.height*scale;
    const Vector2 origin{64.f*scale,92.f*scale+size.y*.25f};
    DrawTexturePro(overlay,{0,0,float(overlay.width),float(overlay.height)},
                   {x,y,w,h},origin,90.f*cell.rotation,tint);
}
void drawMap(const Battlefield::MapData& map,const GameAssets& assets,bool grid,bool showSpawns,const Camera2D* camera,const Rectangle* viewport,bool showObjects,bool showUnits,const std::set<int>* hiddenLayers) {
    using namespace Battlefield;
    int firstX=0, firstY=0, lastX=map.width(), lastY=map.height();
    if (camera) {
        const Rectangle view=viewport?*viewport:Rectangle{0,0,float(GetScreenWidth()),float(GetScreenHeight())};
        Vector2 a=GetScreenToWorld2D({view.x,view.y},*camera);
        Vector2 b=GetScreenToWorld2D({view.x+view.width,view.y+view.height},*camera);
        firstX=std::clamp(int(a.x/tile)-objectSearchPadding,0,lastX);
        firstY=std::clamp(int(a.y/tile)-objectSearchPadding,0,lastY);
        lastX=std::clamp(int(b.x/tile)+objectSearchPadding+1,firstX,lastX);
        lastY=std::clamp(int(b.y/tile)+objectSearchPadding+1,firstY,lastY);
    }
    for (int y=firstY; y<lastY; ++y) {
        for (int x=firstX; x<lastX; ++x) {
            const auto& cell=map.at(x,y);
            float px=x*tile+tile/2.f, py=y*tile+tile/2.f;
            sprite(assets.terrain[int(cell.terrain)],px,py,tile,tile,90.f*cell.terrainRotation);
        }
    }
    struct Placed {int x,y;const Cell* cell;};
    std::vector<Placed> visible;
    for(int l=0;l<map.layers();++l)for(int py=firstY;py<lastY;++py)for(int x=firstX;x<lastX;++x){
        const auto& cell=map.at(x,py+l*map.height());
        if(!cell.occupied()||(hiddenLayers&&hiddenLayers->count(cell.drawOrder)))continue;
        if(isMobileUnit(cell.object)?showUnits:showObjects)visible.push_back({x,py,&cell});
    }
    std::stable_sort(visible.begin(),visible.end(),[](const auto& a,const auto& b){if(isEntranceMarker(a.cell->object)!=isEntranceMarker(b.cell->object))return !isEntranceMarker(a.cell->object);return a.cell->drawOrder<b.cell->drawOrder;});
    for(const auto& item:visible){
        auto preview=*item.cell;preview.team=neutralTeam;
        const float x=item.x*tile+preview.offsetX,y=item.y*tile+preview.offsetY;
        drawObject(preview,assets,x,y);
        drawObjectOverlay(preview,assets,x,y);
        if(showSpawns&&showObjects&&preview.object==Object::MainBuilding)DrawCircleLines(int(x),int(y),spawnRadius,GRAY);
    }
    if(grid)for(int y=firstY;y<lastY;++y)for(int x=firstX;x<lastX;++x)
        DrawRectangleLines(x*tile,y*tile,tile,tile,Fade(BLACK,.3f));
}
// Vereiste 58: 58. useful (non trivial) usage of an external library (not Qt)
// raylib begrenst de weergave tot de viewport met BeginScissorMode en past de 2D-camera toe op de spelwereld.
// Vereiste 39: 39. at least 4 useful const references for functions
// world, assets en debug worden als const-referenties gelezen. Zo blijven simulatie, textures en opties bij de eigenaar.
// Het vierde voorbeeld is world in Tank::step in tank.cpp.
RenderStats drawWorld(const Battlefield::World& world,const GameAssets& assets,Camera2D camera,Rectangle viewport,bool grid,Vehicles::TeamColor teamColor,const DebugOptions& debug,const ParticleSystem* particles,const UI::TacticalIntel* intel,const FogOverlay* fog,int selectedStructure) {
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
    int x0=std::clamp(int(a.x/tile)-objectSearchPadding,0,world.mapData().width()),x1=std::clamp(int(b.x/tile)+objectSearchPadding+1,x0,world.mapData().width());
    int y0=std::clamp(int(a.y/tile)-objectSearchPadding,0,world.mapData().height()),y1=std::clamp(int(b.y/tile)+objectSearchPadding+1,y0,world.mapData().height());
    using Visibility=UI::TacticalIntel::Visibility;
    auto known=[&](int x,int y){return !intel||intel->at(x,y)!=Visibility::Unknown;};
    auto cellAt=[&](int x,int y)->const Cell&{return intel&&!intel->fullReveal()?intel->remembered(x,y):world.at(x,y);};
    auto seen=[&](Vec p){return !intel||intel->sees(p);};
    // Terrain already arrives in layer order; avoid per-tile heap allocations.
    for(int y=y0;y<y1;++y)for(int x=x0;x<x1;++x) {
        // Terrain does not change during a match. The fine fog mask conceals it.
        // Vereiste 38: 38. at least 4 useful const references for variables
        // cell leest de terreincel, viewer de bestuurde eenheid en c de objectcel via cellAt. Elke verwijzing vermijdt een kopie.
        // Het vierde voorbeeld is s in Tank::step in tank.cpp.
        const auto& cell=world.at(x,y);
        sprite(assets.terrain[int(cell.terrain)],x*tile+tile/2.f,y*tile+tile/2.f,tile,tile,90.f*cell.terrainRotation);
    }
    const auto& viewer=world.controlled();
    const bool playing=viewer.alive()&&viewer.present()&&!world.localPlayer().awaitingDeployment;
    const bool engineer=playing&&!world.inTank()&&isEngineer(viewer.type)&&viewer.ejectionTime<=0.f;
    auto offerZone=[&](Vec pos){
        if(!engineer)return;
        const float d=std::hypot(viewer.pos.x-pos.x,viewer.pos.y-pos.y);
        if(d>captureRange+140.f||!seen(pos))return;
        queue.add(Layer::Capture,0,[=]{
            drawCaptureZone(pos,camera.zoom,d<=captureRange);
        });
    };
    EffectCover cover(camera,viewport);
    // Fade a complete overhead layer of a placed prefab when a friendly unit
    // enters any of its opaque tiles/props. Other prefab instances stay opaque.
    bool visibleCanopy=false;
    for(int l=0;l<world.mapData().layers()&&!visibleCanopy;++l)
        for(int py=y0;py<y1&&!visibleCanopy;++py)for(int x=x0;x<x1;++x){
            const auto& c=cellAt(x,py+l*world.mapData().height());
            if(c.prefabId&&c.overhead()&&c.seeThrough){visibleCanopy=true;break;}
        }
    const auto fadedLayers=visibleCanopy?world.fadedPrefabLayers(world.team()):std::set<std::pair<int,int>>{};
    for(int l=0;l<world.mapData().layers();++l)for(int py=y0;py<y1;++py)for(int x=x0;x<x1;++x) {
        int y=py+l*world.mapData().height();const auto& c=cellAt(x,y);
        if(!known(x,y))continue;
        if(c.object==Object::None)continue;
        Vec pos{float(x*tile+c.offsetX),float(py*tile+c.offsetY)};
        auto h=c.objectHalfExtents();
        if(!visible(pos,std::hypot(h.x,h.y)+(c.object==Object::RadarStation?h.y*.25f:0.f)))continue;
        bool tree=c.object==Object::Tree||c.object==Object::GreenTreeSmall||c.object==Object::BrownTreeLarge||c.object==Object::BrownTreeSmall;
        Layer layer=isEntranceMarker(c.object)?Layer::Entrances:(c.overhead()||(tree&&c.walkMode==WalkMode::Legacy))?Layer::Canopy:c.blocks()?Layer::Obstacles:Layer::Decals;
        Color tint=WHITE;
        if(c.overhead()&&c.seeThrough){
            if(c.prefabId){if(fadedLayers.count({c.prefabId,c.drawOrder}))tint=Fade(WHITE,.45f);}
            else {auto shape=world.objectCollider(c,x,y);for(const auto& u:world.units())if(u.team==world.team()&&u.alive()&&u.present()&&Physics::overlaps(Physics::circle(u.pos,1),shape)){tint=Fade(WHITE,.45f);break;}}
        }
        if(c.overhead()&&(tint.a<255||c.opacity<100)){
            const bool under=playing&&Physics::overlaps(Physics::circle(viewer.pos,1),world.objectCollider(c,x,y));
            if(under)cover.enter(c.prefabId,c.drawOrder);
            else if(isTileObject(c.object))cover.add(c.prefabId,c.drawOrder,pos,h);
        }
        if(engineer&&isStructurePlatform(c.object)&&c.buildRemaining<=0.f&&c.team!=world.team()){
            offerZone(pos);
        }
        queue.add(layer,c.drawOrder,[&,pos,x,y,tint]{drawObject(cellAt(x,y),assets,pos.x,pos.y,tint);});
        if(isStructure(c.object)&&seen(pos))queue.add(Layer::Interface,0,[&,pos,x,y,h]{
            const auto& cell=world.at(x,y);if(!isStructure(cell.object))return;
            const auto& spec=structureSpec(cell.object);
            float fraction=0;Color color=GRAY;const char* label=nullptr;
            if(cell.buildRemaining>0){fraction=1.f-cell.buildRemaining/spec.buildSeconds;color=SKYBLUE;label="BUILDING";}
            else if(isFunctionalStructure(cell.object)){fraction=float(cell.structureHealth)/spec.health;color=LIME;}
            else if(cell.captureProgress>0){fraction=cell.captureProgress;color=teamTint(cell.capturingTeam);label="CAPTURING";}
            else return;
            const float top=pos.y-h.y-12.f;
            DrawRectangleRec({pos.x-30,top,60,6},Fade(BLACK,.85f));
            DrawRectangleRec({pos.x-29,top+1,58*std::clamp(fraction,0.f,1.f),4},color);
            if(label)UI::drawText(label,int(pos.x-30),int(top-12),10,color);
        });
        if(c.buildRemaining>0)queue.add(Layer::Canopy,0,[&,pos,x,y]{
            auto building=cellAt(x,y);const float progress=1.f-building.buildRemaining/structureSpec(building.object).buildSeconds;
            building.object=baseStructure(building.object);
            drawObject(building,assets,pos.x,pos.y,Fade(SKYBLUE,.18f+.65f*std::clamp(progress,0.f,1.f)));
        });
        if(c.object==Object::RadarStation) queue.add(Layer::Canopy,c.drawOrder,[&,pos,x,y]{
            drawObjectOverlay(cellAt(x,y),assets,pos.x,pos.y);
        });
        if(debug.colliders&&c.blocks()&&(!intel||intel->at(x,y)==Visibility::Visible))queue.add(Layer::Debug,0,[&,x,y] {
            drawCollider(world.objectCollider(world.at(x,y),x,y),ORANGE);
        });
    }
    for(const auto& drop:world.salvage())if(visible(drop.pos,22)&&seen(drop.pos))queue.add(Layer::Decals,2,[&assets,&drop]{
        const auto texture=assets.resourceIcons[Economy::index(drop.type)];
        const float scale=18.f/std::max(texture.width,texture.height);
        const Color tint=WHITE;
        DrawCircleV({drop.pos.x,drop.pos.y},12,Fade(BLACK,.5f));
        sprite(texture,drop.pos.x,drop.pos.y,texture.width*scale,texture.height*scale,0,tint);
        UI::drawText(TextFormat("+%d",drop.amount),int(drop.pos.x-8),int(drop.pos.y+11),10,GOLD);
    });
    for(const auto& mine:world.mines())if(visible(mine.pos,12)&&(!intel||mine.team==world.team()))queue.add(Layer::Decals,1,[&mine] {
        DrawCircleV({mine.pos.x,mine.pos.y},8,{55,62,58,255});
        DrawCircleLines(int(mine.pos.x),int(mine.pos.y),8,DARKGRAY);
        DrawCircleV({mine.pos.x,mine.pos.y},3,mine.armTime>0?ORANGE:RED);
    });
    for(const auto& unit:world.units()){
        if(!unit.present()||unit.wreckOpacity()<=0.f)continue;
        if(!unit.alive()&&intel&&!intel->fullReveal())continue;
        ++stats.total;if(!visible(unit.pos,160.f*unit.size))continue;
        if(unit.team!=world.team()&&(world.concealed(unit.pos)||(world.inSmoke(unit.pos)&&(!intel||!intel->actuallySees(unit.pos,65.f)))))continue;
        if(intel && !intel->friendly(unit) && !seen(unit.pos))continue;
        ++stats.visible;
        const bool enemyHidden=unit.alive()&&unit.camouflaged&&unit.team!=world.team()&&(!intel||!intel->detects(unit));
        if(!enemyHidden&&unit.alive()&&isDefenseTurret(unit.type)&&unit.team==neutralTeam)
            offerZone(unit.pos);
        if(!enemyHidden&&unit.alive())queue.add(Layer::Shadows,0,[&unit] {
            DrawEllipse(int(unit.pos.x+3),int(unit.pos.y+4),unit.radius()*.95f,unit.radius()*.65f,Fade(BLACK,.16f));
        });
        queue.add(unit.alive()?Layer::Units:Layer::Decals,0,[&,ptr=&unit,enemyHidden] {
            const auto& u=*ptr;
            if(enemyHidden) {
                return; // Hidden Phantom has no moving proxy sprite.
            }
            Color tint=u.camouflaged?Fade(WHITE,.45f):WHITE;
            if(!u.alive())tint.a=static_cast<unsigned char>(255.f*u.wreckOpacity());
            drawCombatUnit(u,assets,tint,u.id!=world.controlled().id);
        });
        if(debug.colliders&&unit.alive()&&!enemyHidden)queue.add(Layer::Debug,0,[&world,&unit] {
            drawCollider(world.collider(unit),LIME);
        });
        if(debug.ids&&!enemyHidden)queue.add(Layer::Debug,1,[&unit] {
            UI::drawText(TextFormat("#%u P%u",unit.id,unit.controller),int(unit.pos.x),int(unit.pos.y-unit.radius()-25),12,GOLD);
        });
    }
    if(intel&&!intel->fullReveal())for(const auto& entry:intel->rememberedWrecks()){
        const auto& wreck=entry.second;
        if(!visible(wreck.pos,160.f*wreck.size))continue;
        queue.add(Layer::Decals,0,[&assets,ptr=&wreck]{
            drawCombatUnit(*ptr,assets,Fade(WHITE,ptr->wreckOpacity()),false);
        });
    }
    if(const auto* near=world.nearbyTank();near&&seen(near->pos))queue.add(Layer::Debug,0,[&world,near] {
        DrawCircleLines(int(near->pos.x),int(near->pos.y),Physics::anchorExtent(world.collider(*near))+5,GOLD);
    });
    if(const auto* near=world.nearbySentry();near&&seen(near->pos))queue.add(Layer::Debug,0,[&world,near] {
        DrawCircleLines(int(near->pos.x),int(near->pos.y),Physics::anchorExtent(world.collider(*near))+5,LIME);
    });
    cover.prepare();
    auto effect=[&](int order,Vec from,Vec to,float margin,auto draw){
        queue.add(Layer::Effects,order,[&cover,from,to,margin,draw]{cover.draw(from,to,margin,draw);});
    };
    for(const auto& cloud:world.smokeZones())if(visible(cloud.pos,70)&&seen(cloud.pos))
        effect(3,cloud.pos,cloud.pos,75.f,[&cloud]{
            const float a=std::min(1.f,cloud.remaining),t=float(GetTime());
            for(int i=0;i<9;++i){const float q=i*2.4f+t*.3f;
                DrawCircleV({cloud.pos.x+std::cos(q)*37.f,cloud.pos.y+std::sin(q)*37.f},30.f,Fade(GRAY,.30f*a));
            }
        });
    // Alleen op zichtbare posities en via dezelfde daklaag als granaten.
    for (const auto& charge : world.charges()) {
        const auto p = charge.pos;
        if (!visible(p,18) || !seen(p)) continue;
        effect(0,p,p,18.f,[p,remaining=charge.remaining] {
            DrawRectangle(int(p.x)-8,int(p.y)-6,16,12,BLACK);
            DrawRectangleLines(int(p.x)-8,int(p.y)-6,16,12,ORANGE);
            DrawCircleV({p.x-4,p.y},2.f,std::fmod(remaining,.5)<.25 ? RED : MAROON);
            DrawText(TextFormat("%d",int(std::ceil(remaining))),int(p.x),int(p.y)-5,10,WHITE);
        });
    }
    for(const auto& g:world.grenades()){
        const float k=std::clamp(g.elapsed/.65f,0.f,1.f);
        const Vec p{g.from.x+(g.to.x-g.from.x)*k,g.from.y+(g.to.y-g.from.y)*k};
        if(visible(p,9)&&seen(p))effect(0,p,p,10.f,[p,&g]{DrawCircleV({p.x,p.y},5.f,g.smoke?LIGHTGRAY:DARKGREEN);});
    }
    for(const auto& mark:world.scorchMarks())if(visible(mark.pos,25)&&seen(mark.pos))
        effect(0,mark.pos,mark.pos,25.f,[&mark]{
            DrawCircleV({mark.pos.x,mark.pos.y},21.f,Fade(BLACK,.38f*std::min(1.f,mark.remaining/3.f)));
        });
    for(const auto& f:world.fireZones())if(visible(f.pos,25)&&seen(f.pos))
        effect(1,f.pos,f.pos,30.f,[&f]{
            const float alpha=std::min(1.f,f.remaining*2.f),t=float(GetTime());
            DrawCircleV({f.pos.x,f.pos.y},22.f,Fade(BLACK,.38f*alpha));
            for(int i=0;i<5;++i){
                const float a=i*1.2566f+t*3.f;const float r=6.f+3.f*std::sin(t*12.f+i);
                DrawCircleV({f.pos.x+std::cos(a)*13.f,f.pos.y+std::sin(a)*13.f},r,Fade(ORANGE,.78f*alpha));
                DrawCircleV({f.pos.x+std::cos(a)*13.f,f.pos.y+std::sin(a)*13.f},r*.45f,Fade(YELLOW,.65f*alpha));
            }
        });
    for(const auto& order:world.teamOrders())if(order.team==world.team()&&visible(order.pos,65))
        queue.add(Layer::Interface,1,[&order]{
            DrawCircleLines(int(order.pos.x),int(order.pos.y),26,SKYBLUE);
            const auto* label=teamOrderName(order.type);
            UI::drawText(label,int(order.pos.x-UI::measureText(label,13)/2),int(order.pos.y-43),13,SKYBLUE);
        });
    for(const auto& shot:world.projectiles()){
        const bool beam=Weapons::areaBeam(shot.type);
        if(!(visible(shot.pos,24)&&seen(shot.pos))&&!(beam&&visible(shot.beamStart,24)&&seen(shot.beamStart)))continue;
        // The entire flame fan can widen beyond its centre ray.
        const float margin=shot.type==Weapons::ProjectileType::Flame?shot.beamRange*.45f+24.f:
                           isRocket(shot.type)?30.f:shot.beamWidth*.5f+16.f;
        effect(0,beam?shot.beamStart:shot.pos,shot.pos,margin,[&assets,&shot]{drawProjectile(shot,assets);});
    }
    for(const auto& impact:world.impacts())if(visible(impact.position,43)&&seen(impact.position))
        effect(1,impact.position,impact.position,48.f,[&assets,&impact]{
            drawFireball({impact.position.x,impact.position.y},21.f,std::clamp(impact.age/.35f,0.f,1.f),0.f,assets);
        });
    if(particles){
        for(const auto& mark:particles->tracks())if(visible(mark.pos,mark.radius)&&seen(mark.pos))queue.add(Layer::Decals,0,[&assets,&mark]{
            const auto texture=assets.trackTextures.at(mark.variant);
            const float width=mark.radius*2.f,height=width*16.f/texture.width;
            // Exactly one repeated tread row from the original paired decal.
            const float fade=std::clamp((mark.lifetime-mark.age)/3.f,0.f,1.f);
            DrawTexturePro(texture,{0,0,float(texture.width),16.f},{mark.pos.x,mark.pos.y,width,height},{width*.5f,height*.5f},mark.heading,Fade(WHITE,fade));
        });
        for(const auto& particle:particles->all())if(visible(particle.pos,particle.radius*3.f)&&seen(particle.pos)){
            const bool decal=particle.kind==ParticleKind::Casing||particle.kind==ParticleKind::BloodStain||particle.kind==ParticleKind::TankFragment;
            const bool groundEffect=particle.kind==ParticleKind::BloodDrop||particle.kind==ParticleKind::GearFragment||particle.kind==ParticleKind::CrateFragment||particle.kind==ParticleKind::BarrelFragment||particle.kind==ParticleKind::CrateLid;
            auto drawParticle=[&assets,&particle]{
                const float fraction=particle.age/particle.lifetime,fade=1.f-fraction;
                Texture2D texture{};Color tint=WHITE;float radius=particle.radius,angle=particle.heading;
                switch(particle.kind){
                case ParticleKind::BloodStain:{
                    const float alpha=.75f*std::min(1.f,(particle.lifetime-particle.age)/3.f);
                    const Color blood=Fade({116,23,24,255},alpha);
                    DrawEllipse(int(particle.pos.x),int(particle.pos.y),radius*1.35f,radius*.80f,blood);
                    DrawCircleV({particle.pos.x+radius*.8f,particle.pos.y-radius*.5f},radius*.43f,blood);
                    DrawCircleV({particle.pos.x-radius*.9f,particle.pos.y+radius*.45f},radius*.34f,blood);
                    return;
                }
                case ParticleKind::BloodDrop:{
                    const Color blood=particle.variant==1?Color{160,35,36,255}:Color{127,22,25,255};
                    DrawCircleV({particle.pos.x,particle.pos.y},std::max(.65f,radius*(1.f-.35f*fraction)),Fade(blood,fade));
                    return;
                }
                case ParticleKind::TankFragment:{
                    const auto type=particle.source;
                    if(!Battlefield::isTank(type))return;
                    const auto& spec=Battlefield::unitSpec(type);
                    const auto tankType=Battlefield::tankTypeFor(type);
                    const unsigned i=particle.variant;
                    Texture2D t{};Rectangle src{};float scale=particle.spriteScale;
                    if(i<6){
                        t=assets.unitBody(type,particle.team);
                        const float w=t.width*.5f,h=t.height/3.f;
                        src={w*(i%2),h*(i/2),w,h};scale*=spec.scale;
                    }else{
                        const auto slot=i>=8?Vehicles::TurretSlot::Secondary:Vehicles::TurretSlot::Main;
                        const auto layout=Vehicles::turretLayout(tankType,slot);
                        const bool base=i%2==0;
                        t=base?assets.tankBase(particle.team):(slot==Vehicles::TurretSlot::Secondary?assets.secondaryBarrel(particle.team):assets.unitWeapon(type,particle.team));
                        src={0,0,float(t.width),float(t.height)};scale*=base?layout.baseScale:layout.barrelScale;
                    }
                    const float a=std::clamp((particle.lifetime-particle.age)/4.5f,0.f,1.f);
                    const float w=src.width*scale,h=src.height*scale;
                    const Vector2 center{particle.pos.x,particle.pos.y};
                    const Color tint=Fade({116,106,96,255},a);
                    if(t.id)DrawTexturePro(t,src,{center.x,center.y,w,h},{w*.5f,h*.5f},angle,tint);
                    return;
                }
                case ParticleKind::TankExplosion:
                    drawFireball({particle.pos.x,particle.pos.y},radius,fraction,angle,assets);
                    return;
                case ParticleKind::BarrelFragment:{
                    using Battlefield::Object;
                    const auto type=Object(particle.variant>>2);
                    Color color=type==Object::RedBarrel?Color{177,58,47,255}:type==Object::GreenBarrel?Color{93,121,73,255}:type==Object::BlackBarrel?Color{77,83,91,255}:Color{156,98,57,255};
                    const float w=radius*1.9f,h=radius*.90f;
                    const Vector2 p{particle.pos.x,particle.pos.y};
                    const float a=std::min(1.f,fade*2.7f);
                    DrawRectanglePro({p.x,p.y,w+1.6f,h+1.6f},{(w+1.6f)/2,(h+1.6f)/2},angle,Fade({45,42,40,255},a));
                    DrawRectanglePro({p.x,p.y,w,h},{w/2,h/2},angle,Fade(color,a));
                    DrawRectanglePro({p.x,p.y,w*.84f,1.8f},{w*.42f,.9f},angle,Fade({168,171,166,255},a));
                    return;
                }
                case ParticleKind::GearFragment:case ParticleKind::CrateFragment:case ParticleKind::CrateLid:{
                    const bool lid=particle.kind==ParticleKind::CrateLid,gear=particle.kind==ParticleKind::GearFragment,metal=(particle.variant&1u)!=0||gear;
                    const float w=radius*(lid?2.1f:metal?1.4f:2.7f),h=radius*(lid?1.65f:metal?.8f:.67f);
                    const float alpha=std::min(1.f,fade*2.7f);
                    const Color edge=Fade(metal?Color{54,66,73,255}:Color{91,53,28,255},alpha);
                    const Color fill=Fade(metal?Color{157,176,185,255}:Color{181,118,63,255},alpha);
                    const Vector2 p{particle.pos.x,particle.pos.y};
                    DrawRectanglePro({p.x,p.y,w+1.6f,h+1.6f},{(w+1.6f)/2,(h+1.6f)/2},angle,edge);
                    DrawRectanglePro({p.x,p.y,w,h},{w/2,h/2},angle,fill);
                    if(lid)DrawRectanglePro({p.x,p.y,w*.89f,2.f},{w*.445f,1.f},angle+25.f,edge);
                    return;
                }
                case ParticleKind::Track:return;
                case ParticleKind::Casing:texture=assets.casing;tint=Fade(GOLD,fade*.9f);break;
                case ParticleKind::Flash:drawMuzzle(particle,assets);return;
                case ParticleKind::Shockwave:drawShockwave(particle,assets);return;
                case ParticleKind::Exhaust:drawExhaust(particle,assets);return;
                case ParticleKind::Chip:case ParticleKind::Ricochet:drawDebris(particle);return;
                case ParticleKind::Spark:texture=assets.spark;tint=Fade(GOLD,fade);break;
                case ParticleKind::Burst:texture=assets.burst;tint=Fade(ORANGE,fade);radius*=1.f+fraction;break;
                case ParticleKind::Fire:texture=assets.flame;tint=Fade(ORANGE,fade*.95f);break;
                case ParticleKind::Dust:texture=assets.dust;tint=Fade({165,137,100,255},fade*.55f);radius*=1.f+fraction;break;
                case ParticleKind::Smoke:{
                    const auto frame=std::min(assets.smokeFrames.size()-1,std::size_t(fraction*assets.smokeFrames.size()));
                    texture=assets.smokeFrames[frame];tint=Fade(WHITE,fade*.68f*std::min(1.f,particle.age*8.f));radius*=1.f+fraction;angle+=fraction*30.f;break;
                }
                }
                if(texture.id){
                    const float scale=radius*2.f/std::max(texture.width,texture.height);
                    const float w=texture.width*scale,h=texture.height*scale;
                    sprite(texture,particle.pos.x,particle.pos.y,w,h,angle,tint);
                }
            };
            if(decal||groundEffect)queue.add(decal?Layer::Decals:Layer::Weapons,2,drawParticle);
            else{
                // Rockets pass in front of their own smoke. A pressure wave
                // only needs its outer radius for roof clipping.
                const bool trail=particle.kind==ParticleKind::Exhaust;
                const float extent=particle.kind==ParticleKind::Shockwave?1.5f:trail?3.7f:3.f;
                const int order=trail?-1:particle.kind==ParticleKind::Smoke?1:2;
                effect(order,particle.pos,particle.pos,particle.radius*extent+2.f,drawParticle);
            }
        }
    }
    for(const auto& beam:world.repairBeams())if(seen(beam.from))effect(3,beam.from,beam.to,16.f,[&beam]{
        drawRepairBeam(beam);
    });
    queue.flush();
    if(grid)for(int y=y0;y<y1;++y)for(int x=x0;x<x1;++x)DrawRectangleLines(x*tile,y*tile,tile,tile,Fade(BLACK,.3f));
    if(debug.sectors) {
        constexpr int size=Physics::SpatialGrid::cellSize;
        for(int y=std::max(0,int(a.y/size));y<=std::min(world.mapData().height()*tile/size,int(b.y/size)+1);++y)for(int x=std::max(0,int(a.x/size));x<=std::min(world.mapData().width()*tile/size,int(b.x/size)+1);++x)DrawRectangleLines(x*size,y*size,size,size,Fade(GOLD,.65f));
    }
    // Blend a single world-aligned, bilinearly filtered texture over every layer.
    if(intel&&fog)fog->draw({0,0,float(world.mapData().width()*tile),float(world.mapData().height()*tile)});
    if(const auto* selected=world.structureCell(selectedStructure);selected&&selected->object==Object::MainBuilding){
        const Vec p{float(selectedStructure%world.mapData().width()*tile+selected->offsetX),float(world.mapData().physicalY(selectedStructure/world.mapData().width())*tile+selected->offsetY)};
        if(seen(p)||selected->team==world.team())DrawCircleLines(int(p.x),int(p.y),spawnRadius,teamTint(selected->team));
    }
    EndMode2D();
    EndScissorMode();
    return stats;
}
}


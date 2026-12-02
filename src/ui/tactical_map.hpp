#pragma once
#include "fog_overlay.hpp"
#include "world.hpp"
#include "ui_skin.hpp"
namespace UI {
// Shared projection preserves the map aspect ratio at every window size.
struct MapProjection {
    Rectangle bounds;
    float scale;
    static MapProjection fit(Rectangle area,float worldWidth,float worldHeight){
        const float s=std::min(area.width/worldWidth,area.height/worldHeight);
        const float w=worldWidth*s,h=worldHeight*s;
        return {{area.x+(area.width-w)/2,area.y+(area.height-h)/2,w,h},s};
    }
    Vector2 point(AnnihilationProtocol::Vec p) const{return {bounds.x+p.x*scale,bounds.y+p.y*scale};}
};
// Pan in normalized map coordinates, independent of resolution and battlefield camera.
struct TacticalView {
    float zoom=1.f;
    Vector2 center{.5f,.5f}, lastMouse{};
    bool dragging=false;
    void reset(){*this=TacticalView{};}
    MapProjection projection(Rectangle area,float w,float h){
        auto p=MapProjection::fit(area,w,h);
        p.scale*=zoom;p.bounds.width=w*p.scale;p.bounds.height=h*p.scale;
        auto limit=[](float c,float span,float view){
            if(span<=view)return .5f;
            const float edge=view/(2*span);return std::clamp(c,edge,1-edge);
        };
        center.x=limit(center.x,p.bounds.width,area.width);
        center.y=limit(center.y,p.bounds.height,area.height);
        p.bounds.x=area.x+area.width*.5f-center.x*p.bounds.width;
        p.bounds.y=area.y+area.height*.5f-center.y*p.bounds.height;
        return p;
    }
    void zoomAt(Rectangle area,float w,float h,Vector2 mouse,float factor){
        const auto old=projection(area,w,h);
        const Vector2 target{(mouse.x-old.bounds.x)/old.bounds.width,(mouse.y-old.bounds.y)/old.bounds.height};
        zoom=std::clamp(zoom*factor,1.f,8.f);
        const auto fit=MapProjection::fit(area,w,h);
        center={target.x-(mouse.x-area.x-area.width*.5f)/(w*fit.scale*zoom),
                target.y-(mouse.y-area.y-area.height*.5f)/(h*fit.scale*zoom)};
        projection(area,w,h);
    }
    void pan(Rectangle area,float w,float h,Vector2 delta){
        const auto p=projection(area,w,h);
        center.x-=delta.x/p.bounds.width;center.y-=delta.y/p.bounds.height;
        projection(area,w,h);
    }
};
void drawTacticalMap(const Battlefield::World& world,const TacticalIntel& intel,const Skin& skin,
                     Rectangle area,Camera2D camera,Rectangle field,bool large,TacticalView* view=nullptr,const Rendering::FogOverlay* fog=nullptr);
bool drawTacticalScreen(const Battlefield::World& world,const TacticalIntel& intel,const Skin& skin,
                        int width,int height,Camera2D camera,Rectangle field,TacticalView& view,const char* mapKey,const Rendering::FogOverlay* fog=nullptr);
}

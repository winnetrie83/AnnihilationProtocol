#pragma once
#include "tactical_intel.hpp"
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
void drawTacticalMap(const Battlefield::World& world,const TacticalIntel& intel,const Skin& skin,
                     Rectangle area,Camera2D camera,Rectangle field,bool large);
bool drawTacticalScreen(const Battlefield::World& world,const TacticalIntel& intel,const Skin& skin,
                        int width,int height,Camera2D camera,Rectangle field);
}

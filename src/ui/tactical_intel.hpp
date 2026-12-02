#pragma once
#include "combat_units.hpp"
#include <algorithm>
#include <cmath>
#include <vector>
namespace UI {
// Presentation-only reconnaissance. Never changes simulation or AI behavior.
class TacticalIntel {
public:
    static constexpr float detectionRange=320.f;
    enum class Visibility : unsigned char { Unknown, Explored, Visible };
    void reset(){width=height=0;team=255;tiles.clear();memory.clear();observers.clear();}
    void update(const Battlefield::MapData& map,const std::vector<Battlefield::CombatUnit>& units,unsigned localTeam){
        using namespace Battlefield;
        if(width!=map.width()||height!=map.height()||team!=localTeam){
            width=map.width();height=map.height();team=localTeam;
            tiles.assign(static_cast<std::size_t>(width*height),Visibility::Unknown);
            memory.resize(tiles.size());
        }
        for(auto& v:tiles)if(v==Visibility::Visible)v=Visibility::Explored;
        observers.clear();
        for(const auto& unit:units){
            if(!unit.alive()||!unit.present()||unit.team!=team||unit.unmanned)continue;
            const auto p=unit.pos;observers.push_back(p);
            const int x0=std::max(0,int(std::floor((p.x-detectionRange)/tile)));
            const int y0=std::max(0,int(std::floor((p.y-detectionRange)/tile)));
            const int x1=std::min(width-1,int(std::floor((p.x+detectionRange)/tile)));
            const int y1=std::min(height-1,int(std::floor((p.y+detectionRange)/tile)));
            for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){
                // Reveal a tile if any part intersects a sensor circle.
                const float dx=p.x-std::clamp(p.x,float(x*tile),float((x+1)*tile));
                const float dy=p.y-std::clamp(p.y,float(y*tile),float((y+1)*tile));
                if(dx*dx+dy*dy<=detectionRange*detectionRange){
                    tiles[y*width+x]=Visibility::Visible;
                    memory[y*width+x]=map.at(x,y);
                }
            }
        }
    }
    Visibility at(int x,int y) const {
        if(x<0||y<0||x>=width||y>=height)return Visibility::Unknown;
        return tiles[y*width+x];
    }
    const Battlefield::Cell& remembered(int x,int y) const { return memory.at(y*width+x); }
    bool sees(AnnihilationProtocol::Vec pos,float range=detectionRange) const {
        for(const auto& p:observers){
            const float dx=p.x-pos.x,dy=p.y-pos.y;
            if(dx*dx+dy*dy<=range*range)return true;
        }
        return false;
    }
    bool detects(const Battlefield::CombatUnit& unit) const {
        if(!unit.present()||!unit.alive())return false;
        if(unit.team==team&&!unit.unmanned)return true;
        const float range=unit.camouflaged&&unit.team!=team?Battlefield::stealthRevealRange:detectionRange;
        return sees(unit.pos,range);
    }
private:
    int width=0,height=0;
    unsigned team=255;
    std::vector<Visibility> tiles;
    std::vector<Battlefield::Cell> memory;
    std::vector<AnnihilationProtocol::Vec> observers;
};
}

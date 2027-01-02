#pragma once
#include "vision.hpp"
#include <algorithm>
#include <cmath>
#include <vector>
#include <cstdint>
#include <unordered_map>
namespace UI {
// Presentation-only reconnaissance. Never changes simulation or AI behavior.
class TacticalIntel {
public:
    // Shared by every player on the same team, independent of controller.
    static constexpr bool isStructure(Battlefield::Object o){return Battlefield::isDefenseTurret(o);}
    static float sensorRange(const Battlefield::CombatUnit& unit,Entities::EntityId) {
        return Battlefield::sightRange(unit);
    }
    bool friendly(const Battlefield::CombatUnit& unit) const {
        return unit.present() && unit.alive() && unit.team==team;
    }
    // Eight mask samples per terrain tile, with a proportional smooth falloff.
    static constexpr int fogSpacing=4;
    static constexpr float fadeFraction=.2f;
    int fogWidth() const { return width*Battlefield::tile/fogSpacing; }
    int fogHeight() const { return height*Battlefield::tile/fogSpacing; }
    const std::vector<std::uint8_t>& fogAlpha() const { return alpha; }
    std::uint64_t fogRevision() const { return revision; }
    static float visibilityStrength(float distance,float range,float fade=0.f) {
        if(fade<=0)fade=range*fadeFraction;
        const float t=std::clamp((range-distance)/fade,0.f,1.f);
        return t*t*(3.f-2.f*t);
    }
    enum class Visibility : unsigned char { Unknown, Explored, Visible };
    enum class FogMode { Normal, ExploredOnly, Disabled };
    FogMode fogMode() const { return mode; }
    bool fullReveal() const { return mode==FogMode::Disabled; }
    void setFogEnabled(bool enabled){mode=enabled?FogMode::Normal:FogMode::Disabled;if(width&&height)refreshFog();}
    void cycleFog() {
        mode=mode==FogMode::Normal?FogMode::ExploredOnly:mode==FogMode::ExploredOnly?FogMode::Disabled:FogMode::Normal;
        if(width&&height)refreshFog();
    }
    const std::unordered_map<Entities::EntityId,Battlefield::CombatUnit>& rememberedWrecks() const { return wrecks; }
    void reset(){mode=FogMode::Normal;wrecks.clear();width=height=0;team=255;tiles.clear();memory.clear();observers.clear();previousObservers.clear();exploration.clear();current.clear();alpha.clear();++revision;}
    void update(const Battlefield::MapData& map,const std::vector<Battlefield::CombatUnit>& units,unsigned localTeam,Entities::EntityId localControlled,float elapsed=0.f){
        using namespace Battlefield;
        const bool fresh=width!=map.width()||height!=map.height()||memory.size()!=std::size_t(map.width()*map.objectRows())||team!=localTeam;
        if(fresh){
            wrecks.clear();
            width=map.width();height=map.height();team=localTeam;
            tiles.assign(static_cast<std::size_t>(width*height),Visibility::Unknown);
            memory.assign(std::size_t(map.width()*map.objectRows()),Cell{});
            const auto n=static_cast<std::size_t>(fogWidth())*fogHeight();
            exploration.assign(n,0);current.assign(n,0);alpha.assign(n,255);
        }
        for(auto& v:tiles)if(v==Visibility::Visible)v=Visibility::Explored;
        previousObservers.swap(observers);
        observers.clear();
        auto reveal=[&](AnnihilationProtocol::Vec p,float range){
            observers.push_back({p,range,range*fadeFraction});
            const int x0=std::max(0,int(std::floor((p.x-range)/tile)));
            const int y0=std::max(0,int(std::floor((p.y-range)/tile)));
            const int x1=std::min(width-1,int(std::floor((p.x+range)/tile)));
            const int y1=std::min(height-1,int(std::floor((p.y+range)/tile)));
            for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){
                // Reveal a tile if any part intersects a sensor circle.
                const float dx=p.x-std::clamp(p.x,float(x*tile),float((x+1)*tile));
                const float dy=p.y-std::clamp(p.y,float(y*tile),float((y+1)*tile));
                if(dx*dx+dy*dy<=range*range){
                    tiles[y*width+x]=Visibility::Visible;
                    for(int layer=0;layer<map.layers();++layer){int sy=y+layer*height;const auto& live=map.at(x,sy);
                    // Terrain is immutable in a match. Refresh obstacle memory only at its
                    // own visible position; otherwise retain the last observed object.
                    auto& saved=memory[sy*width+x];
                    const Cell& anchor=saved.object!=Object::None?saved:live;
                    const float ax=x*tile+anchor.offsetX-p.x, ay=y*tile+anchor.offsetY-p.y;
                    saved.terrain=live.terrain;
                    if(ax*ax+ay*ay<=range*range) saved=live;}
                }
            }
        };
        for(const auto& unit:units)if(friendly(unit))reveal(unit.pos,sensorRange(unit,localControlled));
        // Friendly owned sites remain visible to their team, even when no player is nearby.
        for(int y=0;y<map.objectRows();++y)for(int x=0;x<width;++x){const auto& c=map.at(x,y);if(Battlefield::isStructure(c.object)&&c.team==localTeam)reveal({float(x*tile+c.offsetX),float(map.physicalY(y)*tile+c.offsetY)},Battlefield::structureSight);}
        // Preserve only actually observed wrecks. Debug visibility never writes intel.
        for(auto& entry:wrecks)entry.second.ageWreck(elapsed);
        for(const auto& unit:units) {
            if(!unit.present()||!actuallySees(unit.pos))continue;
            if(unit.alive()){wrecks.erase(unit.id);continue;}
            if(unit.wreckOpacity()>0.f)wrecks.insert_or_assign(unit.id,unit);
            else wrecks.erase(unit.id);
        }
        for(auto it=wrecks.begin();it!=wrecks.end();){
            if(it->second.wreckOpacity()<=0.f)it=wrecks.erase(it);else ++it;
        }
        // Static observers do not require a new GPU texture upload.
        const bool moved=fresh||observers.size()!=previousObservers.size()||
            !std::equal(observers.begin(),observers.end(),previousObservers.begin(),previousObservers.end(),
                        [](const Observer& a,const Observer& b){return a.pos.x==b.pos.x&&a.pos.y==b.pos.y&&a.range==b.range&&a.fade==b.fade;});
        if(moved) refreshFog();
    }
    Visibility at(int x,int y) const {
        if(width<=0||height<=0||x<0||y<0||x>=width||y>=int(memory.size())/width)return Visibility::Unknown;
        return fullReveal()?Visibility::Visible:tiles[(y%height)*width+x];
    }
    const Battlefield::Cell& remembered(int x,int y) const { return memory.at(y*width+x); }
    bool sees(AnnihilationProtocol::Vec pos,float maxRange=10000.f) const {
        return fullReveal()||actuallySees(pos,maxRange);
    }
    bool actuallySees(AnnihilationProtocol::Vec pos,float maxRange=10000.f) const {
        for(const auto& observer:observers){
            const float range=std::min(observer.range,maxRange);
            const float dx=observer.pos.x-pos.x,dy=observer.pos.y-pos.y;
            if(dx*dx+dy*dy<=range*range)return true;
        }
        return false;
    }
    bool detects(const Battlefield::CombatUnit& unit) const {
        if(!unit.present()||!unit.alive())return false;
        if(friendly(unit))return true;
        return unit.camouflaged?sees(unit.pos,Battlefield::stealthRevealRange):sees(unit.pos);
    }
private:
    struct Observer { AnnihilationProtocol::Vec pos; float range,fade; };
    FogMode mode=FogMode::Normal;
    std::unordered_map<Entities::EntityId,Battlefield::CombatUnit> wrecks;
    int width=0,height=0;
    unsigned team=255;
    std::vector<Visibility> tiles;
    std::vector<Battlefield::Cell> memory;
    std::vector<Observer> observers,previousObservers;
    std::vector<std::uint8_t> exploration,current,alpha;
    std::uint64_t revision=0;
    void refreshFog(){
        const int w=fogWidth(),h=fogHeight();
        std::fill(current.begin(),current.end(),0);
        for(const auto& observer:observers){
            const auto p=observer.pos;
            const float range=observer.range;
            const int x0=std::max(0,int(std::floor((p.x-range)/fogSpacing)));
            const int y0=std::max(0,int(std::floor((p.y-range)/fogSpacing)));
            const int x1=std::min(w-1,int(std::floor((p.x+range)/fogSpacing)));
            const int y1=std::min(h-1,int(std::floor((p.y+range)/fogSpacing)));
            for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){
                const float dx=(x+.5f)*fogSpacing-p.x,dy=(y+.5f)*fogSpacing-p.y;
                const float d2=dx*dx+dy*dy;
                if(d2>=range*range)continue;
                const auto strength=static_cast<std::uint8_t>(std::lround(255.f*visibilityStrength(std::sqrt(d2),range,observer.fade)));
                auto& v=current[static_cast<std::size_t>(y)*w+x];v=std::max(v,strength);
            }
        }
        for(std::size_t i=0;i<alpha.size();++i){
            exploration[i]=std::max(exploration[i],current[i]);
            // Unknown = opaque; remembered = 160 alpha; fully visible = transparent.
            const unsigned remembered=mode==FogMode::ExploredOnly?160u:255u-(95u*exploration[i]+127u)/255u;
            alpha[i]=mode==FogMode::Disabled?0:static_cast<std::uint8_t>((remembered*(255u-current[i])+127u)/255u);
        }
        ++revision;
    }
};
}


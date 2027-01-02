#pragma once
#include "world.hpp"
#include "fog_shadows.hpp"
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
    // Sixteen mask samples across each terrain tile.
    static constexpr int fogSpacing=4;
    static constexpr float fadeFraction=.2f;
    int fogWidth() const { return width*Battlefield::tile/fogSpacing; }
    int fogHeight() const { return height*Battlefield::tile/fogSpacing; }
    const std::vector<std::uint8_t>& fogAlpha() const { return alpha; }
    std::uint64_t fogRevision() const { return revision; }
    // Half-open bounds in fog texels. Include the old sight area too so
    // that moving a camera or losing a sensor never leaves a bright trail.
    struct Bounds {
        int left=0,top=0,right=0,bottom=0;
        bool touches(Bounds b)const{
            return left<=b.right&&b.left<=right&&top<=b.bottom&&b.top<=bottom;
        }
    };
    const std::vector<Bounds>& fogChanges()const{return changedBounds;}
    static float visibilityStrength(float distance,float range,float fade=0.f) {
        if(fade<=0)fade=range*fadeFraction;
        const float t=std::clamp((range-distance)/fade,0.f,1.f);
        return t*t*(3.f-2.f*t);
    }
    enum class Visibility : unsigned char { Unknown, Explored, Visible };
    enum class FogMode { Normal, ExploredOnly, Disabled };
    FogMode fogMode() const { return mode; }
    bool fullReveal() const { return mode==FogMode::Disabled; }
    void setFogEnabled(bool enabled){mode=enabled?FogMode::Normal:FogMode::Disabled;if(width&&height)refreshFog(true);}
    void cycleFog() {
        mode=mode==FogMode::Normal?FogMode::ExploredOnly:mode==FogMode::ExploredOnly?FogMode::Disabled:FogMode::Normal;
        if(width&&height)refreshFog(true);
    }
    const std::unordered_map<Entities::EntityId,Battlefield::CombatUnit>& rememberedWrecks() const { return wrecks; }
    void reset(){
        const auto next=revision+1;
        *this=TacticalIntel{};
        revision=next;
    }
    void update(const Battlefield::World& world,float elapsed=0.f){
        const auto& geometry=world.sight();
        const bool changed=!fromWorld||geometry.revision()!=sourceRevision||
                           mapRevision!=world.mapData().sightRevision();
        if(changed){
            sight=geometry;
            fromWorld=true;
            sourceRevision=geometry.revision();
        }
        observe(world.mapData(),world.units(),world.team(),world.sightObservers(world.team()),elapsed,changed);
    }
    // Map-only scenarios and headless tests have no texture mask catalogue.
    void update(const Battlefield::MapData& map,const std::vector<Battlefield::CombatUnit>& units,
                unsigned localTeam,Entities::EntityId localControlled,float elapsed=0.f){
        using namespace Battlefield;
        sight.rebuild(map);
        fromWorld=false;
        std::vector<SightObserver> sensors;
        for(const auto& u:units)if(u.team==localTeam&&u.present()&&u.alive())
            sensors.push_back({u.pos,sensorRange(u,localControlled)});
        for(int y=0;y<map.objectRows();++y)for(int x=0;x<map.width();++x){
            const auto& c=map.at(x,y);
            if(Battlefield::isStructure(c.object)&&c.team==localTeam)
                sensors.push_back({map.position(x,y,c),structureSight,y*map.width()+x});
        }
        observe(map,units,localTeam,std::move(sensors),elapsed,mapRevision!=map.sightRevision()||sourceRevision!=0);
        sourceRevision=0;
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
        return sight.sees(observers,pos,maxRange);
    }
    bool seesSite(AnnihilationProtocol::Vec p,int site) const{
        return fullReveal()||sight.sees(observers,p,10000.f,site);
    }
    // Sample the placed tile in world space. An offset roof can overlap
    // several terrain cells and a doorway may expose only one corner.
    bool visibleArea(AnnihilationProtocol::Vec center,AnnihilationProtocol::Vec half) const{
        if(fullReveal())return true;
        const int x0=std::max(0,int(std::ceil((center.x-half.x)/fogSpacing-.5f)));
        const int y0=std::max(0,int(std::ceil((center.y-half.y)/fogSpacing-.5f)));
        const int x1=std::min(fogWidth(),int(std::ceil((center.x+half.x)/fogSpacing-.5f)));
        const int y1=std::min(fogHeight(),int(std::ceil((center.y+half.y)/fogSpacing-.5f)));
        for(int y=y0;y<y1;++y)for(int x=x0;x<x1;++x)
            if(current[y*fogWidth()+x])return true;
        return false;
    }
    bool detects(const Battlefield::CombatUnit& unit) const {
        if(!unit.present()||!unit.alive())return false;
        if(friendly(unit))return true;
        return unit.camouflaged?sees(unit.pos,Battlefield::stealthRevealRange):sees(unit.pos);
    }
private:
    Battlefield::SightMap sight;
    std::uint64_t mapRevision=0,sourceRevision=0;
    bool fromWorld=false;
    FogShadows shadows;
    FogMode mode=FogMode::Normal;
    std::unordered_map<Entities::EntityId,Battlefield::CombatUnit> wrecks;
    int width=0,height=0;
    unsigned team=255;
    std::vector<Visibility> tiles;
    std::vector<Battlefield::Cell> memory;
    std::vector<Battlefield::SightObserver> observers;
    std::vector<std::uint8_t> exploration,current,alpha;
    std::uint64_t revision=0;
    void observe(const Battlefield::MapData& map,const std::vector<Battlefield::CombatUnit>& units,
                 unsigned localTeam,std::vector<Battlefield::SightObserver> sensors,float elapsed,bool changed){
        using namespace Battlefield;
        const bool fresh=width!=map.width()||height!=map.height()||memory.size()!=std::size_t(map.width()*map.objectRows())||team!=localTeam;
        if(fresh){
            wrecks.clear();
            visibleTiles.clear();
            width=map.width();height=map.height();team=localTeam;
            tiles.assign(static_cast<std::size_t>(width*height),Visibility::Unknown);
            memory.assign(std::size_t(map.width()*map.objectRows()),Cell{});
            const auto n=static_cast<std::size_t>(fogWidth())*fogHeight();
            exploration.assign(n,0);current.assign(n,0);alpha.assign(n,255);
        }
        mapRevision=map.sightRevision();
        const bool moved=sensors.size()!=observers.size()||
            !std::equal(sensors.begin(),sensors.end(),observers.begin(),[](const auto& a,const auto& b){
                return a.pos.x==b.pos.x&&a.pos.y==b.pos.y&&a.range==b.range&&a.site==b.site;
            });
        observers=std::move(sensors);
        if(fresh||moved||changed)refreshFog(fresh);

        // A visible corner of a tile must not expose a crate or a building's
        // live state beyond a wall. Static floor and roof artwork may straddle
        // the sight boundary; the fine mask clips their unseen pixels.
        for(int id:visibleTiles){
            const int x=id%width,py=id/width;
            for(int y=py;y<map.objectRows();y+=height){
                const int index=y*width+x;
                const auto& live=map.at(x,y);
                auto& saved=memory[index];
                saved.terrain=live.terrain;
                if(live.object==Object::None&&saved.object==Object::None)continue;
                if(live.object!=Object::None&&(isTileObject(live.object)||isEntranceMarker(live.object)||
                   sight.sees(observers,map.position(x,y,live),10000.f,index)))saved=live;
                else if(saved.object!=Object::None&&sight.sees(observers,map.position(x,y,saved),10000.f,index))
                    saved.clearObject();
            }
        }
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
    }
    std::vector<int> visibleTiles;
    std::vector<Bounds> activeBounds,changedBounds;
    // Keep distant observers separate. Otherwise two scouts in opposite
    // corners would force a full 2048 x 2048 texture upload on every step.
    static void addArea(std::vector<Bounds>& areas,Bounds b){
        for(std::size_t i=0;i<areas.size();){
            const auto a=areas[i];
            if(!a.touches(b)){++i;continue;}
            b={std::min(a.left,b.left),std::min(a.top,b.top),
               std::max(a.right,b.right),std::max(a.bottom,b.bottom)};
            areas[i]=areas.back();areas.pop_back();
            i=0; // The expanded rectangle may now touch an earlier one.
        }
        areas.push_back(b);
    }
    void refreshFog(bool all=false){
        const int w=fogWidth(),h=fogHeight();
        for(int id:visibleTiles)tiles[id]=Visibility::Explored;
        visibleTiles.clear();
        if(all)changedBounds.assign(1,Bounds{0,0,w,h});
        else changedBounds=activeBounds;
        for(auto area:changedBounds)for(int y=area.top;y<area.bottom;++y)
            std::fill(current.begin()+y*w+area.left,current.begin()+y*w+area.right,0);
        activeBounds.clear();
        for(const auto& observer:observers){
            const auto p=observer.pos;
            const float range=observer.range;
            const int x0=std::max(0,int(std::floor((p.x-range)/fogSpacing)));
            const int y0=std::max(0,int(std::floor((p.y-range)/fogSpacing)));
            const int x1=std::min(w-1,int(std::floor((p.x+range)/fogSpacing)));
            const int y1=std::min(h-1,int(std::floor((p.y+range)/fogSpacing)));
            if(x0>x1||y0>y1)continue;
            addArea(activeBounds,{x0,y0,x1+1,y1+1});
            shadows.build(sight,observer,x0,y0,x1-x0+1,y1-y0+1,fogSpacing);
            for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){
                if(shadows.blocked(x-x0,y-y0))continue;
                const float dx=(x+.5f)*fogSpacing-p.x,dy=(y+.5f)*fogSpacing-p.y;
                const float d2=dx*dx+dy*dy;
                if(d2>=range*range)continue;
                const int id=(y*fogSpacing/Battlefield::tile)*width+x*fogSpacing/Battlefield::tile;
                if(tiles[id]!=Visibility::Visible){tiles[id]=Visibility::Visible;visibleTiles.push_back(id);}
                const auto strength=static_cast<std::uint8_t>(std::lround(255.f*visibilityStrength(std::sqrt(d2),range)));
                auto& v=current[static_cast<std::size_t>(y)*w+x];v=std::max(v,strength);
            }
        }
        if(!all)for(auto area:activeBounds)addArea(changedBounds,area);
        for(auto area:changedBounds)for(int y=area.top;y<area.bottom;++y)for(int x=area.left;x<area.right;++x){
            const int i=y*w+x;
            exploration[i]=std::max(exploration[i],current[i]);
            // Unknown = opaque; remembered = 160 alpha; fully visible = transparent.
            const unsigned remembered=mode==FogMode::ExploredOnly?160u:255u-(95u*exploration[i]+127u)/255u;
            alpha[i]=mode==FogMode::Disabled?0:static_cast<std::uint8_t>((remembered*(255u-current[i])+127u)/255u);
        }
        ++revision;
    }
};
}


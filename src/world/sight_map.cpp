#include "world.hpp"
#include <algorithm>
#include <cmath>
#include <map>

namespace Battlefield {
namespace {
using Block=SightMap::Block;
// The creator uses quarter turns. Group solid texels into horizontal runs
// and join identical runs on consecutive rows, preserving every door gap.
std::vector<Block> solidParts(const Physics::SpriteMask& mask){
    std::vector<Block> parts;
    std::vector<unsigned char> pixels(mask.width*mask.height,0);
    for(const auto& n:mask.nodes)if(n.solid)
        for(int y=n.y;y<n.y+n.h;++y)
            std::fill_n(pixels.begin()+y*mask.width+n.x,n.w,1);
    std::vector<int> last(mask.width,-1);
    for(int y=0;y<mask.height;++y)for(int x=0;x<mask.width;){
        if(!pixels[y*mask.width+x]){++x;continue;}
        const int left=x;
        while(x<mask.width&&pixels[y*mask.width+x])++x;
        int& i=last[left];
        if(i>=0&&parts[i].bottom==y&&parts[i].right==x)parts[i].bottom=y+1.f;
        else{
            i=int(parts.size());
            parts.push_back({float(left),float(y),float(x),float(y+1),-1});
        }
    }
    for(auto& b:parts){
        b.left=b.left/mask.width-.5f;b.right=b.right/mask.width-.5f;
        b.top=b.top/mask.height-.5f;b.bottom=b.bottom/mask.height-.5f;
    }
    return parts;
}
bool intersects(const Block& b,Vec start,Vec end){
    float enter=0.f,leave=1.f;
    auto clip=[&](float origin,float delta,float low,float high){
        if(delta==0.f)return origin>=low&&origin<=high;
        float a=(low-origin)/delta, z=(high-origin)/delta;
        if(a>z)std::swap(a,z);
        enter=std::max(enter,a);
        leave=std::min(leave,z);
        return enter<=leave;
    };
    // A wall's near face is visible. Touching a corner on the way to a
    // target still blocks vision, including at a seam between two barriers.
    return clip(start.x,end.x-start.x,b.left,b.right)&&clip(start.y,end.y-start.y,b.top,b.bottom)
        &&enter<1.f&&leave>0.f;
}
}

void SightMap::add(Block b){
    int id=int(blocks.size());
    blocks.push_back(b);
    for(int y=row(b.top);y<=row(b.bottom);++y)
        for(int x=col(b.left);x<=col(b.right);++x)buckets[y*columns+x].push_back(id);
}
void SightMap::rebuild(const MapData& map,const Physics::MaskCatalog* masks){
    ++version;
    columns=(map.width()*tile+bucketSize-1)/bucketSize;
    rows=(map.height()*tile+bucketSize-1)/bucketSize;
    blocks.clear();
    buckets.assign(columns*rows,{});
    for(auto b:map.barriers())add({float(b.x),float(b.y),float(b.x+b.w),float(b.y+b.h),-1});
    std::map<Object,std::vector<Block>> sprites;
    for(int y=0;y<map.objectRows();++y)for(int x=0;x<map.width();++x){
        const auto& c=map.at(x,y);
        const bool closed=c.overhead()&&!c.seeThrough;
        const bool wall=c.blocks()&&isTileObject(c.object);
        const bool building=isFunctionalStructure(c.object)&&c.buildRemaining<=0.f;
        if(!wall&&!building&&!closed)continue;
        const auto pos=map.position(x,y,c);
        const auto half=c.objectHalfExtents();
        const int site=y*map.width()+x;
        const auto mask=masks?masks->objects.at(int(c.object)).get():nullptr;
        if(!mask||building){
            // Structures have an enclosed footprint. Grates and gaps in their
            // artwork are not windows. A vacant platform casts no shadow.
            add({pos.x-half.x,pos.y-half.y,pos.x+half.x,pos.y+half.y,site});
            continue;
        }
        auto it=sprites.try_emplace(c.object);
        if(it.second)it.first->second=solidParts(*mask);
        for(auto b:it.first->second){
            for(int i=0;i<c.rotation;++i)b={-b.bottom,b.left,-b.top,b.right,site};
            add({pos.x+b.left*2*half.x,pos.y+b.top*2*half.y,
                 pos.x+b.right*2*half.x,pos.y+b.bottom*2*half.y,site});
        }
    }
}
bool SightMap::clear(Vec from,Vec to,int sourceSite,int targetSite) const{
    if(blocks.empty()||(from.x==to.x&&from.y==to.y))return true;
    const int x0=col(std::min(from.x,to.x)),x1=col(std::max(from.x,to.x));
    const int y0=row(std::min(from.y,to.y)),y1=row(std::max(from.y,to.y));
    for(int y=y0;y<=y1;++y)for(int x=x0;x<=x1;++x){
        for(int id:buckets[y*columns+x]){
            const auto& b=blocks[id];
            if(b.site>=0&&(b.site==sourceSite||b.site==targetSite))continue;
            if(intersects(b,from,to))return false;
        }
    }
    return true;
}
bool SightMap::sees(const std::vector<SightObserver>& sensors,Vec pos,float maxRange,int targetSite) const{
    for(const auto& s:sensors){
        const float dx=s.pos.x-pos.x,dy=s.pos.y-pos.y,r=std::min(maxRange,s.range);
        if(dx*dx+dy*dy<=r*r&&clear(s.pos,pos,s.site,targetSite))return true;
    }
    return false;
}
std::vector<int> SightMap::nearby(Vec p,float r) const{
    std::vector<int> result;
    if(blocks.empty())return result;
    const int x0=col(p.x-r),y0=row(p.y-r);
    for(int y=y0;y<=row(p.y+r);++y)for(int x=x0;x<=col(p.x+r);++x){
        for(int id:buckets[y*columns+x]){
            const auto& b=blocks[id];
            // Process a long wall only in the first shared bucket.
            if(x!=std::max(x0,col(b.left))||y!=std::max(y0,row(b.top)))continue;
            if(b.left<=p.x+r&&b.right>=p.x-r&&b.top<=p.y+r&&b.bottom>=p.y-r)result.push_back(id);
        }
    }
    return result;
}
const SightMap& World::sight() const{
    if(sightRevision!=map.sightRevision()){
        sightMap.rebuild(map,spriteMasks);
        sightRevision=map.sightRevision();
    }
    return sightMap;
}
std::vector<SightObserver> World::sightObservers(unsigned team) const{
    std::vector<SightObserver> observers;
    for(const auto& u:units())if(u.present()&&u.alive()&&u.team==team)
        observers.push_back({u.pos,sightRange(u)});
    for(int id:structureCells){
        int x=id%map.width(),y=id/map.width();
        const auto& c=at(x,y);
        if(isStructure(c.object)&&c.team==team)observers.push_back({map.position(x,y,c),structureSight,id});
    }
    return observers;
}
}

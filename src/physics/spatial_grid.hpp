#pragma once
#include "entity_id.hpp"
#include "math.hpp"
#include <algorithm>
#include <vector>
namespace Physics {
// Center buckets; callers expand query bounds by the maximum collider extent.
class SpatialGrid {
public:
    static constexpr int cellSize=128;
    void reset(int width,int height) {
        cols=(width+cellSize-1)/cellSize;
        rows=(height+cellSize-1)/cellSize;
        buckets.assign(cols*rows,{});
    }
    void insert(Entities::EntityId id,AnnihilationProtocol::Vec p) {
        buckets[index(p)].push_back(id);
    }
    void move(Entities::EntityId id,AnnihilationProtocol::Vec from,AnnihilationProtocol::Vec to) {
        auto a=index(from),b=index(to);
        if(a==b)return;
        auto& v=buckets[a];
        v.erase(std::remove(v.begin(),v.end(),id),v.end());
        buckets[b].push_back(id);
    }
    template<class Visitor> void visit(AnnihilationProtocol::Vec p,float range,Visitor visit) const {
        for(int y=coord(p.y-range,rows);y<=coord(p.y+range,rows);++y)for(int x=coord(p.x-range,cols);x<=coord(p.x+range,cols);++x)for(auto id:buckets[y*cols+x])visit(id);
    }
private:
    static int coord(float x,int max){return std::clamp(int(x/cellSize),0,max-1);}
    int index(AnnihilationProtocol::Vec p) const{return coord(p.y,rows)*cols+coord(p.x,cols);}
    int cols=1,rows=1;
    std::vector<std::vector<Entities::EntityId>> buckets{1};
};
}

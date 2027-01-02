#pragma once
#include "vision.hpp"
#include "mask_catalog.hpp"
#include <vector>

namespace Battlefield {
struct SightObserver {
    AnnihilationProtocol::Vec pos;
    float range;
    int site=-1; // A building sensor may look out through its own footprint.
};

// A separate sight query keeps vision independent of damage and movement.
// The fog image and the exact point tests use the same world-space rectangles.
class SightMap {
    using Vec=AnnihilationProtocol::Vec;
public:
    struct Block {float left,top,right,bottom; int site;};
    void rebuild(const MapData& map,const Physics::MaskCatalog* masks=nullptr);
    bool clear(Vec from,Vec to,int sourceSite=-1,int targetSite=-1) const;
    bool sees(const std::vector<SightObserver>& sensors,Vec pos,float maxRange=10000.f,int targetSite=-1) const;
    std::uint64_t revision() const{return version;}
    std::vector<int> nearby(Vec pos,float radius) const;
    const Block& block(int i) const{return blocks[i];}
private:
    static constexpr int bucketSize=256;
    int columns=0,rows=0;
    std::uint64_t version=0;
    std::vector<Block> blocks;
    std::vector<std::vector<int>> buckets;
    int col(float x)const{return std::clamp(int(x/bucketSize),0,columns-1);}
    int row(float y)const{return std::clamp(int(y/bucketSize),0,rows-1);}
    void add(Block b);
};
}

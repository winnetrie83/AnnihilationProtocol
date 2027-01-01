#pragma once
#include "math.hpp"
#include "raylib.h"
#include <algorithm>
#include <cmath>
#include <set>
#include <utility>
#include <vector>

namespace Rendering {
// Opaque roofs need only draw order. A friendly unit can fade a whole roof
// even when the viewer is outside. In that case clip only the covered
// pixels, so a beam can enter a door and emerge at the opposite side.
class EffectCover {
    using Vec=AnnihilationProtocol::Vec;
    using LayerKey=std::pair<int,int>;
    struct Box { int left,top,right,bottom; };
    struct Roof { LayerKey key; Box box; };
    Camera2D camera;
    Box field;
    std::set<LayerKey> inside;
    std::vector<Roof> roofs;
    std::vector<Box> pieces;

    Box bounds(Vec a,Vec b,float pad) const{
        const auto p=GetWorldToScreen2D({std::min(a.x,b.x)-pad,std::min(a.y,b.y)-pad},camera);
        const auto q=GetWorldToScreen2D({std::max(a.x,b.x)+pad,std::max(a.y,b.y)+pad},camera);
        return {int(std::floor(p.x)),int(std::floor(p.y)),int(std::ceil(q.x)),int(std::ceil(q.y))};
    }
    static void clip(Box b){
        BeginScissorMode(b.left,b.top,b.right-b.left,b.bottom-b.top);
    }
    static bool overlaps(Box a,Box b){
        return a.left<b.right&&a.right>b.left&&a.top<b.bottom&&a.bottom>b.top;
    }
    // Split around the common area into at most four non-overlapping strips.
    void subtract(Box roof){
        for(std::size_t n=pieces.size();n>0;--n){
            const auto part=pieces[n-1];
            if(!overlaps(part,roof))continue;
            pieces[n-1]=pieces.back();
            pieces.pop_back();
            const int top=std::max(part.top,roof.top),bottom=std::min(part.bottom,roof.bottom);
            if(part.top<top)pieces.push_back({part.left,part.top,part.right,top});
            if(bottom<part.bottom)pieces.push_back({part.left,bottom,part.right,part.bottom});
            if(part.left<roof.left)pieces.push_back({part.left,top,roof.left,bottom});
            if(roof.right<part.right)pieces.push_back({roof.right,top,part.right,bottom});
        }
    }
public:
    EffectCover(Camera2D view,Rectangle viewport):camera(view),
        field{int(viewport.x),int(viewport.y),int(viewport.x)+int(viewport.width),int(viewport.y)+int(viewport.height)}{}
    void enter(int prefab,int order){if(prefab)inside.emplace(prefab,order);}
    void add(int prefab,int order,Vec center,Vec half){
        roofs.push_back({{prefab,order},bounds({center.x-half.x,center.y-half.y},{center.x+half.x,center.y+half.y},0)});
    }
    void prepare(){
        // The map is visited row by row. Join adjoining tiles so a long
        // beam does not need a separate scissor pass for every roof tile.
        std::size_t count=0;
        for(const auto& roof:roofs){
            if(inside.count(roof.key))continue;
            if(count){
                auto& previous=roofs[count-1].box;
                const auto& next=roof.box;
                if(previous.top==next.top&&previous.bottom==next.bottom&&
                   previous.left<=next.left&&next.left<=previous.right){
                    previous.right=std::max(previous.right,next.right);
                    continue;
                }
            }
            roofs[count++]=roof;
        }
        roofs.resize(count);
    }
    template<class Draw> void draw(Vec from,Vec to,float margin,const Draw& paint){
        if(roofs.empty()){paint();return;}
        const auto extent=bounds(from,to,margin);
        pieces.clear();
        for(const auto& roof:roofs){
            if(!overlaps(extent,roof.box))continue;
            if(pieces.empty()){
                const Box start{std::max(field.left,extent.left),std::max(field.top,extent.top),
                    std::min(field.right,extent.right),std::min(field.bottom,extent.bottom)};
                if(start.left>=start.right||start.top>=start.bottom)return;
                pieces.push_back(start);
            }
            subtract(roof.box);
            if(pieces.empty())return;
        }
        if(pieces.empty()){paint();return;}
        // Raylib scissors do not nest. Restore the field before drawing the next item.
        EndScissorMode();
        for(const auto& piece:pieces){clip(piece);paint();EndScissorMode();}
        clip(field);
    }
};
}

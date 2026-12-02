#pragma once
#include "math.hpp"
#include "sprite_mask.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
namespace Physics {
using AnnihilationProtocol::Vec;
inline Vec sub(Vec a,Vec b){return {a.x-b.x,a.y-b.y};}
inline float dot(Vec a,Vec b){return a.x*b.x+a.y*b.y;}
inline Vec axis(float angle){return AnnihilationProtocol::forward(angle);}
struct Collider {
    Vec center; float radius=0; Vec half{}; float angle=0; bool box=false;
    const SpriteMask* mask=nullptr;
    Vec anchor{},scale{1,1},pivot{.5f,.5f};
    Vec right{1,0},down{0,1};
};
inline Collider circle(Vec p,float r){return {p,r,{},0,false};}
inline Collider rectangle(Vec p,Vec half,float angle=0){
    Collider c{p,0,half,angle,true};c.right=axis(angle+90);auto f=axis(angle);c.down={-f.x,-f.y};return c;
}
inline Vec spritePoint(const Collider& c,Vec pixel){
    float x=(pixel.x-c.mask->width*c.pivot.x)*c.scale.x;
    float y=(pixel.y-c.mask->height*c.pivot.y)*c.scale.y;
    return {c.anchor.x+c.right.x*x+c.down.x*y,c.anchor.y+c.right.y*x+c.down.y*y};
}
inline Collider nodeBox(const Collider& c,int node){
    const auto& n=c.mask->nodes[node];
    Collider result{spritePoint(c,{n.x+n.w*.5f,n.y+n.h*.5f}),0,{n.w*c.scale.x*.5f,n.h*c.scale.y*.5f},c.angle,true};
    result.right=c.right;result.down=c.down;return result;
}
inline Collider spriteCollider(const SpriteMask& mask,Vec anchor,Vec scale,float angle,Vec pivot={.5f,.5f}){
    Collider c=rectangle(anchor,{},angle);c.mask=&mask;c.anchor=anchor;c.scale=scale;c.pivot=pivot;
    if(mask.root>=0){auto bounds=nodeBox(c,mask.root);c.center=bounds.center;c.half=bounds.half;}
    return c;
}
inline float extent(const Collider& c){return c.box?std::hypot(c.half.x,c.half.y):c.radius;}
inline float anchorExtent(const Collider& c){return extent(c)+(c.mask?std::hypot(c.center.x-c.anchor.x,c.center.y-c.anchor.y):0.f);}
inline Vec local(const Collider& c,Vec p) {
    auto d=sub(p,c.center);
    return {dot(d,c.right),dot(d,c.down)};
}
inline float projection(const Collider& c,Vec a) {
    return c.box?std::abs(dot(a,c.right))*c.half.x+std::abs(dot(a,c.down))*c.half.y:c.radius;
}
inline bool primitiveOverlap(const Collider& a,const Collider& b){
    // Contact without penetration is allowed. A tiny tolerance avoids float jitter.
    constexpr float epsilon=.0001f;
    if(!a.box&&!b.box) {
        auto d=sub(a.center,b.center);float r=std::max(0.f,a.radius+b.radius-epsilon);
        return dot(d,d)<r*r;
    }
    if(a.box!=b.box) {
        const auto& r=a.box?a:b;const auto& c=a.box?b:a;auto p=local(r,c.center);
        float x=p.x-std::clamp(p.x,-r.half.x,r.half.x),y=p.y-std::clamp(p.y,-r.half.y,r.half.y);
        float radius=std::max(0.f,c.radius-epsilon);return x*x+y*y<radius*radius;
    }
    auto d=sub(a.center,b.center);
    for(auto v:{a.right,a.down,b.right,b.down})
        if(std::abs(dot(d,v))>=projection(a,v)+projection(b,v)-epsilon)return false;
    return true;
}
inline bool maskOverlap(const Collider& a,int ai,const Collider& b,int bi){
    const Collider aa=ai<0?a:nodeBox(a,ai),bb=bi<0?b:nodeBox(b,bi);
    if(!primitiveOverlap(aa,bb))return false;
    const bool splitA=ai>=0&&!a.mask->nodes[ai].solid,splitB=bi>=0&&!b.mask->nodes[bi].solid;
    if(!splitA&&!splitB)return true;
    if(splitA&&(!splitB||extent(aa)>=extent(bb))){
        for(int child:a.mask->nodes[ai].children)if(child>=0&&maskOverlap(a,child,b,bi))return true;
    }else{
        for(int child:b.mask->nodes[bi].children)if(child>=0&&maskOverlap(a,ai,b,child))return true;
    }
    return false;
}
inline bool overlaps(const Collider& a,const Collider& b){
    if((a.mask&&a.mask->root<0)||(b.mask&&b.mask->root<0))return false;
    if(!primitiveOverlap(a,b))return false;
    return maskOverlap(a,a.mask?a.mask->root:-1,b,b.mask?b.mask->root:-1);
}
// Returns first segment contact in [0,1], or infinity.
inline float primitiveRaycast(Vec from,Vec to,const Collider& c,float padding=0){
    constexpr float miss=std::numeric_limits<float>::infinity();
    if(!c.box) {
        auto p=sub(from,c.center),d=sub(to,from);
        float r=c.radius+padding,A=dot(d,d),B=dot(p,d),C=dot(p,p)-r*r;
        if(C<=0)return 0;
        if(A<=0)return miss;
        float q=B*B-A*C;
        if(q<0)return miss;
        float t=(-B-std::sqrt(q))/A;
        return t>=0&&t<=1?t:miss;
    }
    auto p=local(c,from),q=local(c,to),d=sub(q,p);float lo=0,hi=1;
    for(int i=0;i<2;++i) {
        float x=i?p.y:p.x,v=i?d.y:d.x,h=(i?c.half.y:c.half.x)+padding;
        if(std::abs(v)<1e-6f) {if(std::abs(x)>h)return miss;continue;}
        float a=(-h-x)/v,b=(h-x)/v;if(a>b)std::swap(a,b);
        lo=std::max(lo,a);hi=std::min(hi,b);if(lo>hi)return miss;
    }
    return lo;
}
inline float roundedRaycast(Vec from,Vec to,const Collider& c,float padding){
    if(!c.box||padding<=0)return primitiveRaycast(from,to,c,padding);
    // Swept disk vs rectangle: two extended strips plus four circular corners.
    Collider a=c,b=c;a.half.x+=padding;b.half.y+=padding;
    float best=std::min(primitiveRaycast(from,to,a),primitiveRaycast(from,to,b));
    auto x=c.right,y=c.down;
    for(int i:{-1,1})for(int j:{-1,1}){
        Vec p{c.center.x+i*x.x*c.half.x+j*y.x*c.half.y,c.center.y+i*x.y*c.half.x+j*y.y*c.half.y};
        best=std::min(best,primitiveRaycast(from,to,circle(p,padding)));
    }
    return best;
}
inline float maskRaycast(Vec from,Vec to,const Collider& c,int index,float padding,float best){
    const auto box=nodeBox(c,index);
    const float t=primitiveRaycast(from,to,box,padding);
    if(!std::isfinite(t)||t>=best)return best;
    if(c.mask->nodes[index].solid)return std::min(best,roundedRaycast(from,to,box,padding));
    for(int child:c.mask->nodes[index].children)if(child>=0)best=maskRaycast(from,to,c,child,padding,best);
    return best;
}
inline float raycast(Vec from,Vec to,const Collider& c,float padding=0){
    if(!c.mask)return roundedRaycast(from,to,c,padding);
    const float miss=std::numeric_limits<float>::infinity();
    if(c.mask->root<0)return miss;
    return maskRaycast(from,to,c,c.mask->root,padding,miss);
}
}

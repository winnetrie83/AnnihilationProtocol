#pragma once
#include "math.hpp"
#include <array>
#include <algorithm>
#include <vector>
#include <stdexcept>
namespace Physics {
// CPU alpha mask, built once from the original texture. A compact quadtree skips
// transparent regions and collapses solid rectangles; leaves are exact texels.
class SpriteMask {
public:
    struct Node {
        int x=0,y=0,w=0,h=0;
        std::array<int,4> children{{-1,-1,-1,-1}};
        bool solid=false;
    };
    struct Edge { AnnihilationProtocol::Vec a,b; };
    void build(int w,int h,const std::vector<unsigned char>& alpha) {
        if(w<=0||h<=0||alpha.size()!=std::size_t(w)*h)throw std::invalid_argument("Invalid sprite mask");
        width=w;height=h;nodes.clear();edges.clear();root=-1;
        // Summed-area table: count opaque pixels in any rectangle in O(1).
        std::vector<int> sum(std::size_t(w+1)*(h+1));
        auto opaque=[&](int x,int y){return x>=0&&y>=0&&x<w&&y<h&&alpha[y*w+x]>=128;};
        int x0=w,y0=h,x1=0,y1=0;
        for(int y=0;y<h;++y)for(int x=0;x<w;++x){
            const bool hit=opaque(x,y);const int i=(y+1)*(w+1)+x+1;
            sum[i]=int(hit)+sum[i-1]+sum[i-w-1]-sum[i-w-2];
            if(hit){x0=std::min(x0,x);y0=std::min(y0,y);x1=std::max(x1,x+1);y1=std::max(y1,y+1);}
        }
        if(x0>=x1||y0>=y1)return;
        root=buildNode(x0,y0,x1-x0,y1-y0,sum);
        // Boundary segments for F6, merged along rows/columns.
        for(int y=0;y<=h;++y)for(int x=0;x<w;){
            if(opaque(x,y)==opaque(x,y-1)){++x;continue;}
            int start=x;while(x<w&&opaque(x,y)!=opaque(x,y-1))++x;
            edges.push_back({{float(start),float(y)},{float(x),float(y)}});
        }
        for(int x=0;x<=w;++x)for(int y=0;y<h;){
            if(opaque(x,y)==opaque(x-1,y)){++y;continue;}
            int start=y;while(y<h&&opaque(x,y)!=opaque(x-1,y))++y;
            edges.push_back({{float(x),float(start)},{float(x),float(y)}});
        }
    }
    int width=0,height=0,root=-1;
    std::vector<Node> nodes;
    std::vector<Edge> edges;
private:
    int buildNode(int x,int y,int w,int h,const std::vector<int>& sum){
        if(w<=0||h<=0)return -1;
        const int stride=width+1;
        const int count=sum[(y+h)*stride+x+w]-sum[y*stride+x+w]-sum[(y+h)*stride+x]+sum[y*stride+x];
        if(!count)return -1;
        const int index=int(nodes.size());nodes.push_back({x,y,w,h});
        if(count==w*h){nodes[index].solid=true;return index;}
        const int a=w/2,b=h/2;
        std::array<int,4> child{{buildNode(x,y,a,b,sum),buildNode(x+a,y,w-a,b,sum),
            buildNode(x,y+b,a,h-b,sum),buildNode(x+a,y+b,w-a,h-b,sum)}};
        nodes[index].children=child;
        return index;
    }
};
}

#pragma once
#include "sight_map.hpp"
#include <algorithm>
#include <cmath>
#include <vector>

namespace UI {
// Project each wall onto the fog grid, one horizontal span per row.
// A thin barrier still casts a shadow even if it lies between two samples.
class FogShadows {
    int width=0,height=0;
    float left=0,top=0,spacing=1;
    std::vector<unsigned char> hidden;
    int firstSample(float x)const{
        return int(std::ceil(std::clamp((x-left)/spacing,0.f,float(width))));
    }
    int afterSample(float x)const{
        return int(std::floor(std::clamp((x-left)/spacing,-1.f,float(width-1))))+1;
    }
    void project(const Battlefield::SightMap::Block& b,AnnihilationProtocol::Vec eye){
        const float l=b.left-eye.x,r=b.right-eye.x;
        const int start=firstSample(b.left),end=firstSample(b.right);
        for(int y=0;y<height;++y){
            const float dy=top+y*spacing-eye.y;
            // Clip the rectangle to the space between the eye and this row.
            const float near=std::max(0.f,dy<0?eye.y-b.bottom:b.top-eye.y);
            const float far=std::min(std::abs(dy),dy<0?eye.y-b.top:b.bottom-eye.y);
            if(far<near||(dy!=0&&far==0))continue;
            int x0=0,x1=width;
            if(dy==0){
                if(l>=0)x0=start;
                if(r<=0)x1=end;
            }else{
                const float a=l<0?near:far, z=r>0?near:far;
                if(a>0)x0=firstSample(eye.x+l*std::abs(dy)/a);
                else if(l>0)continue;
                if(z>0)x1=afterSample(eye.x+r*std::abs(dy)/z);
                else if(r<0)continue;
            }
            if(x0>=x1)continue;
            auto row=hidden.begin()+y*width;
            // Show the surface of the first obstacle itself. Never clear a
            // shadow already thrown by a nearer obstacle on the same row.
            if(top+y*spacing>=b.top&&top+y*spacing<b.bottom){
                if(x0<start)std::fill(row+x0,row+std::min(start,x1),1);
                if(x1>end)std::fill(row+std::max(end,x0),row+x1,1);
            }else std::fill(row+x0,row+x1,1);
        }
    }
public:
    void build(const Battlefield::SightMap& sight,const Battlefield::SightObserver& sensor,
               int x,int y,int w,int h,int step){
        width=w;height=h;spacing=float(step);
        left=(x+.5f)*step;top=(y+.5f)*step;
        hidden.assign(w*h,0);
        for(int i:sight.nearby(sensor.pos,sensor.range)){
            const auto& b=sight.block(i);
            if(b.site>=0&&b.site==sensor.site)continue;
            project(b,sensor.pos);
        }
    }
    bool blocked(int x,int y)const{return hidden[y*width+x]!=0;}
};
}

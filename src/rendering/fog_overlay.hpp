#pragma once
#include "raylib.h"
#include "tactical_intel.hpp"
#include <stdexcept>
namespace Rendering {
// Single reusable fog texture for world, minimap and tactical map. CPU mask
// generation is independent of raylib, and the texture is updated only on changes.
class FogOverlay {
public:
    FogOverlay()=default;
    FogOverlay(const FogOverlay&)=delete;
    FogOverlay& operator=(const FogOverlay&)=delete;
    ~FogOverlay(){if(texture.id)UnloadTexture(texture);}
    void sync(const UI::TacticalIntel& intel){
        const int w=intel.fogWidth(),h=intel.fogHeight();
        if(w<=0||h<=0)return;
        if(texture.id&&texture.width==w&&texture.height==h&&revision==intel.fogRevision())return;
        const bool create=!texture.id||texture.width!=w||texture.height!=h;
        // A skipped frame or resized map requires a full resync.
        if(create||revision+1!=intel.fogRevision())upload(intel,{0,0,w,h},create);
        else for(auto area:intel.fogChanges())upload(intel,area,false);
        revision=intel.fogRevision();
    }
    void draw(Rectangle bounds) const {
        if(texture.id)DrawTexturePro(texture,{0,0,float(texture.width),float(texture.height)},bounds,{0,0},0,WHITE);
    }
    unsigned textureCount()const{return texture.id?1u:0u;}
private:
    Texture2D texture{};
    std::vector<Color> pixels;
    std::uint64_t revision=0;
    void upload(const UI::TacticalIntel& intel,UI::TacticalIntel::Bounds area,bool create){
        const int w=intel.fogWidth(),h=intel.fogHeight();
        const int left=std::max(0,area.left-1),top=std::max(0,area.top-1);
        const int right=std::min(w,area.right+1),bottom=std::min(h,area.bottom+1);
        const int stride=right-left;
        pixels.resize(stride*(bottom-top));
        const auto& a=intel.fogAlpha();
        // A 3x3 tent filter softens diagonal shadows for display only.
        // Enemy detection and permanent exploration use unfiltered sight.
        for(int y=top;y<bottom;++y){
            const auto* row=a.data()+y*w;
            const auto* up=y?row-w:row;
            const auto* down=y+1<h?row+w:row;
            auto* out=pixels.data()+(y-top)*stride;
            auto column=[&](int x){return up[x]+2*row[x]+down[x];};
            int prev=column(std::max(0,left-1)),mid=column(left);
            for(int x=left;x<right;++x){
                const int next=column(std::min(w-1,x+1));
                *out++={8,12,15,static_cast<unsigned char>((prev+2*mid+next+8)/16)};
                prev=mid;mid=next;
            }
        }
        if(create){
            if(texture.id)UnloadTexture(texture);
            Image image{pixels.data(),w,h,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
            texture=LoadTextureFromImage(image);
            if(!texture.id)throw std::runtime_error("Could not create fog texture");
            SetTextureFilter(texture,TEXTURE_FILTER_BILINEAR);
            SetTextureWrap(texture,TEXTURE_WRAP_CLAMP);
        }else UpdateTextureRec(texture,{float(left),float(top),float(stride),float(bottom-top)},pixels.data());
    }
};
}

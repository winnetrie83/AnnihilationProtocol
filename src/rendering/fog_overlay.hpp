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
        if(texture.id&&revision==intel.fogRevision())return;
        pixels.resize(intel.fogAlpha().size());
        for(std::size_t i=0;i<pixels.size();++i)pixels[i]={8,12,15,intel.fogAlpha()[i]};
        if(!texture.id||texture.width!=w||texture.height!=h){
            if(texture.id)UnloadTexture(texture);
            Image image{pixels.data(),w,h,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};
            texture=LoadTextureFromImage(image);
            if(!texture.id)throw std::runtime_error("Could not create fog texture");
            SetTextureFilter(texture,TEXTURE_FILTER_BILINEAR);
            SetTextureWrap(texture,TEXTURE_WRAP_CLAMP);
        }else UpdateTexture(texture,pixels.data());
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
};
}

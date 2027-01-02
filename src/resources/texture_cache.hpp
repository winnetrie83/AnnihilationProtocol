#pragma once
#include "raylib.h"
#include <filesystem>
#include <unordered_map>
#include <stdexcept>
namespace Resources {
class TextureCache {
public:
    TextureCache()=default;
    TextureCache(const TextureCache&)=delete;
    TextureCache& operator=(const TextureCache&)=delete;
    // Vereiste 24: 24. at least 2 destructors
    // Elke geladen textuur wordt bij vernietiging van de cache één keer uit het GPU-geheugen vrijgegeven.
    ~TextureCache(){for(const auto& item:loaded)UnloadTexture(item.second);}
    Texture2D load(const std::filesystem::path& path){
        auto key=path.lexically_normal().string();
        auto found=loaded.find(key);
        if(found!=loaded.end())return found->second;
        auto t=LoadTexture(key.c_str());if(!t.id)throw std::runtime_error("Missing asset: "+key);
        SetTextureFilter(t,TEXTURE_FILTER_BILINEAR);SetTextureWrap(t,TEXTURE_WRAP_CLAMP);
        try{loaded.emplace(key,t);}catch(...){UnloadTexture(t);throw;}return t;
    }
    Texture2D derived(const std::string& key,Image image){
        const auto name="derived:"+key;auto found=loaded.find(name);if(found!=loaded.end())return found->second;
        auto t=LoadTextureFromImage(image);if(!t.id)throw std::runtime_error("Cannot create texture: "+key);
        SetTextureFilter(t,TEXTURE_FILTER_POINT);SetTextureWrap(t,TEXTURE_WRAP_CLAMP);
        try{loaded.emplace(name,t);}catch(...){UnloadTexture(t);throw;}return t;
    }
    const std::string& sourcePath(Texture2D texture) const {
        for(const auto& item:loaded)if(item.second.id==texture.id)return item.first;
        throw std::runtime_error("Texture source not in cache");
    }
    unsigned size()const{return unsigned(loaded.size());}
private:std::unordered_map<std::string,Texture2D> loaded;
};
}

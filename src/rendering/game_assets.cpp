#include "game_assets.hpp"
#include "medium_tank.hpp"
#include "heavy_tank.hpp"
#include <stdexcept>
namespace Rendering {
// Vereiste 44: 44. useful string class usage (c++ functionality)
// De bestandsnaam wordt opgebouwd uit het gemeenschappelijke pad en de spritenaam.
Texture2D GameAssets::load(const std::string& name) {
    auto path=(assetRoot/ ("Topdown Tanks Remastered/PNG/Retina/"+name+".png")).string();
    Texture2D texture=LoadTexture(path.c_str());
    if (!texture.id) throw std::runtime_error("Missing asset: "+path);
    SetTextureFilter(texture,TEXTURE_FILTER_BILINEAR);
    SetTextureWrap(texture,TEXTURE_WRAP_CLAMP);
    textures.push_back(texture);
    return texture;
}
GameAssets::GameAssets() {
    assetRoot=std::filesystem::path(GetApplicationDirectory())/"assets";
    if (!std::filesystem::exists(assetRoot)) assetRoot=ANNIHILATION_PROTOCOL_ASSETS;
    textures.reserve(terrain.size()+objects.size()+3*Vehicles::teamColorNames.size()+1+explosionFrames.size());
    try {
        for (std::size_t i=0; i<terrain.size(); ++i) terrain[i]=load(std::string("tiles/")+Battlefield::terrainCatalog[i].sprite);
        for (std::size_t i=1; i<objects.size(); ++i) objects[i]=load(std::string("map_objects/")+Battlefield::objectCatalog[i].sprite);
        for (std::size_t i=0; i<Vehicles::teamColorNames.size(); ++i) {
            const std::string color=Vehicles::teamColorNames[i];
            const std::string folder="colors/"+color+"/";
            const std::string suffix=color+"_outline";
            bodies[0][i]=load(folder+"medium_"+suffix);
            bodies[1][i]=load(folder+"heavy_"+suffix);
            barrels[i]=load(folder+"barrel1_"+suffix);
            SetTextureFilter(bodies[0][i],TEXTURE_FILTER_POINT);
            SetTextureFilter(bodies[1][i],TEXTURE_FILTER_POINT);
            SetTextureFilter(barrels[i],TEXTURE_FILTER_POINT);
        }
        bullet=load("colors/blue/bulletBlue1_outline");
        for (std::size_t i=0; i<explosionFrames.size(); ++i)
            explosionFrames[i]=load("neutral/explosion"+std::to_string(i+1));
    } catch (...) {
        for (auto texture : textures) UnloadTexture(texture);
        throw;
    }
}
// Vereiste 24: 24. at least 2 destructors
// Geeft alle geladen GPU-texturen vrij voordat het venster sluit.
GameAssets::~GameAssets() {
    for (auto texture : textures) UnloadTexture(texture);
}
}

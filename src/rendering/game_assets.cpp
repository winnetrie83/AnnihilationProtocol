#include "game_assets.hpp"
#include "medium_tank.hpp"
#include "heavy_tank.hpp"
#include <stdexcept>
namespace Rendering {
// Vereiste 44: 44. useful string class usage (c++ functionality)
// De bestandsnaam wordt opgebouwd uit het gemeenschappelijke pad en de spritenaam.
Texture2D GameAssets::load(const std::string& name) {
    return loadAsset("Topdown Tanks Remastered/PNG/Retina/"+name+".png");
}
Texture2D GameAssets::loadAsset(const std::string& relativePath) {
    auto path=(assetRoot/relativePath).string();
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
        for (std::size_t i=1; i<std::size_t(Battlefield::Object::LightTank); ++i) objects[i]=load(std::string("map_objects/")+Battlefield::objectCatalog[i].sprite);
        for (std::size_t i=0; i<Vehicles::teamColorNames.size(); ++i) {
            const std::string color=Vehicles::teamColorNames[i];
            const std::string folder="colors/"+color+"/";
            const std::string suffix=color+"_outline";
            bodies[0][i]=load(folder+"medium_"+suffix);
            bodies[1][i]=load(folder+"heavy_"+suffix);
            barrels[i]=load(folder+"barrel1_"+suffix);
            bodies[2][i]=bodies[0][i];
            bodies[3][i]=load(folder+"tankBody_huge_outline");
            lightBarrels[i]=load(folder+"barrel2_"+suffix);
            mammothBarrels[i]=load(folder+"specialBarrel5_outline");
            auto colored=[&](std::string name) {
                const auto marker=name.find("{color}");
                if (marker!=std::string::npos) name.replace(marker,7,color);
                return load(folder+name);
            };
            for (std::size_t u=0;u<Battlefield::unitSpecs.size();++u) {
                const auto& spec=Battlefield::unitSpecs[u];
                // The metal sentry stand is neutral and already loaded as a map object.
                unitBodies[u][i]=u==std::size_t(Battlefield::unitIndex(Battlefield::Object::SentryGun))
                    ? objects[std::size_t(Battlefield::Object::MetalBarricade)] : colored(spec.sprite);
                if (*spec.weapon) unitWeapons[u][i]=colored(spec.weapon);
            }
            SetTextureFilter(bodies[0][i],TEXTURE_FILTER_POINT);
            SetTextureFilter(bodies[1][i],TEXTURE_FILTER_POINT);
            SetTextureFilter(barrels[i],TEXTURE_FILTER_POINT);
        }
        // Existing Kenney sprites, one for each projectile category.
        using Weapons::ProjectileType;
        auto projectile=[&](ProjectileType type, Texture2D texture) {
            projectileTextures[static_cast<std::size_t>(type)]=texture;
        };
        projectile(ProjectileType::Pistol,load("colors/dark/bulletDark1_outline"));
        projectile(ProjectileType::ShotgunPellet,loadAsset("Tower Defense/PNG/Retina/towerDefense_tile275.png"));
        projectile(ProjectileType::Rifle,load("colors/dark/bulletDark3_outline"));
        projectile(ProjectileType::Gatling,load("neutral/shotThin"));
        projectile(ProjectileType::CannonShell,load("colors/dark/bulletDark2_outline"));
        projectile(ProjectileType::TurretRocket,loadAsset("Tower Defense/PNG/Retina/towerDefense_tile252.png"));
        projectile(ProjectileType::BazookaRocket,loadAsset("Tower Defense/PNG/Retina/towerDefense_tile251.png"));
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

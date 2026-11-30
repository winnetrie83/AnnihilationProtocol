#include "game_assets.hpp"
#include "medium_tank.hpp"
#include "heavy_tank.hpp"
#include <stdexcept>
#include <algorithm>
namespace Rendering {
Texture2D GameAssets::load(const std::string& name) {
    return loadAsset("Topdown Tanks Remastered/PNG/Retina/"+name+".png");
}
Texture2D GameAssets::loadAsset(const std::string& relativePath) {
    return loadAssetAny({relativePath});
}
Texture2D GameAssets::loadAssetAny(const std::vector<std::string>& relativePaths) {
    for (const auto& relativePath : relativePaths) {
        auto full=assetRoot/relativePath;
        if (!std::filesystem::exists(full)) continue;
        Texture2D texture=LoadTexture(full.string().c_str());
        if (!texture.id) continue;
        SetTextureFilter(texture,TEXTURE_FILTER_BILINEAR);
        SetTextureWrap(texture,TEXTURE_WRAP_CLAMP);
        textures.push_back(texture);
        return texture;
    }
    throw std::runtime_error("Missing asset: "+relativePaths.front());
}
Texture2D GameAssets::loadColoredAsset(const std::string& color,const std::string& name) {
    // A team-colored sprite must exist in the requested team folder.
    return load("colors/"+color+"/"+name);
}
GameAssets::GameAssets() {
    assetRoot=std::filesystem::path(GetApplicationDirectory())/"assets";
    if (!std::filesystem::exists(assetRoot)) assetRoot=ANNIHILATION_PROTOCOL_ASSETS;
    textures.reserve(terrain.size()+objects.size()+6*Vehicles::teamColorNames.size()+1+explosionFrames.size());
    try {
        for (std::size_t i=0; i<terrain.size(); ++i) terrain[i]=load(std::string("tiles/")+Battlefield::terrainCatalog[i].sprite);
        for (std::size_t i=1; i<std::size_t(Battlefield::Object::LightTank); ++i) objects[i]=load(std::string("map_objects/")+Battlefield::objectCatalog[i].sprite);
        for (std::size_t i=0; i<Vehicles::teamColorNames.size(); ++i) {
            const std::string color=Vehicles::teamColorNames[i];
            tankTurretBases[i]=loadColoredAsset(color,"towerDefense_tile181");
            mammothSecondaryBarrels[i]=loadColoredAsset(color,"specialBarrel7_outline");
            auto colored=[&](std::string name) {
                const auto marker=name.find("{color}");
                if (marker!=std::string::npos) name.replace(marker,7,color);
                return loadColoredAsset(color,name);
            };
            for (std::size_t u=0;u<Battlefield::unitSpecs.size();++u) {
                const auto& spec=Battlefield::unitSpecs[u];
                unitBodies[u][i]=u==std::size_t(Battlefield::unitIndex(Battlefield::Object::SentryGun))
                    ? objects[std::size_t(Battlefield::Object::MetalBarricade)] : colored(spec.sprite);
                if (*spec.weapon) unitWeapons[u][i]=colored(spec.weapon);
            }
            SetTextureFilter(tankTurretBases[i],TEXTURE_FILTER_POINT);
            SetTextureFilter(mammothSecondaryBarrels[i],TEXTURE_FILTER_POINT);
            for (std::size_t u=0;u<Battlefield::unitSpecs.size();++u) {
                SetTextureFilter(unitBodies[u][i],TEXTURE_FILTER_POINT);
                if (unitWeapons[u][i].id) SetTextureFilter(unitWeapons[u][i],TEXTURE_FILTER_POINT);
            }
        }
        using Weapons::ProjectileType;
        auto projectile=[&](ProjectileType type, Texture2D texture) {
            projectileTextures[static_cast<std::size_t>(type)]=texture;
        };
        projectile(ProjectileType::Pistol,load("colors/dark/bulletDark1_outline"));
        projectile(ProjectileType::ShotgunPellet,loadAsset("Tower Defense/PNG/Retina/towerDefense_tile275.png"));
        projectile(ProjectileType::Rifle,load("colors/dark/bulletDark3_outline"));
        projectile(ProjectileType::Mag,projectileTextures[static_cast<std::size_t>(ProjectileType::Rifle)]);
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
GameAssets::~GameAssets() {
    for (auto texture : textures) UnloadTexture(texture);
}
}

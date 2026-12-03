#pragma once
#include "raylib.h"
#include "texture_cache.hpp"
#include "map_catalog.hpp"
#include "combat_units.hpp"
#include "team_color.hpp"
#include "mask_catalog.hpp"
#include "resource_stockpile.hpp"
#include <array>
#include <filesystem>
#include <string>
#include <vector>
namespace Rendering {
class GameAssets {
public:
    GameAssets();
    ~GameAssets();
    GameAssets(const GameAssets&) = delete;
    GameAssets& operator=(const GameAssets&) = delete;
    std::array<Texture2D,Battlefield::terrainCatalog.size()> terrain{};
    std::array<Texture2D,Battlefield::objectCatalog.size()> objects{};
    struct BuildingTextures {
        std::array<std::array<Texture2D,4>,14> states{};
        std::array<Texture2D,9> gates{};
        std::array<std::array<Texture2D,8>,14> dish{};
    };
    std::array<BuildingTextures,8> buildings{};
    std::array<Texture2D,12> fans{};
    Texture2D constructionPad{};
    std::array<Texture2D,Vehicles::teamColorNames.size()> tankTurretBases{}, mammothSecondaryBarrels{};
    std::array<std::array<Texture2D,Vehicles::teamColorNames.size()>,Battlefield::unitSpecs.size()> unitBodies{}, unitWeapons{};
    std::array<Texture2D,static_cast<std::size_t>(Weapons::ProjectileType::Count)> projectileTextures{};
    std::array<Texture2D,5> explosionFrames{};
    std::array<Texture2D,Economy::resourceCount> resourceIcons{};
    std::array<Texture2D,3> trackTextures{}; // small, large, double; paired ground marks
    std::array<Texture2D,8> crosshairs{}; // projectile order
    Texture2D muzzleSmall{},muzzleHeavy{},spark{},flame{},dust{},casing{},burst{};
    std::array<Texture2D,5> smokeFrames{},steamFrames{};
    Texture2D abilityIcon{},infoIcon{},healthIcon{},readyIcon{},warningIcon{},targetIcon{},stealthIcon{},driveIcon{};
    Physics::MaskCatalog masks;
    unsigned textureCount() const { return cache.size(); }
    const std::filesystem::path& root() const { return assetRoot; }
private:
    std::filesystem::path assetRoot;
    Resources::TextureCache cache;
    Texture2D load(const std::string& name);
    Texture2D loadAsset(const std::string& relativePath);
    Texture2D loadAssetAny(const std::vector<std::string>& relativePaths);
    Texture2D loadColoredAsset(const std::string& color,const std::string& name);
};
}

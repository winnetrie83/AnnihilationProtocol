#pragma once
#include "raylib.h"
#include "texture_cache.hpp"
#include "map_catalog.hpp"
#include "combat_units.hpp"
#include "team_color.hpp"
#include "mask_catalog.hpp"
#include "resource_stockpile.hpp"
#include <array>
#include <functional>
#include <filesystem>
#include <string>
#include <vector>
namespace Rendering {
class GameAssets {
public:
    using Progress=std::function<void(float,const char*)>;
    explicit GameAssets(Progress progress={});
    ~GameAssets();
    GameAssets(const GameAssets&) = delete;
    GameAssets& operator=(const GameAssets&) = delete;
    std::array<Texture2D,Battlefield::terrainCatalog.size()> terrain{};
    std::array<Texture2D,Battlefield::objectCatalog.size()> objects{};
    std::array<std::array<Texture2D,Vehicles::teamColorNames.size()>,8> structurePlatforms{}, structures{};
    std::array<Texture2D,8> neutralPlatforms{};
    std::array<Texture2D,Vehicles::teamColorNames.size()> radarAntennae{};
    std::array<Texture2D,Vehicles::teamColorNames.size()> tankTurretBases{}, mammothSecondaryBarrels{};
    std::array<std::array<Texture2D,Vehicles::teamColorNames.size()>,Battlefield::unitSpecs.size()> unitBodies{}, unitWeapons{};
    std::array<Texture2D,static_cast<std::size_t>(Weapons::ProjectileType::Count)> projectileTextures{};
    std::array<Texture2D,5> explosionFrames{};
    std::array<Texture2D,Economy::resourceCount> resourceIcons{};
    std::array<Texture2D,3> trackTextures{}; // small, large, double; paired ground marks
    std::array<Texture2D,static_cast<std::size_t>(Weapons::ProjectileType::Count)> crosshairs{}; // projectile order
    Texture2D muzzleSmall{},muzzleHeavy{},spark{},flame{},flameAlt{},dust{},casing{},burst{};
    std::array<Texture2D,5> smokeFrames{};
    Texture2D abilityIcon{},infoIcon{},healthIcon{},readyIcon{},warningIcon{},targetIcon{},stealthIcon{},driveIcon{};
    Physics::MaskCatalog masks;
    unsigned textureCount() const { return cache.size(); }
    const std::filesystem::path& root() const { return assetRoot; }
    Texture2D objectTexture(Battlefield::Object object,std::uint8_t team=0) const;
    Texture2D overlayTexture(Battlefield::Object object,std::uint8_t team=0) const;
    Texture2D unitBody(Battlefield::Object object,std::uint8_t team) const;
    Texture2D unitWeapon(Battlefield::Object object,std::uint8_t team) const;
    Texture2D tankBase(std::uint8_t team) const;
    Texture2D secondaryBarrel(std::uint8_t team) const;
private:
    std::filesystem::path assetRoot;
    Resources::TextureCache cache;
    std::array<Texture2D,Battlefield::unitSpecs.size()> neutralBodies{},neutralWeapons{};
    std::array<Texture2D,8> neutralStructures{};
    Texture2D neutralAntenna{},neutralTankBase{},neutralSecondary{};
    std::array<std::array<Texture2D,15>,3> defensePlatforms{};
    Texture2D deriveTexture(Texture2D source,const std::string& key,bool platform=false,int color=14);
    Texture2D load(const std::string& name);
    Texture2D loadAsset(const std::string& relativePath);
    Texture2D loadAssetAny(const std::vector<std::string>& relativePaths);
    Texture2D loadColoredAsset(const std::string& color,const std::string& name);
};
}


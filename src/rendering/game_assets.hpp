// Vereiste 13: 13. correct protections (for header files)
// Voorkomt dat dit headerbestand meermaals wordt verwerkt.
#pragma once
#include "raylib.h"
#include "map_catalog.hpp"
#include "combat_units.hpp"
#include "team_color.hpp"
#include <array>
#include <filesystem>
#include <string>
#include <vector>
namespace Rendering {
// Owns the loaded textures until the game closes.
class GameAssets {
public:
    // Vereiste 21: 21. at least 2 default constructors
    // Laadt de standaardtextures zonder dat de aanroeper paden moet kiezen.
    GameAssets();
    ~GameAssets();
    GameAssets(const GameAssets&) = delete;
    GameAssets& operator=(const GameAssets&) = delete;
    std::array<Texture2D,Battlefield::terrainCatalog.size()> terrain{};
    std::array<Texture2D,Battlefield::objectCatalog.size()> objects{};
    std::array<std::array<Texture2D, Vehicles::teamColorNames.size()>,4> bodies{};
    std::array<Texture2D, Vehicles::teamColorNames.size()> barrels{};
    std::array<std::array<Texture2D,Vehicles::teamColorNames.size()>,Battlefield::unitSpecs.size()> unitBodies{}, unitWeapons{};
    std::array<Texture2D,Vehicles::teamColorNames.size()> mammothBarrels{}, lightBarrels{};
    std::array<Texture2D,static_cast<std::size_t>(Weapons::ProjectileType::Count)> projectileTextures{};
    std::array<Texture2D,5> explosionFrames{};
    const std::filesystem::path& root() const { return assetRoot; }
private:
    std::filesystem::path assetRoot;
    std::vector<Texture2D> textures;
    Texture2D load(const std::string& name);
    Texture2D loadAsset(const std::string& relativePath);
};
}

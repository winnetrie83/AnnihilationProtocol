// Vereiste 13: 13. correct protections (for header files)
// Deze header mag via meerdere includes binnenkomen. De compiler verwerkt de declaraties eenmaal per vertaaleenheid.
#pragma once
#include "map_data.hpp"
#include <cstdlib>
#include <string>
namespace Battlefield {
enum class AssetCategory { All, Nature, Roads, Floors, Walls, Roofs, Furniture, Crates, Industrial, Decorations, Loot, Units, Bases, Other, Favorites, Recent, Entrances };
inline constexpr const char* assetCategoryNames[]={"All assets","Nature","Roads & markings","Floors & ground","Walls & doors","Roofs","Furniture & interior","Crates & containers","Industrial & barriers","Decorations & debris","Loot crates","Units","Bases & turrets","Other","Favorites","Recently used","Entrances"};
inline constexpr int assetCategoryCount=int(AssetCategory::Entrances)+1;
// The repository's original tilesheet is numbered from left to right, 27 columns.
// Classification changes display only, never persisted catalogue IDs.
inline AssetCategory shooterCategory(int n){
    using C=AssetCategory;
    auto in=[&](int a,int b){return n>=a&&n<=b;};
    // These are plain grey floor tiles, not walls.
    if(n==169||n==178||n==340)return C::Floors;
    if(in(1,6)||in(17,20)||n==134||in(181,186)||in(208,213)||in(235,240))return C::Nature;
    if(in(28,41)||in(55,68)||in(82,95))return C::Roads;
    if(in(7,16)||in(42,47)||in(69,74)||in(96,101)||in(271,279)||in(298,306)||in(325,333)||in(352,360)||in(379,387)||in(406,413))return C::Floors;
    if(in(109,127)||in(136,153)||in(163,180)||in(190,207)||in(217,234)||in(244,261)||in(280,288)||in(307,315)||in(334,342)||in(361,369)||in(388,396)||in(414,423)||in(433,446)||in(460,473)||in(487,500)||in(514,527))return C::Walls;
    if(in(21,26)||in(48,53)||in(75,80)||in(102,107)||in(294,297)||in(321,324)||in(343,351)||in(370,378)||in(397,405)||in(424,432)||in(447,457)||in(474,484)||in(501,511)||in(528,538)||n==243||n==270)return C::Furniture;
    if(in(129,130)||in(156,157)||n==131||n==158||in(316,319))return C::Crates;
    if(in(187,188)||n==161||n==269)return C::Industrial;
    if(in(132,133)||in(159,160)||in(214,215)||in(241,242)||in(262,268)||in(289,293)||n==320)return C::Decorations;
    return C::Other;
}
inline AssetCategory terrainCategory(int id){
    if(id>=roofTerrainStart)return AssetCategory::Roofs;
    if(id>=shooterTerrainStart)return shooterCategory(std::atoi(terrainCatalog.at(id).sprite+5));
    return id==0||id==4||id==5||id==6||(id>=31&&id<=34)?AssetCategory::Nature:AssetCategory::Roads;
}
inline bool overlayTile(int id){
    const auto category=terrainCategory(id);
    return category==AssetCategory::Walls||category==AssetCategory::Roofs;
}
inline AssetCategory objectCategory(int id){
    using C=AssetCategory;
    const auto o=Object(id);
    if(isStructure(o)||isDefenseTurret(o))return C::Bases;
    if(isCombatUnit(o))return C::Units;
    if(isEntranceMarker(o))return C::Entrances;
    if(id>=roofObjectStart&&id<roofObjectStart+roofTileCount)return C::Roofs;
    if(id>=baseTileObjectStart)return terrainCategory(id-baseTileObjectStart);
    if(id>=shooterObjectStart)return terrainCategory(id-shooterObjectStart+shooterTerrainStart);
    if(isLootCrate(o))return C::Loot;
    if(id>=10&&id<=13)return C::Crates;
    if(id==2||id==5||id==6||id==7||id==20||id==21||id==25||id==26)return C::Nature;
    if(id==1||id==3||id==4||(id>=14&&id<=17)||(id>=22&&id<=24))return C::Industrial;
    return C::Decorations;
}
inline std::string assetDisplayName(int tab,int id){
    const auto& entry=tab==0?terrainCatalog.at(id):objectCatalog.at(id);
    const std::string name=entry.name;
    if(tab==1&&isLootCrate(Object(id)))return name+" (loot)";
    if(name.rfind("Shooter ",0)==0)return std::string(assetCategoryNames[int(tab==0?terrainCategory(id):objectCategory(id))])+" "+name.substr(8);
    return name;
}
}


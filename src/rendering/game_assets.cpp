#include "game_assets.hpp"
#include "medium_tank.hpp"
#include "heavy_tank.hpp"
#include <stdexcept>
#include <algorithm>
#include <unordered_map>
#include <memory>
namespace Rendering {
// Vereiste 44: 44. useful string class usage (c++ functionality)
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
        return cache.load(full);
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
    {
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
        const char* buildingNames[]={"vehicle_plant","android_barracks","radar_station","command_center","power_plant","helipad","repair_facility","hospital"};
        const char* states[]={"base.png","lightly_damaged.png","heavily_damaged.png","destroyed.png"};
        auto frameName=[](int i){return (i<10?std::string("0"):std::string())+std::to_string(i)+".png";};
        for(int b=0;b<8;++b){
            std::string root=std::string("Buildings/")+buildingNames[b]+"/";
            for(int t=0;t<14;++t){
                std::string variant=t?std::to_string(t)+"/":"";
                for(int s=0;s<4;++s){auto& texture=buildings[b].states[t][s];texture=loadAsset(root+variant+states[s]);SetTextureFilter(texture,TEXTURE_FILTER_BILINEAR);}
                if(b==2)for(int f=0;f<8;++f){auto& texture=buildings[b].dish[t][f];texture=loadAsset(root+"dish/"+variant+frameName(f));SetTextureFilter(texture,TEXTURE_FILTER_BILINEAR);}
            }
            if(b<3)for(int f=0;f<9;++f)buildings[b].gates[f]=loadAsset(root+"gate/"+frameName(f));
            objects[int(Battlefield::Object::VehiclePlant)+b]=buildings[b].states[0][0];
        }
        constructionPad=loadAsset("Buildings/construction_pad.png");
        objects[int(Battlefield::Object::ResourceNode)]=loadAsset("Buildings/resource_node.png");
        for(int f=0;f<12;++f)fans[f]=loadAsset("Buildings/fan/"+frameName(f));
        // Decode original PNG alpha once on the CPU. No GPU readback or per-tick image decoding.
        std::unordered_map<unsigned,std::shared_ptr<const Physics::SpriteMask>> maskCache;
        auto makeMask=[&](Texture2D texture)->std::shared_ptr<const Physics::SpriteMask>{
            auto found=maskCache.find(texture.id);if(found!=maskCache.end())return found->second;
            Image image=LoadImage(cache.sourcePath(texture).c_str());
            if(!image.data)throw std::runtime_error("Cannot read sprite alpha");
            if(image.width!=texture.width||image.height!=texture.height){UnloadImage(image);throw std::runtime_error("Sprite mask dimensions differ from texture");}
            Color* pixels=LoadImageColors(image);
            if(!pixels){UnloadImage(image);throw std::runtime_error("Cannot read sprite colors");}
            std::shared_ptr<Physics::SpriteMask> mask;
            try {
                mask=std::make_shared<Physics::SpriteMask>();
                std::vector<unsigned char> alpha(std::size_t(image.width)*image.height);
                for(std::size_t i=0;i<alpha.size();++i)alpha[i]=pixels[i].a;
                mask->build(image.width,image.height,alpha);
            }catch(...){UnloadImageColors(pixels);UnloadImage(image);throw;}
            UnloadImageColors(pixels);UnloadImage(image);
            maskCache.emplace(texture.id,mask);return mask;
        };
        for(std::size_t i=1;i<std::size_t(Battlefield::Object::LightTank);++i)masks.objects[i]=makeMask(objects[i]);
        // A door animation never changes the collision footprint of a building.
        for(int b=0;b<8;++b){
            const auto id=int(Battlefield::Object::VehiclePlant)+b;
            masks.objects[id]=makeMask(objects[id]);
        }
        for(std::size_t u=0;u<unitBodies.size();++u)for(std::size_t t=0;t<Vehicles::teamColorNames.size();++t)
            masks.units[u][t]=makeMask(unitBodies[u][t]);
        // Original CC0 assets selected from the supplied project asset library.
        resourceIcons[0]=loadAsset("Generic Items/PNG/Colored/genericItem_color_159.png");
        resourceIcons[1]=loadAsset("Generic Items/PNG/Colored/genericItem_color_059.png");
        resourceIcons[2]=loadAsset("Generic Items/PNG/Colored/genericItem_color_075.png");
        resourceIcons[3]=objects[std::size_t(Battlefield::Object::RedBarrel)];
        trackTextures={load("neutral/tracksSmall"),load("neutral/tracksLarge"),load("neutral/tracksDouble")};
        const char* crosshairNames[]={"020","089","022","025","009","047","055","031"};
        for(std::size_t i=0;i<crosshairs.size();++i)
            crosshairs[i]=loadAsset(std::string("Crosshair Pack/PNG/Light/crosshair-")+crosshairNames[i]+".png");
        auto particle=[&](const char* name){return loadAsset(std::string("Particle Pack/PNG (Transparent)/")+name+".png");};
        muzzleSmall=particle("muzzle_01");muzzleHeavy=particle("muzzle_03");spark=particle("spark_03");
        flame=particle("fire_01");dust=particle("dirt_01");casing=particle("trace_01");burst=particle("star_04");
        for(std::size_t i=0;i<smokeFrames.size();++i){
            const int frame=int(i)*5;
            smokeFrames[i]=loadAsset(std::string("Smoke Particles/PNG/Black smoke/blackSmoke")+(frame<10?"0":"")+std::to_string(frame)+".png");
            steamFrames[i]=loadAsset(std::string("Buildings/steam/blackSmoke")+(frame<10?"0":"")+std::to_string(frame)+".png");
        }
        abilityIcon=loadAsset("Game Icons/PNG/White/1x/wrench.png");
        infoIcon=loadAsset("Game Icons/PNG/White/1x/information.png");
        healthIcon=loadAsset("Generic Items/PNG/Colored/genericItem_color_102.png");
        readyIcon=loadAsset("Game Icons/PNG/White/1x/checkmark.png");
        warningIcon=loadAsset("Game Icons/PNG/White/1x/warning.png");
        targetIcon=loadAsset("Game Icons/PNG/White/1x/target.png");
        stealthIcon=loadAsset("Game Icons/PNG/White/1x/signal1.png");
        driveIcon=loadAsset("Game Icons Expansion/PNG/White/1x/car.png");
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
    }
}
GameAssets::~GameAssets() = default;
}

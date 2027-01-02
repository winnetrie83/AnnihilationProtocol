#include "game_assets.hpp"
#include "asset_categories.hpp"
#include "medium_tank.hpp"
#include "heavy_tank.hpp"
#include <stdexcept>
#include <algorithm>
#include <unordered_map>
#include <memory>
namespace Rendering {
namespace {
int structureIndex(Battlefield::Object object){
    switch(Battlefield::baseStructure(object)){
    case Battlefield::Object::RadarStation: return 0;
    case Battlefield::Object::OilRefinery: return 1;
    case Battlefield::Object::VehicleRepairCenter: return 2;
    case Battlefield::Object::Hospital: return 3;
    case Battlefield::Object::ElectronicsPlant: return 4;
    case Battlefield::Object::MetalProcessingPlant: return 5;
    case Battlefield::Object::MainBuilding: return 6;
    case Battlefield::Object::EnergyPlant: return 7;
    default: return -1;
    }
}
}
// Vereiste 44: 44. useful string class usage (c++ functionality)
// De gedeelde mapnaam en extensie worden rond de assetnaam gezet. De aanroeper hoeft alleen de naam van de sprite te kennen.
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
Texture2D GameAssets::deriveTexture(Texture2D source,const std::string& key,bool platform,int color){
    if(!source.id)return {};
    Image original=LoadImage(cache.sourcePath(source).c_str());
    if(!original.data)throw std::runtime_error("Cannot decode source for "+key);
    Color* raw=LoadImageColors(original);
    if(!raw){UnloadImage(original);throw std::runtime_error("Cannot read pixels for "+key);}
    const int w=original.width,h=original.height;
    std::vector<Color> pixels(raw,raw+std::size_t(w)*h);
    UnloadImageColors(raw);UnloadImage(original);
    const Color colors[]={{54,146,255,255},{232,71,71,255},{62,190,102,255},{88,98,110,255},{201,178,126,255},{245,140,58,255},{235,213,83,255},{166,100,218,255},{71,197,219,255},{232,125,194,255},{235,235,235,255},{126,151,65,255},{151,102,68,255},{48,52,58,255},{155,160,161,255}};
    auto opaque=[&](int x,int y){return x>=0&&y>=0&&x<w&&y<h&&pixels[std::size_t(y)*w+x].a>127;};
    for(int y=0;y<h;++y)for(int x=0;x<w;++x){auto& p=pixels[std::size_t(y)*w+x];if(!p.a)continue;
        if(!platform){auto g=static_cast<unsigned char>((int(p.r)*30+int(p.g)*59+int(p.b)*11)/100);p.r=p.g=p.b=g;continue;}
        const bool edge=!opaque(x-2,y)||!opaque(x+2,y)||!opaque(x,y-2)||!opaque(x,y+2);
        const bool border=!opaque(x-5,y)||!opaque(x+5,y)||!opaque(x,y-5)||!opaque(x,y+5);
        const bool seam=x%32<2||y%32<2;
        const bool bolts=(x%32==6||x%32==7)&&(y%32==6||y%32==7);
        const int gray=edge?75:seam?116:bolts?85:150+((x/4+y/4)%3)*4;
        if(border&&!edge&&((x+y)/9)%2==0){auto c=colors[color];p.r=c.r;p.g=c.g;p.b=c.b;}
        else{p.r=static_cast<unsigned char>(gray);p.g=static_cast<unsigned char>(gray+3);p.b=static_cast<unsigned char>(gray+4);}
    }
    Image image{pixels.data(),w,h,1,PIXELFORMAT_UNCOMPRESSED_R8G8B8A8};return cache.derived(key,image);
}
GameAssets::GameAssets(Progress progress) {
    auto report=[&](float fraction,const char* stage){if(progress)progress(fraction,stage);};
    report(0.f,"Preparing asset paths");
    assetRoot=std::filesystem::path(GetApplicationDirectory())/"assets";
#ifndef AP_PORTABLE_RELEASE
    if (!std::filesystem::exists(assetRoot)) assetRoot=ANNIHILATION_PROTOCOL_ASSETS;
#endif
    {
        for(std::size_t i=0;i<terrain.size();++i){
            terrain[i]=i>=Battlefield::roofTerrainStart?loadAsset(std::string("RoofTiles/")+Battlefield::terrainCatalog[i].sprite+".png"):i<Battlefield::shooterTerrainStart?load(std::string("tiles/")+Battlefield::terrainCatalog[i].sprite):loadAsset(std::string("Topdown Shooter/PNG/Tiles/")+Battlefield::terrainCatalog[i].sprite+".png");
            if(i%8==0||i+1==terrain.size())report(.02f+.25f*float(i+1)/terrain.size(),"Loading terrain textures");
        }
        for (std::size_t i=1; i<std::size_t(Battlefield::Object::LightTank); ++i) {
            const auto object=Battlefield::Object(i);
            if(Battlefield::isStructure(object)) continue;
            objects[i]=load(std::string("map_objects/")+Battlefield::objectCatalog[i].sprite);
        }
        for(std::size_t i=Battlefield::shooterObjectStart;i<std::size_t(Battlefield::Object::FlamethrowerTank);++i){
            const auto terrainId=Battlefield::shooterTerrainStart+i-Battlefield::shooterObjectStart;
            objects[i]=terrain[terrainId];
            // Legacy ground tiles retain their original texture. Wall props use the
            // transparent variant when present, including its alpha collision mask.
            if(Battlefield::terrainCategory(int(terrainId))==Battlefield::AssetCategory::Walls){
                const auto path=std::string("Topdown Shooter/PNG/Wall Props/")+Battlefield::terrainCatalog[terrainId].sprite+".png";
                if(std::filesystem::is_regular_file(assetRoot/path))objects[i]=loadAsset(path);
            }
        }
        for(int i=0;i<Battlefield::shooterTerrainStart;++i)objects[Battlefield::baseTileObjectStart+i]=terrain[i];
        for(int i=0;i<Battlefield::roofTileCount;++i)objects[Battlefield::roofObjectStart+i]=terrain[Battlefield::roofTerrainStart+i];
        objects[int(Battlefield::Object::EntranceMarker)]=loadAsset("Gameplay/entrance_marker.png");
        report(.29f,"Loading props");
        for (std::size_t i=0; i<Vehicles::teamColorNames.size(); ++i) {
            report(.30f+.25f*float(i)/Vehicles::teamColorNames.size(),"Loading team textures");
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
            for (std::size_t s=0;s<structures.size();++s){
                const int n=int(s)+4;
                structures[s][i]=loadAsset("RTS Sci-fi/PNG/Retina/colors/"+color+"/scifiStructure_"+(n<10?"0":"")+std::to_string(n)+".png");
                if(n!=12) structurePlatforms[s][i]=loadAsset("RTS Sci-fi/PNG/Retina/colors/"+color+"/scifiPlatform_"+(n<10?"0":"")+std::to_string(n)+".png");
                SetTextureFilter(structures[s][i],TEXTURE_FILTER_POINT);
                if(n!=12) SetTextureFilter(structurePlatforms[s][i],TEXTURE_FILTER_POINT);
            }
            radarAntennae[i]=loadAsset("RTS Sci-fi/PNG/Retina/colors/"+color+"/scifiStructure_12.png");
            SetTextureFilter(radarAntennae[i],TEXTURE_FILTER_POINT);
            for (std::size_t u=0;u<Battlefield::unitSpecs.size();++u) {
                SetTextureFilter(unitBodies[u][i],TEXTURE_FILTER_POINT);
                if (unitWeapons[u][i].id) SetTextureFilter(unitWeapons[u][i],TEXTURE_FILTER_POINT);
            }
        }
        for(std::size_t i=std::size_t(Battlefield::Object::RadarPlatform);i<objects.size();++i){
            const auto object=Battlefield::Object(i);
            const int index=structureIndex(object);
            if(index<0) continue;
            objects[i]=Battlefield::isStructurePlatform(object)?structurePlatforms[index][0]:structures[index][0];
        }
        for(int i=0;i<8;++i){int n=i+4;neutralPlatforms[i]=loadAsset(std::string("RTS Sci-fi/PNG/Retina/colors/neutral/scifiPlatform_")+(n<10?"0":"")+std::to_string(n)+".png");SetTextureFilter(neutralPlatforms[i],TEXTURE_FILTER_POINT);}
        report(.56f,"Preparing neutral textures");
        // Neutral previews and turret platforms are derived once from the actual installed sprites.
        for(std::size_t i=0;i<unitBodies.size();++i){neutralBodies[i]=deriveTexture(unitBodies[i][0],"neutral-body-"+std::to_string(i));neutralWeapons[i]=deriveTexture(unitWeapons[i][0],"neutral-weapon-"+std::to_string(i));}
        for(int i=0;i<8;++i)neutralStructures[i]=deriveTexture(structures[i][0],"neutral-structure-"+std::to_string(i));
        neutralAntenna=deriveTexture(radarAntennae[0],"neutral-antenna");neutralTankBase=deriveTexture(tankTurretBases[0],"neutral-tank-base");neutralSecondary=deriveTexture(mammothSecondaryBarrels[0],"neutral-secondary");
        for(int i=0;i<3;++i)for(int color=0;color<=Battlefield::neutralTeam;++color)
            defensePlatforms[i][color]=deriveTexture(unitBodies[Battlefield::unitIndex(Battlefield::Object(int(Battlefield::Object::GatlingTurret)+i))][0],"defense-platform-"+std::to_string(i)+"-"+std::to_string(color),true,color);
        report(.62f,"Building collision masks");
        // Decode original PNG alpha once on the CPU. No GPU readback or per-tick image decoding.
        // Vereiste 40: 40. 2 useful and correct smart pointers
        // De cache en de catalogus delen één masker per textuur-ID. Na het laden blijven de maskers via de catalogus bestaan.
        // De audiomixer in battlefield_loops.cpp heeft juist één eigenaar.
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
        for(std::size_t i=Battlefield::shooterObjectStart;i<std::size_t(Battlefield::Object::FlamethrowerTank);++i){
            masks.objects[i]=makeMask(objects[i]);
            if(i%8==0)report(.63f+.20f*float(i-Battlefield::shooterObjectStart)/float(std::size_t(Battlefield::Object::FlamethrowerTank)-Battlefield::shooterObjectStart),"Building terrain collision masks");
        }
        for(int i=0;i<Battlefield::shooterTerrainStart;++i)masks.objects[Battlefield::baseTileObjectStart+i]=makeMask(terrain[i]);
        for(int i=0;i<Battlefield::roofTileCount;++i)masks.objects[Battlefield::roofObjectStart+i]=makeMask(terrain[Battlefield::roofTerrainStart+i]);
        masks.objects[int(Battlefield::Object::EntranceMarker)]=makeMask(objects[int(Battlefield::Object::EntranceMarker)]);
        // Identical alpha channels: one immutable mask per building/platform pair.
        for(int i=int(Battlefield::Object::RadarPlatform);i<=int(Battlefield::Object::EnergyPlantPlatform);++i){
            const auto building=Battlefield::baseStructure(Battlefield::Object(i));
            const auto mask=makeMask(objects[std::size_t(building)]);
            masks.objects[std::size_t(building)]=mask;
            masks.objects[std::size_t(i)]=mask;
        }
        for(std::size_t u=0;u<unitBodies.size();++u){
            for(std::size_t t=0;t<Vehicles::teamColorNames.size();++t)masks.units[u][t]=makeMask(unitBodies[u][t]);
            report(.84f+.11f*float(u+1)/unitBodies.size(),"Building unit collision masks");
        }
        report(.95f,"Loading effects and icons");
        // Original, coordinated resource pictograms used by HUD, deployment and salvage.
        const char* resourceNames[]={"credits","metal","electronics","oil"};
        for(std::size_t i=0;i<resourceIcons.size();++i)resourceIcons[i]=loadAsset(std::string("Gameplay/")+resourceNames[i]+".png");
        trackTextures={load("neutral/tracksSmall"),load("neutral/tracksLarge"),load("neutral/tracksDouble")};
        const char* crosshairNames[]={"020","089","022","025","009","047","055","031","089","047"};
        for(std::size_t i=0;i<crosshairs.size();++i)
            crosshairs[i]=loadAsset(std::string("Crosshair Pack/PNG/Light/crosshair-")+crosshairNames[i]+".png");
        auto particle=[&](const char* name){return loadAsset(std::string("Particle Pack/PNG (Transparent)/")+name+".png");};
        muzzleSmall=particle("muzzle_01");muzzleHeavy=particle("muzzle_03");spark=particle("spark_03");
        // Decorative fire textures are optional upgrades, not startup requirements.
        auto optionalParticle=[&](const char* name,Texture2D fallback){
            try{return particle(name);}catch(const std::runtime_error&){return fallback;}
        };
        flame=optionalParticle("fire_01",muzzleHeavy);
        flameAlt=optionalParticle("fire_02",flame);
        dust=particle("dirt_01");casing=particle("trace_01");burst=particle("star_04");
        for(std::size_t i=0;i<smokeFrames.size();++i){
            const int frame=int(i)*5;
            smokeFrames[i]=loadAsset(std::string("Smoke Particles/PNG/Black smoke/blackSmoke")+(frame<10?"0":"")+std::to_string(frame)+".png");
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
        projectile(ProjectileType::Flame,flame);
        projectile(ProjectileType::Microwave,spark);
        for (std::size_t i=0; i<explosionFrames.size(); ++i)
            explosionFrames[i]=load("neutral/explosion"+std::to_string(i+1));
        report(1.f,"Textures and masks ready");
    }
}
Texture2D GameAssets::objectTexture(Battlefield::Object object,std::uint8_t team) const {
    const auto tint=Vehicles::colorForTeam(team);
    if(Battlefield::isTurretPlatform(object))return defensePlatforms[int(object)-int(Battlefield::Object::GatlingPlatform)][tint];
    const int index=structureIndex(object);
    if(index<0) return objects[std::size_t(object)];
    if(team==Battlefield::neutralTeam)return Battlefield::isStructurePlatform(object)?neutralPlatforms[index]:neutralStructures[index];
    return Battlefield::isStructurePlatform(object)?structurePlatforms[index][tint]:structures[index][tint];
}
Texture2D GameAssets::overlayTexture(Battlefield::Object object,std::uint8_t team) const {
    if(object!=Battlefield::Object::RadarStation) return Texture2D{};
    return team==Battlefield::neutralTeam?neutralAntenna:radarAntennae[Vehicles::colorForTeam(team)];
}
Texture2D GameAssets::unitBody(Battlefield::Object object,std::uint8_t team) const {const int i=Battlefield::unitIndex(object);return team==Battlefield::neutralTeam?neutralBodies[i]:unitBodies[i][Vehicles::colorForTeam(team)];}
Texture2D GameAssets::unitWeapon(Battlefield::Object object,std::uint8_t team) const {const int i=Battlefield::unitIndex(object);return team==Battlefield::neutralTeam?neutralWeapons[i]:unitWeapons[i][Vehicles::colorForTeam(team)];}
Texture2D GameAssets::tankBase(std::uint8_t team) const {return team==Battlefield::neutralTeam?neutralTankBase:tankTurretBases[Vehicles::colorForTeam(team)];}
Texture2D GameAssets::secondaryBarrel(std::uint8_t team) const {return team==Battlefield::neutralTeam?neutralSecondary:mammothSecondaryBarrels[Vehicles::colorForTeam(team)];}
GameAssets::~GameAssets() = default;
}



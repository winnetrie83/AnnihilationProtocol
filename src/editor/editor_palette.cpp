#include "ui_text.hpp"
#include "map_paths.hpp"
#include "map_editor.hpp"
#include "menus.hpp"
#include "world_renderer.hpp"
#include "asset_categories.hpp"
#include <algorithm>
#include <cctype>
#include <fstream>
namespace MapEditor {
using namespace Battlefield;
namespace {
std::string lower(std::string s){for(auto& c:s)c=char(std::tolower(static_cast<unsigned char>(c)));return s;}
std::filesystem::path favoritesPath(){return Settings::GameSettings::configPath().parent_path()/"asset_favorites.txt";}
}
void Editor::loadFavorites(){
    std::ifstream in(favoritesPath());int tab,id;
    while(in>>tab>>id)if(tab>=0&&tab<4&&id>=0&&id<int(tab==0?terrainCatalog.size():objectCatalog.size()))favorites.insert({tab,id});
}
void Editor::saveFavorites() const {
    std::error_code ec;std::filesystem::create_directories(favoritesPath().parent_path(),ec);
    std::ofstream out(favoritesPath());for(auto [tab,id]:favorites)out<<tab<<' '<<id<<'\n';
}
void Editor::palette(const Rendering::GameAssets& assets,int height){
    using C=AssetCategory;
    const char* labels[]={"Tiles","Props","Units","Bases","Custom"};
    float tw=(sidebar-20)/2;
    for(int t=0;t<5;++t){Rectangle r{12+(t%2)*(tw+4),48.f+(t/2)*31,tw,28};
        if(skin.button(labels[t],r,(t!=4||!creator)&&(!editingPrefab||t!=4))){int group=editingPrefab;cancelTool();editingPrefab=group;paletteTab=t;category=0;categoryOpen=false;page=0;refreshPrefabs();}
        if(paletteTab==t)DrawRectangleLinesEx(r,2,UI::Theme::glow);
    }
    Rectangle search{12,145,sidebar-16,27};
    if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT))editingSearch=CheckCollisionPointRec(GetMousePosition(),search);
    if(editingSearch){
        editingName=false;auto previous=assetSearch;
        for(int c=GetCharPressed();c;c=GetCharPressed())if(c>=32&&c<=126&&assetSearch.size()<48)assetSearch+=char(c);
        if(IsKeyPressed(KEY_BACKSPACE)&&!assetSearch.empty())assetSearch.pop_back();
        if(IsKeyPressed(KEY_ENTER)||IsKeyPressed(KEY_ESCAPE))editingSearch=false;
        if(previous!=assetSearch)page=0;
    }
    skin.field(search,editingSearch);UI::Skin::label(assetSearch.empty()?"Search assets...":assetSearch.c_str(),search,14,assetSearch.empty()?GRAY:RAYWHITE);
    if(paletteTab!=4){
        std::vector<int> choices{0};
        if(paletteTab<=1){
            for(int c=1;c<=int(C::Decorations);++c){
                if(c==int(C::Roads)||(paletteTab==1&&c==int(C::Walls)))continue;
                choices.push_back(c);
            }
            if(paletteTab==1){choices.push_back(int(C::Loot));choices.push_back(int(C::Entrances));}
            choices.push_back(int(C::Other));
        }
        choices.push_back(int(C::Favorites));choices.push_back(int(C::Recent));
        if(std::find(choices.begin(),choices.end(),category)==choices.end())category=0;
        int choice=int(std::find(choices.begin(),choices.end(),category)-choices.begin());
        if(skin.button("<",{12,176,28,26})){category=choices[(choice+int(choices.size())-1)%choices.size()];page=0;}
        if(skin.button(">",{sidebar-32,176,28,26})){category=choices[(choice+1)%choices.size()];page=0;}
        if(skin.button(assetCategoryNames[category],{42,176,sidebar-76,26}))categoryOpen=!categoryOpen;
        if(categoryOpen){
            Rectangle menu{12,207,sidebar-16,float((choices.size()+1)/2)*29+8};
            if(IsMouseButtonPressed(MOUSE_BUTTON_LEFT)&&!CheckCollisionPointRec(GetMousePosition(),menu)&&!CheckCollisionPointRec(GetMousePosition(),{42,176,sidebar-76,26}))categoryOpen=false;
            else{
                skin.panel(menu);float w=(menu.width-12)/2;
                for(int i=0;i<int(choices.size());++i){
                    Rectangle b{menu.x+4+(i%2)*(w+4),menu.y+4+(i/2)*29,w,26};
                    if(skin.button(assetCategoryNames[choices[i]],b)){category=choices[i];page=0;categoryOpen=false;return;}
                    if(choices[i]==category)DrawRectangleLinesEx(b,1,UI::Theme::glow);
                }
                return;
            }
        }
    }
    const bool terrainTab=paletteTab==0;
    auto match=[&](int id){
        auto name=paletteTab==4?prefabs[id]:assetDisplayName(paletteTab,id);
        if(paletteTab<4){
            auto cat=terrainTab?terrainCategory(id):objectCategory(id);
            if(cat==C::Roads||(paletteTab==1&&cat==C::Walls))return false;
            if(paletteTab==1&&(id==int(Object::GreenLeaf)||id==int(Object::BrownLeaf)||
               (id>=int(Object::WoodCrateWreck)&&id<=int(Object::RustBarrelWreck))))return false;
            if(category==int(C::Favorites)){if(!favorites.count({paletteTab,id}))return false;}
            else if(category==int(C::Recent)){if(std::find(recent.begin(),recent.end(),Coord{paletteTab,id})==recent.end())return false;}
            else if(category&&category!=int(cat))return false;
            name+=" ";name+=terrainTab?terrainCatalog[id].sprite:objectCatalog[id].sprite;
            name+=" ";name+=assetCategoryNames[int(cat)];
        }
        return lower(name).find(lower(assetSearch))!=std::string::npos;
    };
    std::vector<int> entries;
    if(paletteTab==4){for(int i=0;i<int(prefabs.size());++i)if(match(i))entries.push_back(i);}
    else if(terrainTab){for(int i=0;i<int(terrainCatalog.size());++i)if(match(i))entries.push_back(i);}
    else for(int id=1;id<int(objectCatalog.size());++id){
        auto o=Object(id);
        if(((paletteTab==1&&(id<baseTileObjectStart||id>=roofObjectStart)&&!isCombatUnit(o)&&!isStructure(o))||(paletteTab==2&&isMobileUnit(o))||(paletteTab==3&&(isStructure(o)||isDefenseTurret(o))))&&match(id))entries.push_back(id);
    }
    if(category==int(C::Recent)&&paletteTab!=4)std::stable_sort(entries.begin(),entries.end(),[&](int a,int b){return std::find(recent.begin(),recent.end(),Coord{paletteTab,a})<std::find(recent.begin(),recent.end(),Coord{paletteTab,b});});
    const int columns=paletteTab==4?1:3;
    const float top=207,bottom=height-190.f,rh=paletteTab==4?29.f:72.f;
    const float cw=(sidebar-16.f)/columns;
    const int rows=std::max(1,int((bottom-top-20)/rh)),perPage=rows*columns;
    const int lastPage=std::max(0,(int(entries.size())-1)/perPage);
    if(CheckCollisionPointRec(GetMousePosition(),{12,top,sidebar-16,std::max(0.f,bottom-top)}))page-=int(GetMouseWheelMove());
    page=std::clamp(page,0,lastPage);
    std::string hoverName;
    auto use=[&](int tab,int id){Coord key{tab,id};recent.erase(std::remove(recent.begin(),recent.end(),key),recent.end());recent.insert(recent.begin(),key);if(recent.size()>80)recent.pop_back();};
    auto chooseLayer=[&](bool interactive){
        if(!creator)return true;
        const auto& layers=map.creatorLayers();
        auto suitable=[&](int i){return !hiddenLayers.count(i)&&!lockedLayers.count(i)&&(interactive?layers[i].interactive:!layers[i].interactive&&layers[i].mode==WalkMode::Under);};
        if(suitable(activeLayer))return true;
        for(int i=0;i<int(layers.size());++i)if(suitable(i)){chooseCreatorLayer(i);return true;}
        if(layers.size()>=maxCreatorLayers){message="No editable compatible layer; unlock one";return false;}
        remember();int i=map.addCreatorLayer(interactive);
        if(!interactive)map.setCreatorLayer(i,{WalkMode::Under,true,100});
        chooseCreatorLayer(i);dirty=true;return true;
    };
    for(int i=0;i<perPage&&page*perPage+i<int(entries.size());++i){
        int id=entries[page*perPage+i];Rectangle r{12+(i%columns)*cw,top+(i/columns)*rh,cw-3,rh-3};
        bool hover=CheckCollisionPointRec(GetMousePosition(),r);skin.field(r,hover);
        if(paletteTab==4){
            UI::Skin::label(prefabs[id].c_str(),r,14);
            if(hover&&IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){try{auto next=MapFile(customMapDirectory().parent_path()/"objects").load(prefabs[id]);next.prepareCreator();cancelTool();prefabBrush=std::move(next);mode=Mode::Prefab;message="Click to place custom object";}catch(const std::exception& e){message=e.what();}}continue;
        }
        const bool unit=!terrainTab&&isCombatUnit(Object(id));
        auto texture=terrainTab?(overlayTile(id)?assets.objectTexture(tileObject(Terrain(id))):assets.terrain[id]):unit?assets.unitBody(Object(id),neutralTeam):assets.objectTexture(Object(id),neutralTeam);
        float extent=std::min(44.f,cw-12),factor=extent/std::max(1,std::max(texture.width,texture.height));
        if(unit){
            CombatUnit icon{Object(id),{r.x+r.width/2,r.y+25},neutralTeam,0,0,0,factor/unitSpec(Object(id)).scale,unitSpec(Object(id)).health,true};
            Rendering::drawCombatUnit(icon,assets);
        }else if(texture.id)DrawTextureEx(texture,{r.x+(r.width-texture.width*factor)/2,r.y+25-texture.height*factor/2},0,factor,WHITE);
        auto label=assetDisplayName(paletteTab,id);
        // Keep the entire name in the hover/status line; concise IDs on small thumbnails.
        const std::string shortLabel=label.find(" roof")!=std::string::npos?label.substr(0,label.size()-5):label;
        UI::Skin::label(shortLabel.c_str(),{r.x+1,r.y+49,r.width-2,18},11,RAYWHITE);
        Rectangle star{r.x+r.width-18,r.y+2,16,16};bool favorite=favorites.count({paletteTab,id});
        skin.field(star,CheckCollisionPointRec(GetMousePosition(),star));
        UI::Skin::label(favorite?"*":"+",star,15,favorite?GOLD:LIGHTGRAY,true);
        if(CheckCollisionPointRec(GetMousePosition(),star)&&IsMouseButtonPressed(MOUSE_BUTTON_LEFT)){
            if(favorite)favorites.erase({paletteTab,id});else favorites.insert({paletteTab,id});saveFavorites();continue;
        }
        if((terrainTab&&mode==Mode::Terrain&&terrainId==id)||(!terrainTab&&mode==Mode::Object&&int(brush.object)==id))DrawRectangleLinesEx(r,2,UI::Theme::glow);
        if(hover)hoverName=label;
        if(!hover||!IsMouseButtonPressed(MOUSE_BUTTON_LEFT))continue;
        skin.selectionSound();int group=editingPrefab;cancelTool();editingPrefab=group;use(paletteTab,id);
        const bool roof=terrainTab?id>=roofTerrainStart:id>=roofObjectStart&&id<roofObjectStart+roofTileCount;
        if(roof&&!chooseLayer(false))continue;
        if(creator&&terrainTab&&terrainCategory(id)==C::Walls){
            const auto& layers=map.creatorLayers();
            if(layers[activeLayer].mode!=WalkMode::Block||layers[activeLayer].interactive){
                int solid=-1;
                for(int l=activeLayer+1;l<int(layers.size());++l){
                    if(!layers[l].interactive&&layers[l].mode==WalkMode::Block&&
                       !hiddenLayers.count(l)&&!lockedLayers.count(l)){solid=l;break;}
                }
                if(solid>=0)chooseCreatorLayer(solid);
                else {message="Select an editable solid layer above the floor";continue;}
            }
        }
        if(!terrainTab&&(isLootCrate(Object(id))||isEntranceMarker(Object(id)))&&!chooseLayer(true))continue;
        if(terrainTab){
            mode=Mode::Terrain;terrainId=id;
            if(terrainCategory(id)==C::Walls)
                message=creator?"Paint walls on a separate solid layer above the floor":"Drag to paint walls above the ground";
        }
        else {
            mode=Mode::Object;brush=Cell{};brush.object=Object(id);
            brush.solid=defaultSolid(brush.object);
            if(!supportsTeamOwnership(brush.object))brush.walkMode=brush.solid?WalkMode::Block:WalkMode::OnTop;
            brush.team=(isStructurePlatform(brush.object)||isDefenseTurret(brush.object)||!supportsTeamOwnership(brush.object))?neutralTeam:activeTeam;
            if(isFunctionalStructure(brush.object)&&brush.team==neutralTeam)brush.team=0;
            if(roof){brush.walkMode=WalkMode::Under;brush.solid=false;brush.indestructible=true;}
            if(isEntranceMarker(brush.object)){brush.walkMode=WalkMode::OnTop;brush.solid=false;brush.indestructible=true;brush.seeThrough=false;message="Place at the doorway; rotate arrow towards interior";}
            if(isLootCrate(brush.object)){brush.walkMode=WalkMode::Block;brush.solid=true;brush.lootAmount=20;brush.lootMode=LootMode::Both;}
        }
        // Selection can switch tab; stop processing the old results immediately.
        break;
    }
    const float y=bottom+1;
    if(skin.button("<",{12,y,36,26},page>0))--page;
    if(skin.button(">",{sidebar-40,y,36,26},page<lastPage))++page;
    UI::Skin::label(TextFormat("%d/%d | %d assets",page+1,lastPage+1,int(entries.size())),{50,y,sidebar-94,26},12,LIGHTGRAY);
    if(entries.empty())UI::Skin::label("No matching assets",{12,top,sidebar-16,26},14,GRAY);
    if(!hoverName.empty())UI::Skin::label(hoverName.c_str(),{12,bottom-19,sidebar-16,18},13,GOLD);
    else if(paletteTab<4)UI::Skin::label("+ / * : favorite",{12,bottom-19,sidebar-16,18},12,LIGHTGRAY);
}
}


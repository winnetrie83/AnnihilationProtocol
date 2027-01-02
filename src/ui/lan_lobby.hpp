#pragma once
#include "lan.hpp"
#include "match_map_selection.hpp"
#include "ui_skin.hpp"
#include "game_assets.hpp"
namespace UI {
// Full-screen lobby owns its preview and Kenney icons, not the networking state.
class LanLobby {
public:
    explicit LanLobby(const Rendering::GameAssets& assets);
    ~LanLobby();
    void open(bool host,Network::Lan& lan,const std::string& commander);
    bool draw(Network::Lan& lan,Battlefield::World& world,const Skin& skin,int sw,int sh);
private:
    enum Icon { Players, Player, Check, Gear, Info, Home, Lock, Trophy, Left, Right, Play, Cross, List, Signal, Download, IconCount };
    enum Focus { None, Address, Name, Chat };
    const Rendering::GameAssets& assets;
    Resources::TextureCache icons;
    std::array<Texture2D,IconCount> symbols{};
    RenderTexture2D preview{};
    std::uint64_t previewRevision=0;
    std::array<std::uint8_t,14> previewColors{};
    bool hosting=false,settingsOpen=false,colorsOpen=false,previewRandom=false;
    std::string selectedHost; unsigned short selectedPort=Network::lanPort; int hostOffset=0;
    Focus focus=None;
    std::string address="127.0.0.1",name="Player",chatText,feedback;
    std::vector<std::string> maps;
    int mapIndex=0,chatOffset=0;
    Network::MatchSettings draft;
    std::array<std::uint8_t,14> draftColors{};
    void clearPreview();
    void refreshPreview(const Network::Lan& lan);
    Battlefield::MatchMapSearch search;
    void chooseMap(int direction);
    void finishMapSearch(Network::Lan& lan);
    void drawSettings(Network::Lan& lan,const Skin& skin,int sw,int sh);
    void drawColors(Network::Lan& lan,const Skin& skin,int sw,int sh);
    void section(const Skin& skin,Rectangle r,const char* text,Icon icon,int size)const;
    bool button(const Skin& skin,Rectangle r,const char* text,Icon icon,Color accent,bool enabled=true)const;
    void input(const Skin& skin,Rectangle r,std::string& value,Focus field,const char* hint,bool enabled=true);
};
}

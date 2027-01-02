#include "game_settings.hpp"
#include <fstream>
#include <iomanip>
#include <cstdlib>
#include <algorithm>
#include <cmath>
namespace Settings {
int GameSettings::defaultKey(Action a) const {
    if(a==Action::Map){
        if(layout==Layout::Azerty)return KEY_SEMICOLON;
        if(layout==Layout::Auto){
            const int k=logicalLetterKey('M');
            // Avoid overlaps with other default actions on unusual layouts.
            for(std::size_t i=0;i<count;++i)if(i!=std::size_t(a)&&bindings[i].physical==k)return KEY_M;
            return k;
        }
    }
    return bindings[std::size_t(a)].physical;
}
int GameSettings::key(Action a) const {const int k=overrides[std::size_t(a)];return k?k:defaultKey(a);}
std::string GameSettings::label(Action a) const {
    const int k=key(a);
    switch(k){case KEY_UP:return "Up";case KEY_DOWN:return "Down";case KEY_LEFT:return "Left";case KEY_RIGHT:return "Right";case KEY_RIGHT_CONTROL:return "Right Ctrl";case KEY_RIGHT_SHIFT:return "Right Shift";case KEY_LEFT_CONTROL:return "Left Ctrl";case KEY_LEFT_SHIFT:return "Left Shift";case KEY_SPACE:return "Space";case KEY_TAB:return "Tab";case KEY_ENTER:return "Enter";case KEY_BACKSPACE:return "Backspace";default:break;}
    if(k>=KEY_F1&&k<=KEY_F12)return "F"+std::to_string(k-KEY_F1+1);
    if(layout==Layout::Azerty){switch(k){case KEY_W:return "Z";case KEY_Z:return "W";case KEY_A:return "Q";case KEY_Q:return "A";case KEY_M:return ",";case KEY_SEMICOLON:return "M";case KEY_COMMA:return ";";default:break;}}
    if(layout==Layout::Auto){auto name=nativeKeyLabel(k);if(!name.empty())return name;}
    if(k>=33&&k<=96)return std::string(1,char(k));
    return "Key "+std::to_string(k);
}
bool GameSettings::validKey(int k){
    // Esc and F11 remain global; avoid modifiers that would interfere with OS shortcuts.
    return (k>=KEY_A&&k<=KEY_Z)||(k>=KEY_ZERO&&k<=KEY_NINE)||
        k==KEY_SPACE||k==KEY_SEMICOLON||k==KEY_COMMA||k==KEY_PERIOD||k==KEY_SLASH||k==KEY_APOSTROPHE||k==KEY_MINUS||k==KEY_EQUAL||k==KEY_LEFT_BRACKET||k==KEY_RIGHT_BRACKET||k==KEY_BACKSLASH||k==KEY_GRAVE||
        (k>=KEY_F1&&k<=KEY_F12&&k!=KEY_F11)||(k>=KEY_RIGHT&&k<=KEY_UP)||k==KEY_RIGHT_CONTROL||k==KEY_RIGHT_SHIFT||k==KEY_LEFT_CONTROL||k==KEY_LEFT_SHIFT||k==KEY_TAB||k==KEY_ENTER||k==KEY_BACKSPACE;
}
void GameSettings::rebind(Action a,int k){
    if(!validKey(k))return;
    const int old=key(a);if(k==old)return;
    for(std::size_t i=0;i<count;++i)if(i!=std::size_t(a)&&key(static_cast<Action>(i))==k)overrides[i]=old;
    overrides[std::size_t(a)]=k;
}
std::filesystem::path GameSettings::configPath(){
#ifdef _WIN32
    if(const char* root=std::getenv("LOCALAPPDATA"))return std::filesystem::path(root)/"AnnihilationProtocol"/"settings.cfg";
#else
    if(const char* root=std::getenv("XDG_CONFIG_HOME"))return std::filesystem::path(root)/"AnnihilationProtocol"/"settings.cfg";
    if(const char* home=std::getenv("HOME"))return std::filesystem::path(home)/".config"/"AnnihilationProtocol"/"settings.cfg";
#endif
    return std::filesystem::path(GetApplicationDirectory())/"settings.cfg";
}
bool GameSettings::load(const std::filesystem::path& path){
    std::ifstream in(path);int version=0,l=0,m=0;float a,b,c;
    if(!(in>>version>>l>>a>>b>>c>>m)||(version<1||version>10)||l<0||l>2||!std::isfinite(a)||!std::isfinite(b)||!std::isfinite(c))return false;
    GameSettings candidate;candidate.layout=Layout(l);candidate.master=std::clamp(a,0.f,1.f);candidate.weapons=std::clamp(b,0.f,1.f);candidate.effects=std::clamp(c,0.f,1.f);candidate.muted=m!=0;
    if(version>=2){float e;if(!(in>>e)||!std::isfinite(e))return false;candidate.engines=std::clamp(e,0.f,1.f);}
    constexpr std::size_t previousCount=std::size_t(Action::Deployment);
    const std::size_t oldCount = version<3 ? previousCount-1 : version==3 ? previousCount+1 : version==4 ? previousCount+2 : version==5 ? previousCount : version<10 ? previousCount+1 : count;
    for(std::size_t i=0;i<oldCount;++i){
        int k=0;if(!(in>>k)||(k&&!validKey(k)))return false;
        if(version==3||version==4){
            // Old production/construction controls were directly before FogTest.
            if(i==previousCount-1||i==previousCount)continue;
            if(i==previousCount+1){candidate.overrides[previousCount-1]=k;continue;}
        }
        candidate.overrides[i]=k;
    }
    if(version<4){
        auto used=[&](int k){for(std::size_t i=0;i<previousCount-1;++i)if(candidate.key(Action(i))==k)return true;return false;};
        if(used(KEY_F12))for(int k=KEY_A;k<=KEY_Z;++k)if(!used(k)){candidate.overrides[previousCount-1]=k;break;}
    }
    if(version<6){
        auto used=[&](int k){for(std::size_t i=0;i<previousCount;++i)if(candidate.key(Action(i))==k)return true;return false;};
        if(used(KEY_F5)){for(int k=KEY_A;k<=KEY_Z;++k)if(!used(k)){candidate.overrides[previousCount]=k;break;}}
    }
    if(version<10)for(std::size_t i=previousCount+1;i<count;++i){
        auto used=[&](int k){for(std::size_t j=0;j<i;++j)if(candidate.key(Action(j))==k)return true;return false;};
        if(used(candidate.key(Action(i))))for(int k=KEY_A;k<=KEY_Z;++k)if(!used(k)){candidate.overrides[i]=k;break;}
    }
    // A changed system layout or damaged config must not introduce duplicate bindings.
    for(std::size_t i=0;i<count;++i)for(std::size_t j=0;j<i;++j)if(candidate.key(Action(i))==candidate.key(Action(j))){candidate.resetKeys();break;}
    if(version>=7){std::string name;if(!(in>>std::quoted(name))||name.empty()||name.size()>10||name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_- ")!=std::string::npos)return false;candidate.commander=name;}
    // Older profiles inherit defaults for the new channels, keeping all bindings and levels.
    if(version>=8){
        for(float* level:{&candidate.movement,&candidate.ambience,&candidate.interfaceVolume,&candidate.commanderVolume}){
            if(!(in>>*level)||!std::isfinite(*level))return false;
            *level=std::clamp(*level,0.f,1.f);
        }
        if(!(in>>candidate.argusEnabled))return false;
    }
    if(version>=9){
        if(!(in>>candidate.music>>candidate.musicEnabled)||!std::isfinite(candidate.music))return false;
        candidate.music=std::clamp(candidate.music,0.f,1.f);
    }
    *this=candidate;return true;
}
bool GameSettings::save(const std::filesystem::path& path) const {
    std::error_code ec;if(!path.parent_path().empty())std::filesystem::create_directories(path.parent_path(),ec);
    std::ofstream out(path);if(!out)return false;
    out<<10<<' '<<int(layout)<<' '<<master<<' '<<weapons<<' '<<effects<<' '<<muted<<' '<<engines<<'\n';
    for(int k:overrides)out<<k<<' ';
    out<<'\n'<<std::quoted(commander.find_first_not_of(' ')==std::string::npos?std::string("Player"):commander)<<'\n';
    out<<movement<<' '<<ambience<<' '<<interfaceVolume<<' '<<commanderVolume<<' '<<argusEnabled<<'\n';
    out<<music<<' '<<musicEnabled<<'\n';
    out.flush();return bool(out);
}
}


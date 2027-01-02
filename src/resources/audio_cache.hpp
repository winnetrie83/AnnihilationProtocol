#pragma once
#include "raylib.h"
#include <string>
#include <unordered_map>
namespace Resources {
class AudioCache {
public:
    AudioCache()=default;
    AudioCache(const AudioCache&)=delete;
    AudioCache& operator=(const AudioCache&)=delete;
    // Vereiste 24: 24. at least 2 destructors
    // De cache geeft geldige geluiden met UnloadSound vrij voordat het audioapparaat sluit.
    ~AudioCache(){for(const auto& item:sounds)if(item.second.frameCount)UnloadSound(item.second);}
    Sound load(const std::string& path) {
        auto it=sounds.find(path);
        if(it!=sounds.end())return it->second;
        auto s=LoadSound(path.c_str());
        try {
            sounds.emplace(path,s);
        } catch(...) {
            if(s.frameCount)UnloadSound(s);
            throw;
        }
        return s;
    }
private:std::unordered_map<std::string,Sound> sounds;
};
}

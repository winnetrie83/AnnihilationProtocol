#pragma once
#include "map_file.hpp"
#include <optional>

namespace Battlefield {
struct MatchMapChoice {
    int index;
    MapData map;
};

// Editor drafts remain valid files, but may be unsuitable for a match.
// Traverse each other entry at most once; index 0 is the built-in template.
inline std::optional<MatchMapChoice> nextMatchMap(
    const MapFile& files,const std::vector<std::string>& names,
    int current,int direction,int& skipped) {
    skipped=0;
    const int count=int(names.size())+1;
    const int step=direction<0?-1:1;
    int index=current;
    for(int attempt=1;attempt<count;++attempt) {
        index=(index+step+count)%count;
        if(index==0)return MatchMapChoice{0,MapData::teamScenario()};
        try {
            auto map=files.load(names[index-1]);
            map.validateMatch();
            return MatchMapChoice{index,std::move(map)};
        } catch(const std::exception&) {
            ++skipped; // Missing, corrupt or editor-only map; keep the file intact.
        }
    }
    return std::nullopt;
}
}

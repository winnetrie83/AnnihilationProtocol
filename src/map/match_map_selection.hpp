#pragma once
#include "map_file.hpp"
#include <optional>
#include <atomic>
#include <chrono>
#include <future>
#include <utility>

namespace Battlefield {
struct MatchMapChoice {
    int index;
    MapData map;
};

// Editor drafts remain valid files, but may be unsuitable for a match.
// Traverse each other entry at most once; index 0 is the built-in template.
inline std::optional<MatchMapChoice> nextMatchMap(
    const MapFile& files,const std::vector<std::string>& names,
    int current,int direction,int& skipped,
    const std::atomic<bool>* cancelled=nullptr) {
    skipped=0;
    const int count=int(names.size())+1;
    const int step=direction<0?-1:1;
    int index=current;
    for(int attempt=1;attempt<count;++attempt) {
        if (cancelled && cancelled->load()) return std::nullopt;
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

struct MapSearchResult {
    int skipped = 0;
    std::optional<MatchMapChoice> choice;
};

// Vereiste 50: 50. useful usage of threads
// Eén achtergrondthread leest en valideert kaartbestanden, ook als er veel
// onbruikbare ontwerpen tussen zitten. De lobby kan intussen LAN en invoer verwerken.
// Alleen de hoofdthread beheert de future en past het resultaat toe.
class MatchMapSearch {
public:
    MatchMapSearch() = default;
    MatchMapSearch(const MatchMapSearch&) = delete;
    MatchMapSearch& operator=(const MatchMapSearch&) = delete;
    ~MatchMapSearch() { cancel(); }

    bool busy() const { return task.valid(); }

    bool start(const MapFile& files, const std::vector<std::string>& names,
               int current, int direction) {
        if (busy() || current < 0 || std::size_t(current) > names.size()) return false;
        cancelled.store(false);
        // De thread bezit kopieën van het pad en de namen. Alleen de atomaire
        // stopvlag wordt gedeeld. Er is geen toegang tot raylib, Lan of de UI.
        task = std::async(std::launch::async, [files, names, current, direction, stop=&cancelled] {
            MapSearchResult result;
            result.choice = nextMatchMap(files, names, current, direction, result.skipped, stop);
            return result;
        });
        return true;
    }

    std::optional<MapSearchResult> poll() {
        if (!busy() || task.wait_for(std::chrono::seconds(0)) != std::future_status::ready)
            return std::nullopt;
        return task.get();
    }

    void cancel() {
        if (!busy()) return;
        // Laat hoogstens het lopende bestand uitlezen. Wacht voor hergebruik
        // van de stopvlag en gooi ook een reeds voltooid oud resultaat weg.
        cancelled.store(true);
        task.wait();
        task = {};
    }

private:
    std::atomic<bool> cancelled{false};
    std::future<MapSearchResult> task;
};
}

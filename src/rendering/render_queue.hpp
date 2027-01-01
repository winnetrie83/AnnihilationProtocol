#pragma once
#include <algorithm>
#include <functional>
#include <vector>
namespace Rendering {
enum class Layer { Terrain, Decals, Capture, Shadows, Obstacles, Units, Weapons, Effects, Canopy, Entrances, Debug, Interface };
// The sublayer is local to the render group (e.g. a tank's two turrets).
class RenderQueue {
public:
    template<class Draw> void add(Layer layer,int sublayer,Draw draw) {
        items.push_back({layer,sublayer,std::move(draw)});
    }
    void flush() {
        std::stable_sort(items.begin(),items.end(),[](const Item& a,const Item& b) {
            return a.layer!=b.layer?a.layer<b.layer:a.sublayer<b.sublayer;
        });
        for(const auto& item:items)item.draw();
        items.clear();
    }
private:
    struct Item{Layer layer;int sublayer;std::function<void()> draw;};
    std::vector<Item> items;
};
}


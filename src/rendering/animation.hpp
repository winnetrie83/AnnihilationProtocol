#pragma once
#include <algorithm>
#include <cstddef>
namespace Rendering {
struct SpriteAnimation {
    std::size_t frames; float frameTime; bool loop=false;
    std::size_t frame(float elapsed) const {
        if(!frames||frameTime<=0)return 0;
        auto index=static_cast<std::size_t>(std::max(0.f,elapsed)/frameTime);
        return loop?index%frames:std::min(index,frames-1);
    }
};
}

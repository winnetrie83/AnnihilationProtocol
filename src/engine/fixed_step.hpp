#pragma once
#include <algorithm>
namespace Engine {
class FixedStep {
public:
    static constexpr float interval=1.f/60.f;
    void reset() { accumulated=0; }
    // Vereiste 34: 34. useful template function or class
    // Step laat de aanroeper een eigen simulatiefunctie meegeven. De lus roept die voor elke verstreken 1/60 seconde aan.
    template<class Step> unsigned advance(float dt,Step step) {
        accumulated+=std::clamp(dt,0.f,.1f);
        unsigned count=0;
        while(accumulated>=interval) { step(interval); accumulated-=interval; ++count; }
        return count;
    }
private: float accumulated=0;
};
}

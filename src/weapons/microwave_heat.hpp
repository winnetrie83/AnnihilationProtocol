#pragma once

namespace Weapons {
// Stored on the tank, so changing drivers cannot reset a hot emitter.
struct MicrowaveHeat {
    static constexpr float warningThreshold=.75f;
    static constexpr float firingSeconds=6.f, coolingSeconds=4.f;
    float heat=0.f;
    bool overheated=false;

    float secondsToReady() const { return overheated?heat*coolingSeconds:0.f; }

    void update(bool emitting,float dt){
        // Counting simulation time keeps the meter smooth between beam pulses.
        // Tolerate rounding at the ends of the 360 and 240 tick intervals.
        constexpr float epsilon=.00001f;
        if(emitting&&!overheated){
            heat+=dt/firingSeconds;
            if(heat>=1.f-epsilon){heat=1.f;overheated=true;}
        }else{
            heat-=dt/coolingSeconds;
            if(heat<=epsilon){heat=0.f;overheated=false;}
        }
    }
};
}

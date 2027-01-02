// Vereiste 13: 13. correct protections (for header files)
// Voorkomt dat dit headerbestand meermaals wordt verwerkt.
#pragma once
#include <cmath>

namespace AnnihilationProtocol {
constexpr float pi = 3.14159265358979323846f;
struct Vec { float x = 0, y = 0; };
// Vereiste 33: 33. correct usage of inline function
// Tanks en projectielen delen de richtingsberekening. inline laat dezelfde definitie uit deze header in meerdere vertaaleenheden toe.
inline Vec forward(float angle) {
    return {std::sin(angle*pi/180), -std::cos(angle*pi/180)};
}
// A local coordinate uses +x to the right and +y towards the parent's front.
struct Transform2D {
    Vec position;
    float angle=0, scale=1;
    Vec point(Vec local) const {
        const auto f=forward(angle), r=forward(angle+90.f);
        return {position.x+scale*(r.x*local.x+f.x*local.y),
                position.y+scale*(r.y*local.x+f.y*local.y)};
    }
};
}

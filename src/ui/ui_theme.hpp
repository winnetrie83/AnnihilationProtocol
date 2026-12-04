#pragma once
#include "raylib.h"
namespace UI::Theme {
// Black & Orange palette selected in the interactive lobby designer.
inline constexpr Color background{24,25,28,255}; // #18191C
inline constexpr Color panel{53,52,56,255}; // #353438
inline constexpr Color header{169,78,39,255}; // #A94E27
inline constexpr Color edge{119,106,96,255}; // #776A60
inline constexpr Color row{38,37,41,255}; // #262529
inline constexpr Color text{249,244,235,255}; // #F9F4EB
inline constexpr Color muted{194,185,174,255}; // #C2B9AE
inline constexpr Color button{93,86,81,255}; // #5D5651
inline constexpr Color ready{50,140,94,255}; // #328C5E
inline constexpr Color start{216,123,43,255}; // #D87B2B
inline constexpr Color download{57,141,173,255}; // #398DAD
inline constexpr Color glow{255,164,89,255}; // #FFA459
inline constexpr float glowStrength = .45f;
inline constexpr bool same(Color a,Color b){return a.r==b.r&&a.g==b.g&&a.b==b.b&&a.a==b.a;}
}

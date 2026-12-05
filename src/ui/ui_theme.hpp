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
inline constexpr Color info{130,200,225,255};
inline constexpr Color success{153,235,166,255};
inline constexpr Color warning{255,164,89,255};
inline constexpr Color error{245,95,85,255};
inline constexpr float glowStrength = .45f;
inline constexpr const char* name="Black & Orange";
inline constexpr const char* assetFolder="UITheme";
inline constexpr const char* mainMenuBackground="main_menu_background.png";
inline constexpr int panelBorder=20, buttonBorder=10, fieldBorder=8;
inline constexpr int headerLeft=10,headerTop=35,headerRight=10,headerBottom=9;
inline constexpr int hoverRadius=6, pressedOffset=2;
inline constexpr float modalOpacity=.65f;
inline constexpr Color friendly{100,190,255,255},hostile{255,105,95,255},parked{245,211,122,255};
inline constexpr bool same(Color a,Color b){return a.r==b.r&&a.g==b.g&&a.b==b.b&&a.a==b.a;}
}

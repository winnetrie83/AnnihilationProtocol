// Vereiste 13: 13. correct protections (for header files)
// Deze header mag via meerdere includes binnenkomen. De compiler verwerkt de declaraties eenmaal per vertaaleenheid.
#pragma once
#include <array>
#include <cstdint>
namespace Vehicles {
// Vereiste 37: 37. 2 useful unsigned chars or other better usage of memory efficient type
// Een kleur-ID gebruikt één byte; later bepaalt het team welke kleur wordt gebruikt.
enum class TeamColor : std::uint8_t { Blue, Red, Green, Dark, Sand, Orange, Yellow, Purple, Cyan, Pink, White, Olive, Brown, Black };
inline constexpr std::array<const char*,14> teamColorNames{{"blue","red","green","dark","sand","orange","yellow","purple","cyan","pink","white","olive","brown","black"}};
// Presentation mapping only. A future host lobby can replace this permutation.
inline std::array<std::uint8_t,14> teamColors{{0,1,2,3,4,5,6,7,8,9,10,11,12,13}};
inline std::uint8_t colorForTeam(unsigned team){return team<teamColors.size()?teamColors[team]:14;}
inline bool assignTeamColors(const std::array<std::uint8_t,14>& colors){
    std::array<bool,14> used{};for(auto c:colors){if(c>=used.size()||used[c])return false;used[c]=true;}
    teamColors=colors;return true;
}
inline TeamColor nextTeamColor(TeamColor color) {
    return static_cast<TeamColor>((static_cast<unsigned>(color)+1)%teamColorNames.size());
}
}

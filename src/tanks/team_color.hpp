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
using TeamColors = std::array<std::uint8_t,14>;

// Vereiste 12: 12. no globals, but statics if needed
// De UI en de botsingsmaskers lezen op de spelthread dezelfde kleurindeling.
// Alleen een volledige geldige permutatie mag de indeling vervangen.
class TeamPalette {
public:
    static std::uint8_t color(unsigned team) {
        return team < colors.size() ? colors[team] : 14;
    }
    static bool assign(const TeamColors& next) {
        std::array<bool,14> used{};
        for (auto color : next) {
            if (color >= used.size() || used[color]) return false;
            used[color] = true;
        }
        colors = next;
        return true;
    }
private:
    // Vereiste 35: 35. useful friend function or class
    // Alleen de tijdelijke voorvertoning mag de volledige private tabel kopiëren
    // en bij het verlaten van de scope exact die al gevalideerde waarden terugzetten.
    friend class PreviewPalette;
    inline static TeamColors colors{{0,1,2,3,4,5,6,7,8,9,10,11,12,13}};
};

class PreviewPalette {
public:
    explicit PreviewPalette(const TeamColors& preview) : saved(TeamPalette::colors) {
        TeamPalette::assign(preview);
    }
    ~PreviewPalette() { TeamPalette::colors = saved; }
    PreviewPalette(const PreviewPalette&) = delete;
    PreviewPalette& operator=(const PreviewPalette&) = delete;
private:
    TeamColors saved;
};

inline std::uint8_t colorForTeam(unsigned team) { return TeamPalette::color(team); }
inline bool assignTeamColors(const TeamColors& colors) { return TeamPalette::assign(colors); }
inline TeamColor nextTeamColor(TeamColor color) {
    return static_cast<TeamColor>((static_cast<unsigned>(color)+1)%teamColorNames.size());
}
}

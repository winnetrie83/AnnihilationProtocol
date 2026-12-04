#pragma once
#include "game_settings.hpp"
#include <filesystem>
namespace Battlefield {
// Developer builds keep the project's existing maps; packaged clients use writable app data.
inline std::filesystem::path customMapDirectory(){
    const std::filesystem::path source=ANNIHILATION_PROTOCOL_MAPS;
    if(std::filesystem::exists(source.parent_path()/"CMakeLists.txt")&&std::filesystem::exists(source.parent_path()/"src"))return source/"custom";
    return Settings::GameSettings::configPath().parent_path()/"maps"/"custom";
}
}

#pragma once
#include "game_settings.hpp"
#include "bundled_maps.hpp"

namespace Battlefield {
// Developer builds continue to edit the repository's maps. A portable build
// always uses writable app data, independent of the original build PC.
inline std::filesystem::path customMapDirectory() {
#ifndef AP_PORTABLE_RELEASE
    const std::filesystem::path source = ANNIHILATION_PROTOCOL_MAPS;
    if (std::filesystem::exists(source.parent_path() / "CMakeLists.txt") &&
        std::filesystem::exists(source.parent_path() / "src"))
        return source / "custom";
#endif
    // Do this once per process; files deleted while playing are not recreated
    // during the same session. New bundled files can be picked up on startup.
    static const auto directory = [] {
        const auto userMaps = Settings::GameSettings::configPath().parent_path() / "maps";
        const auto bundled = std::filesystem::path(GetApplicationDirectory()) / "maps";
        const bool mapsOk = seedBundledMaps(bundled / "custom", userMaps / "custom");
        const bool objectsOk = seedBundledMaps(bundled / "objects", userMaps / "objects");
        if (!mapsOk || !objectsOk)
            TraceLog(LOG_WARNING, "Could not copy all bundled maps or objects");
        return userMaps / "custom";
    }();
    return directory;
}
}

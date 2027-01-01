#pragma once
#include <filesystem>

namespace Battlefield {
// Copy only shipped JSON files. Existing user maps and prefabs are never
// overwritten. A missing bundle is harmless (e.g. a developer build).
inline bool seedBundledMaps(const std::filesystem::path& source,
                            const std::filesystem::path& destination) {
    namespace fs = std::filesystem;
    std::error_code ec;
    if (!fs::exists(source, ec)) return !ec;
    if (!fs::is_directory(source, ec)) return false;
    fs::create_directories(destination, ec);
    if (ec) return false;
    if (fs::equivalent(source, destination, ec)) return true;
    if (ec) return false;

    bool ok = true;
    fs::directory_iterator it(source, ec), end;
    while (!ec && it != end) {
        const auto& entry = *it;
        if (entry.path().extension() == ".json") {
            std::error_code fileError;
            if (entry.is_regular_file(fileError))
                fs::copy_file(entry.path(), destination / entry.path().filename(),
                              fs::copy_options::skip_existing, fileError);
            if (fileError) ok = false;
        }
        it.increment(ec);
    }
    return ok && !ec;
}
}

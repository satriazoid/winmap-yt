// config.h - persistent settings in %APPDATA%\winmap\config.json

#ifndef WINMAP_CONFIG_H
#define WINMAP_CONFIG_H

#include <string>
#include <vector>

namespace winmap {

struct Config {
    std::string skinPath;                 // path to .wsz, empty = bundled default
    double volume = 70.0;                 // 0..100
    int winX = 0, winY = 0;               // window position (0,0 = let OS place)
    bool winPlaced = false;
    bool skipOnError = false;               // auto-advance when a track fails
    std::vector<std::string> playlist;    // persisted entries (url or id)

    // Runtime-only: yt-dlp staleness warning, set at startup, not persisted.
    std::string ytdlpWarning;

    // Resolves %APPDATA%\winmap\config.json. Falls back to ./winmap.json
    // when APPDATA is unset (e.g. tests).
    static std::string DefaultPath();

    // Loads from disk. Missing file yields defaults, not an error.
    static Config Load(const std::string& path = "");
    bool Save(const std::string& path = "") const;
};

} // namespace winmap

#endif // WINMAP_CONFIG_H
// playlist.h - ordered entries with M3U8 import/export and persistence.
// Thin: the Player owns the live queue; Playlist is the on-disk document.

#ifndef WINMAP_PLAYLIST_H
#define WINMAP_PLAYLIST_H

#include <string>
#include <vector>

namespace winmap {

class Playlist {
public:
    std::vector<std::string> entries; // urls or ids, in order

    bool LoadM3U(const char* path);
    bool SaveM3U(const char* path) const;

    void Add(const std::string& url);
    void RemoveAt(size_t i);
    void Clear() { entries.clear(); }
};

} // namespace winmap

#endif // WINMAP_PLAYLIST_H
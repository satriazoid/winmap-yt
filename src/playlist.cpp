#include "playlist.h"

#include <fstream>
#include <sstream>

namespace winmap {

void Playlist::Add(const std::string& url) { entries.push_back(url); }

void Playlist::RemoveAt(size_t i) {
    if (i < entries.size()) entries.erase(entries.begin() + i);
}

bool Playlist::LoadM3U(const std::string& path) {
    std::ifstream in(path);
    if (!in) return false;
    entries.clear();
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        entries.push_back(line);
    }
    return true;
}

bool Playlist::SaveM3U(const std::string& path) const {
    std::ofstream out(path, std::ios::trunc);
    if (!out) return false;
    out << "#EXTM3U\n";
    for (const auto& e : entries) out << e << "\n";
    return static_cast<bool>(out);
}

} // namespace winmap
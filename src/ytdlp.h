// ytdlp.h - resolve YouTube URLs to audio stream URLs via yt-dlp subprocess.

#ifndef WINMAP_YTDLP_H
#define WINMAP_YTDLP_H

#include <string>
#include <vector>
#include <cstdint>

namespace winmap {

struct Track {
    std::string id;        // video id
    std::string title;
    double duration = 0;   // seconds
    std::string streamUrl; // resolved audio-only URL (empty for flat entries)
    bool live = false;
};

class Ytdlp {
public:
    // yt-dlp.exe location. Defaults to <exe dir>/tools/yt-dlp.exe.
    explicit Ytdlp(std::string exePath = "");

    // Resolve a single video/playlist URL to a full Track (with streamUrl).
    // Returns false on failure; fills err.
    bool Resolve(const std::string& url, Track& out, std::string& err);

    // List a playlist lazily: returns entries without streamUrl (fast).
    // Each entry can later be Resolve()'d by its url/id.
    bool ListPlaylist(const std::string& url, std::vector<Track>& out, std::string& err);

    // yt-dlp --version string, or "" on failure. Used for the 90-day staleness check.
    std::string Version();

    const std::string& exePath() const { return exe_; }

private:
    std::string exe_;
    // Runs yt-dlp with args, returns stdout. false on non-zero exit.
    bool Run(const std::vector<std::string>& args, std::string& stdout, std::string& err);
};

} // namespace winmap

#endif // WINMAP_YTDLP_H
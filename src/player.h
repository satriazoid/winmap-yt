// player.h - playback state machine + queue + URL refresh policy.
// Sits between the UI and Mpv/Ytdlp. Owns the "what plays next" logic and
// the 403 / network-drop recovery the design calls first-class.

#ifndef WINMAP_PLAYER_H
#define WINMAP_PLAYER_H

#include "mpv.h"
#include "ytdlp.h"

#include <string>
#include <vector>
#include <deque>
#include <chrono>

namespace winmap {

class Player {
public:
    Player(Mpv& mpv, Ytdlp& ytdlp);

    // Enqueue a URL (video or playlist). Playlist expands lazily.
    void Enqueue(const std::string& url);

    // Resolve and play a single URL now, as the current track.
    void PlayUrl(const std::string& url);

    // Drop a queued track, keeping index_ valid for the new layout.
    void RemoveAt(size_t i);

    // Controls.
    void PlayPause();
    void Next();
    void Prev();
    void Seek(double seconds);
    void SetVolume(double v);

    // Pump mpv events + drive recovery. Call once per UI frame.
    void Update();

    PlayerSnapshot State() const { return mpv_.Snapshot(); }
    const std::vector<Track>& Queue() const { return queue_; }
    size_t CurrentIndex() const { return index_; }

    bool skipOnError() const { return skipOnError_; }
    void setSkipOnError(bool v) { skipOnError_ = v; }

private:
    Mpv& mpv_;
    Ytdlp& ytdlp_;
    std::vector<Track> queue_;
    size_t index_ = 0;
    bool skipOnError_ = false;

    // 403 / expiry recovery.
    double resumePos_ = 0;
    bool awaitingResolve_ = false;

    // Network backoff.
    int retryCount_ = 0;
    std::chrono::steady_clock::time_point nextRetry_;

    void PlayIndex(size_t i);
    void ResolveAndPlay(size_t i);
    void HandleEndFile(const Mpv::EventMsg& m);
    int BackoffSeconds() const;
};

} // namespace winmap

#endif // WINMAP_PLAYER_H
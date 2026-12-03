// mpv.h - thin RAII wrapper over libmpv. One GUI thread issues commands;
// a worker thread pumps events into a lock-protected snapshot the UI reads.

#ifndef WINMAP_MPV_H
#define WINMAP_MPV_H

#include <string>
#include <vector>
#include <mutex>
#include <thread>
#include <atomic>
#include <optional>

// libmpv client handle is opaque; forward declare to avoid leaking headers.
struct mpv_handle;

namespace winmap {

enum class PlaybackState { Idle, Loading, Playing, Paused, Error };

struct PlayerSnapshot {
    PlaybackState state = PlaybackState::Idle;
    double timePos = 0;
    double duration = 0;
    double volume = 70;
    bool muted = false;
    std::string mediaTitle;
    std::string errorText;
};

class Mpv {
public:
    Mpv();
    ~Mpv();

    Mpv(const Mpv&) = delete;
    Mpv& operator=(const Mpv&) = delete;

    // Commands (GUI thread).
    void LoadFile(const std::string& url, bool replace = true);
    void SetPause(bool paused);
    void Seek(double seconds);          // absolute
    void SetVolume(double v);           // 0..100
    void SetError(const std::string& msg); // surface yt-dlp/resolve failure
    void Quit();

    // Snapshot read by the UI.
    PlayerSnapshot Snapshot() const;

    // Event types the UI cares about, drained from the worker thread.
    enum class Event { FileLoaded, EndFile, PlaybackRestart, PropertyChange, None };
    struct EventMsg {
        Event type = Event::None;
        bool hadError = false;
        std::string errorText;
    };
    std::optional<EventMsg> Poll();

    bool IsPlaying() const;

private:
    mpv_handle* h_ = nullptr;
    std::thread evThread_;
    std::atomic<bool> running_{false};

    mutable std::mutex snapMutex_;
    PlayerSnapshot snap_;

    std::mutex queueMutex_;
    std::vector<EventMsg> queue_;

    void EventLoop();
};

} // namespace winmap

#endif // WINMAP_MPV_H
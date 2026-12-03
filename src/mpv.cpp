#include "mpv.h"

#include <mpv/client.h>

#include <algorithm>

namespace winmap {

Mpv::Mpv() {
    h_ = mpv_create();
    if (!h_) return;
    mpv_set_option_string(h_, "ao", "wasapi");
    mpv_set_option_string(h_, "audio-display", "no");
    mpv_set_option_string(h_, "video", "no");
    mpv_set_option_string(h_, "cache", "yes");
    mpv_set_option_string(h_, "demuxer-max-bytes", "16MiB");
    mpv_set_option_string(h_, "demuxer-readahead-secs", "15");
    mpv_set_option_string(h_, "idle", "yes");
    mpv_initialize(h_);

    // Observe playback properties; reply userdata is the property id.
    mpv_observe_property(h_, 1, "time-pos", MPV_FORMAT_DOUBLE);
    mpv_observe_property(h_, 2, "duration", MPV_FORMAT_DOUBLE);
    mpv_observe_property(h_, 3, "pause", MPV_FORMAT_FLAG);
    mpv_observe_property(h_, 4, "volume", MPV_FORMAT_DOUBLE);
    mpv_observe_property(h_, 5, "media-title", MPV_FORMAT_STRING);

    running_ = true;
    evThread_ = std::thread([this] { EventLoop(); });
}

Mpv::~Mpv() {
    running_ = false;
    if (h_) {
        mpv_command_string(h_, "quit");
        if (evThread_.joinable()) evThread_.join();
        mpv_terminate_destroy(h_);
        h_ = nullptr;
    } else if (evThread_.joinable()) {
        evThread_.join();
    }
}

void Mpv::LoadFile(const std::string& url, bool replace) {
    if (!h_) return;
    const char* args[] = {"loadfile", url.c_str(), replace ? "replace" : "append", nullptr};
    mpv_command(h_, args);
    std::lock_guard<std::mutex> lk(snapMutex_);
    snap_.state = PlaybackState::Loading;
    snap_.errorText.clear();
}

void Mpv::SetPause(bool paused) {
    if (!h_) return;
    int flag = paused ? 1 : 0;
    mpv_set_property(h_, "pause", MPV_FORMAT_FLAG, &flag);
}

void Mpv::Seek(double seconds) {
    if (!h_) return;
    std::string t = std::to_string(seconds);
    const char* args[] = {"seek", t.c_str(), "absolute", nullptr};
    mpv_command(h_, args);
}

void Mpv::SetVolume(double v) {
    if (!h_) return;
    v = std::clamp(v, 0.0, 100.0);
    mpv_set_property(h_, "volume", MPV_FORMAT_DOUBLE, &v);
    std::lock_guard<std::mutex> lk(snapMutex_);
    snap_.volume = v;
}

void Mpv::SetError(const std::string& msg) {
    std::lock_guard<std::mutex> lk(snapMutex_);
    snap_.state = PlaybackState::Error;
    snap_.errorText = msg;
}

void Mpv::Quit() {
    if (!h_) return;
    mpv_command_string(h_, "quit");
}

PlayerSnapshot Mpv::Snapshot() const {
    std::lock_guard<std::mutex> lk(snapMutex_);
    return snap_;
}

std::optional<Mpv::EventMsg> Mpv::Poll() {
    std::lock_guard<std::mutex> lk(queueMutex_);
    if (queue_.empty()) return std::nullopt;
    EventMsg m = queue_.front();
    queue_.erase(queue_.begin());
    return m;
}

bool Mpv::IsPlaying() const {
    std::lock_guard<std::mutex> lk(snapMutex_);
    return snap_.state == PlaybackState::Playing;
}

void Mpv::EventLoop() {
    while (running_) {
        mpv_event* ev = mpv_wait_event(h_, 0.2);
        if (!ev || ev->event_id == MPV_EVENT_NONE) continue;

        switch (ev->event_id) {
            case MPV_EVENT_FILE_LOADED: {
                {
                    std::lock_guard<std::mutex> lk(snapMutex_);
                    snap_.state = PlaybackState::Playing;
                }
                std::lock_guard<std::mutex> lk(queueMutex_);
                queue_.push_back({Event::FileLoaded, false, ""});
                break;
            }
            case MPV_EVENT_END_FILE: {
                auto* end = static_cast<mpv_event_end_file*>(ev->data);
                bool err = end && end->reason == MPV_END_FILE_REASON_ERROR;
                std::string msg;
                if (err && end) msg = mpv_error_string(end->error);
                {
                    std::lock_guard<std::mutex> lk(snapMutex_);
                    snap_.state = err ? PlaybackState::Error : PlaybackState::Idle;
                    if (err) snap_.errorText = msg;
                }
                std::lock_guard<std::mutex> lk(queueMutex_);
                queue_.push_back({Event::EndFile, err, msg});
                break;
            }
            case MPV_EVENT_PLAYBACK_RESTART: {
                std::lock_guard<std::mutex> lk(queueMutex_);
                queue_.push_back({Event::PlaybackRestart, false, ""});
                break;
            }
            case MPV_EVENT_PROPERTY_CHANGE: {
                auto* pc = static_cast<mpv_event_property*>(ev->data);
                if (!pc) break;
                std::lock_guard<std::mutex> lk(snapMutex_);
                if (pc->name) {
                    std::string name(pc->name);
                    if (name == "time-pos" && pc->format == MPV_FORMAT_DOUBLE) {
                        snap_.timePos = *static_cast<double*>(pc->data);
                    } else if (name == "duration" && pc->format == MPV_FORMAT_DOUBLE) {
                        snap_.duration = *static_cast<double*>(pc->data);
                    } else if (name == "pause" && pc->format == MPV_FORMAT_FLAG) {
                        int flag = *static_cast<int*>(pc->data);
                        if (snap_.state != PlaybackState::Loading &&
                            snap_.state != PlaybackState::Error &&
                            snap_.state != PlaybackState::Idle) {
                            snap_.state = flag ? PlaybackState::Paused : PlaybackState::Playing;
                        }
                    } else if (name == "volume" && pc->format == MPV_FORMAT_DOUBLE) {
                        snap_.volume = *static_cast<double*>(pc->data);
                    } else if (name == "media-title" && pc->format == MPV_FORMAT_STRING) {
                        char* s = *static_cast<char**>(pc->data);
                        snap_.mediaTitle = (s && *s) ? s : "";
                    }
                }
                break;
            }
            default:
                break;
        }
    }
}

} // namespace winmap
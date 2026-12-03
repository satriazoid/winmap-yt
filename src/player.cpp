#include "player.h"

#include <algorithm>

namespace winmap {

Player::Player(Mpv& mpv, Ytdlp& ytdlp) : mpv_(mpv), ytdlp_(ytdlp) {}

void Player::Enqueue(const std::string& url) {
    // Heuristic: a playlist URL yields many entries; resolve lazily.
    std::string err;
    std::vector<Track> listed;
    if (ytdlp_.ListPlaylist(url, listed, err) && listed.size() > 1) {
        for (const auto& t : listed) queue_.push_back(t);
    } else {
        Track t;
        t.id = url;
        t.streamUrl = url; // may be a direct url; Resolve() replaces it
        queue_.push_back(t);
    }
    // Auto-play the first track when the queue was empty before this add.
    if (index_ == 0 && mpv_.Snapshot().state == PlaybackState::Idle) {
        ResolveAndPlay(index_);
    }
}

void Player::PlayUrl(const std::string& url) {
    Track t;
    t.id = url;
    t.streamUrl = url;
    queue_.push_back(t);
    ResolveAndPlay(queue_.size() - 1);
}

void Player::RemoveAt(size_t i) {
    if (i >= queue_.size()) return;
    queue_.erase(queue_.begin() + i);
    if (queue_.empty()) {
        index_ = 0;
        return;
    }
    // Keep index_ pointing at the same track after the shift.
    if (i < index_) {
        --index_;
    } else if (i == index_) {
        if (index_ >= queue_.size()) index_ = queue_.size() - 1;
    }
}

void Player::PlayPause() {
    PlayerSnapshot s = mpv_.Snapshot();
    if (s.state == PlaybackState::Playing) {
        mpv_.SetPause(true);
    } else if (s.state == PlaybackState::Paused) {
        mpv_.SetPause(false);
    } else if (!queue_.empty()) {
        ResolveAndPlay(index_);
    }
}

void Player::Next() {
    if (queue_.empty()) return;
    size_t n = (index_ + 1) % queue_.size();
    ResolveAndPlay(n);
}

void Player::Prev() {
    if (queue_.empty()) return;
    size_t n = (index_ == 0) ? queue_.size() - 1 : index_ - 1;
    ResolveAndPlay(n);
}

void Player::Seek(double seconds) { mpv_.Seek(seconds); }
void Player::SetVolume(double v) { mpv_.SetVolume(v); }

void Player::ResolveAndPlay(size_t i) {
    index_ = i;
    Track& t = queue_[i];
    if (t.streamUrl.empty() || t.id.size() > 11) {
        std::string err;
        Track resolved;
        std::string query = t.id.empty() ? t.streamUrl : "https://www.youtube.com/watch?v=" + t.id;
        if (ytdlp_.Resolve(query, resolved, err)) {
            t = resolved;
        } else {
            // Surface the resolver failure in the status line instead of silence.
            mpv_.SetError(err.empty() ? "yt-dlp resolve failed" : err);
            return;
        }
    }
    resumePos_ = 0;
    retryCount_ = 0;
    mpv_.LoadFile(t.streamUrl, true);
}

void Player::PlayIndex(size_t i) { ResolveAndPlay(i); }

void Player::Update() {
    while (auto ev = mpv_.Poll()) {
        switch (ev->type) {
            case Mpv::Event::FileLoaded:
                retryCount_ = 0;
                break;
            case Mpv::Event::EndFile:
                HandleEndFile(*ev);
                break;
            case Mpv::Event::PlaybackRestart:
                break;
            default:
                break;
        }
    }

    // Network backoff retry.
    if (retryCount_ > 0 && !queue_.empty()) {
        auto now = std::chrono::steady_clock::now();
        if (now >= nextRetry_) {
            Track& t = queue_[index_];
            if (!t.streamUrl.empty()) {
                mpv_.LoadFile(t.streamUrl, true);
                if (resumePos_ > 0) mpv_.Seek(resumePos_);
            }
            nextRetry_ = now + std::chrono::seconds(BackoffSeconds());
        }
    }
}

void Player::HandleEndFile(const Mpv::EventMsg& m) {
    if (!m.hadError) {
        // Natural end -> advance.
        if (!queue_.empty()) Next();
        return;
    }
    // Error. 403 / expiry -> re-resolve once, resume at last pos.
    PlayerSnapshot s = mpv_.Snapshot();
    resumePos_ = s.timePos;
    std::string e = m.errorText;
    bool expiry = e.find("403") != std::string::npos ||
                  e.find("Forbidden") != std::string::npos ||
                  e.find("expired") != std::string::npos;
    if (expiry && !awaitingResolve_ && !queue_.empty()) {
        awaitingResolve_ = true;
        Track& t = queue_[index_];
        std::string id = t.id;
        t.streamUrl.clear();
        ResolveAndPlay(index_);
        awaitingResolve_ = false;
        if (resumePos_ > 0) mpv_.Seek(resumePos_);
        return;
    }
    // Otherwise treat as network: backoff.
    retryCount_++;
    nextRetry_ = std::chrono::steady_clock::now() + std::chrono::seconds(BackoffSeconds());
    if (skipOnError_ && !queue_.empty()) {
        retryCount_ = 0;
        Next();
    }
}

int Player::BackoffSeconds() const {
    int s = 2;
    for (int i = 1; i < retryCount_ && s < 60; ++i) s *= 2;
    return std::min(s, 60);
}

} // namespace winmap
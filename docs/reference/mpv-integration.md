# mpv Integration — winmapyt

## Handle lifecycle

```cpp
Mpv::Mpv() {
  h = mpv_create();
  mpv_set_option_string(h, "ao", "wasapi");
  mpv_set_option_string(h, "audio-display", "no");
  mpv_set_option_string(h, "video", "no");
  mpv_set_option_string(h, "cache", "yes");
  mpv_set_option_string(h, "demuxer-max-bytes", "16MiB");
  mpv_set_option_string(h, "demuxer-readahead-secs", "15");
  mpv_initialize(h);
  eventThread = std::thread([this]{ loop(); });
}
~Mpv() { running=false; mpv_command(h, "quit"); join; mpv_terminate_destroy(h); }
```

## Event loop (worker thread)

`mpv_wait_event(h, 200)` in a loop. Push `mpv_event` into `std::queue` guarded by mutex. UI drains via `poll()` returning `std::optional<Event>`.

Events of interest:
- `MPV_EVENT_FILE_LOADED` → state Playing
- `MPV_EVENT_END_FILE` → check `error`; 403 → player re-resolve
- `MPV_EVENT_PROPERTY_CHANGE` (observe `time-pos`, `duration`, `pause`, `volume`) → update snapshot
- `MPV_EVENT_PLAYBACK_RESTART` → clear loading

## Properties observed

| mpv prop | type | use |
|----------|------|-----|
| `time-pos` | double | seek bar, resume-after-403 |
| `duration` | double | total time |
| `pause` | flag | play/pause |
| `volume` | double | volume slider 0-100 |
| `media-title` | string | now playing |

Observe with `mpv_observe_property(h, replyId, "time-pos", MPV_FORMAT_DOUBLE)`.

## Commands used

| command | args | use |
|---------|------|-----|
| `loadfile` | `<url>` `replace` | play track |
| `set` `pause` | `yes`/`no` | toggle |
| `seek` | `<secs>` `absolute` | seek bar / arrows |
| `set` `volume` | `<0-100>` | volume |
| `quit` | — | shutdown |

## Threading contract

- Only GUI thread touches ImGui / D3D11 device.
- mpv handle touched from GUI thread for commands/props; event thread only reads events.
- State snapshot (`std::mutex`) shared: UI reads `Player::state()`, `time-pos`, etc.

## Error handling

`END_FILE` with `error` set:
- `MPV_ERROR_LOADING_FAILED` / HTTP 403 → re-resolve (see player).
- Network unreachable (`MPV_ERROR_NETWORK`) → exponential backoff 2,4,8..60s, `loadfile` again.

## Audio

libmpv opens WASAPI shared-mode by default. No SDL, no custom ring buffer. `audio-display=no` avoids mpv's own overlay.

## Seeking over HTTP

mpv issues HTTP range requests via FFmpeg's http protocol. Arbitrary seek works without app involvement. No re-resolve needed for seek; only for expiry (403).
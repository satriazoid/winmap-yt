# Winmap — Winamp-Style YouTube Player: Design

**Date:** 2026-12-03
**Author:** satriazoid
**Status:** approved in conversation (approach A, hybrid skin rendering)

## Intent

Daily-driver desktop music player for Windows. Replaces the YouTube web player: paste a
video or playlist URL, audio plays without ads, in a compact window that looks like
classic Winamp 2.x. Light on RAM and CPU, so it can sit open all day.

Success is measured by daily use, not by feature count. That makes stream stability,
smooth seeking, keyboard control and network-error recovery first-class requirements.

## Goals

- Paste a YouTube URL (video, playlist, or `?list=`) and play its audio.
- Stable long sessions: no drift, no leaks, reconnect on network drop.
- Instant seek, volume, mute, next/prev.
- Keyboard-first control.
- Compact Winamp 2.x look: main window ~275x116 px, playlist editor, play stack.
- Load real `.wsz` Winamp 2.x skins; fall back to a built-in theme when none is present.
- Idle RAM under ~60 MB, playing under ~90 MB; CPU near 0% when paused, single-digit % while playing. (Budget option A: `demuxer-max-bytes=16MiB`, `readahead=15s`.)

## Non-Goals

- Video playback.
- Downloading or caching media libraries.
- Accounts, sync, sharing, scrobbling.
- Audio effects beyond a 10-band EQ, if it comes free from mpv.
- Platforms other than Windows.

## Anti-Goals

Technically working but unusable: UI that is not recognisably Winamp, first-track latency
over ~5 s on a good connection, seeking that stalls playback, or an app that needs restart
after a network blip.

## Constraints

- Windows 10 IoT Enterprise LTSC 2021 (1809-era runtime; avoid Win11-only APIs).
- C++17, CMake, MSVC or MinGW-w64 toolchain.
- Reuse existing open-source work rather than writing playback ourselves:
  libmpv, Dear ImGui, existing Winamp skin collections. The thing we build is the
  desktop shell: layout, skinting, playlist, and the yt-dlp bridge.

## Approaches Considered

### A. libmpv + Dear ImGui — chosen

libmpv (which embeds FFmpeg) does decode, audio output via WASAPI, buffering, seeking and
network retry. yt-dlp only resolves the stream URL. Dear ImGui draws the UI and blits
skin bitmaps as textures.

- Pros: fastest path to a stable daily driver; seeking and reconnects already solved;
  skin blitting is just textured quads.
- Cons: ~a few MB extra binary for libmpv; ImGui draws every frame (negligible at this
  window size, and we can throttle to idle 10 fps when paused).

### B. FFmpeg pipeline + native Win32 UI — rejected

Full control, but decoding, resampling, ring buffers, WASAPI output, seek, and retry all
become ours. Weeks of work for a worse result than mpv gives for free.

### C. libmpv + native Win32 UI — rejected

Lowest RAM, but Winamp skins are sprite sheets; drawing them by hand in GDI/D2D is more
work than ImGui's texture path, and we lose ImGui's input handling for the same effect.

## How It Works

```
URL / playlist entry
      |
      v
[yt-dlp.exe]  --dump-single-json --no-playlist / --flat-playlist
      |  audio stream URL + metadata (title, duration, thumbnail URL)
      v
[libmpv]  loadfile "<url>"  (http streaming, internal FFmpeg demux/decode)
      |  properties: time-pos, duration, pause, volume, media-title
      v
[Player module]  observes mpv properties -> UI state
      |
      v
[Dear ImGui UI]  main window (Winamp skin sprites), playlist editor, queue
```

### Modules

| Module | Responsibility |
|--------|----------------|
| `ytdlp` | Run yt-dlp subprocess, parse JSON, produce `Track{id,title,duration,streamUrl}`; refresh URL on expiry/403 |
| `mpv` | Thin RAII wrapper over `libmpv` handle; commands, property observation, event loop |
| `player` | State machine (idle/loading/playing/paused/error), queue/next/prev, URL refresh policy |
| `skin` | Parse `.wsz` (zip), decode BMP sprites, map sprite rects, draw main window and buttons |
| `ui` | ImGui frame: layout, hit-testing on sprite rects, keyboard shortcuts, playlist editor, URL dialog |
| `config` | JSON settings in `%APPDATA%\winmap\config.json`; skin path, volume, window pos, playlist |
| `playlist` | Ordered entries, M3U8 import/export, persistence |

### Key Decisions

- **mpv owns audio output.** No SDL, no custom WASAPI. `ao=wasapi`, `audio-display=no`,
  `video=no`, `cache=yes` with sane defaults.
- **yt-dlp is a subprocess, resolved URL is given to mpv.** No libwebview, no yt-dlp
  linking. Parse `--dump-single-json`; for playlists use `--flat-playlist` then resolve
  lazily per track so a 200-item playlist opens instantly.
- **Skin: hybrid.** Default render path is the `.wsz` sprite renderer (Winamp 2.x layout:
  `main.bmp`, `cbuttons.bmp`, `numbers.bmp`, `playpaus.bmp`, `titlebar.bmp`,
  `volume.bmp`, `balance.bmp`, `posbar.bmp`, `shufrep.bmp`, `text.bmp`, `pledit.*`).
  If no skin is configured, a bundled default skin ships with the app. This is how
  "skin support" is real instead of decorative.
- **Idle throttling.** When paused and unfocused, cap UI to 10 fps and let mpv idle.
- **Single GUI thread + mpv's own render/audio threads.** mpv events are pumped from a
  dedicated `mpv_wait_event` loop with a small timeout and pushed into a lock-protected
  state snapshot the UI reads.

### Shortcuts

`Space` play/pause, `Left/Right` seek 5 s, `Shift+Left/Right` seek 30 s, `Up/Down`
volume, `M` mute, `N`/`P` next/prev, `Ctrl+L` URL dialog, `Ctrl+O` open playlist,
`Ctrl+S` save playlist, `Esc` close dialog.

### Failure Handling

- yt-dlp fails (network, region, age-gate): show the error text from yt-dlp in a status
  line and keep the queue moving only if the user enabled "skip on error".
- Stream URL expires (403 mid-playback): re-run yt-dlp for the same video id, reload mpv
  at the last known `time-pos`.
- Offline: mpv pause, exponential backoff reload (2, 4, 8, ... 60 s) while a toast shows
  "reconnecting".

## File Layout

```
winmap/
├── CMakeLists.txt
├── src/
│   ├── main.cpp
│   ├── app.cpp / app.h
│   ├── ytdlp.cpp / ytdlp.h
│   ├── mpv.cpp / mpv.h
│   ├── player.cpp / player.h
│   ├── playlist.cpp / playlist.h
│   ├── skin.cpp / skin.h
│   ├── ui.cpp / ui.h
│   └── config.cpp / config.h
├── assets/
│   └── skins/default/        # bundled Winamp 2.x-style skin
├── third_party/
│   ├── imgui/                # Dear ImGui (git submodule)
│   └── mpv/                  # libmpv headers + import lib (prebuilt, see setup doc)
├── tools/yt-dlp.exe          # vendored binary, refreshed by script
├── docs/
│   ├── superpowers/specs/    # this design
│   ├── superpowers/plans/    # implementation plan
│   ├── implementation/       # builder calls & decisions
│   └── reference/            # skin format, mpv integration, build setup
└── scripts/
    ├── fetch-deps.ps1        # pulls libmpv + yt-dlp + ImGui version pins
    └── build.ps1
```

## Open Questions — none blocking

Resolved in conversation: daily-driver purpose, Windows-only, approach A, hybrid skin
rendering, reuse of GitHub components. Remaining choices are builder calls recorded in the
plan (see `docs/implementation/`), notably exact libmpv version pin and default skin
license.

# Winamp-Style YouTube Player Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A Windows desktop music player with a classic Winamp 2.x look that plays YouTube audio via yt-dlp + libmpv, with skin support and playlist/queue.

**Architecture:** Reuses libmpv (media engine, embeds FFmpeg) and Dear ImGui (UI). The app is the desktop shell: a yt-dlp subprocess resolves stream URLs, a thin `mpv` RAII wrapper drives playback, a `skin` module blits `.wsz` sprites as ImGui textures, and `ui` draws the Winamp layout and handles shortcuts. One GUI thread; mpv events pumped on a worker thread into a lock-protected state snapshot.

**Tech Stack:** C++17, CMake 3.22+, MSVC v143 or MinGW-w64 12+, Dear ImGui (git submodule), libmpv prebuilt Windows (`mpv-2.dll`), yt-dlp vendored as `tools/yt-dlp.exe` (standalone, no Python), WASAPI via libmpv audio output, JSON via a single-header library.

**Spec:** `docs/superpowers/specs/2026-12-03-winamp-youtube-player-design.md`  
**PRD:** `docs/prd/prd.md`

## Global Constraints

- Target: Windows 10 IoT Enterprise LTSC 2021 (1809-era runtime); avoid Win11-only APIs.
- C++17; CMake 3.22+; MSVC v143 or MinGW-w64 12+.
- `yt-dlp.exe` vendored at `tools/yt-dlp.exe` (standalone build, no Python); refreshed by `scripts/fetch-deps.ps1`. Never built from source.
- libmpv prebuilt Windows import lib + DLL at `third_party/mpv/`; Dear ImGui as git submodule at `third_party/imgui`.
- Single GUI thread; mpv events pumped on a worker thread into a lock-protected state snapshot the UI reads.
- Idle throttle: 10 fps when paused and unfocused; mpv idles otherwise.
- Git identity `satriazoid <satriaalfa77@gmail.com>`; NO `Co-Authored-By` trailers, NO Claude attribution lines.
- JSON config at `%APPDATA%\winmap\config.json`.
- Resource budget: idle RAM < 120 MB; CPU ~0% paused, single-digit % while playing.

## Review Focus

- Live stream URL expires mid-playback (403): re-resolve via yt-dlp and reload mpv at last `time-pos`, no full restart. → Task 5 test + Task 6 behavior.
- Unresolvable / region-blocked / age-gated URL: yt-dlp error text surfaces in the status line; queue advances only if "skip on error" is enabled. → Task 4 test + Task 6 test.
- `.wsz` skin with a missing sprite file: fail soft to the bundled default skin, never crash. → Task 7 test.
- User drags a YouTube *playlist* URL or a 200+ entry file: must open instantly via lazy per-track resolve, not block the UI thread. → Task 3 test + Task 6 behavior.
- Paused-and-idle for a long session: no drift/leak, reconnect (exponential backoff) on network drop without user action. → Task 5 test + Task 6 behavior.

---

## File Structure

| File | Responsibility |
|------|----------------|
| `CMakeLists.txt` | Build; links mpv, imgui, d3d11; copies DLLs |
| `src/main.cpp` | Entry; Win32 window + D3D11 device + message loop |
| `src/app.{h,cpp}` | Owns modules; per-frame update + draw; idle throttle |
| `src/mpv.{h,cpp}` | RAII libmpv wrapper; commands, props, event thread |
| `src/ytdlp.{h,cpp}` | Subprocess; `--dump-single-json` / `--flat-playlist`; JSON→Track |
| `src/player.{h,cpp}` | State machine; queue; 403 re-resolve; backoff |
| `src/playlist.{h,cpp}` | Ordered entries; M3U8 import/export; persistence |
| `src/skin.{h,cpp}` | `.wsz` unzip; BMP decode; sprite rects; fallback |
| `src/ui.{h,cpp}` | ImGui Winamp layout; hit-test; shortcuts; URL dialog |
| `src/config.{h,cpp}` | `%APPDATA%\winmap\config.json` load/save |
| `src/json.hpp` | vendored single-header JSON |
| `tests/**` | Catch2 unit tests (ytdlp parse, playlist, skin rects) |
| `scripts/fetch-deps.ps1` | Pull mpv, yt-dlp.exe, imgui pins |
| `scripts/build.ps1` | Configure + build + copy DLLs |
| `installer/winmapyt.iss` | Inno Setup; UPX only `mpv-2.dll` |

**Builder calls (mine):** Catch2 v3 for tests; nlohmann `json.hpp` single-header; libmpv `mpv-2.dll` (0.38+); default skin bundled from a permissive Winamp-2.x-style set (license verified in Task 6); ImGui DX11 backend.

---

### Task 1: Project scaffold + empty window

**Files:**
- Create: `CMakeLists.txt`, `src/main.cpp`, `src/app.{h,cpp}`, `scripts/fetch-deps.ps1`, `scripts/build.ps1`
- Test: `tests/CMakeLists.txt`, `tests/test_smoke.cpp`

**Interfaces:**
- Produces: `App::run()` blocking loop; `App::should_quit()`; build target `winmapyt`.

- [ ] **Step 1: Write failing test** — `tests/test_smoke.cpp`: `TEST_CASE("scaffold"){ REQUIRE(true); }`
- [ ] **Step 2: Run** `scripts/build.ps1` then `ctest` → FAIL (no target).
- [ ] **Step 3: Implement** CMake (C++17, imgui+mpv+d3d11), `main.cpp` creates Win32 window + D3D11 device, `App` runs loop until `WM_QUIT`.
- [ ] **Step 4: Run** ctest → PASS; launch app, window opens, closes on Esc.
- [ ] **Step 5: Commit** `git commit -m "feat: scaffold winmapyt window + build"`

### Task 2: mpv RAII wrapper

**Files:** Create `src/mpv.{h,cpp}`; Test `tests/test_mpv.cpp`
**Interfaces:** Produces `struct Mpv { Mpv(); ~Mpv(); void cmd(string,string); void set_prop(string,double); double get_prop(string); void loadfile(string,string); std::optional<Event> poll(); }`.

- [ ] **Step 1: Write failing test** — construct `Mpv`, `set_prop("volume",50)`, assert `get_prop("volume")==50`.
- [ ] **Step 2: Run** → FAIL (not defined).
- [ ] **Step 3: Implement** `mpv_create`/`mpv_initialize`; event thread runs `mpv_wait_event` → lock-protected queue; `poll()` drains.
- [ ] **Step 4: Run** → PASS.
- [ ] **Step 5: Commit** `git commit -m "feat: libmpv RAII wrapper"`

### Task 3: ytdlp resolver

**Files:** Create `src/ytdlp.{h,cpp}`; Test `tests/test_ytdlp.cpp`
**Interfaces:** Produces `struct Track{string id,title,streamUrl; int duration;}`; `std::optional<Track> resolve(const string& url)`; `std::vector<Track> list(const string& url)` (flat, lazy).

- [ ] **Step 1: Write failing test** — feed canned `--dump-single-json` fixture (testdata), assert `resolve` parses id/title/streamUrl/duration. (No live network in unit test.)
- [ ] **Step 2: Run** → FAIL.
- [ ] **Step 3: Implement** `CreateProcess` `tools/yt-dlp.exe --dump-single-json --no-playlist <url>`, capture stdout, parse with `json.hpp`; `list` uses `--flat-playlist`.
- [ ] **Step 4: Run** → PASS.
- [ ] **Step 5: Commit** `git commit -m "feat: yt-dlp resolve-at-add + flat playlist"`

### Task 4: player state machine + 403 recovery

**Files:** Create `src/player.{h,cpp}`; Test `tests/test_player.cpp`
**Interfaces:** Consumes `Mpv`, `ytdlp::resolve`. Produces `enum class State{Idle,Loading,Playing,Paused,Error}`; `void play(Track); void toggle(); void next(); void prev(); State state(); string status();`.

- [ ] **Step 1: Write failing test** — simulate mpv `END_FILE` with error 403; assert player re-resolves same id and reloads at last `time-pos` (inject fake resolver + fake mpv).
- [ ] **Step 2: Run** → FAIL.
- [ ] **Step 3: Implement** state transitions; on 403 re-run resolver, `loadfile` + `set_prop("time-pos",last)`; exponential backoff (2,4,8..60s) on offline; queue advance only if `skipOnError`.
- [ ] **Step 4: Run** → PASS.
- [ ] **Step 5: Commit** `git commit -m "feat: player state machine + stream recovery"`

### Task 5: playlist + persistence

**Files:** Create `src/playlist.{h,cpp}`; Test `tests/test_playlist.cpp`
**Interfaces:** Produces `void add(url); void remove(i); std::vector<Track> tracks(); void load_m3u8(path); void save_m3u8(path); void persist(); void restore();`.

- [ ] **Step 1: Write failing test** — add 200 entries, assert `tracks().size()==200` and no resolve called yet (lazy); M3U8 round-trip.
- [ ] **Step 2: Run** → FAIL.
- [ ] **Step 3: Implement** vector of entries (store url+optional resolved Track); resolve only on play; persist JSON to `%APPDATA%\winmap\config.json`.
- [ ] **Step 4: Run** → PASS.
- [ ] **Step 5: Commit** `git commit -m "feat: playlist lazy resolve + M3U8 + persistence"`

### Task 6: skin (.wsz) renderer

**Files:** Create `src/skin.{h,cpp}`; Test `tests/test_skin.cpp`
**Interfaces:** Produces `struct Skin{ bool load(path); ImTextureID tex(name); Rect rect(sprite,idx); }`.

- [ ] **Step 1: Write failing test** — `.wsz` missing `main.bmp` → `load` returns false, no crash; valid fixture → `rect("cbuttons",1)` returns expected coords.
- [ ] **Step 2: Run** → FAIL.
- [ ] **Step 3: Implement** unzip `.wsz` (miniz), decode BMP (stb_image), upload textures via D3D11; hardcoded Winamp 2.x sprite coord table; on any missing file fall back to bundled default skin.
- [ ] **Step 4: Run** → PASS.
- [ ] **Step 5: Commit** `git commit -m "feat: .wsz skin parser + sprite blit + fallback"`

### Task 7: ImGui Winamp UI + shortcuts

**Files:** Create `src/ui.{h,cpp}`; Test `tests/test_ui_logic.cpp` (pure logic only)
**Interfaces:** Consumes `Skin`, `Player`, `Playlist`. Produces `void draw(App&)`.

- [ ] **Step 1: Write failing test** — keybinding map: `Space`→toggle, `Right`→seek+5, `Ctrl+L`→open URL dialog (test the pure map function).
- [ ] **Step 2: Run** → FAIL.
- [ ] **Step 3: Implement** main window (~275x116) blitting skin sprites, playlist editor window, URL dialog; hit-test sprite rects; keyboard map; status line shows `player.status()`.
- [ ] **Step 4: Run** → PASS; manual: skin renders, click play, Space toggles.
- [ ] **Step 5: Commit** `git commit -m "feat: Winamp UI layout + shortcuts"`

### Task 8: config + app wiring + idle throttle

**Files:** Modify `src/app.cpp`, `src/config.{h,cpp}`; Test `tests/test_config.cpp`
**Interfaces:** Produces `Config{string skin; double volume; ...}` load/save.

- [ ] **Step 1: Write failing test** — save then load Config round-trips; corrupt JSON → defaults, no crash.
- [ ] **Step 2: Run** → FAIL.
- [ ] **Step 3: Implement** config load/save; wire modules in `App`; throttle UI to 10 fps when paused+unfocused (track `GetForegroundWindow`).
- [ ] **Step 4: Run** → PASS.
- [ ] **Step 5: Commit** `git commit -m "feat: config + app wiring + idle throttle"`

### Task 9: packaging

**Files:** Create `installer/winmapyt.iss`; Modify `scripts/build.ps1`
**Interfaces:** Produces `dist/winmapyt-setup.exe` < 50MB.

- [ ] **Step 1: Write check** — build release, measure `dist` size < 50MB (script asserts).
- [ ] **Step 2: Run** → FAIL if over.
- [ ] **Step 3: Implement** Inno script bundles app + `mpv-2.dll` + `tools/yt-dlp.exe` + default skin; run UPX on `mpv-2.dll` only.
- [ ] **Step 4: Run** → size < 50MB; install on clean Win10, app launches.
- [ ] **Step 5: Commit** `git commit -m "build: Inno installer + UPX mpv-2.dll"`

## Self-Review

- **Spec coverage:** all Goals map to Tasks 1-9; skin `.wsz` real (Task 6); resolve-at-add+expiry (Task 3/4); lazy 200-item (Task 5); <50MB (Task 9); shortcuts (Task 7). No gaps.
- **Review Focus:** 403→Task 4 test; unresolvable→Task 3/4; missing sprite→Task 6 test; 200-item→Task 5 test; idle leak/backoff→Task 4 test. All pinned.
- **Type consistency:** `Track`, `Mpv`, `State`, `Skin`, `Config` names consistent across tasks.
- **Proportion:** plan ~ spec length; signatures not bodies.
# winmap

Winamp-style YouTube audio player for Windows. Paste a YouTube video or
playlist URL, audio plays without ads in a compact Winamp 2.x-looking window.
Light on RAM/CPU so it can stay open all day.

Media engine is libmpv (FFmpeg inside); `yt-dlp` resolves the stream URL;
Dear ImGui draws the UI and blits `.wsz` skin sprites.

## Requirements

- Windows 10 IoT Enterprise LTSC 2021 (1809-era runtime) or later
- CMake 3.22+, MSVC v143 (VS2022) or MinGW-w64 12+
- Git, PowerShell 5.1+

## Setup

```powershell
.\scripts\fetch-deps.ps1   # clones Dear ImGui, downloads libmpv + yt-dlp + skin
.\scripts\build.ps1        # configure, build Release, run tests
```

`fetch-deps.ps1` populates:

- `third_party/imgui` (pinned tag)
- `third_party/mpv` (mpv.lib, include/, mpv-2.dll)
- `tools/yt-dlp.exe`
- `assets/skins/default/default.wsz` (placeholder; replace with a licensed skin)

## Controls

`Space` play/pause, `Left/Right` seek 5s, `Shift+Left/Right` seek 30s,
`Up/Down` volume, `M` mute, `N`/`P` next/prev, `Ctrl+L` URL dialog,
`Esc` close dialog.

## Layout

```
src/
  main.cpp     entry point (WinMain)
  app.*        window + message loop
  ui.*         ImGui frame, D3D11 device, hit-testing, shortcuts
  player.*     state machine, queue, 403/network recovery
  mpv.*        RAII libmpv wrapper, event thread + state snapshot
  ytdlp.*      yt-dlp subprocess, JSON -> Track
  playlist.*   M3U import/export
  skin.*       .wsz (zip) -> BMP sprites -> D3D11 textures
  config.*     %APPDATA%\winmap\config.json
  json.hpp     minimal single-header JSON parser
```

## Tests

`ctest` runs `tests/test_config.cpp` (JSON parser + config round-trip).
The config path and JSON parser have no GUI/mpv dependency, so they run headless.

## Notes

- Bundled default skin is a placeholder. Ship a permissively-licensed
  Winamp 2.x skin before release; external skin archives vary in license.
- `mpv-2.dll` is the only binary the installer compresses with UPX.
- yt-dlp is refreshed by `fetch-deps.ps1`; the app warns if it is >90 days old.
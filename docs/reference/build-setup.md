# Build Setup — winmapyt

## Prerequisites (target: Windows 10 IoT LTSC 2021)

| Tool | Version | Notes |
|------|---------|-------|
| CMake | 3.22+ | generator: "Visual Studio 17 2022" or Ninja |
| MSVC | v143 (VS2022) | or MinGW-w64 12+ |
| Git | any | for submodules |
| PowerShell | 5.1+ | scripts use it |
| Inno Setup | 6.x | installer |
| UPX | 4.x | compress mpv-2.dll only |

## Dependency acquisition

Run once:

```powershell
.\scripts\fetch-deps.ps1
```

This script:

1. Clones Dear ImGui into `third_party/imgui` (pinned commit).
2. Downloads libmpv Windows build (`mpv-2.dll` + headers + `.lib`) into `third_party/mpv/`. Pinned version: **mpv 0.38.0** (shinchiro builds). URL template in script.
3. Downloads standalone `yt-dlp.exe` into `tools/yt-dlp.exe`. Pinned: latest release at fetch time.
4. Downloads default skin `.wsz` (Winamp 2.x style, permissive license) into `assets/skins/default/`.

All downloads verify SHA256 against a checked-in `scripts/checksums.txt`.

## libmpv pin

- File: `third_party/mpv/mpv-2.dll` (~40MB) + `mpv.lib` + `include/mpv/`.
- Source: https://github.com/shinchiro/mpv-winbuild-cmake/releases ( LGPL ).
- After build, `build.ps1` copies `mpv-2.dll` next to the exe.
- Installer runs `upx --best` on `mpv-2.dll` only (→ ~17MB). `yt-dlp.exe` stays uncompressed.

## yt-dlp pin

- `tools/yt-dlp.exe` standalone (no Python). Source: yt-dlp/yt-dlp releases.
- App never builds it. `fetch-deps.ps1` refreshes it. App shows status-line warning if `yt-dlp --version` older than 90 days.

## Dear ImGui

- Submodule `third_party/imgui`, pinned tag `v1.90.4` (docking branch not needed).
- Backends compiled: `imgui_impl_win32.cpp` + `imgui_impl_dx11.cpp`.

## CMake configure

```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64 -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
.\scripts\build.ps1   # copies DLLs, runs tests
```

`build.ps1` also runs `ctest --output-on-failure` and asserts `dist` size < 50MB after packaging.

## Directory layout after fetch

```
third_party/imgui/        # git submodule
third_party/mpv/
  include/mpv/client.h ...
  mpv.lib
  mpv-2.dll
tools/yt-dlp.exe
assets/skins/default/main.bmp ...
```

## CI notes

- No CI required for v1. `build.ps1` is the single entry point.
- If added later: GitHub Actions windows-latest, cache `third_party/`, run `build.ps1` + `ctest`.
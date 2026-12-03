# Implementation Notes — winmapyt

Builder calls & decisions locked during planning. Reference for executors.

## Decisions (mine, not user's)

| Area | Call | Reason |
|------|------|--------|
| Test framework | Catch2 v3 | header-friendly, C++17, single-header option |
| JSON | nlohmann `json.hpp` single-header | no lib link, vendored at `src/json.hpp` |
| libmpv | `mpv-2.dll` 0.38.0 (shinchiro) | WASAPI, stable, LGPL |
| ImGui backend | Win32 + DX11 | ships with Windows, no runtime |
| Default skin | permissive Winamp 2.x-style set | license verified Task 6 |
| yt-dlp | standalone exe, resolve-at-add | no Python dep |
| Packaging | Inno Setup + UPX mpv-2.dll only | ~37MB, AV-safe |

## Task order rationale

1. Scaffold → window opens (walking skeleton).
2. mpv wrapper → can play a file (no UI yet).
3. ytdlp → resolve URL (unit-testable with fixture, no network).
4. player → state + 403 recovery (fake mpv/resolver injected).
5. playlist → lazy + M3U8 + persist.
6. skin → .wsz parse + fallback.
7. ui → layout + shortcuts.
8. config + wiring + throttle.
9. packaging → <50MB assert.

Tasks 2-5 are testable without a window. Task 7 is the first that needs manual run.

## Testing seams

- `ytdlp::resolve` takes a command-runner functor (default = CreateProcess) so tests inject canned stdout.
- `Player` takes `Mpv*` and `Resolver` interfaces (abstract) so tests inject fakes for 403/offline.
- `Skin::load` takes a path; tests point at fixture `.wsz` in `tests/testdata/`.

## Risks

- yt-dlp extractor rot → fetch-deps refresh + status warning (90 days).
- libmpv DLL AV false-positive after UPX → ship UPX'd only mpv-2.dll, document.
- `.wsz` sprite coords vary by skin version → hardcode 2.x table; non-2.x skins may misalign (acceptable v1).

## Out of scope (v1)

EQ (free from mpv only), crossfade, gapless (mpv default gapless on), visualizer (spectrum via mpv `lavfi` if time), global hotkeys.
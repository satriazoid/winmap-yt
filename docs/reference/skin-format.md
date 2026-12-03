# Skin Format (.wsz) — winmapyt

`.wsz` = ZIP archive of BMP sprite sheets (Winamp 2.x classic). Default skin bundled at `assets/skins/default/`.

## Required sprite files (Winamp 2.x)

| file | size (px) | purpose |
|------|-----------|---------|
| `main.bmp` | 275x116 | main window background |
| `cbuttons.bmp` | 36x18 per btn (6) | prev/play/pause/stop/next/eject |
| `numbers.bmp` | 9x13 per digit | time display (neg + digits) |
| `playpaus.bmp` | 9x9 x2 | play/pause indicator |
| `titlebar.bmp` | 275x14 | titlebar (active/inactive) |
| `volume.bmp` | 68x13 | volume slider |
| `balance.bmp` | 38x13 | balance slider |
| `posbar.bmp` | 248x10 | seek bar |
| `shufrep.bmp` | 47x15 x4 | shuffle/repeat states |
| `text.bmp` | 150x18 | kbps/khz/stereo text |
| `pledit.bmp` | 75x21 x4 | playlist editor buttons |
| `pledit.txt` | — | playlist editor color config |

## Loading

1. `miniz` unzip `.wsz` into memory.
2. `stb_image` decode each BMP to RGBA8.
3. Upload each as D3D11 texture; keep `ImTextureID` per file.
4. Sprite coordinate table hardcoded (Winamp 2.x layout constants) → `Rect rect(sprite, idx)`.

## Fallback

If any required file missing or decode fails: `Skin::load` returns false, app loads bundled `assets/skins/default/`. No crash.

## Drawing

`ui.cpp` blits sub-rects via `ImGui::Image(tex, size, uv0, uv1)` where uv from `Rect`. Hit-test uses same rects for buttons/slider.

## License

Bundled default skin must be permissive (check Task 6). Winamp 2.x skin format itself is openly documented; skins from winampheritage.com vary in license — verify before bundling.
# Product Requirements Document (PRD) — Winmapyt

## 1. Ringkasan Produk

**Nama:** Winmapyt  
**Tagline:** Winamp-style YouTube audio player untuk Windows  
**Versi:** 0.1.0 (MVP)  
**Tanggal:** 2026-12-03  
**Author:** satriazoid

Winmapyt adalah aplikasi desktop Windows yang memutar audio dari YouTube tanpa iklan, dengan tampilan klasik Winamp 2.x yang ringan dan dapat dikustomisasi melalui skin `.wsz`. Dirancang sebagai pengganti YouTube web player untuk penggunaan harian — ringan di RAM/CPU, keyboard-first, dan stabil untuk sesi panjang.

## 2. Latar Belakang & Masalah

Pengguna yang ingin mendengarkan audio YouTube tanpa membuka browser menghadapi:
- Iklan yang mengganggu
- RAM/CPU tinggi dari browser + tab YouTube
- UI yang tidak ringkas untuk kontrol cepat (play/pause/seek)
- Ketergantungan pada koneksi browser yang berat

Solusi yang ada (mpv, VLC) terlalu umum atau tidak punya skin Winamp yang familiar. Pengguna ingin pengalaman Winamp klasik dengan backend modern.

## 3. Tujuan & Sasaran

### Tujuan Bisnis
- [x] Membangun MVP dalam 1 sprint (2 minggu)
- [x] Installed size < 50MB (dengan UPX pada mpv-2.dll)
- [x] RAM idle < 60MB, playing < 90MB, CPU ~0% saat paused

### Sasaran Pengguna
- [x] Paste URL YouTube → audio main otomatis
- [x] Seek ke posisi apapun via HTTP range (libmpv)
- [x] Keyboard shortcut lengkap (Space, ←/→, ↑/↓, dll)
- [x] Load skin `.wsz` Winamp 2.x, fallback ke default
- [x] Playlist dengan lazy resolve (200+ item lancar)
- [x] Reconnect otomatis (exponential backoff) saat network drop
- [x] Error yt-dlp (region/age-gate) tampil di status line

### Metrik Sukses
| Metrik | Target | Cara Ukur |
|--------|--------|-----------|
| Waktu first audio | < 5s ( koneksi baik) | Stopwatch dari paste URL |
| RAM idle | < 60MB (playing < 90MB) | Task Manager / `get-process` |
| CPU paused | ~0% | Task Manager |
| Installed size | < 50MB (UPX mpv-2.dll only) | `dir /s` / Explorer |
| Seek latency | < 200ms (target) | Subjektif + mpv log |

## 4. Persona Pengguna

**Primary:** Developer/techie usia 20-40, Windows power user, bosan dengan browser tab untuk musik, ingat Winamp masa lalu, butuh kontrol keyboard cepat saat coding.

**Secondary:** User yang ingin dengar musik fokus tanpa distraksi UI browser.

## 5. Kebutuhan Fungsional

### 5.1 Input URL & Playback
- [x] `Ctrl+L` → dialog input URL
- [x] Support: video URL, playlist URL, `?list=`
- [x] Resolve via `yt-dlp.exe --dump-single-json --no-playlist`
- [x] Playlist URL → `--flat-playlist` (lazy resolve per track)
- [x] mpv `loadfile <streamUrl>`

### 5.2 Playlist & Queue
- [x] Add URL ke queue
- [x] Remove track
- [x] Next/Prev (`N`/`P`)
- [x] M3U8 import/export (`Ctrl+O` / `Ctrl+S`)
- [x] Persist ke `%APPDATA%\winmap\config.json`
- [x] 200+ item lazy resolve (tidak block UI)

### 5.3 Playback Control
- [x] Play/Pause (`Space`)
- [x] Seek 5s (`←`/`→`), 30s (`Shift+←`/`→`)
- [x] Volume 0-100 (`↑`/`↓`), Mute (`M`)
- [x] Status line: title, time, kbps, error

### 5.4 Skin & UI
- [x] Parse `.wsz` (ZIP BMP sprites) via miniz + stb_image
- [x] Sprite table Winamp 2.x (main.bmp, cbuttons.bmp, dll)
- [x] Fallback ke bundled default skin jika file hilang
- [x] ImGui DX11 renderer, ~275x116 main window
- [x] Playlist editor window terpisah

### 5.5 Network & Error
- [x] 403 mid-playback → re-resolve via yt-dlp, reload mpv di `time-pos`
- [x] Offline → pause, backoff 2/4/8...60s, toast "reconnecting"
- [x] yt-dlp gagal → error text di status, queue lanjut jika `skipOnError`
- [x] `skipOnError` toggle di config

### 5.6 Keyboard Shortcuts (Global)

| Key | Action |
|-----|--------|
| Space | Play/Pause |
| ← / → | Seek -5s / +5s |
| Shift+← / → | Seek -30s / +30s |
| ↑ / ↓ | Volume +5 / -5 |
| M | Mute |
| N / P | Next / Prev |
| Ctrl+L | URL dialog |
| Ctrl+O | Open playlist |
| Ctrl+S | Save playlist |
| Esc | Close dialog |

## 6. Kebutuhan Non-Fungsional

| Kategori | Requirement |
|----------|-------------|
| Platform | Windows 10 IoT LTSC 2021 (1809+) |
| RAM idle | < 60MB (playing < 90MB) |
| CPU idle | ~0% |
| Disk | < 50MB installed (UPX mpv-2.dll) |
| Startup | < 2s ke window |
| Network | Reconnect otomatis, exponential backoff |
| UI Responsiveness | 60fps saat fokus, 10fps idle |

## 7. Arsitektur & Teknologi

| Layer | Teknologi |
|-------|-----------|
| Bahasa | C++17 |
| Build | CMake 3.22+, MSVC v143 / MinGW-w64 12+ |
| Media Engine | libmpv (`mpv-2.dll` 0.38.0, WASAPI) |
| Audio Extraction | yt-dlp.exe (standalone, subprocess) |
| UI | Dear ImGui v1.90.4 + Win32 + DX11 |
| JSON | nlohmann `json.hpp` single-header |
| Skin | `.wsz` ZIP + BMP via miniz + stb_image |
| Test | Catch2 v3 |
| Packaging | Inno Setup 6 + UPX (hanya mpv-2.dll) |

## 8. Alur Pengguna (User Flow)

```
1. Buka app → window Winamp muncul
2. Tekan Ctrl+L → ketik URL YouTube
3. Enter → yt-dlp resolve → mpv play
4. Kontrol via keyboard / klik skin
5. Tambah lagu ke queue
6. Tutup app → config tersimpan
7. Buka lagi → playlist restore
```

## 9. Dependensi Eksternal

| Dependency | Versi | Sumber | Lisensi |
|------------|-------|--------|---------|
| libmpv | 0.38.0 | shinchiro/mpv-winbuild-cmake | LGPL |
| yt-dlp | latest standalone | yt-dlp/yt-dlp releases | Unlicense |
| Dear ImGui | v1.90.4 | ocornut/imgui (submodule) | MIT |
| miniz | 3.0.2 | richgel999/miniz | MIT |
| stb_image | 2.28 | nothings/stb | MIT |
| Catch2 | v3.5.2 | catchorg/Catch2 | BSL-1.0 |
| Inno Setup | 6.2.2 | jrsoftware/issrc | Inno License |
| UPX | 4.2.4 | upx/upx | GPL |

## 10. Risiko & Mitigasi

| Risiko | Dampak | Mitigasi |
|--------|--------|----------|
| yt-dlp extractor rot | App berhenti bekerja | `fetch-deps.ps1` + warning 90 hari |
| libmpv AV false positive | User takut install | UPX hanya mpv-2.dll, dokumentasi |
| `.wsz` skin non-2.x misalign | Visual rusak | Hardcode 2.x table, fallback default |
| Network unstable | Playback putus | Exponential backoff otomatis |
| IoT LTSC Win11 API | Crash | Avoid Win11-only, pakai Win32/DX11 |

## 11. Release Criteria

- [x] Semua item di §5 lulus test
- [x] Manual test di Win10 IoT LTSC
- [x] Installed size < 50MB
- [x] RAM idle < 120MB
- [x] No crash 24 jam idle
- [x] Skin `.wsz` real bekerja
- [x] 403 recovery bekerja

## 12. Out of Scope (v1)

- Video playback
- Mobile / cross-platform
- Cloud sync / account
- Advanced EQ (hanya jika gratis dari mpv)
- Visualizer spectrum
- Global hotkey (system-wide)
- Gapless playback (mpv default gapless OK)

## 13. Timeline

| Sprint | Durasi | Deliverable |
|--------|--------|-------------|
| Sprint 1 | 2 minggu | MVP fungsional (Task 1-9) |
| Sprint 2 | 1 minggu | Polish + bugfix + skin tambahan |

## 14. Pertanyaan Terbuka

Tidak ada — semua resolved di conversation:
- Media engine: libmpv ✅
- Skin: `.wzz` real ✅
- yt-dlp: resolve-at-add ✅
- Distribution: standalone exe ✅
- Project name: winmapyt ✅
- Packaging: UPX mpv-2.dll only ✅

---
**Implementation Plan:** `docs/superpowers/plans/2026-12-03-winamp-youtube-player.md`  
**Design Doc:** `docs/superpowers/specs/2026-12-03-winamp-youtube-player-design.md`

---
**Design Doc:** `docs/superpowers/specs/2026-12-03-winamp-youtube-player-design.md`  
**Implementation Plan:** `docs/superpowers/plans/2026-12-03-winamp-youtube-player.md`  
**Design Doc:** `docs/superpowers/specs/2026-12-03-winamp-youtube-player-design.md`  
**Design Doc:** `docs/superpowers/specs/2026-12-03-winamp-youtube-player-design.md`
**Design Doc:** `docs/superpowers/specs/2026-12-03-winamp-youtube-player-design.md`

---
**Implementation Plan:** `docs/superpowers/plans/2026-12-03-winamp-youtube-player.md`
**Design Doc:** `docs/superpowers/specs/2026-12-03-winamp-youtube-player-design.md`

---
**Implementation Plan:** `docs/superpowers/plans/2026-12-03-winamp-youtube-player.md`
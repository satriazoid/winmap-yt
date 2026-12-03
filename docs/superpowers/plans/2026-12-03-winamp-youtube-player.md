# Winamp-Style YouTube Player Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A Windows desktop music player with a classic Winamp 2.x look that plays YouTube audio via yt-dlp + libmpv, with skin support and playlist/queue.

**Architecture:** Reuses libmpv (media engine, embeds FFmpeg) and Dear ImGui (UI). The app is the desktop shell: a yt-dlp subprocess resolves stream URLs, a thin `mpv` RAII wrapper drives playback, a `skin` module blits `.wsz` sprites as ImGui textures, and `ui` draws the Winamp layout and handles shortcuts. One GUI thread; mpv events pumped on a worker thread into a lock-protected state snapshot.

**Tech Stack:** C++17, CMake 3.22+, MSVC v143 or MinGW-w64 12+, Dear ImGui (git submodule), libmpv prebuilt Windows (`mpv-2.dll`), yt-dlp vendored as `tools/yt-dlp.exe` (standalone, no Python), WASAPI via libmpv audio output, JSON via a single-header library.

**Spec:** `docs/superpowers/specs/2026-12-03-winamp-youtube-player-design.md`  
**PRD:** `docs/prd/prd.md`

## Global Constraints
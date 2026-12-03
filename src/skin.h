// skin.h - parse a Winamp 2.x .wsz (zip of BMPs), decode sprites, expose
// sub-rects for the fixed 2.x layout. Hybrid: if load fails, the UI falls
// back to a bundled default theme drawn with ImGui primitives.

#ifndef WINMAP_SKIN_H
#define WINMAP_SKIN_H

#include <string>
#include <vector>
#include <utility>
#include <cstdint>

#include "imgui.h"

struct ID3D11Device;

namespace winmap {

struct Rect {
    int x, y, w, h;
};

class Skin {
public:
    // Loads a .wsz from disk into D3D11 textures. Returns false if any required
    // sprite is missing or fails to decode; caller then uses the built-in fallback.
    bool Load(const std::string& wszPath, ID3D11Device* dev);

    bool Loaded() const { return loaded_; }

    // Sprite atlas access. Each entry is one decoded BMP as an RGBA8 texture.
    // name is the file inside the .wsz (e.g. "main.bmp").
    ImTextureID Texture(const std::string& name) const;
    int TexWidth(const std::string& name) const;
    int TexHeight(const std::string& name) const;

    // Fixed Winamp 2.x sub-rect helpers (in the named sprite's pixel space).
    static Rect MainBg()        { return {0, 0, 275, 116}; }
    static Rect CButton(int i)  { return {i * 15, 0, 15, 18}; } // prev/play/pause/stop/next/eject
    static Rect TitleBar(bool active) { return {0, active ? 0 : 14, 275, 14}; }
    static Rect PosBar()        { return {0, 0, 248, 10}; }
    static Rect Volume()        { return {0, 0, 68, 13}; }

private:
    struct Sprite {
        ImTextureID tex = nullptr;
        int w = 0, h = 0;
    };
    std::vector<std::pair<std::string, Sprite>> sprites_;
    bool loaded_ = false;

    Sprite* Find(const std::string& name);
    const Sprite* Find(const std::string& name) const;
};

} // namespace winmap

#endif // WINMAP_SKIN_H
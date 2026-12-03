// ui.h - ImGui frame: Winamp layout, hit-testing on sprite rects, shortcuts,
// playlist editor, URL dialog. Owns the D3D11 device + swap chain.

#ifndef WINMAP_UI_H
#define WINMAP_UI_H

#include "config.h"
#include "player.h"
#include "playlist.h"
#include "skin.h"

#include "imgui.h"
#include <windows.h>

struct ID3D11Device;
struct ID3D11DeviceContext;
struct IDXGISwapChain;
struct ID3D11RenderTargetView;

namespace winmap {

class Ui {
public:
    Ui(HWND hwnd, const Config& cfg);
    ~Ui();

    bool Init();
    void NewFrame();
    void Render(Player& player, Playlist& playlist, Config& cfg);
    void Present();

    ImTextureID FallbackWhite() const { return fallbackWhite_; }
    HWND hwnd() const { return hwnd_; }

private:
    HWND hwnd_ = nullptr;
    Config cfg_;
    Skin skin_;

    ID3D11Device* device_ = nullptr;
    ID3D11DeviceContext* ctx_ = nullptr;
    IDXGISwapChain* swapChain_ = nullptr;
    ID3D11RenderTargetView* rtv_ = nullptr;
    ImTextureID fallbackWhite_ = nullptr;

    bool showUrlDialog_ = false;
    char urlBuf_[2048] = {};
    bool showPlaylist_ = true;

    void CreateRenderTarget();
    void CleanupRenderTarget();
    void DrawMain(Player& player, Config& cfg);
    void DrawPlaylist(Playlist& playlist, Player& player);
    void DrawUrlDialog(Player& player);
    void HandleShortcuts(Player& player, Playlist& playlist, Config& cfg);
};

} // namespace winmap

#endif // WINMAP_UI_H
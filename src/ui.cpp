#include "ui.h"

#include <d3d11.h>
#include <dxgi.h>
#include <windows.h>
#include <commdlg.h>
#include "backends/imgui_impl_win32.h"
#include "backends/imgui_impl_dx11.h"

#include <vector>
#include <string>
#include <cstdio>

namespace winmap {

namespace {

bool CreateDeviceD3D(HWND hwnd, ID3D11Device** outDev,
                     ID3D11DeviceContext** outCtx,
                     IDXGISwapChain** outSwap,
                     ID3D11RenderTargetView** outRtv) {
    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;

    const D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };
    D3D_FEATURE_LEVEL got{};
    HRESULT hr = D3D11CreateDeviceAndSwapChain(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, levels, 2,
        D3D11_SDK_VERSION, &sd, outSwap, outDev, &got, outCtx);
    if (hr == DXGI_ERROR_UNSUPPORTED) {
        hr = D3D11CreateDeviceAndSwapChain(
            nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, levels, 2,
            D3D11_SDK_VERSION, &sd, outSwap, outDev, &got, outCtx);
    }
    if (FAILED(hr)) return false;

    ID3D11Texture2D* back = nullptr;
    hr = (*outSwap)->GetBuffer(0, IID_PPV_ARGS(&back));
    if (FAILED(hr)) return false;
    hr = (*outDev)->CreateRenderTargetView(back, nullptr, outRtv);
    back->Release();
    return SUCCEEDED(hr);
}

} // namespace

Ui::Ui(HWND hwnd, const Config& cfg) : hwnd_(hwnd), cfg_(cfg) {}

Ui::~Ui() {
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    CleanupRenderTarget();
    if (swapChain_) swapChain_->Release();
    if (ctx_) ctx_->Release();
    if (device_) device_->Release();
}

bool Ui::Init() {
    if (!CreateDeviceD3D(hwnd_, &device_, &ctx_, &swapChain_, &rtv_)) return false;

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    io.IniFilename = nullptr; // no imgui.ini; we persist our own config
    ImGui::StyleColorsDark();
    ImGui_ImplWin32_Init(hwnd_);
    ImGui_ImplDX11_Init(device_, ctx_);

    // 1x1 white fallback texture for the built-in theme.
    unsigned char white[4] = {255, 255, 255, 255};
    D3D11_TEXTURE2D_DESC d{};
    d.Width = d.Height = 1;
    d.MipLevels = 1; d.ArraySize = 1;
    d.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    d.SampleDesc.Count = 1;
    d.Usage = D3D11_USAGE_DEFAULT;
    d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    D3D11_SUBRESOURCE_DATA sd{}; sd.pSysMem = white; sd.SysMemPitch = 4;
    ID3D11Texture2D* t = nullptr;
    device_->CreateTexture2D(&d, &sd, &t);
    ID3D11ShaderResourceView* v = nullptr;
    device_->CreateShaderResourceView(t, nullptr, &v);
    t->Release();
    fallbackWhite_ = v;

    if (!cfg_.skinPath.empty()) skin_.Load(cfg_.skinPath, device_);
    return true;
}

void Ui::CreateRenderTarget() {
    ID3D11Texture2D* back = nullptr;
    if (SUCCEEDED(swapChain_->GetBuffer(0, IID_PPV_ARGS(&back)))) {
        device_->CreateRenderTargetView(back, nullptr, &rtv_);
        back->Release();
    }
}

void Ui::CleanupRenderTarget() {
    if (rtv_) { rtv_->Release(); rtv_ = nullptr; }
}

void Ui::NewFrame() {
    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();
}

void Ui::Present() {
    ImGui::Render();
    const float clear[4] = {0.05f, 0.05f, 0.06f, 1.0f};
    ctx_->OMSetRenderTargets(1, &rtv_, nullptr);
    ctx_->ClearRenderTargetView(rtv_, clear);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    swapChain_->Present(1, 0);
}

namespace {

bool OpenM3uPath(FILE* outFile) {
    FILE* ofn = nullptr;
    if (!GetOpenFileNameA(outFile, &ofn)) return false;
    if (ofn) {
        *outFile = ofn;
        return true;
    }
    return false;
}

bool SaveM3uPath(FILE* outFile) {
    FILE* ofn = nullptr;
    if (!GetSaveFileNameA(outFile, &ofn)) return false;
    if (ofn) {
        *outFile = ofn;
        return true;
    }
    return false;
}

} // namespace

void Ui::HandleShortcuts(Player& player, Playlist& playlist, Config& cfg) {
    ImGuiIO& io = ImGui::GetIO();
    if (io.WantCaptureKeyboard) return;
    if (ImGui::IsKeyPressed(ImGuiKey_Space)) player.PlayPause();
    if (ImGui::IsKeyPressed(ImGuiKey_Left)) {
        if (io.KeyShift) player.Seek(player.State().timePos - 30);
        else player.Seek(player.State().timePos - 5);
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Right)) {
        if (io.KeyShift) player.Seek(player.State().timePos + 30);
        else player.Seek(player.State().timePos + 5);
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Up)) player.SetVolume(player.State().volume + 5);
    if (ImGui::IsKeyPressed(ImGuiKey_Down)) player.SetVolume(player.State().volume - 5);
    if (ImGui::IsKeyPressed(ImGuiKey_M)) player.SetVolume(0);
    if (ImGui::IsKeyPressed(ImGuiKey_N)) player.Next();
    if (ImGui::IsKeyPressed(ImGuiKey_P)) player.Prev();
    if (ImGui::IsKeyPressed(ImGuiKey_L) && io.KeyCtrl) showUrlDialog_ = true;
    if (ImGui::IsKeyPressed(ImGuiKey_Escape)) showUrlDialog_ = false;
    if (ImGui::IsKeyPressed(ImGuiKey_O) && io.KeyCtrl) {
        FILE* fp = fopen(path.c_str(), "r");
        if (OpenM3uPath(fp)) {
            playlist.LoadM3U(path.c_str());
        }
    }
    if (ImGui::IsKeyPressed(ImGuiKey_S) && io.KeyCtrl) {
        FILE* fp = fopen(path.c_str(), "w");
        if (SaveM3uPath(fp)) {
            playlist.SaveM3U(path.c_str());
        }
    }
}

void Ui::DrawMain(Player& player, Config& cfg) {
    PlayerSnapshot s = player.State();

    ImGui::SetNextWindowPos(ImVec2(cfg.winX, cfg.winY), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(275, 116), ImGuiCond_FirstUseEver);
    ImGui::Begin("Winmap", nullptr, ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse);

    ImTextureID tex = skin_.Loaded() ? skin_.Texture("main.bmp") : fallbackWhite_;
    if (tex) {
        ImVec2 uv0(0, 0), uv1(1, 1);
        if (skin_.Loaded()) {
            // draw titlebar active/inactive
            ImTextureID tb = skin_.Texture("titlebar.bmp");
            if (tb) ImGui::Image(tb, ImVec2(275, 14), ImVec2(0, 0), ImVec2(1, 0.5f));
        }
        ImGui::Image(tex, ImVec2(275, 116), uv0, uv1);
    } else {
        ImGui::TextUnformatted(s.mediaTitle.empty() ? "Winmap" : s.mediaTitle.c_str());
    }

    // Status line: title + time/duration + state.
    char statusBuf[512];
    int len = 0;
    const int cap = (int)sizeof(statusBuf) - 1;
    if (!s.mediaTitle.empty()) {
        len += snprintf(statusBuf + len, cap - len, "%s  ", s.mediaTitle.c_str());
        if (len > cap) len = cap;
    }
    if (s.duration > 0) {
        int t = (int)s.timePos;
        int d = (int)s.duration;
        len += snprintf(statusBuf + len, cap - len, "%d:%02d/%d:%02d  ",
            t / 60, t % 60, d / 60, d % 60);
        if (len > cap) len = cap;
    } else if (s.timePos > 0) {
        int t = (int)s.timePos;
        len += snprintf(statusBuf + len, cap - len, "%d:%02d  ", t / 60, t % 60);
        if (len > cap) len = cap;
    }
    const char* stateStr = "idle";
    switch (s.state) {
        case PlaybackState::Idle: stateStr = "idle"; break;
        case PlaybackState::Loading: stateStr = "loading..."; break;
        case PlaybackState::Playing: stateStr = "playing"; break;
        case PlaybackState::Paused: stateStr = "paused"; break;
        case PlaybackState::Error: stateStr = s.errorText.c_str(); break;
    }
    len += snprintf(statusBuf + len, cap - len, "%s", stateStr);
    if (len > cap) len = cap;
    ImGui::TextUnformatted(statusBuf);

    if (!cfg.ytdlpWarning.empty()) {
        ImGui::TextColored(ImVec4(1.0f, 0.7f, 0.2f, 1.0f), "%s", cfg.ytdlpWarning.c_str());
    }

    ImGui::End();
}

void Ui::DrawPlaylist(Playlist& playlist, Player& player) {
    if (!showPlaylist_) return;
    ImGui::SetNextWindowSize(ImVec2(300, 200), ImGuiCond_FirstUseEver);
    ImGui::Begin("Playlist");
    for (size_t i = 0; i < playlist.entries.size(); ++i) {
        ImGui::PushID((int)i);
        bool sel = (i == player.CurrentIndex());
        if (ImGui::Selectable(playlist.entries[i].c_str(), sel))
            player.PlayUrl(playlist.entries[i]);
        ImGui::SameLine();
        if (ImGui::SmallButton("X")) {
            playlist.RemoveAt(i);
            ImGui::PopID();
            break;
        }
        ImGui::PopID();
    }
    if (ImGui::Button("Clear")) playlist.Clear();
    ImGui::End();
}

void Ui::DrawUrlDialog(Player& player) {
    if (!showUrlDialog_) return;
    ImGui::OpenPopup("Open URL");
    if (ImGui::BeginPopupModal("Open URL", &showUrlDialog_)) {
        ImGui::InputText("URL", urlBuf_, sizeof(urlBuf_));
        if (ImGui::Button("Play", ImVec2(80, 0))) {
            if (urlBuf_[0]) {
                player.Enqueue(urlBuf_);
                urlBuf_[0] = 0;
                showUrlDialog_ = false;
            }
        }
        ImGui::SameLine();
        if (ImGui::Button("Cancel", ImVec2(80, 0))) showUrlDialog_ = false;
        ImGui::EndPopup();
    }
}

void Ui::Render(Player& player, Playlist& playlist, Config& cfg) {
    HandleShortcuts(player, playlist, cfg);
    DrawMain(player, cfg);
    DrawPlaylist(playlist, player);
    DrawUrlDialog(player);
}

} // namespace winmap
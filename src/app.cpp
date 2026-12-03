#include "app.h"
#include "ui.h"
#include "mpv.h"
#include "player.h"
#include "playlist.h"
#include "ytdlp.h"

#include <windows.h>
#include <memory>
#include <ctime>
#include "backends/imgui_impl_win32.h"

namespace winmap {

namespace {
App* g_app = nullptr;
}

App::App(const Config& cfg) : cfg_(cfg) {}

App::~App() {
    if (hwnd_) DestroyWindow(hwnd_);
}

bool App::Init() {
    WNDCLASSEXA wc{};
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = GetModuleHandleA(nullptr);
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.lpszClassName = "WinmapClass";
    RegisterClassExA(&wc);

    int sx = cfg_.winPlaced ? cfg_.winX : CW_USEDEFAULT;
    int sy = cfg_.winPlaced ? cfg_.winY : CW_USEDEFAULT;
    hwnd_ = CreateWindowExA(0, "WinmapClass", "Winmap",
        WS_OVERLAPPEDWINDOW, sx, sy, 275, 116,
        nullptr, nullptr, wc.hInstance, nullptr);
    if (!hwnd_) return false;
    g_app = this;
    ShowWindow(hwnd_, SW_SHOW);
    return true;
}

int App::Run() {
    std::unique_ptr<Ui> ui(new Ui(hwnd_, cfg_));
    if (!ui->Init()) return 1;

    Mpv mpv;
    mpv.SetVolume(cfg_.volume); // apply persisted volume at startup
    Ytdlp ytdlp;
    {
        std::string ver = ytdlp.Version();
        if (!ver.empty()) {
            // yt-dlp versions are YYYY.MM.DD; warn if older than 90 days.
            int y = 0, mo = 0, d = 0;
            if (sscanf(ver.c_str(), "%d.%d.%d", &y, &mo, &d) == 3 && y > 0) {
                char today[16];
                time_t now = time(nullptr);
                struct tm* t = localtime(&now);
                strftime(today, sizeof(today), "%Y.%m.%d", t);
                int ty = 0, tm = 0, td = 0;
                sscanf(today, "%d.%d.%d", &ty, &tm, &td);
                long days = (ty - y) * 365 + (tm - mo) * 30 + (td - d);
                if (days > 90) {
                    cfg_.ytdlpWarning = "yt-dlp is over 90 days old — run fetch-deps.ps1 to update";
                }
            }
        }
    }
    Player player(mpv, ytdlp);
    player.setSkipOnError(cfg_.skipOnError);
    Playlist playlist;
    playlist.entries = cfg_.playlist;

    // Throttle: 60 fps active, 10 fps when paused+unfocused.
    bool running = true;
    while (running) {
        MSG msg;
        while (PeekMessageA(&msg, nullptr, 0, 0, PM_REMOVE)) {
            if (msg.message == WM_QUIT) running = false;
            TranslateMessage(&msg);
            DispatchMessageA(&msg);
        }
        if (!running) break;

        player.Update();

        ui->NewFrame();
        ui->Render(player, playlist, cfg_);
        ui->Present();

        PlayerSnapshot s = player.State();
        bool idle = (s.state == PlaybackState::Paused || s.state == PlaybackState::Idle);
        bool focused = (GetForegroundWindow() == hwnd_);
        DWORD delay = (idle && !focused) ? 100 : 16;
        Sleep(delay);
    }

    SaveWindowPos();
    cfg_.playlist = playlist.entries;
    cfg_.skipOnError = player.skipOnError();
    cfg_.Save();
    return 0;
}

LRESULT CALLBACK App::WndProc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
    if (m == WM_EXITSIZEMOVE) {
        if (g_app) g_app->SaveWindowPos();
        return 0;
    }
    if (ImGui_ImplWin32_WndProcHandler(h, m, w, l)) return true;
    return DefWindowProcA(h, m, w, l);
}

void App::SaveWindowPos() {
    if (!hwnd_) return;
    RECT r;
    if (GetWindowRect(hwnd_, &r)) {
        cfg_.winX = r.left;
        cfg_.winY = r.top;
        cfg_.winPlaced = true;
    }
}

} // namespace winmap
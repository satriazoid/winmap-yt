#include "app.h"
#include "config.h"

#include <windows.h>

int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    winmap::Config cfg = winmap::Config::Load();
    winmap::App app(cfg);
    if (!app.Init()) {
        MessageBoxA(nullptr, "Failed to initialize Winmap.", "Winmap", MB_ICONERROR);
        return 1;
    }
    return app.Run();
}
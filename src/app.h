// app.h - top-level shell: window, message loop, wiring.

#ifndef WINMAP_APP_H
#define WINMAP_APP_H

#include "config.h"

#include <windows.h>

namespace winmap {

class App {
public:
    explicit App(const Config& cfg);
    ~App();

    bool Init();
    int Run();

private:
    Config cfg_;
    HWND hwnd_ = nullptr;

    static LRESULT CALLBACK WndProc(HWND, UINT, WPARAM, LPARAM);
    void SaveWindowPos();
};

} // namespace winmap

#endif // WINMAP_APP_H
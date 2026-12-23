#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <cstdint>
#include <vector>

namespace tvc {

class Overlay {
public:
    bool Create(HINSTANCE inst);
    void Destroy();
    void Hide();
    // Hide and destroy the layered window so a previous bitmap cannot stay on screen.
    void Dismiss();
    void SetOwner(HWND owner);
    // Places the bitmap above the owner window. Windowed mode stays non-topmost
    // so other apps cover it. A topmost owner, such as TVTest fullscreen, keeps
    // the overlay in that same topmost band.
    void ShowBitmap(int screenX, int screenY, const std::vector<uint32_t>& pixels, int width, int height);

private:
    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp);
    bool EnsureWindow();

    HWND hwnd_ = nullptr;
    HWND owner_ = nullptr;
    HINSTANCE inst_ = nullptr;
};

}  // namespace tvc

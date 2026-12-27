#include "overlay.h"

#include "osd_client.h"

#include <cstring>
#include <vector>

namespace tvc {
namespace {

constexpr wchar_t kClass[] = L"TVCaptionZhOverlay";

void Premultiply(uint32_t& p) {
    uint32_t a = (p >> 24) & 0xFF;
    uint32_t r = (p >> 16) & 0xFF;
    uint32_t g = (p >> 8) & 0xFF;
    uint32_t b = p & 0xFF;
    r = r * a / 255;
    g = g * a / 255;
    b = b * a / 255;
    p = (a << 24) | (r << 16) | (g << 8) | b;
}

}  // namespace

LRESULT CALLBACK Overlay::WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCHITTEST) return HTTRANSPARENT;
    return DefWindowProcW(hwnd, msg, wp, lp);
}

bool Overlay::Create(HINSTANCE inst) {
    inst_ = inst;
    WNDCLASSW wc{};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = inst;
    wc.lpszClassName = kClass;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassW(&wc);
    return EnsureWindow();
}

bool Overlay::EnsureWindow() {
    if (hwnd_ && IsWindow(hwnd_)) return true;
    hwnd_ = CreateWindowExW(WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                            kClass, L"", WS_POPUP, 0, 0, 0, 0, owner_, nullptr, inst_, nullptr);
    return hwnd_ != nullptr;
}

void Overlay::SetOwner(HWND owner) {
    if (owner_ == owner && hwnd_ && IsWindow(hwnd_) && GetWindow(hwnd_, GW_OWNER) == owner) return;
    owner_ = owner;
    if (hwnd_) {
        DestroyWindow(hwnd_);
        hwnd_ = nullptr;
    }
    EnsureWindow();
}

void Overlay::Destroy() {
    if (hwnd_) DestroyWindow(hwnd_);
    hwnd_ = nullptr;
}

void Overlay::Hide() {
    if (hwnd_) ShowWindow(hwnd_, SW_HIDE);
}

void Overlay::Dismiss() {
    Hide();
    Destroy();
}

void Overlay::ShowBitmap(int screenX, int screenY, const std::vector<uint32_t>& pixels, int width, int height) {
    if (!EnsureWindow() || width <= 0 || height <= 0 || static_cast<int>(pixels.size()) < width * height) {
        Hide();
        return;
    }
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = width;
    bi.bmiHeader.biHeight = -height;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HDC screen = GetDC(nullptr);
    if (!screen) {
        Hide();
        return;
    }
    HDC mem = CreateCompatibleDC(screen);
    HBITMAP bmp = mem ? CreateDIBSection(mem, &bi, DIB_RGB_COLORS, &bits, nullptr, 0) : nullptr;
    if (!mem || !bmp || !bits) {
        if (bmp) DeleteObject(bmp);
        if (mem) DeleteDC(mem);
        ReleaseDC(nullptr, screen);
        Hide();
        return;
    }
    HGDIOBJ old = SelectObject(mem, bmp);
    auto* dst = static_cast<uint32_t*>(bits);
    for (int i = 0; i < width * height; ++i) {
        dst[i] = pixels[static_cast<size_t>(i)];
        Premultiply(dst[i]);
    }
    HWND owner = owner_ ? owner_ : GetWindow(hwnd_, GW_OWNER);
    bool ownerTopmost = owner && (GetWindowLongW(owner, GWL_EXSTYLE) & WS_EX_TOPMOST) != 0;
    HWND insertAfter = HWND_TOP;
    if (ownerTopmost) {
        insertAfter = HWND_TOPMOST;
    } else if (owner) {
        HWND above = GetWindow(owner, GW_HWNDPREV);
        insertAfter = above ? above : HWND_TOP;
        if (GetWindowLongW(hwnd_, GWL_EXSTYLE) & WS_EX_TOPMOST) {
            SetWindowPos(hwnd_, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
        }
    }
    SetWindowPos(hwnd_, insertAfter, screenX, screenY, width, height, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    POINT src{0, 0};
    SIZE size{width, height};
    BLENDFUNCTION blend{AC_SRC_OVER, 0, 255, AC_SRC_ALPHA};
    POINT dstPt{screenX, screenY};
    UpdateLayeredWindow(hwnd_, screen, &dstPt, &size, mem, &src, 0, &blend, ULW_ALPHA);
    SelectObject(mem, old);
    DeleteObject(bmp);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
}

}  // namespace tvc

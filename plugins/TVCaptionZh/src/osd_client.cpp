#include "osd_client.h"

#include <algorithm>
#include <cstring>

namespace tvc {
namespace {

constexpr wchar_t kCompositorClass[] = L"TVTest Plugin OsdCompositor";
constexpr UINT kWmAddTexture = WM_APP + 1;
constexpr UINT kWmDeleteTexture = WM_APP + 2;
constexpr UINT kWmGetSurfaceRect = WM_APP + 5;
constexpr UINT kWmUpdateSurface = WM_APP + 6;

struct TextureParam {
    int nSize;
    int id;
    int left;
    int top;
    HBITMAP bitmap;
};

}  // namespace

HWND OsdClient::Find() const {
    HWND hwnd = nullptr;
    while ((hwnd = FindWindowExW(HWND_MESSAGE, hwnd, kCompositorClass, nullptr)) != nullptr) {
        DWORD pid = 0;
        GetWindowThreadProcessId(hwnd, &pid);
        if (pid == GetCurrentProcessId()) return hwnd;
    }
    return nullptr;
}

bool OsdClient::Available() const { return Find() != nullptr; }

bool OsdClient::SurfaceRect(RECT& rc) const {
    HWND hwnd = Find();
    if (!hwnd) return false;
    rc = {};
    if (!SendMessageW(hwnd, kWmGetSurfaceRect, 0, reinterpret_cast<LPARAM>(&rc))) return false;
    return rc.right > rc.left && rc.bottom > rc.top;
}

bool OsdClient::SurfaceSize(int& width, int& height) const {
    RECT rc{};
    if (!SurfaceRect(rc)) return false;
    width = rc.right - rc.left;
    height = rc.bottom - rc.top;
    return width > 0 && height > 0;
}

bool OsdClient::SendTexture(int slot, HBITMAP bitmap, int left, int top) {
    HWND hwnd = Find();
    if (!hwnd || slot < 0 || slot >= 4) return false;
    if (ids_[slot]) {
        SendMessageW(hwnd, kWmDeleteTexture, 0, ids_[slot]);
        ids_[slot] = 0;
    }
    TextureParam param{};
    param.nSize = sizeof(param);
    param.left = left;
    param.top = top;
    param.bitmap = bitmap;
    int id = static_cast<int>(SendMessageW(hwnd, kWmAddTexture, 0, reinterpret_cast<LPARAM>(&param)));
    if (!id) return false;
    ids_[slot] = id;
    SendMessageW(hwnd, kWmUpdateSurface, 0, 0);
    return true;
}

bool OsdClient::SetTexture(int slot, const std::vector<uint32_t>& pixels, int width, int height, int left, int top) {
    if (width <= 0 || height <= 0 || static_cast<int>(pixels.size()) < width * height) return false;
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = width;
    bi.bmiHeader.biHeight = height;  // bottom-up, as the compositor expects
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!bmp || !bits) return false;
    auto* dst = static_cast<uint32_t*>(bits);
    for (int y = 0; y < height; ++y) {
        const uint32_t* src = pixels.data() + (height - 1 - y) * width;
        memcpy(dst + y * width, src, static_cast<size_t>(width) * 4);
    }
    bool ok = SendTexture(slot, bmp, left, top);
    DeleteObject(bmp);
    return ok;
}

void OsdClient::ClearTexture(int slot) {
    if (slot < 0 || slot >= 4 || !ids_[slot]) return;
    HWND hwnd = Find();
    if (hwnd) {
        SendMessageW(hwnd, kWmDeleteTexture, 0, ids_[slot]);
        SendMessageW(hwnd, kWmUpdateSurface, 0, 0);
    }
    ids_[slot] = 0;
}

void OsdClient::ClearAll() {
    bool any = false;
    for (int i = 0; i < 4; ++i) {
        if (!ids_[i]) continue;
        any = true;
        ClearTexture(i);
    }
    if (!any) {
        HWND hwnd = Find();
        if (hwnd) SendMessageW(hwnd, kWmUpdateSurface, 0, 0);
    }
}

bool RenderTextBitmapEx(const std::wstring& text, int fontSize, const std::wstring& fontName,
                        int maxWidth, bool singleLine, std::vector<uint32_t>& pixels, int& width, int& height) {
    pixels.clear();
    width = height = 0;
    if (text.empty() || maxWidth < 40) return false;
    if (fontSize < 12) fontSize = 12;

    HDC screen = GetDC(nullptr);
    if (!screen) return false;
    HDC mem = CreateCompatibleDC(screen);
    if (!mem) {
        ReleaseDC(nullptr, screen);
        return false;
    }
    HFONT font = nullptr;
    HGDIOBJ oldFont = nullptr;
    RECT measure{};
    int textW = 0;
    int textH = 0;
    UINT format = singleLine ? (DT_CENTER | DT_SINGLELINE | DT_NOPREFIX)
                             : (DT_CENTER | DT_WORDBREAK | DT_NOPREFIX);
    for (;;) {
        if (font) {
            SelectObject(mem, oldFont);
            DeleteObject(font);
            font = nullptr;
        }
        font = CreateFontW(-fontSize, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                           OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                           DEFAULT_PITCH | FF_DONTCARE, fontName.c_str());
        if (!font) {
            DeleteDC(mem);
            ReleaseDC(nullptr, screen);
            return false;
        }
        oldFont = SelectObject(mem, font);
        measure = {0, 0, singleLine ? 0 : maxWidth - 24, 0};
        DrawTextW(mem, text.c_str(), -1, &measure, format | DT_CALCRECT);
        textW = measure.right - measure.left;
        textH = measure.bottom - measure.top;
        if (!singleLine || textW + 28 <= maxWidth || fontSize <= 12) break;
        --fontSize;
    }
    if (singleLine && textW + 28 > maxWidth) {
        // Still too wide at the minimum size. Keep one line and clip to the video width.
        textW = maxWidth - 28;
    }
    width = (std::min)(maxWidth, textW + 28);
    height = textH + 16;
    if (width < 8) width = 8;
    if (height < 8) height = 8;

    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = width;
    bi.bmiHeader.biHeight = -height;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(mem, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!bmp || !bits) {
        if (bmp) DeleteObject(bmp);
        if (oldFont) SelectObject(mem, oldFont);
        DeleteObject(font);
        DeleteDC(mem);
        ReleaseDC(nullptr, screen);
        return false;
    }
    HGDIOBJ oldBmp = SelectObject(mem, bmp);
    memset(bits, 0, static_cast<size_t>(width) * height * 4);

    RECT plate{0, 0, width, height};
    HBRUSH brush = CreateSolidBrush(RGB(12, 12, 12));
    FillRect(mem, &plate, brush);
    DeleteObject(brush);

    RECT textRc{12, 6, width - 12, height - 6};
    SetBkMode(mem, TRANSPARENT);
    SetTextColor(mem, RGB(0, 0, 0));
    for (int dx = -2; dx <= 2; ++dx) {
        for (int dy = -2; dy <= 2; ++dy) {
            if (dx == 0 && dy == 0) continue;
            RECT o = textRc;
            OffsetRect(&o, dx, dy);
            DrawTextW(mem, text.c_str(), -1, &o, format);
        }
    }
    SetTextColor(mem, RGB(255, 236, 150));
    DrawTextW(mem, text.c_str(), -1, &textRc, format);

    pixels.resize(static_cast<size_t>(width) * height);
    auto* src = static_cast<uint32_t*>(bits);
    for (int i = 0; i < width * height; ++i) {
        uint32_t p = src[i];
        uint32_t r = (p >> 16) & 0xFF;
        uint32_t g = (p >> 8) & 0xFF;
        uint32_t b = p & 0xFF;
        uint32_t cover = r;
        if (g > cover) cover = g;
        if (b > cover) cover = b;
        if (cover < 8) {
            pixels[static_cast<size_t>(i)] = 0;
        } else if (r > 40 || g > 40) {
            // Straight alpha. Coverage comes from the brightest channel so
            // antialiased Latin strokes stay visible.
            uint32_t alpha = cover;
            if (singleLine)
                alpha = cover * 150 / 255;
            pixels[static_cast<size_t>(i)] = (alpha << 24) | (255u << 16) | (236u << 8) | 150u;
        } else {
            uint32_t a = cover < 180 ? cover : 180;
            if (singleLine)
                a = a * 120 / 255;
            pixels[static_cast<size_t>(i)] = (a << 24) | (12u << 16) | (12u << 8) | 12u;
        }
    }

    SelectObject(mem, oldBmp);
    SelectObject(mem, oldFont);
    DeleteObject(bmp);
    DeleteObject(font);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
    return true;
}

bool RenderTextBitmap(const std::wstring& text, int fontSize, const std::wstring& fontName,
                      int maxWidth, std::vector<uint32_t>& pixels, int& width, int& height) {
    return RenderTextBitmapEx(text, fontSize, fontName, maxWidth, false, pixels, width, height);
}

bool RenderStatusLine(const std::wstring& text, int fontSize, const std::wstring& fontName,
                      int maxWidth, std::vector<uint32_t>& pixels, int& width, int& height) {
    return RenderTextBitmapEx(text, fontSize, fontName, maxWidth, true, pixels, width, height);
}

namespace {

uint32_t PremulBlend(uint32_t dst, uint32_t srcRgb, uint32_t srcA) {
    if (srcA == 0) return dst;
    uint32_t dstA = (dst >> 24) & 0xFF;
    uint32_t dstR = (dst >> 16) & 0xFF;
    uint32_t dstG = (dst >> 8) & 0xFF;
    uint32_t dstB = dst & 0xFF;
    uint32_t srcR = (srcRgb >> 16) & 0xFF;
    uint32_t srcG = (srcRgb >> 8) & 0xFF;
    uint32_t srcB = srcRgb & 0xFF;
    uint32_t outA = srcA + dstA * (255 - srcA) / 255;
    if (outA == 0) return 0;
    uint32_t outR = (srcR * srcA + dstR * dstA * (255 - srcA) / 255) / outA;
    uint32_t outG = (srcG * srcA + dstG * dstA * (255 - srcA) / 255) / outA;
    uint32_t outB = (srcB * srcA + dstB * dstA * (255 - srcA) / 255) / outA;
    return (outA << 24) | (outR << 16) | (outG << 8) | outB;
}

bool InsideRoundRect(int x, int y, int w, int h, int radius) {
    if (x < 0 || y < 0 || x >= w || y >= h) return false;
    if (radius <= 0) return true;
    int cx = x < radius ? radius : (x >= w - radius ? w - radius - 1 : x);
    int cy = y < radius ? radius : (y >= h - radius ? h - radius - 1 : y);
    if (cx == x || cy == y) return true;
    int dx = x - cx;
    int dy = y - cy;
    return dx * dx + dy * dy <= radius * radius;
}

}  // namespace

int MeasureTextWidth(HDC mem, const std::wstring& text) {
    if (text.empty()) return 0;
    SIZE sz{};
    GetTextExtentPoint32W(mem, text.c_str(), static_cast<int>(text.size()), &sz);
    return sz.cx;
}

bool IsWrapBreak(wchar_t ch) {
    switch (ch) {
    case L' ':
    case L'，':
    case L'。':
    case L'！':
    case L'？':
    case L'、':
    case L'；':
    case L'：':
    case L',':
    case L'.':
    case L'!':
    case L'?':
    case L';':
    case L':':
        return true;
    default:
        return false;
    }
}

void SplitTwoLines(HDC mem, const std::wstring& text, int maxInner,
                   std::wstring& line1, std::wstring& line2) {
    line1 = text;
    line2.clear();
    if (text.empty() || MeasureTextWidth(mem, text) <= maxInner) return;

    size_t fit = 0;
    for (size_t n = 1; n <= text.size(); ++n) {
        if (MeasureTextWidth(mem, text.substr(0, n)) <= maxInner) fit = n;
        else break;
    }
    if (fit == 0) fit = 1;
    if (fit >= text.size()) return;

    size_t br = fit;
    size_t minKeep = fit / 2;
    if (minKeep < 1) minKeep = 1;
    for (size_t i = fit; i > minKeep; --i) {
        if (IsWrapBreak(text[i - 1])) {
            br = i;
            break;
        }
    }
    line1 = text.substr(0, br);
    line2 = text.substr(br);
    while (!line1.empty() && line1.back() == L' ') line1.pop_back();
    while (!line2.empty() && line2.front() == L' ') line2.erase(line2.begin());
    if (line2.empty()) {
        line1 = text;
    }
}

bool RenderCaptionBlock(const std::wstring& text, int fontSize, const std::wstring& fontName,
                        int maxWidth, int maxLines, const CaptionStyle& style,
                        std::vector<uint32_t>& pixels, int& width, int& height) {
    pixels.clear();
    width = height = 0;
    if (text.empty() || maxWidth < 40) return false;
    if (fontSize < 12) fontSize = 12;
    if (maxLines < 1) maxLines = 1;
    if (maxLines > 2) maxLines = 2;
    int pad = style.boxPadding < 0 ? 0 : style.boxPadding;
    int outline = style.outline < 0 ? 0 : style.outline;
    int opacity = style.backOpacity;
    if (opacity < 0) opacity = 0;
    if (opacity > 100) opacity = 100;
    int inset = pad + outline;
    int innerMax = maxWidth - inset * 2;
    if (innerMax < 8) innerMax = 8;
    int lineGap = 2;

    HDC screen = GetDC(nullptr);
    if (!screen) return false;
    HDC mem = CreateCompatibleDC(screen);
    if (!mem) {
        ReleaseDC(nullptr, screen);
        return false;
    }
    HFONT font = nullptr;
    HGDIOBJ oldFont = nullptr;
    std::wstring line1, line2;
    int textW = 0;
    int textH = 0;
    int lineH = 0;
    for (;;) {
        if (font) {
            SelectObject(mem, oldFont);
            DeleteObject(font);
        }
        font = CreateFontW(-fontSize, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                           OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                           DEFAULT_PITCH | FF_DONTCARE, fontName.c_str());
        if (!font) {
            DeleteDC(mem);
            ReleaseDC(nullptr, screen);
            return false;
        }
        oldFont = SelectObject(mem, font);
        RECT measure{0, 0, 0, 0};
        DrawTextW(mem, L"字", -1, &measure, DT_SINGLELINE | DT_NOPREFIX | DT_CALCRECT);
        lineH = measure.bottom - measure.top;
        int fullW = MeasureTextWidth(mem, text);
        line1 = text;
        line2.clear();
        if (fullW <= innerMax || maxLines == 1) {
            textW = fullW;
            textH = lineH;
        } else {
            SplitTwoLines(mem, text, innerMax, line1, line2);
            int w1 = MeasureTextWidth(mem, line1);
            int w2 = MeasureTextWidth(mem, line2);
            textW = (std::max)(w1, w2);
            textH = line2.empty() ? lineH : lineH * 2 + lineGap;
        }
        bool fits = textW <= innerMax && (line2.empty() || MeasureTextWidth(mem, line2) <= innerMax);
        if (fits || fontSize <= 12) break;
        --fontSize;
    }
    if (textW > innerMax) textW = innerMax;
    width = textW + inset * 2;
    height = textH + inset * 2;
    if (width > maxWidth) width = maxWidth;
    if (width < 8) width = 8;
    if (height < 8) height = 8;

    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = width;
    bi.bmiHeader.biHeight = -height;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    HBITMAP bmp = CreateDIBSection(mem, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (!bmp || !bits) {
        if (bmp) DeleteObject(bmp);
        if (oldFont) SelectObject(mem, oldFont);
        DeleteObject(font);
        DeleteDC(mem);
        ReleaseDC(nullptr, screen);
        return false;
    }
    HGDIOBJ oldBmp = SelectObject(mem, bmp);
    memset(bits, 0, static_cast<size_t>(width) * height * 4);
    SetBkMode(mem, TRANSPARENT);
    SetTextColor(mem, RGB(255, 255, 255));
    auto drawLine = [&](const std::wstring& line, int top) {
        if (line.empty()) return;
        RECT textRc{inset, top, width - inset, top + lineH};
        UINT fmt = DT_SINGLELINE | DT_NOPREFIX | DT_CENTER | DT_END_ELLIPSIS;
        DrawTextW(mem, line.c_str(), -1, &textRc, fmt);
    };
    drawLine(line1, inset);
    if (!line2.empty()) drawLine(line2, inset + lineH + lineGap);

    std::vector<uint8_t> cover(static_cast<size_t>(width) * height);
    auto* src = static_cast<uint32_t*>(bits);
    for (int i = 0; i < width * height; ++i) {
        uint32_t p = src[i];
        uint32_t r = (p >> 16) & 0xFF;
        uint32_t g = (p >> 8) & 0xFF;
        uint32_t b = p & 0xFF;
        uint32_t c = r;
        if (g > c) c = g;
        if (b > c) c = b;
        cover[static_cast<size_t>(i)] = static_cast<uint8_t>(c);
    }

    pixels.assign(static_cast<size_t>(width) * height, 0);
    int radius = 6;
    if (radius * 2 > width) radius = width / 2;
    if (radius * 2 > height) radius = height / 2;
    uint32_t backA = static_cast<uint32_t>(opacity * 255 / 100);
    for (int y = 0; y < height; ++y) {
        for (int x = 0; x < width; ++x) {
            if (!InsideRoundRect(x, y, width, height, radius)) continue;
            pixels[static_cast<size_t>(y) * width + x] = (backA << 24) | (style.backColor & 0xFFFFFF);
        }
    }

    auto stamp = [&](int dx, int dy, uint32_t rgb) {
        for (int y = 0; y < height; ++y) {
            int sy = y - dy;
            if (sy < 0 || sy >= height) continue;
            for (int x = 0; x < width; ++x) {
                int sx = x - dx;
                if (sx < 0 || sx >= width) continue;
                uint8_t a = cover[static_cast<size_t>(sy) * width + sx];
                if (a < 8) continue;
                size_t i = static_cast<size_t>(y) * width + x;
                pixels[i] = PremulBlend(pixels[i], rgb, a);
            }
        }
    };
    if (outline > 0) {
        for (int dy = -outline; dy <= outline; ++dy) {
            for (int dx = -outline; dx <= outline; ++dx) {
                if (dx == 0 && dy == 0) continue;
                stamp(dx, dy, 0x000000);
            }
        }
    }
    stamp(0, 0, style.textColor & 0xFFFFFF);

    SelectObject(mem, oldBmp);
    SelectObject(mem, oldFont);
    DeleteObject(bmp);
    DeleteObject(font);
    DeleteDC(mem);
    ReleaseDC(nullptr, screen);
    return true;
}

bool RenderCaptionLine(const std::wstring& text, int fontSize, const std::wstring& fontName,
                       int maxWidth, const CaptionStyle& style,
                       std::vector<uint32_t>& pixels, int& width, int& height) {
    return RenderCaptionBlock(text, fontSize, fontName, maxWidth, 1, style, pixels, width, height);
}

}  // namespace tvc

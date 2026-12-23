#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <cstdint>
#include <string>
#include <vector>

namespace tvc {

// Talks to the process-wide "TVTest Plugin OsdCompositor" window created by
// TVCaptionMod2 when EnOsdCompositor=1. Textures are added to the video surface,
// so Method=3 Japanese captions stay visible. Only textures created here are deleted.
class OsdClient {
public:
    bool Available() const;
    bool SurfaceSize(int& width, int& height) const;
    bool SurfaceRect(RECT& rc) const;
    // pixels are top-down, straight alpha, 0xAARRGGBB.
    bool SetTexture(int slot, const std::vector<uint32_t>& pixels, int width, int height, int left, int top);
    void ClearTexture(int slot);
    void ClearAll();

private:
    HWND Find() const;
    bool SendTexture(int slot, HBITMAP bitmap, int left, int top);

    int ids_[4]{};
};

// Render UTF-16 text into a top-down straight-alpha bitmap.
bool RenderTextBitmap(const std::wstring& text, int fontSize, const std::wstring& fontName,
                      int maxWidth, std::vector<uint32_t>& pixels, int& width, int& height);

struct CaptionStyle {
    uint32_t textColor = 0xFFFFFF;  // 0xRRGGBB
    uint32_t backColor = 0x000000;
    int backOpacity = 60;           // percent
    int boxPadding = 6;
    int outline = 1;                // glyph outline radius in pixels
};

// One caption line on a semi-transparent box. Shrinks from fontSize down to 12
// until the line fits maxWidth. Pixels are top-down straight alpha.
bool RenderCaptionLine(const std::wstring& text, int fontSize, const std::wstring& fontName,
                       int maxWidth, const CaptionStyle& style,
                       std::vector<uint32_t>& pixels, int& width, int& height);

// Same style as RenderCaptionLine. Very long text wraps to at most maxLines
// (1 or 2) and stays within maxWidth.
bool RenderCaptionBlock(const std::wstring& text, int fontSize, const std::wstring& fontName,
                        int maxWidth, int maxLines, const CaptionStyle& style,
                        std::vector<uint32_t>& pixels, int& width, int& height);

// Status line. Keeps the previous yellow caption style.
bool RenderStatusLine(const std::wstring& text, int fontSize, const std::wstring& fontName,
                      int maxWidth, std::vector<uint32_t>& pixels, int& width, int& height);

}  // namespace tvc

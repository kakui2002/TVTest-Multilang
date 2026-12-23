#pragma once

#include <algorithm>
#include <cmath>

namespace tvc {

struct CaptionRect {
    int left = 0;
    int top = 0;
    int right = 0;
    int bottom = 0;

    bool Empty() const { return right <= left || bottom <= top; }
    int Width() const { return right - left; }
    int Height() const { return bottom - top; }
};

// One ARIB statement in caption-plane coordinates.
// bounds is the union of every row, including character and line spacing.
struct StatementLayout {
    int planeWidth = 960;
    int planeHeight = 540;
    CaptionRect bounds;
    int rowCount = 0;
    int linePitch = 0;  // char height + vertical spacing, plane units
    int charPitch = 0;  // char width + horizontal spacing, plane units
    int textTop = 0;    // top of the first non-ruby row
    int lastRowTop = 0;
};

struct Mod2View {
    int viewXAdjust = 0;
    int viewYAdjust = 0;
    int fontSizeAdjust = 100;
    bool centering = false;
    bool shrinkSD = false;
};

struct PlaceRequest {
    int areaW = 0;
    int areaH = 0;
    int blockW = 0;
    int blockH = 0;
    CaptionRect japanese;
    bool avoidJapanese = true;
    int avoidGap = 8;
    bool preferAbove = false;
    int marginBottom = 36;
    int offsetX = 0;
    int offsetY = 0;
};

struct PlaceResult {
    int x = 0;
    int y = 0;
};

inline int ClampInt(int v, int lo, int hi) {
    if (v < lo) return lo;
    if (v > hi) return hi;
    return v;
}

// Scale a windowed pixel size to the current video height.
// baseHeight 480 keeps the configured size at the user's usual windowed video.
inline int ScaleMetric(int value, int videoHeight, int baseHeight, int minValue, int maxValue) {
    if (value <= 0) return 0;
    if (baseHeight < 1) baseHeight = 480;
    if (videoHeight < 1) videoHeight = baseHeight;
    int scaled = (value * videoHeight + baseHeight / 2) / baseHeight;
    return ClampInt(scaled, minValue, maxValue);
}

struct CaptionMetrics {
    int fontSize = 28;
    int japaneseFontSize = 22;
    int boxPadding = 6;
    int avoidGap = 8;
    int marginBottom = 36;
    int lineGap = 6;
    int outline = 1;
};

inline CaptionMetrics ScaleCaptionMetrics(const CaptionMetrics& base, bool autoScale,
                                          int videoHeight, int baseHeight) {
    if (!autoScale) return base;
    CaptionMetrics out = base;
    out.fontSize = ScaleMetric(base.fontSize, videoHeight, baseHeight, 12, 96);
    out.japaneseFontSize = ScaleMetric(base.japaneseFontSize, videoHeight, baseHeight, 12, 80);
    out.boxPadding = ScaleMetric(base.boxPadding, videoHeight, baseHeight, 2, 28);
    out.avoidGap = ScaleMetric(base.avoidGap, videoHeight, baseHeight, 2, 36);
    out.marginBottom = ScaleMetric(base.marginBottom, videoHeight, baseHeight, 8, 140);
    out.lineGap = ScaleMetric(base.lineGap, videoHeight, baseHeight, 2, 28);
    if (base.outline <= 0) out.outline = 0;
    else out.outline = ScaleMetric(base.outline, videoHeight, baseHeight, 1, 6);
    return out;
}

// If the union stopped at the first row, grow it to the full statement:
// rowCount * line pitch, and last row top + pitch. Pitch includes spacing.
inline void ExpandStatementBounds(StatementLayout& layout) {
    if (layout.rowCount <= 0 || layout.linePitch <= 0) return;
    if (layout.bounds.Empty() && layout.textTop >= 0) {
        layout.bounds.top = layout.textTop;
        layout.bounds.bottom = layout.textTop;
        layout.bounds.left = 0;
        layout.bounds.right = 1;
    }
    int lastBottom = layout.lastRowTop + layout.linePitch;
    if (lastBottom > layout.bounds.bottom) layout.bounds.bottom = lastBottom;

    // Packed TV captions advance by one line pitch per row. Using the full row
    // count covers the second row even if the stored box stopped at the first.
    // If the rows are farther apart, the union is already taller than this.
    int packedBottom = layout.textTop + layout.rowCount * layout.linePitch;
    if (packedBottom > layout.bounds.bottom) layout.bounds.bottom = packedBottom;
    if (layout.bounds.top > layout.textTop) layout.bounds.top = layout.textTop;
}

inline void PlaneDivisor(int planeW, int planeH, int& divW, int& divH, bool& profileC) {
    profileC = false;
    if (planeW == 320 && planeH == 180) {
        // TVCaptionMod2 C profile: scaleX /= 320+20/2
        divW = 330;
        divH = 180;
        profileC = true;
        return;
    }
    if (planeW == 720 && planeH == 480) {
        divW = 720;
        divH = 480;
        return;
    }
    if (planeW == 1920 && planeH == 1080) {
        divW = 1920;
        divH = 1080;
        return;
    }
    // HD default, same as TVCaptionMod2: 960x540 mapped onto the video rect.
    divW = 960;
    divH = 540;
}

// Map a plane rect into video-relative pixels, mirroring Mod2::SetOsdWindowOffsetAndScale.
inline CaptionRect MapStatementToVideo(const StatementLayout& layout, int videoW, int videoH,
                                       const Mod2View& view) {
    CaptionRect out;
    if (videoW <= 0 || videoH <= 0 || layout.bounds.Empty()) return out;

    int divW = 960, divH = 540;
    bool profileC = false;
    PlaneDivisor(layout.planeWidth, layout.planeHeight, divW, divH, profileC);

    double scaleX = static_cast<double>(videoW) / divW;
    double scaleY = static_cast<double>(videoH) / divH;
    double offsetX = 0;
    double offsetY = 0;
    bool shrink = false;
    if (profileC) {
        offsetY += (180 - 24 * 3) * scaleY;
    } else if (divW == 720 && divH == 480 && view.shrinkSD) {
        shrink = true;
        scaleX = scaleX * 27.0 / 32.0;
        offsetX += videoW * (32 - 27) / 32.0 / 2.0;
    }
    if (view.centering) {
        scaleX /= 1.5;
        scaleY /= 1.5;
        offsetX += videoW * (shrink ? 27 : 32) / 32.0 / 6.0;
    }
    int vx = ClampInt(view.viewXAdjust, -99, 99);
    int vy = ClampInt(view.viewYAdjust, -99, 99);
    offsetX += videoW * vx / 100.0;
    offsetY += videoH * vy / 100.0;

    out.left = static_cast<int>(std::floor(offsetX + layout.bounds.left * scaleX));
    out.top = static_cast<int>(std::floor(offsetY + layout.bounds.top * scaleY));
    out.right = static_cast<int>(std::ceil(offsetX + layout.bounds.right * scaleX));
    out.bottom = static_cast<int>(std::ceil(offsetY + layout.bounds.bottom * scaleY));

    // FontSizeAdjust enlarges glyphs inside the cell. Grow the avoid rect so a
    // larger Mod2 face still stays clear of the Chinese box.
    int adjust = view.fontSizeAdjust;
    if (adjust < 50) adjust = 50;
    if (adjust > 200) adjust = 200;
    if (adjust != 100 && layout.linePitch > 0) {
        int extra = static_cast<int>(std::ceil(layout.linePitch * scaleY * std::abs(adjust - 100) / 100.0));
        if (adjust > 100) {
            out.top -= extra / 2;
            out.bottom += extra - extra / 2;
            out.left -= extra / 2;
            out.right += extra - extra / 2;
        }
    }
    if (out.right <= out.left) out.right = out.left + 1;
    if (out.bottom <= out.top) out.bottom = out.top + 1;
    return out;
}

inline bool FitsInside(int y, int blockH, int areaH) {
    return y >= 0 && y + blockH <= areaH;
}

inline bool OverlapsY(int y, int blockH, const CaptionRect& ja, int gap) {
    if (ja.Empty()) return false;
    return y < ja.bottom + gap && y + blockH > ja.top - gap;
}

// Place the Chinese box beside the full Japanese statement.
// Prefer below (or above). If that side has no room, use the other side.
// Japanese at the top always puts Chinese below. Result is clamped to the video.
inline PlaceResult PlaceCaption(const PlaceRequest& req) {
    PlaceResult out;
    out.x = (req.areaW - req.blockW) / 2 + req.offsetX;
    if (req.blockW > 0) {
        if (out.x < 0) out.x = 0;
        if (out.x + req.blockW > req.areaW) out.x = (std::max)(0, req.areaW - req.blockW);
    }

    int gap = req.avoidGap < 0 ? 0 : req.avoidGap;
    bool useAvoid = req.avoidJapanese && !req.japanese.Empty() && req.blockH > 0 && req.areaH > 0;
    if (!useAvoid) {
        out.y = req.areaH - req.blockH - req.marginBottom + req.offsetY;
    } else {
        int below = req.japanese.bottom + gap;
        int above = req.japanese.top - gap - req.blockH;
        bool belowFits = FitsInside(below, req.blockH, req.areaH);
        bool aboveFits = FitsInside(above, req.blockH, req.areaH);
        bool japaneseAtTop = req.japanese.top <= req.areaH / 5;

        bool choseAbove = false;
        if (japaneseAtTop) {
            if (belowFits) out.y = below;
            else if (aboveFits) {
                out.y = above;
                choseAbove = true;
            } else {
                out.y = below;
            }
        } else if (req.preferAbove) {
            if (aboveFits) {
                out.y = above;
                choseAbove = true;
            } else if (belowFits) {
                out.y = below;
            } else {
                out.y = above;
                choseAbove = true;
            }
        } else {
            if (belowFits) out.y = below;
            else if (aboveFits) {
                out.y = above;
                choseAbove = true;
            } else {
                int roomBelow = req.areaH - req.japanese.bottom;
                int roomAbove = req.japanese.top;
                if (roomBelow >= roomAbove) out.y = below;
                else {
                    out.y = above;
                    choseAbove = true;
                }
            }
        }
        out.y += req.offsetY;
        (void)choseAbove;
    }

    if (req.blockH > 0 && req.areaH > 0) {
        if (out.y < 0) out.y = 0;
        if (out.y + req.blockH > req.areaH) out.y = (std::max)(0, req.areaH - req.blockH);
    }

    // After clamping, if the box still covers the Japanese rect, try the other side.
    if (useAvoid && OverlapsY(out.y, req.blockH, req.japanese, gap)) {
        int below = req.japanese.bottom + gap + req.offsetY;
        int above = req.japanese.top - gap - req.blockH + req.offsetY;
        int alt = (out.y + req.blockH / 2 >= (req.japanese.top + req.japanese.bottom) / 2) ? above : below;
        if (FitsInside(alt, req.blockH, req.areaH) && !OverlapsY(alt, req.blockH, req.japanese, gap)) {
            out.y = alt;
        }
    }
    return out;
}

}  // namespace tvc

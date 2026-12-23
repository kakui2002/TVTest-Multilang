#include "caption_extract.h"

#include "aribcaption/caption.hpp"
#include "aribcaption/context.hpp"
#include "aribcaption/decoder.hpp"

#include <algorithm>
#include <climits>
#include <set>

namespace tvc {
namespace {

void IncludeBox(CaptionRect& box, bool& any, int left, int top, int right, int bottom) {
    if (right <= left || bottom <= top) return;
    if (!any) {
        box.left = left;
        box.top = top;
        box.right = right;
        box.bottom = bottom;
        any = true;
        return;
    }
    box.left = (std::min)(box.left, left);
    box.top = (std::min)(box.top, top);
    box.right = (std::max)(box.right, right);
    box.bottom = (std::max)(box.bottom, bottom);
}

}  // namespace

struct CaptionExtractor::Impl {
    aribcaption::Context context;
    aribcaption::Decoder caption{context};
    aribcaption::Decoder super{context};
    bool ready = false;
};

CaptionExtractor::CaptionExtractor() : impl_(new Impl) {
    bool a = impl_->caption.Initialize(aribcaption::EncodingScheme::kARIB_STD_B24_JIS,
                                       aribcaption::CaptionType::kCaption);
    bool b = impl_->super.Initialize(aribcaption::EncodingScheme::kARIB_STD_B24_JIS,
                                     aribcaption::CaptionType::kSuperimpose);
    impl_->ready = a && b;
}

CaptionExtractor::~CaptionExtractor() { delete impl_; }

bool CaptionExtractor::Ready() const { return impl_ && impl_->ready; }

void CaptionExtractor::Reset() {
    if (!impl_) return;
    impl_->caption.Flush();
    impl_->super.Flush();
}

bool CaptionExtractor::Decode(const uint8_t* payload, size_t len, int64_t ptsMs, bool superimpose, ExtractedCaption& out) {
    if (!Ready() || !payload || len == 0) return false;
    aribcaption::Decoder& dec = superimpose ? impl_->super : impl_->caption;
    aribcaption::DecodeResult result;
    auto status = dec.Decode(payload, len, ptsMs < 0 ? aribcaption::PTS_NOPTS : ptsMs, result);
    if (status != aribcaption::DecodeStatus::kGotCaption || !result.caption) return false;

    const aribcaption::Caption& cap = *result.caption;
    out = {};
    out.ptsMs = cap.pts == aribcaption::PTS_NOPTS ? -1 : cap.pts;
    out.planeHeight = cap.plane_height > 0 ? cap.plane_height : 540;
    out.superimpose = superimpose;
    out.clear = (cap.flags & aribcaption::kCaptionFlagsClearScreen) != 0;
    out.layout.planeWidth = cap.plane_width > 0 ? cap.plane_width : 960;
    out.layout.planeHeight = out.planeHeight;

    std::string text = cap.text;
    bool any = false;
    int textTop = INT_MAX;
    int lastRowTop = 0;
    int linePitch = 0;
    int charPitch = 0;
    std::set<int> rows;

    for (const auto& region : cap.regions) {
        int regionRight = region.x + region.width;
        int regionBottom = region.y + region.height;
        IncludeBox(out.layout.bounds, any, region.x, region.y, regionRight, regionBottom);

        for (const auto& ch : region.chars) {
            int pitchW = ch.section_width();
            int pitchH = ch.section_height();
            if (pitchW < ch.char_width) pitchW = ch.char_width;
            if (pitchH < ch.char_height) pitchH = ch.char_height;
            IncludeBox(out.layout.bounds, any, ch.x, ch.y, ch.x + pitchW, ch.y + pitchH);
            if (!region.is_ruby) {
                if (pitchH > linePitch) linePitch = pitchH;
                if (pitchW > charPitch) charPitch = pitchW;
            }
            if (text.empty()) {
                if (ch.type == aribcaption::CaptionCharType::kDRCS) {
                    auto it = cap.drcs_map.find(ch.drcs_code);
                    if (it != cap.drcs_map.end() && !it->second.alternative_text.empty()) {
                        text += it->second.alternative_text;
                    }
                } else if (ch.u8str[0]) {
                    text += ch.u8str;
                }
            }
        }
        if (text.empty() && !region.chars.empty()) text.push_back('\n');

        if (!region.is_ruby) {
            rows.insert(region.y);
            if (region.y < textTop) textTop = region.y;
            if (region.y > lastRowTop) lastRowTop = region.y;
            if (region.height > linePitch) linePitch = region.height;
        }
    }

    out.layout.rowCount = static_cast<int>(rows.size());
    out.layout.linePitch = linePitch;
    out.layout.charPitch = charPitch;
    out.layout.textTop = textTop == INT_MAX ? 0 : textTop;
    out.layout.lastRowTop = lastRowTop;
    if (any) ExpandStatementBounds(out.layout);
    out.bottomY = any ? out.layout.bounds.bottom : 0;
    out.text = text;
    if (out.text.empty() && !out.clear) out.clear = true;
    return true;
}

}  // namespace tvc

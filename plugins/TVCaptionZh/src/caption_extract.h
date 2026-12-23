#pragma once

#include "caption_place.h"

#include <cstdint>
#include <string>

namespace tvc {

struct ExtractedCaption {
    std::string text;
    int64_t ptsMs = -1;
    int planeHeight = 540;
    int bottomY = 0;
    StatementLayout layout;
    bool clear = false;
    bool superimpose = false;
};

class CaptionExtractor {
public:
    CaptionExtractor();
    ~CaptionExtractor();
    CaptionExtractor(const CaptionExtractor&) = delete;
    CaptionExtractor& operator=(const CaptionExtractor&) = delete;

    bool Ready() const;
    void Reset();
    bool Decode(const uint8_t* payload, size_t len, int64_t ptsMs, bool superimpose, ExtractedCaption& out);

private:
    struct Impl;
    Impl* impl_ = nullptr;
};

}  // namespace tvc

#include "caption_gate.h"

namespace tvc {

void CaptionGate::Reset() {
    pending_.clear();
    lastFinal_.clear();
    lastOffered_.clear();
    pendingSince_ = 0;
    hasPending_ = false;
}

bool CaptionGate::Offer(const std::string& cleaned, int64_t nowMs) {
    if (cleaned == lastOffered_) return false;
    lastOffered_ = cleaned;
    pending_ = cleaned;
    pendingSince_ = nowMs;
    hasPending_ = true;
    return true;
}

bool CaptionGate::TakeFinal(int64_t nowMs, std::string& out) {
    if (!hasPending_) return false;
    if (nowMs - pendingSince_ < finalizeMs_) return false;
    hasPending_ = false;
    if (pending_ == lastFinal_) return false;
    lastFinal_ = pending_;
    out = pending_;
    return true;
}

void ContextWindow::Push(const std::string& line) {
    if (limit_ <= 0 || line.empty()) return;
    if (!lines_.empty() && lines_.back() == line) return;
    lines_.push_back(line);
    while (static_cast<int>(lines_.size()) > limit_) lines_.erase(lines_.begin());
}

std::string ContextWindow::Join() const {
    std::string o;
    for (const auto& line : lines_) {
        if (!o.empty()) o.push_back('\n');
        o += line;
    }
    return o;
}

}  // namespace tvc

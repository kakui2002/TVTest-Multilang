#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace tvc {

// Holds the newest caption until it stays unchanged for finalizeMs.
// Intermediate ARIB updates are dropped so only finalized text is translated.
class CaptionGate {
public:
    void Reset();
    void SetFinalizeMs(int ms) { finalizeMs_ = ms < 0 ? 0 : ms; }

    // Returns true if this text is new relative to the last accepted caption.
    bool Offer(const std::string& cleaned, int64_t nowMs);

    // If a caption has been stable long enough, returns it once.
    bool TakeFinal(int64_t nowMs, std::string& out);

    const std::string& Pending() const { return pending_; }
    const std::string& LastFinal() const { return lastFinal_; }

private:
    int finalizeMs_ = 450;
    std::string pending_;
    std::string lastFinal_;
    std::string lastOffered_;
    int64_t pendingSince_ = 0;
    bool hasPending_ = false;
};

class ContextWindow {
public:
    void SetLimit(int n) { limit_ = n < 0 ? 0 : n; }
    void Clear() { lines_.clear(); }
    void Push(const std::string& line);
    std::string Join() const;

private:
    int limit_ = 3;
    std::vector<std::string> lines_;
};

}  // namespace tvc

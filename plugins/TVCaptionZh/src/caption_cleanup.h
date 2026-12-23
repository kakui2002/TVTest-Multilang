#pragma once

#include <string>
#include <string_view>

namespace tvc {

struct CleanupOptions {
    bool stripSpeaker = true;
    bool stripMusic = true;
    bool stripRubyMarks = true;
    bool collapseSpace = true;
};

// Clean ARIB-derived caption text before translation.
// Drops replacement/PUA leftovers, speaker labels, music marks, and ruby brackets.
std::string CleanupCaptionText(std::string_view utf8, const CleanupOptions& opt = {});

// True when the cleaned line has nothing worth sending to a translator.
bool CaptionTextIsSkippable(std::string_view cleaned);

// ARIB ClearScreen means the previous caption is erased before this statement is shown.
// A statement that still has text must be translated even when that flag is set.
bool CaptionShouldTranslate(bool clearScreen, std::string_view cleaned);

}  // namespace tvc

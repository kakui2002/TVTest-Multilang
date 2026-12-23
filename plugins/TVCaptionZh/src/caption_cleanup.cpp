#include "caption_cleanup.h"

#include "utf8.h"

#include <string>
#include <vector>

namespace tvc {
namespace {

bool IsMusic(char32_t cp) {
    return cp == 0x266A || cp == 0x2669 || cp == 0x266B || cp == 0x266C || cp == 0xFF04 ||
           cp == 0x301C || cp == 0xFF5E;
}

bool IsOpenSpeaker(char32_t cp) {
    return cp == '(' || cp == 0xFF08 || cp == 0x3010 || cp == 0x3014 || cp == 0x300C || cp == 0x300E;
}

char32_t CloseOf(char32_t open) {
    switch (open) {
    case '(': return ')';
    case 0xFF08: return 0xFF09;
    case 0x3010: return 0x3011;
    case 0x3014: return 0x3015;
    case 0x300C: return 0x300D;
    case 0x300E: return 0x300F;
    default: return 0;
    }
}

bool LooksLikeSpeaker(std::string_view inner) {
    std::string t = TrimCopy(inner);
    if (t.empty() || t.size() > 36) return false;
    // Speaker labels are short and usually have no sentence punctuation.
    size_t i = 0;
    char32_t cp = 0;
    int chars = 0;
    while (Utf8Next(t, i, cp)) {
        ++chars;
        if (cp == 0x3002 || cp == 0xFF01 || cp == 0xFF1F || cp == '!' || cp == '?' || cp == 0x3001) return false;
    }
    return chars > 0 && chars <= 12;
}

std::string StripSpeakerLabels(std::string_view s) {
    std::string out;
    size_t i = 0;
    while (i < s.size()) {
        size_t start = i;
        char32_t cp = 0;
        Utf8Next(s, i, cp);
        char32_t close = IsOpenSpeaker(cp) ? CloseOf(cp) : 0;
        if (!close) {
            out.append(s.substr(start, i - start));
            continue;
        }
        size_t innerBegin = i;
        bool closed = false;
        size_t j = i;
        while (j < s.size()) {
            size_t before = j;
            char32_t c2 = 0;
            Utf8Next(s, j, c2);
            if (c2 == close) {
                std::string_view inner = s.substr(innerBegin, before - innerBegin);
                if (LooksLikeSpeaker(inner)) {
                    i = j;
                    closed = true;
                }
                break;
            }
            if (c2 == '\n') break;
        }
        if (!closed) out.append(s.substr(start, i - start));
    }
    return out;
}

std::string StripRubyMarks(std::string_view s) {
    // 《漢字》 or 漢字《かんじ》 leftovers: drop the ruby annotation in 《》 / 〈〉.
    std::string out;
    size_t i = 0;
    while (i < s.size()) {
        size_t start = i;
        char32_t cp = 0;
        Utf8Next(s, i, cp);
        char32_t close = 0;
        if (cp == 0x300A) close = 0x300B;
        else if (cp == 0x3008) close = 0x3009;
        if (!close) {
            out.append(s.substr(start, i - start));
            continue;
        }
        bool closed = false;
        size_t j = i;
        while (j < s.size()) {
            char32_t c2 = 0;
            Utf8Next(s, j, c2);
            if (c2 == close) { closed = true; break; }
            if (c2 == '\n') break;
        }
        if (closed) i = j;
        else out.append(s.substr(start, i - start));
    }
    return out;
}

}  // namespace

std::string CleanupCaptionText(std::string_view utf8, const CleanupOptions& opt) {
    std::string filtered;
    filtered.reserve(utf8.size());
    size_t i = 0;
    char32_t cp = 0;
    while (Utf8Next(utf8, i, cp)) {
        if (cp == 0xFFFD) continue;
        if (cp >= 0xE000 && cp <= 0xF8FF) continue;          // BMP PUA gaiji leftovers
        if (cp >= 0xF0000 && cp <= 0x10FFFD) continue;        // supplementary PUA
        if (cp < 0x20 && cp != '\n' && cp != '\t') continue;
        if (opt.stripMusic && IsMusic(cp)) continue;
        if (cp == '\t') cp = ' ';
        AppendUtf8(filtered, cp);
    }

    if (opt.stripRubyMarks) filtered = StripRubyMarks(filtered);
    if (opt.stripSpeaker) filtered = StripSpeakerLabels(filtered);

    if (opt.collapseSpace) {
        std::string collapsed;
        collapsed.reserve(filtered.size());
        bool prevSpace = false;
        size_t k = 0;
        char32_t c = 0;
        while (Utf8Next(filtered, k, c)) {
            bool sp = (c == ' ' || c == 0x3000);
            if (c == '\n') {
                while (!collapsed.empty() && (collapsed.back() == ' ')) collapsed.pop_back();
                if (!collapsed.empty() && collapsed.back() != '\n') collapsed.push_back('\n');
                prevSpace = false;
                continue;
            }
            if (sp) {
                if (!prevSpace && !collapsed.empty() && collapsed.back() != '\n') {
                    collapsed.push_back(' ');
                    prevSpace = true;
                }
                continue;
            }
            AppendUtf8(collapsed, c);
            prevSpace = false;
        }
        filtered.swap(collapsed);
    }

    // Drop empty lines produced by cleanup.
    std::string lines;
    size_t pos = 0;
    while (pos <= filtered.size()) {
        size_t nl = filtered.find('\n', pos);
        std::string_view line = nl == std::string::npos
            ? std::string_view(filtered).substr(pos)
            : std::string_view(filtered).substr(pos, nl - pos);
        std::string t = TrimCopy(line);
        if (!t.empty()) {
            if (!lines.empty()) lines.push_back('\n');
            lines += t;
        }
        if (nl == std::string::npos) break;
        pos = nl + 1;
    }
    return lines;
}

bool CaptionTextIsSkippable(std::string_view cleaned) {
    std::string t = TrimCopy(cleaned);
    if (t.empty()) return true;
    size_t i = 0;
    char32_t cp = 0;
    int meaningful = 0;
    while (Utf8Next(t, i, cp)) {
        if (cp == ' ' || cp == '\n' || cp == 0x3000 || cp == 0x30FB || cp == 0x2026 ||
            cp == '.' || cp == 0x3002 || cp == '-' || cp == 0x30FC ||
            cp == 0x266A || cp == 0x2669 || cp == 0x266B || cp == 0x266C) {
            continue;
        }
        ++meaningful;
    }
    return meaningful == 0;
}

bool CaptionShouldTranslate(bool clearScreen, std::string_view cleaned) {
    (void)clearScreen;
    return !CaptionTextIsSkippable(cleaned);
}

}  // namespace tvc

#pragma once

#include <string>

namespace tvc {

// Collapse ARIB line breaks so each language is drawn as one line.
inline std::string JoinOneLine(const std::string& text) {
    std::string out;
    out.reserve(text.size());
    bool pendingBreak = false;
    for (unsigned char ch : text) {
        if (ch == '\n' || ch == '\r') {
            pendingBreak = !out.empty();
            continue;
        }
        if (pendingBreak) {
            if (ch != ' ' && (out.empty() || out.back() != ' ')) out.push_back(' ');
            pendingBreak = false;
        }
        out.push_back(static_cast<char>(ch));
    }
    while (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}

// chinese: translation only. japanese: source only. both: source, then translation.
inline std::string BuildDisplayText(const std::string& mode, const std::string& japanese,
                                    const std::string& chinese) {
    std::string ja = JoinOneLine(japanese);
    std::string zh = JoinOneLine(chinese);
    if (mode == "japanese") return ja;
    if (mode == "both") {
        if (ja.empty()) return zh;
        if (zh.empty()) return ja;
        return ja + "\n" + zh;
    }
    return zh;
}

}  // namespace tvc

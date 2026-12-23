#pragma once

#include <string>
#include <string_view>

namespace tvc {

inline bool Utf8Next(std::string_view s, size_t& i, char32_t& cp) {
    if (i >= s.size()) return false;
    unsigned char c = static_cast<unsigned char>(s[i]);
    if (c < 0x80) {
        cp = c;
        i += 1;
        return true;
    }
    int need = 0;
    char32_t minv = 0;
    if ((c & 0xE0) == 0xC0) { need = 1; cp = c & 0x1F; minv = 0x80; }
    else if ((c & 0xF0) == 0xE0) { need = 2; cp = c & 0x0F; minv = 0x800; }
    else if ((c & 0xF8) == 0xF0) { need = 3; cp = c & 0x07; minv = 0x10000; }
    else { cp = 0xFFFD; i += 1; return true; }
    if (i + need >= s.size()) { cp = 0xFFFD; i = s.size(); return true; }
    for (int n = 1; n <= need; ++n) {
        unsigned char cc = static_cast<unsigned char>(s[i + n]);
        if ((cc & 0xC0) != 0x80) { cp = 0xFFFD; i += 1; return true; }
        cp = (cp << 6) | (cc & 0x3F);
    }
    if (cp < minv || cp > 0x10FFFF || (cp >= 0xD800 && cp <= 0xDFFF)) cp = 0xFFFD;
    i += static_cast<size_t>(need + 1);
    return true;
}

inline void AppendUtf8(std::string& out, char32_t cp) {
    if (cp < 0x80) {
        out.push_back(static_cast<char>(cp));
    } else if (cp < 0x800) {
        out.push_back(static_cast<char>(0xC0 | (cp >> 6)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else if (cp < 0x10000) {
        out.push_back(static_cast<char>(0xE0 | (cp >> 12)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    } else {
        out.push_back(static_cast<char>(0xF0 | (cp >> 18)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 12) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | ((cp >> 6) & 0x3F)));
        out.push_back(static_cast<char>(0x80 | (cp & 0x3F)));
    }
}

inline std::string TrimCopy(std::string_view s) {
    size_t b = 0, e = s.size();
    auto issp = [](unsigned char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n' || c == '\v' || c == '\f'; };
    while (b < e && issp(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && issp(static_cast<unsigned char>(s[e - 1]))) --e;
    // Also trim ideographic space U+3000
    auto trimWide = [&](bool front) {
        while (b < e) {
            size_t i = front ? b : e;
            if (!front) {
                // walk back one codepoint
                size_t j = e;
                while (j > b && (static_cast<unsigned char>(s[j - 1]) & 0xC0) == 0x80) --j;
                if (j > b) --j;
                i = j;
            }
            size_t k = i;
            char32_t cp = 0;
            if (!Utf8Next(s, k, cp)) break;
            if (cp != 0x3000 && cp != 0x00A0) break;
            if (front) b = k;
            else e = i;
        }
    };
    trimWide(true);
    trimWide(false);
    return std::string(s.substr(b, e - b));
}

inline std::string JsonEscape(std::string_view s) {
    std::string o;
    o.reserve(s.size() + 8);
    for (unsigned char c : s) {
        switch (c) {
        case '"': o += "\\\""; break;
        case '\\': o += "\\\\"; break;
        case '\b': o += "\\b"; break;
        case '\f': o += "\\f"; break;
        case '\n': o += "\\n"; break;
        case '\r': o += "\\r"; break;
        case '\t': o += "\\t"; break;
        default:
            if (c < 0x20) {
                const char* hex = "0123456789abcdef";
                o += "\\u00";
                o.push_back(hex[c >> 4]);
                o.push_back(hex[c & 0xF]);
            } else {
                o.push_back(static_cast<char>(c));
            }
        }
    }
    return o;
}

}  // namespace tvc

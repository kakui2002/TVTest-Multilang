#include "json_util.h"

#include "utf8.h"

namespace tvc {
namespace {

void SkipWs(std::string_view s, size_t& i) {
    while (i < s.size() && (s[i] == ' ' || s[i] == '\t' || s[i] == '\r' || s[i] == '\n')) ++i;
}

bool ParseString(std::string_view s, size_t& i, std::string& out) {
    if (i >= s.size() || s[i] != '"') return false;
    ++i;
    out.clear();
    while (i < s.size()) {
        unsigned char c = static_cast<unsigned char>(s[i++]);
        if (c == '"') return true;
        if (c == '\\') {
            if (i >= s.size()) return false;
            char e = s[i++];
            switch (e) {
            case '"': case '\\': case '/': out.push_back(e); break;
            case 'b': out.push_back('\b'); break;
            case 'f': out.push_back('\f'); break;
            case 'n': out.push_back('\n'); break;
            case 'r': out.push_back('\r'); break;
            case 't': out.push_back('\t'); break;
            case 'u': {
                if (i + 4 > s.size()) return false;
                auto hex = [](char h) -> int {
                    if (h >= '0' && h <= '9') return h - '0';
                    if (h >= 'a' && h <= 'f') return h - 'a' + 10;
                    if (h >= 'A' && h <= 'F') return h - 'A' + 10;
                    return -1;
                };
                int v = 0;
                for (int n = 0; n < 4; ++n) {
                    int h = hex(s[i++]);
                    if (h < 0) return false;
                    v = (v << 4) | h;
                }
                char32_t cp = static_cast<char32_t>(v);
                if (cp >= 0xD800 && cp <= 0xDBFF && i + 6 <= s.size() && s[i] == '\\' && s[i + 1] == 'u') {
                    i += 2;
                    int v2 = 0;
                    bool ok = true;
                    for (int n = 0; n < 4; ++n) {
                        int h = hex(s[i++]);
                        if (h < 0) { ok = false; break; }
                        v2 = (v2 << 4) | h;
                    }
                    if (ok && v2 >= 0xDC00 && v2 <= 0xDFFF) {
                        cp = 0x10000 + (((cp - 0xD800) << 10) | (v2 - 0xDC00));
                    }
                }
                AppendUtf8(out, cp);
                break;
            }
            default: out.push_back(e); break;
            }
        } else {
            out.push_back(static_cast<char>(c));
        }
    }
    return false;
}

bool SkipValue(std::string_view s, size_t& i);

bool SkipValue(std::string_view s, size_t& i) {
    SkipWs(s, i);
    if (i >= s.size()) return false;
    char c = s[i];
    if (c == '"') {
        std::string tmp;
        return ParseString(s, i, tmp);
    }
    if (c == '{') {
        ++i;
        SkipWs(s, i);
        if (i < s.size() && s[i] == '}') { ++i; return true; }
        while (i < s.size()) {
            SkipWs(s, i);
            std::string key;
            if (!ParseString(s, i, key)) return false;
            SkipWs(s, i);
            if (i >= s.size() || s[i] != ':') return false;
            ++i;
            if (!SkipValue(s, i)) return false;
            SkipWs(s, i);
            if (i < s.size() && s[i] == ',') { ++i; continue; }
            if (i < s.size() && s[i] == '}') { ++i; return true; }
            return false;
        }
        return false;
    }
    if (c == '[') {
        ++i;
        SkipWs(s, i);
        if (i < s.size() && s[i] == ']') { ++i; return true; }
        while (i < s.size()) {
            if (!SkipValue(s, i)) return false;
            SkipWs(s, i);
            if (i < s.size() && s[i] == ',') { ++i; continue; }
            if (i < s.size() && s[i] == ']') { ++i; return true; }
            return false;
        }
        return false;
    }
    // literal / number
    while (i < s.size()) {
        char d = s[i];
        if (d == ',' || d == '}' || d == ']' || d == ' ' || d == '\t' || d == '\r' || d == '\n') break;
        ++i;
    }
    return true;
}

void Walk(std::string_view s, size_t& i, std::string_view key, std::vector<std::string>* all, std::string* first, bool& found) {
    SkipWs(s, i);
    if (i >= s.size() || found && first) return;
    char c = s[i];
    if (c == '{') {
        ++i;
        SkipWs(s, i);
        if (i < s.size() && s[i] == '}') { ++i; return; }
        while (i < s.size()) {
            SkipWs(s, i);
            std::string k;
            if (!ParseString(s, i, k)) return;
            SkipWs(s, i);
            if (i >= s.size() || s[i] != ':') return;
            ++i;
            SkipWs(s, i);
            if (k == key && i < s.size() && s[i] == '"') {
                std::string val;
                size_t save = i;
                if (ParseString(s, i, val)) {
                    if (all) all->push_back(val);
                    if (first && !found) { *first = val; found = true; return; }
                } else {
                    i = save;
                    if (!SkipValue(s, i)) return;
                }
            } else {
                Walk(s, i, key, all, first, found);
                if (found && first) return;
            }
            SkipWs(s, i);
            if (i < s.size() && s[i] == ',') { ++i; continue; }
            if (i < s.size() && s[i] == '}') { ++i; return; }
            return;
        }
        return;
    }
    if (c == '[') {
        ++i;
        SkipWs(s, i);
        if (i < s.size() && s[i] == ']') { ++i; return; }
        while (i < s.size()) {
            Walk(s, i, key, all, first, found);
            if (found && first) return;
            SkipWs(s, i);
            if (i < s.size() && s[i] == ',') { ++i; continue; }
            if (i < s.size() && s[i] == ']') { ++i; return; }
            return;
        }
        return;
    }
    SkipValue(s, i);
}

}  // namespace

bool JsonFindString(std::string_view json, std::string_view key, std::string& out) {
    size_t i = 0;
    bool found = false;
    out.clear();
    Walk(json, i, key, nullptr, &out, found);
    return found;
}

void JsonFindAllStrings(std::string_view json, std::string_view key, std::vector<std::string>& out) {
    size_t i = 0;
    bool found = false;
    Walk(json, i, key, &out, nullptr, found);
}

bool JsonOpenAiContent(std::string_view json, std::string& out) {
    // Prefer message.content. A naive search for "content" can hit reasoning_content first
    // on some providers, so walk objects and take the content inside message.
    size_t msg = json.find("\"message\"");
    if (msg != std::string_view::npos) {
        std::string_view tail = json.substr(msg);
        if (JsonFindString(tail, "content", out) && !out.empty()) return true;
    }
    return JsonFindString(json, "content", out) && !out.empty();
}

bool JsonTranslationTexts(std::string_view json, std::vector<std::string>& out) {
    out.clear();
    JsonFindAllStrings(json, "text", out);
    // Azure/DeepL responses also contain other "text"? DeepL uses translations[].text.
    // Azure uses translations[].text as well. Filter empties.
    std::vector<std::string> kept;
    for (auto& t : out) {
        if (!t.empty()) kept.push_back(std::move(t));
    }
    out.swap(kept);
    return !out.empty();
}

}  // namespace tvc

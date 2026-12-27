#include "translate_api.h"

#include "json_util.h"
#include "utf8.h"

#include <cctype>
#include <sstream>

namespace tvc {
namespace {

std::string Lower(std::string_view s) {
    std::string o(s);
    for (char& c : o) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return o;
}

std::string TrimSlash(std::string s) {
    while (!s.empty() && (s.back() == '/' || s.back() == ' ')) s.pop_back();
    return s;
}

bool ContainsI(std::string_view hay, std::string_view needle) {
    return Lower(hay).find(Lower(needle)) != std::string::npos;
}

std::string JsonStringArray(const std::vector<std::string>& items) {
    std::string o = "[";
    for (size_t i = 0; i < items.size(); ++i) {
        if (i) o += ",";
        o += "\"";
        o += JsonEscape(items[i]);
        o += "\"";
    }
    o += "]";
    return o;
}

bool DeepLFreeKey(std::string_view key) {
    return key.size() >= 3 && key.substr(key.size() - 3) == ":fx";
}

std::string DeepLHost(const BackendConfig& cfg) {
    std::string mode = Lower(cfg.endpointMode.empty() ? "auto" : cfg.endpointMode);
    if (mode == "free") return "https://api-free.deepl.com";
    if (mode == "pro") return "https://api.deepl.com";
    return DeepLFreeKey(cfg.apiKey) ? "https://api-free.deepl.com" : "https://api.deepl.com";
}

// Minimal nested-array walker for the unofficial Google Translate web payload.
bool ParseJsonStringAt(std::string_view s, size_t& i, std::string& out) {
    if (i >= s.size() || s[i] != '"') return false;
    ++i;
    out.clear();
    while (i < s.size()) {
        char c = s[i++];
        if (c == '"') return true;
        if (c == '\\' && i < s.size()) {
            char e = s[i++];
            if (e == 'n') out.push_back('\n');
            else if (e == 't') out.push_back('\t');
            else if (e == 'u' && i + 4 <= s.size()) {
                auto hex = [](char h) -> int {
                    if (h >= '0' && h <= '9') return h - '0';
                    if (h >= 'a' && h <= 'f') return h - 'a' + 10;
                    if (h >= 'A' && h <= 'F') return h - 'A' + 10;
                    return -1;
                };
                int v = 0;
                bool ok = true;
                for (int n = 0; n < 4; ++n) {
                    int h = hex(s[i++]);
                    if (h < 0) { ok = false; break; }
                    v = (v << 4) | h;
                }
                if (ok) AppendUtf8(out, static_cast<char32_t>(v));
            } else out.push_back(e);
        } else {
            out.push_back(c);
        }
    }
    return false;
}

void SkipWsLocal(std::string_view s, size_t& i) {
    while (i < s.size() && (s[i] == ' ' || s[i] == '\n' || s[i] == '\r' || s[i] == '\t')) ++i;
}

}  // namespace

const char* BackendName(BackendKind kind) {
    switch (kind) {
    case BackendKind::Edge: return "edge";
    case BackendKind::GoogleWeb: return "googleweb";
    case BackendKind::DeepLWeb: return "deeplweb";
    case BackendKind::GoogleCloud: return "googlecloud";
    case BackendKind::DeepL: return "deepl";
    case BackendKind::Azure: return "azure";
    case BackendKind::Gemini: return "gemini";
    case BackendKind::DeepSeek: return "deepseek";
    case BackendKind::OpenAI: return "openai";
    }
    return "edge";
}

bool BackendIsNoKey(BackendKind kind) {
    return kind == BackendKind::Edge || kind == BackendKind::GoogleWeb || kind == BackendKind::DeepLWeb;
}

bool ParseBackendKind(std::string_view name, BackendKind& out) {
    std::string n = Lower(TrimCopy(name));
    if (n == "edge" || n == "microsoft" || n == "bing") { out = BackendKind::Edge; return true; }
    if (n == "deeplweb" || n == "deepl-web" || n == "deeplx") { out = BackendKind::DeepLWeb; return true; }
    if (n == "googleweb" || n == "google" || n == "gtx") { out = BackendKind::GoogleWeb; return true; }
    if (n == "googlecloud" || n == "gcloud" || n == "cloudtranslate") { out = BackendKind::GoogleCloud; return true; }
    if (n == "deepl" || n == "deeplfree" || n == "deepl-free") { out = BackendKind::DeepL; return true; }
    if (n == "azure") { out = BackendKind::Azure; return true; }
    if (n == "gemini") { out = BackendKind::Gemini; return true; }
    if (n == "deepseek") { out = BackendKind::DeepSeek; return true; }
    if (n == "openai" || n == "openai-compatible") { out = BackendKind::OpenAI; return true; }
    return false;
}

std::vector<BackendKind> ParseBackendList(std::string_view csv) {
    std::vector<BackendKind> out;
    std::string cur;
    auto flush = [&]() {
        BackendKind k;
        if (ParseBackendKind(cur, k)) out.push_back(k);
        cur.clear();
    };
    for (char c : csv) {
        if (c == ',' || c == ';' || c == '|' || c == ' ') flush();
        else cur.push_back(c);
    }
    flush();
    return out;
}

std::string UrlEncode(std::string_view s) {
    static const char* hex = "0123456789ABCDEF";
    std::string o;
    for (unsigned char c : s) {
        if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~') o.push_back(static_cast<char>(c));
        else {
            o.push_back('%');
            o.push_back(hex[c >> 4]);
            o.push_back(hex[c & 0xF]);
        }
    }
    return o;
}

std::string JoinChatCompletionsUrl(std::string_view baseUrl) {
    std::string b = TrimSlash(std::string(baseUrl));
    if (b.size() >= 17 && b.compare(b.size() - 17, 17, "/chat/completions") == 0) return b;
    return b + "/chat/completions";
}

std::string NormalizeTargetLanguage(std::string_view language) {
    std::string value(language);
    for (char& c : value) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (value.empty()) return {};
    if (value == "zh-cn" || value == "zh-hans" || value == "zh_cn" || value == "zh" || value == "chinese")
        return "zh-CN";
    if (value == "zh-tw" || value == "zh-hant" || value == "zh_tw") return "zh-TW";
    if (value == "en" || value == "en-us" || value == "english") return "en";
    if (value == "ko" || value == "ko-kr" || value == "korean") return "ko";
    return {};
}

static const char* GoogleTarget(std::string_view language) {
    std::string lang = NormalizeTargetLanguage(language);
    if (lang == "zh-TW") return "zh-TW";
    if (lang == "en") return "en";
    if (lang == "ko") return "ko";
    if (lang == "zh-CN") return "zh-CN";
    return "";
}

static const char* HansTarget(std::string_view language) {
    std::string lang = NormalizeTargetLanguage(language);
    if (lang == "zh-TW") return "zh-Hant";
    if (lang == "en") return "en";
    if (lang == "ko") return "ko";
    if (lang == "zh-CN") return "zh-Hans";
    return "";
}

static const char* DeepLTarget(std::string_view language) {
    std::string lang = NormalizeTargetLanguage(language);
    if (lang == "zh-TW") return "ZH-HANT";
    if (lang == "en") return "EN";
    if (lang == "ko") return "KO";
    if (lang == "zh-CN") return "ZH-HANS";
    return "";
}

static const char* TargetLanguageName(std::string_view language) {
    std::string lang = NormalizeTargetLanguage(language);
    if (lang == "zh-TW") return "Traditional Chinese";
    if (lang == "en") return "English";
    if (lang == "ko") return "Korean";
    if (lang == "zh-CN") return "Simplified Chinese";
    return "";
}

std::string BuildSubtitlePrompt(const std::vector<std::string>& sources, std::string_view context,
                                std::string_view targetLanguage) {
    std::ostringstream os;
    const std::string lang = NormalizeTargetLanguage(targetLanguage);
    if (lang.empty()) return {};
    if (lang == "zh-CN") {
        os << "把下面的日本电视字幕翻译成简体中文。\n"
              "要求：\n"
              "1. 只输出译文，不要解释、不要引号、不要标注“译文”。\n"
              "2. 一行原文对应一行译文，行数必须一致。\n"
              "3. 口语自然，符合新闻、综艺、剧集字幕习惯。\n"
              "4. 人名、地名、节目名使用通行的简体中文写法。\n"
              "5. 不要翻译上下文，上下文只帮助理解指代。\n";
    } else {
        os << "Translate the following Japanese TV captions into " << TargetLanguageName(lang) << ".\n"
              "Requirements:\n"
              "1. Output only the translation. No notes, quotes, or labels.\n"
              "2. One source line must produce one translated line.\n"
              "3. Use natural spoken subtitle style.\n"
              "4. Use the usual written forms of names and titles in the target language.\n"
              "5. Do not translate the context. Context is only for resolving references.\n";
    }
    if (!context.empty()) {
        os << "上下文（不要输出）：\n" << context << "\n";
    }
    os << "原文：\n";
    for (size_t i = 0; i < sources.size(); ++i) {
        os << (i + 1) << ". " << sources[i] << "\n";
    }
    return os.str();
}

HttpRequest BuildTranslateRequest(const BackendConfig& cfg,
                                  const std::vector<std::string>& sources,
                                  std::string_view context) {
    HttpRequest req;

    if (cfg.kind == BackendKind::Edge) {
        req.url = std::string("https://edge.microsoft.com/translate/translatetext?from=ja&to=") +
                  HansTarget(cfg.targetLanguage) + "&isEnterpriseClient=false";
        req.headers.push_back({"Content-Type", "application/json; charset=UTF-8"});
        req.headers.push_back({"User-Agent",
            "Mozilla/5.0 (Windows NT 10.0; Win64; x64) AppleWebKit/537.36 (KHTML, like Gecko) Chrome/131.0.0.0 Safari/537.36 Edg/131.0.0.0"});
        req.body = JsonStringArray(sources);
        return req;
    }

    req.headers.push_back({"User-Agent", "TVCaptionZh/1.0"});

    if (cfg.kind == BackendKind::DeepLWeb) {
        req.url = "https://oneshot-free.www.deepl.com/v1/translate";
        req.headers.push_back({"Content-Type", "application/json; charset=UTF-8"});
        req.headers.push_back({"Authorization", "None"});
        req.body = std::string("{\"text\":") + JsonStringArray(sources) +
                   ",\"source_lang\":\"ja\",\"target_lang\":\"" + std::string(HansTarget(cfg.targetLanguage)) + "\"}";
        return req;
    }

    if (cfg.kind == BackendKind::GoogleWeb) {
        // Unofficial endpoint used by the Google Translate web client. One caption per request.
        std::string q = sources.empty() ? "" : sources.front();
        req.method = "POST";
        req.url = std::string("https://translate.googleapis.com/translate_a/single?client=gtx&sl=ja&tl=") +
                  GoogleTarget(cfg.targetLanguage) + "&dt=t";
        req.headers.push_back({"Content-Type", "application/x-www-form-urlencoded; charset=UTF-8"});
        req.body = "q=" + UrlEncode(q);
        return req;
    }

    if (cfg.kind == BackendKind::GoogleCloud) {
        std::string mode = Lower(cfg.endpointMode.empty() ? "v2" : cfg.endpointMode);
        if (mode == "v3" && !cfg.projectId.empty()) {
            req.url = "https://translation.googleapis.com/v3/projects/" + cfg.projectId +
                      "/locations/global:translateText";
            req.headers.push_back({"Content-Type", "application/json; charset=UTF-8"});
            if (!cfg.accessToken.empty()) {
                req.headers.push_back({"Authorization", "Bearer " + cfg.accessToken});
            } else if (!cfg.apiKey.empty()) {
                req.headers.push_back({"x-goog-api-key", cfg.apiKey});
            }
            req.body = std::string("{\"contents\":") + JsonStringArray(sources) +
                       ",\"sourceLanguageCode\":\"ja\",\"targetLanguageCode\":\"" +
                       std::string(GoogleTarget(cfg.targetLanguage)) + "\",\"mimeType\":\"text/plain\"}";
            return req;
        }
        req.url = "https://translation.googleapis.com/language/translate/v2";
        if (!cfg.apiKey.empty()) req.url += "?key=" + UrlEncode(cfg.apiKey);
        req.headers.push_back({"Content-Type", "application/json; charset=UTF-8"});
        if (!cfg.accessToken.empty()) req.headers.push_back({"Authorization", "Bearer " + cfg.accessToken});
        req.body = std::string("{\"q\":") + JsonStringArray(sources) +
                   ",\"source\":\"ja\",\"target\":\"" + std::string(GoogleTarget(cfg.targetLanguage)) +
                   "\",\"format\":\"text\"}";
        return req;
    }

    if (cfg.kind == BackendKind::DeepL) {
        req.url = DeepLHost(cfg) + "/v2/translate";
        req.headers.push_back({"Content-Type", "application/json; charset=UTF-8"});
        req.headers.push_back({"Authorization", "DeepL-Auth-Key " + cfg.apiKey});
        req.body = std::string("{\"text\":") + JsonStringArray(sources) +
                   ",\"source_lang\":\"JA\",\"target_lang\":\"" + std::string(DeepLTarget(cfg.targetLanguage)) + "\"";
        if (!context.empty()) {
            req.body += ",\"context\":\"";
            req.body += JsonEscape(context);
            req.body += "\"";
        }
        req.body += "}";
        return req;
    }

    if (cfg.kind == BackendKind::Azure) {
        std::string base = cfg.baseUrl.empty() ? "https://api.cognitive.microsofttranslator.com" : TrimSlash(cfg.baseUrl);
        req.url = base + "/translate?api-version=3.0&from=ja&to=" + HansTarget(cfg.targetLanguage);
        req.headers.push_back({"Content-Type", "application/json; charset=UTF-8"});
        req.headers.push_back({"Ocp-Apim-Subscription-Key", cfg.apiKey});
        if (!cfg.region.empty()) req.headers.push_back({"Ocp-Apim-Subscription-Region", cfg.region});
        req.body = "[";
        for (size_t i = 0; i < sources.size(); ++i) {
            if (i) req.body += ",";
            req.body += "{\"Text\":\"";
            req.body += JsonEscape(sources[i]);
            req.body += "\"}";
        }
        req.body += "]";
        return req;
    }

    // Gemini, DeepSeek, and generic OpenAI-compatible chat completions.
    std::string base = cfg.baseUrl;
    std::string model = cfg.model;
    if (cfg.kind == BackendKind::Gemini) {
        if (base.empty()) base = "https://generativelanguage.googleapis.com/v1beta/openai/";
        if (model.empty()) model = "gemini-3.5-flash-lite";
    } else if (cfg.kind == BackendKind::DeepSeek) {
        if (base.empty()) base = "https://api.deepseek.com";
        if (model.empty()) model = "deepseek-flash";
    }
    req.url = JoinChatCompletionsUrl(base);
    req.headers.push_back({"Content-Type", "application/json; charset=UTF-8"});
    if (!cfg.apiKey.empty()) req.headers.push_back({"Authorization", "Bearer " + cfg.apiKey});

    std::string prompt = BuildSubtitlePrompt(sources, context, cfg.targetLanguage);
    req.body = "{\"model\":\"" + JsonEscape(model) + "\",\"temperature\":0.2,\"max_tokens\":512,\"messages\":[";
    req.body += "{\"role\":\"system\",\"content\":\"You are a TV caption translator. Output only the ";
    req.body += TargetLanguageName(cfg.targetLanguage);
    req.body += " translation.\"},";
    req.body += "{\"role\":\"user\",\"content\":\"" + JsonEscape(prompt) + "\"}]";
    if (cfg.kind == BackendKind::DeepSeek || ContainsI(base, "deepseek.com")) {
        req.body += ",\"thinking\":{\"type\":\"disabled\"}";
    }
    if (cfg.kind == BackendKind::Gemini || ContainsI(base, "generativelanguage.googleapis.com")) {
        req.body += ",\"reasoning_effort\":\"low\"";
    }
    req.body += "}";
    return req;
}

HttpRequest BuildGoogleDictRequest(std::string_view source, std::string_view targetLanguage) {
    HttpRequest req;
    req.method = "GET";
    req.url = std::string("https://clients5.google.com/translate_a/t?client=dict-chrome-ex&sl=ja&tl=") +
              GoogleTarget(targetLanguage) + "&q=" + UrlEncode(source);
    req.headers.push_back({"User-Agent", "TVCaptionZh/1.0"});
    return req;
}

bool ParseGoogleDictBody(std::string_view body, std::string& out) {
    out.clear();
    size_t i = 0;
    SkipWsLocal(body, i);
    if (i >= body.size() || body[i] != '[') return false;
    ++i;
    SkipWsLocal(body, i);
    if (!ParseJsonStringAt(body, i, out)) return false;
    out = TrimCopy(out);
    return !out.empty();
}

bool LooksLikeGarbageTranslation(std::string_view source, std::string_view translated) {
    std::string t = TrimCopy(translated);
    if (t.empty()) return true;
    if (t.find('<') != std::string::npos && ContainsI(t, "<html")) return true;
    if (ContainsI(t, "older version of DeepL")) return true;
    if (ContainsI(t, "please update to the latest version")) return true;
    if (ContainsI(t, "too many requests")) return true;
    if (ContainsI(t, "mymemory warning")) return true;
    if (ContainsI(t, "session is invalid")) return true;
    if (ContainsI(t, "just a moment")) return true;
    // A no-op echo of a Japanese sentence is not a usable Chinese translation.
    if (TrimCopy(source) == t) {
        size_t i = 0;
        char32_t cp = 0;
        int kana = 0;
        while (Utf8Next(source, i, cp)) {
            if ((cp >= 0x3040 && cp <= 0x30FF) || (cp >= 0x31F0 && cp <= 0x31FF)) ++kana;
        }
        if (kana >= 2) return true;
    }
    return false;
}

bool ParseGoogleWebBody(std::string_view body, std::string& out) {
    out.clear();
    size_t i = 0;
    SkipWsLocal(body, i);
    if (i >= body.size() || body[i] != '[') return false;
    ++i;
    SkipWsLocal(body, i);
    if (i >= body.size() || body[i] != '[') return false;
    ++i;
    // body[0] is an array of segments; each segment[0] is a translated piece.
    while (i < body.size()) {
        SkipWsLocal(body, i);
        if (i < body.size() && body[i] == ']') break;
        if (i >= body.size() || body[i] != '[') return false;
        ++i;
        SkipWsLocal(body, i);
        std::string piece;
        if (!ParseJsonStringAt(body, i, piece)) return false;
        out += piece;
        // skip rest of this segment
        int depth = 1;
        while (i < body.size() && depth > 0) {
            char c = body[i];
            if (c == '"') {
                std::string ignore;
                if (!ParseJsonStringAt(body, i, ignore)) return false;
                continue;
            }
            if (c == '[') ++depth;
            else if (c == ']') --depth;
            ++i;
        }
        SkipWsLocal(body, i);
        if (i < body.size() && body[i] == ',') { ++i; continue; }
    }
    out = TrimCopy(out);
    return !out.empty();
}

bool SplitLlmLines(std::string_view reply, size_t expectCount, std::vector<std::string>& out) {
    out.clear();
    std::string text = TrimCopy(reply);
    // Drop a leading fence if the model added one.
    if (text.rfind("```", 0) == 0) {
        size_t nl = text.find('\n');
        if (nl != std::string::npos) text = text.substr(nl + 1);
        if (text.size() >= 3 && text.compare(text.size() - 3, 3, "```") == 0) text.resize(text.size() - 3);
        text = TrimCopy(text);
    }
    std::vector<std::string> lines;
    size_t pos = 0;
    while (pos <= text.size()) {
        size_t nl = text.find('\n', pos);
        std::string line = TrimCopy(nl == std::string::npos ? text.substr(pos) : text.substr(pos, nl - pos));
        if (!line.empty()) {
            // Strip "1. " prefixes.
            size_t k = 0;
            while (k < line.size() && std::isdigit(static_cast<unsigned char>(line[k]))) ++k;
            if (k > 0 && k < line.size() && (line[k] == '.' || line[k] == ')' || line[k] == ':')) {
                line = TrimCopy(line.substr(k + 1));
            }
            lines.push_back(std::move(line));
        }
        if (nl == std::string::npos) break;
        pos = nl + 1;
    }
    if (expectCount == 1) {
        if (lines.empty()) return false;
        std::string joined = lines[0];
        for (size_t i = 1; i < lines.size(); ++i) {
            joined.push_back('\n');
            joined += lines[i];
        }
        out.push_back(std::move(joined));
        return true;
    }
    if (lines.size() != expectCount) return false;
    out.swap(lines);
    return true;
}

FailKind ClassifyFailure(BackendKind kind, int httpStatus, std::string_view body) {
    if (httpStatus == 0) return FailKind::Retry;
    if (httpStatus == 429 || httpStatus == 408 || httpStatus == 425 || httpStatus >= 500) return FailKind::Retry;
    if (httpStatus == 456) return FailKind::Quota;
    if (httpStatus == 402) return FailKind::Quota;
    if (httpStatus == 401) return FailKind::Auth;
    if (httpStatus == 403) {
        // Unofficial endpoints use 403 for blocks and rate limits, not for a missing key.
        if (BackendIsNoKey(kind)) return FailKind::Retry;
        if (ContainsI(body, "quota") || ContainsI(body, "limit") || ContainsI(body, "exceed") ||
            ContainsI(body, "billing") || ContainsI(body, "RESOURCE_EXHAUSTED")) {
            return FailKind::Quota;
        }
        return FailKind::Auth;
    }
    if (ContainsI(body, "quota") || ContainsI(body, "RESOURCE_EXHAUSTED") || ContainsI(body, "insufficient")) {
        return FailKind::Quota;
    }
    (void)kind;
    if (httpStatus >= 400) return FailKind::Fatal;
    return FailKind::Ok;
}

TranslateResult ParseTranslateResponse(BackendKind kind, int httpStatus,
                                       std::string_view body, size_t expectCount) {
    TranslateResult r;
    r.httpStatus = httpStatus;
    if (httpStatus < 200 || httpStatus >= 300) {
        r.fail = ClassifyFailure(kind, httpStatus, body);
        r.error = "HTTP " + std::to_string(httpStatus);
        return r;
    }

    if (kind == BackendKind::GoogleWeb) {
        std::string text;
        if (!ParseGoogleWebBody(body, text)) {
            r.fail = FailKind::Fatal;
            r.error = "google web response parse failed";
            return r;
        }
        r.ok = true;
        r.fail = FailKind::Ok;
        r.texts.push_back(std::move(text));
        return r;
    }

    if (kind == BackendKind::DeepL || kind == BackendKind::Azure ||
        kind == BackendKind::Edge || kind == BackendKind::DeepLWeb) {
        std::vector<std::string> texts;
        if (!JsonTranslationTexts(body, texts) || texts.size() < expectCount) {
            r.fail = FailKind::Fatal;
            r.error = "translation response missing text";
            return r;
        }
        if (texts.size() > expectCount) texts.resize(expectCount);
        r.ok = true;
        r.fail = FailKind::Ok;
        r.texts = std::move(texts);
        return r;
    }

    if (kind == BackendKind::GoogleCloud) {
        std::vector<std::string> texts;
        JsonFindAllStrings(body, "translatedText", texts);
        if (texts.size() < expectCount) {
            r.fail = FailKind::Fatal;
            r.error = "cloud translation response missing translatedText";
            return r;
        }
        if (texts.size() > expectCount) texts.resize(expectCount);
        r.ok = true;
        r.fail = FailKind::Ok;
        r.texts = std::move(texts);
        return r;
    }

    std::string content;
    if (!JsonOpenAiContent(body, content)) {
        r.fail = FailKind::Fatal;
        r.error = "chat response missing content";
        return r;
    }
    if (!SplitLlmLines(content, expectCount, r.texts)) {
        r.fail = FailKind::Fatal;
        r.error = "chat response line count mismatch";
        return r;
    }
    r.ok = true;
    r.fail = FailKind::Ok;
    return r;
}

}  // namespace tvc

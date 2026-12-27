#include "plugin_config.h"

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#endif

#include "utf8.h"

#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <unordered_map>
#include <vector>

namespace tvc {

BackendConfig PluginConfig::MakeBackend(BackendKind kind) const {
    BackendConfig b;
    b.kind = kind;
    b.targetLanguage = targetLanguage;
    switch (kind) {
    case BackendKind::GoogleWeb:
    case BackendKind::Edge:
    case BackendKind::DeepLWeb:
        break;
    case BackendKind::DeepL:
        b.apiKey = deeplKey;
        b.endpointMode = deeplEndpoint;
        break;
    case BackendKind::Azure:
        b.apiKey = azureKey;
        b.region = azureRegion;
        b.baseUrl = azureEndpoint;
        break;
    case BackendKind::Gemini:
        b.apiKey = geminiKey;
        b.model = geminiModel;
        b.baseUrl = geminiBaseUrl;
        break;
    case BackendKind::DeepSeek:
        b.apiKey = deepseekKey;
        b.model = deepseekModel;
        b.baseUrl = deepseekBaseUrl;
        break;
    case BackendKind::OpenAI:
        b.apiKey = openaiKey;
        b.model = openaiModel;
        b.baseUrl = openaiBaseUrl;
        break;
    case BackendKind::GoogleCloud:
        b.apiKey = googleCloudKey;
        b.projectId = googleCloudProject;
        b.endpointMode = googleCloudMode;
        b.accessToken = googleCloudToken;
        break;
    }
    return b;
}

bool PluginConfig::BackendReady(BackendKind kind) const {
    switch (kind) {
    case BackendKind::GoogleWeb:
    case BackendKind::Edge:
    case BackendKind::DeepLWeb:
        return true;
    case BackendKind::DeepL:
        return !deeplKey.empty();
    case BackendKind::Azure:
        return !azureKey.empty();
    case BackendKind::Gemini:
        return !geminiKey.empty();
    case BackendKind::DeepSeek:
        return !deepseekKey.empty();
    case BackendKind::OpenAI:
        return !openaiKey.empty() && !openaiBaseUrl.empty() && !openaiModel.empty();
    case BackendKind::GoogleCloud:
        return !googleCloudKey.empty() || !googleCloudToken.empty();
    }
    return false;
}

std::vector<BackendKind> PluginConfig::ResolveOrder() const {
    std::vector<BackendKind> order;
    auto add = [&](BackendKind k) {
        if (!BackendReady(k)) return;
        for (BackendKind e : order) if (e == k) return;
        order.push_back(k);
    };

    std::string spec = backendSpec;
    for (char& c : spec) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (spec.empty() || spec == "auto") {
        add(BackendKind::DeepL);
        add(BackendKind::Azure);
        add(BackendKind::GoogleCloud);
        add(BackendKind::Gemini);
        add(BackendKind::DeepSeek);
        add(BackendKind::OpenAI);
        add(BackendKind::Edge);
        add(BackendKind::GoogleWeb);
        add(BackendKind::DeepLWeb);
        return order;
    }

    add(backend);
    for (BackendKind k : fallback) add(k);
    if (order.empty()) {
        add(BackendKind::Edge);
        add(BackendKind::GoogleWeb);
        add(BackendKind::DeepLWeb);
    }
    return order;
}

static int ClampInt(int value, int lo, int hi) {
    if (value < lo) return lo;
    if (value > hi) return hi;
    return value;
}

static std::string LowerAscii(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

static std::string FontNameUtf8(const std::wstring& name) {
    std::string out;
    for (size_t i = 0; i < name.size(); ++i) {
        char32_t cp = static_cast<char32_t>(name[i]);
        if (sizeof(wchar_t) == 2 && cp >= 0xD800 && cp <= 0xDBFF && i + 1 < name.size()) {
            char32_t low = static_cast<char32_t>(name[i + 1]);
            if (low >= 0xDC00 && low <= 0xDFFF) {
                cp = 0x10000 + ((cp - 0xD800) << 10) + (low - 0xDC00);
                ++i;
            }
        }
        if (cp >= 0xD800 && cp <= 0xDFFF) cp = 0xFFFD;
        AppendUtf8(out, cp);
    }
    return out;
}

static std::string FormatColor(uint32_t color) {
    char buf[8];
    std::snprintf(buf, sizeof(buf), "%06X", color & 0xFFFFFFu);
    return buf;
}

static std::string Bool01(bool value) { return value ? "1" : "0"; }

static std::string JoinBackends(const std::vector<BackendKind>& kinds) {
    std::string out;
    for (BackendKind kind : kinds) {
        if (!out.empty()) out += ",";
        out += BackendName(kind);
    }
    return out;
}

static std::string SanitizeIniValue(std::string value) {
    for (char& c : value) {
        if (c == '\r' || c == '\n') c = ' ';
    }
    return value;
}

void ClampPluginConfig(PluginConfig& cfg) {
    // Japanese originals stay with the caption plugin. Old bilingual or
    // original-only values are shown as translation only.
    cfg.displayMode = "chinese";
    cfg.targetLanguage = NormalizeTargetLanguage(cfg.targetLanguage);
    cfg.backendSpec = LowerAscii(TrimCopy(cfg.backendSpec));
    if (cfg.backendSpec.empty()) cfg.backendSpec = "auto";
    if (cfg.backendSpec != "auto") {
        BackendKind backend = BackendKind::Edge;
        if (ParseBackendKind(cfg.backendSpec, backend)) {
            cfg.backend = backend;
            cfg.backendSpec = BackendName(backend);
        } else {
            cfg.backendSpec = "auto";
            cfg.backend = BackendKind::Edge;
        }
    }
    cfg.cooldownSec = ClampInt(cfg.cooldownSec, 0, 86400);
    cfg.quotaCooldownSec = ClampInt(cfg.quotaCooldownSec, 0, 86400);
    cfg.finalizeMs = ClampInt(cfg.finalizeMs, 0, 10000);
    cfg.minIntervalMs = ClampInt(cfg.minIntervalMs, 0, 60000);
    cfg.googleWebMinIntervalMs = ClampInt(cfg.googleWebMinIntervalMs, 0, 60000);
    cfg.timeoutMs = ClampInt(cfg.timeoutMs, 500, 60000);
    cfg.delayMs = ClampInt(cfg.delayMs, 0, 10000);
    cfg.contextLines = ClampInt(cfg.contextLines, 0, 20);
    cfg.cacheSize = ClampInt(cfg.cacheSize, 16, 100000);
    if (cfg.fontName.empty()) cfg.fontName = L"Microsoft YaHei UI";
    cfg.fontSize = ClampInt(cfg.fontSize, 8, 96);
    cfg.japaneseFontSize = ClampInt(cfg.japaneseFontSize, 8, 96);
    cfg.lineGap = ClampInt(cfg.lineGap, 0, 64);
    cfg.captionTimeoutMs = ClampInt(cfg.captionTimeoutMs, 0, 120000);
    cfg.textColor &= 0xFFFFFFu;
    cfg.backColor &= 0xFFFFFFu;
    cfg.backOpacity = ClampInt(cfg.backOpacity, 0, 100);
    cfg.boxPadding = ClampInt(cfg.boxPadding, 0, 64);
    cfg.outline = ClampInt(cfg.outline, 0, 8);
    cfg.marginBottom = ClampInt(cfg.marginBottom, 0, 400);
    cfg.offsetX = ClampInt(cfg.offsetX, -800, 800);
    cfg.offsetY = ClampInt(cfg.offsetY, -800, 800);
    cfg.avoidGap = ClampInt(cfg.avoidGap, 0, 200);
    cfg.preferPosition = LowerAscii(TrimCopy(cfg.preferPosition));
    if (cfg.preferPosition != "above") cfg.preferPosition = "below";
    cfg.scaleBaseHeight = ClampInt(cfg.scaleBaseHeight, 120, 2160);
    cfg.deeplEndpoint = LowerAscii(TrimCopy(cfg.deeplEndpoint));
    if (cfg.deeplEndpoint != "free" && cfg.deeplEndpoint != "pro") cfg.deeplEndpoint = "auto";
    cfg.googleCloudMode = LowerAscii(TrimCopy(cfg.googleCloudMode));
    if (cfg.googleCloudMode != "v3") cfg.googleCloudMode = "v2";
    if (cfg.geminiModel.empty()) cfg.geminiModel = "gemini-3.5-flash-lite";
    if (cfg.geminiBaseUrl.empty()) {
        cfg.geminiBaseUrl = "https://generativelanguage.googleapis.com/v1beta/openai/";
    }
    if (cfg.deepseekModel.empty()) cfg.deepseekModel = "deepseek-flash";
    if (cfg.deepseekBaseUrl.empty()) cfg.deepseekBaseUrl = "https://api.deepseek.com";
    if (cfg.azureEndpoint.empty()) cfg.azureEndpoint = "https://api.cognitive.microsofttranslator.com";
}

std::vector<std::pair<std::string, std::string>> ConfigIniPairs(const PluginConfig& cfg) {
    PluginConfig clean = cfg;
    ClampPluginConfig(clean);
    std::vector<std::pair<std::string, std::string>> out;
    auto add = [&](const char* key, std::string value) {
        out.emplace_back(key, SanitizeIniValue(std::move(value)));
    };
    add("Enable", Bool01(clean.enabled));
    add("Translate", Bool01(clean.translate));
    add("DisplayMode", clean.displayMode);
    if (!clean.targetLanguage.empty()) add("TargetLanguage", clean.targetLanguage);
    add("Backend", clean.backendSpec);
    add("Fallback", JoinBackends(clean.fallback));
    add("CooldownSec", std::to_string(clean.cooldownSec));
    add("QuotaCooldownSec", std::to_string(clean.quotaCooldownSec));
    add("FinalizeMs", std::to_string(clean.finalizeMs));
    add("MinIntervalMs", std::to_string(clean.minIntervalMs));
    add("GoogleWebMinIntervalMs", std::to_string(clean.googleWebMinIntervalMs));
    add("TimeoutMs", std::to_string(clean.timeoutMs));
    add("DelayMs", std::to_string(clean.delayMs));
    add("ContextLines", std::to_string(clean.contextLines));
    add("CacheSize", std::to_string(clean.cacheSize));
    add("PersistCache", Bool01(clean.persistCache));
    add("StripSpeaker", Bool01(clean.cleanup.stripSpeaker));
    add("StripMusic", Bool01(clean.cleanup.stripMusic));
    add("StripRuby", Bool01(clean.cleanup.stripRubyMarks));
    add("FontName", FontNameUtf8(clean.fontName));
    add("FontSize", std::to_string(clean.fontSize));
    add("JapaneseFontSize", std::to_string(clean.japaneseFontSize));
    add("LineGap", std::to_string(clean.lineGap));
    add("CaptionTimeoutMs", std::to_string(clean.captionTimeoutMs));
    add("TextColor", FormatColor(clean.textColor));
    add("BackColor", FormatColor(clean.backColor));
    add("BackOpacity", std::to_string(clean.backOpacity));
    add("BoxPadding", std::to_string(clean.boxPadding));
    add("Outline", std::to_string(clean.outline));
    add("MarginBottom", std::to_string(clean.marginBottom));
    add("OffsetX", std::to_string(clean.offsetX));
    add("OffsetY", std::to_string(clean.offsetY));
    add("FollowCaption", Bool01(clean.followCaption));
    add("AvoidJapanese", Bool01(clean.avoidJapanese));
    add("AvoidGap", std::to_string(clean.avoidGap));
    add("PreferPosition", clean.preferPosition);
    add("ShowStatus", Bool01(clean.showStatus));
    add("DebugLog", Bool01(clean.debugLog));
    add("AutoScale", Bool01(clean.autoScale));
    add("ScaleBaseHeight", std::to_string(clean.scaleBaseHeight));
    add("DeepLKey", clean.deeplKey);
    add("DeepLEndpoint", clean.deeplEndpoint);
    add("AzureKey", clean.azureKey);
    add("AzureRegion", clean.azureRegion);
    add("AzureEndpoint", clean.azureEndpoint);
    add("GeminiKey", clean.geminiKey);
    add("GeminiModel", clean.geminiModel);
    add("GeminiBaseUrl", clean.geminiBaseUrl);
    add("GoogleCloudKey", clean.googleCloudKey);
    add("GoogleCloudProject", clean.googleCloudProject);
    add("GoogleCloudMode", clean.googleCloudMode);
    add("DeepSeekKey", clean.deepseekKey);
    add("DeepSeekModel", clean.deepseekModel);
    add("DeepSeekBaseUrl", clean.deepseekBaseUrl);
    add("OpenAIKey", clean.openaiKey);
    add("OpenAIModel", clean.openaiModel);
    add("OpenAIBaseUrl", clean.openaiBaseUrl);
    return out;
}

static bool KeyEquals(std::string_view a, std::string_view b) {
    if (a.size() != b.size()) return false;
    for (size_t i = 0; i < a.size(); ++i) {
        unsigned char ca = static_cast<unsigned char>(a[i]);
        unsigned char cb = static_cast<unsigned char>(b[i]);
        if (std::tolower(ca) != std::tolower(cb)) return false;
    }
    return true;
}

static size_t StripBomPrefix(const std::string& text) {
    size_t off = 0;
    for (;;) {
        if (off + 3 <= text.size() &&
            static_cast<unsigned char>(text[off]) == 0xEF &&
            static_cast<unsigned char>(text[off + 1]) == 0xBB &&
            static_cast<unsigned char>(text[off + 2]) == 0xBF) {
            off += 3;
            continue;
        }
        if (off + 6 <= text.size() &&
            static_cast<unsigned char>(text[off]) == 0xC3 &&
            static_cast<unsigned char>(text[off + 1]) == 0xAF &&
            static_cast<unsigned char>(text[off + 2]) == 0xC2 &&
            static_cast<unsigned char>(text[off + 3]) == 0xBB &&
            static_cast<unsigned char>(text[off + 4]) == 0xC2 &&
            static_cast<unsigned char>(text[off + 5]) == 0xBF) {
            off += 6;
            continue;
        }
        break;
    }
    return off;
}

std::string UpdateIniText(const std::string& original,
                          const std::vector<std::pair<std::string, std::string>>& values) {
    size_t bom = StripBomPrefix(original);
    std::string text = original.substr(bom);
    const bool crlf = text.find("\r\n") != std::string::npos || text.find('\n') == std::string::npos;
    const char* nl = crlf ? "\r\n" : "\n";

    std::vector<std::string> lines;
    std::string cur;
    for (size_t i = 0; i < text.size(); ++i) {
        if (text[i] == '\n') {
            if (!cur.empty() && cur.back() == '\r') cur.pop_back();
            lines.push_back(cur);
            cur.clear();
        } else {
            cur.push_back(text[i]);
        }
    }
    if (!cur.empty() || text.empty() || (!text.empty() && text.back() != '\n')) lines.push_back(cur);
    if (!text.empty() && text.back() == '\n' && !lines.empty() && lines.back().empty()) {
        // Keep a single trailing empty line only if the file ended with a blank line.
    }

    std::vector<char> found(values.size(), 0);
    bool haveSettings = false;
    for (std::string& line : lines) {
        std::string trimmed = TrimCopy(line);
        if (trimmed.size() >= 10 && trimmed.front() == '[' && trimmed.back() == ']') {
            std::string section = LowerAscii(trimmed.substr(1, trimmed.size() - 2));
            if (section == "settings") haveSettings = true;
        }
        if (trimmed.empty() || trimmed[0] == ';' || trimmed[0] == '#' || trimmed[0] == '[') continue;
        size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        std::string key = TrimCopy(line.substr(0, eq));
        for (size_t i = 0; i < values.size(); ++i) {
            if (!KeyEquals(key, values[i].first)) continue;
            size_t valueAt = eq + 1;
            while (valueAt < line.size() && (line[valueAt] == ' ' || line[valueAt] == '\t')) ++valueAt;
            line = line.substr(0, valueAt) + values[i].second;
            found[i] = 1;
            break;
        }
    }

    std::string out;
    for (size_t i = 0; i < lines.size(); ++i) {
        out += lines[i];
        if (i + 1 < lines.size() || (!text.empty() && (text.back() == '\n'))) out += nl;
    }
    if (out.empty() || (out.back() != '\n')) {
        if (!out.empty()) out += nl;
    }

    bool missing = false;
    for (char bit : found) if (!bit) missing = true;
    if (missing) {
        if (!haveSettings) {
            if (!out.empty() && out.back() != '\n') out += nl;
            out += "[Settings]";
            out += nl;
        }
        for (size_t i = 0; i < values.size(); ++i) {
            if (found[i]) continue;
            out += values[i].first;
            out += "=";
            out += values[i].second;
            out += nl;
        }
    }
    return out;
}

#ifdef _WIN32

std::string ReadEnvUtf8(const wchar_t* name) {
    wchar_t buf[2048];
    DWORD n = GetEnvironmentVariableW(name, buf, 2048);
    if (n == 0 || n >= 2048) return {};
    int bytes = WideCharToMultiByte(CP_UTF8, 0, buf, -1, nullptr, 0, nullptr, nullptr);
    if (bytes <= 1) return {};
    std::string out(static_cast<size_t>(bytes - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, buf, -1, out.data(), bytes, nullptr, nullptr);
    return TrimCopy(out);
}

static std::string WideToUtf8(const std::wstring& w) {
    if (w.empty()) return {};
    int bytes = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
    if (bytes <= 1) return {};
    std::string out(static_cast<size_t>(bytes - 1), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, out.data(), bytes, nullptr, nullptr);
    return out;
}

static std::wstring Utf8ToWide(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, nullptr, 0);
    if (n <= 1) return {};
    std::wstring out(static_cast<size_t>(n - 1), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), -1, out.data(), n);
    return out;
}

static bool ReadIniBytes(const std::wstring& path, std::string& out);

// TVCaptionZh.ini is UTF-8 without a BOM. GetPrivateProfile* treats that as the
// ANSI code page, so non-ASCII values such as FontName would be misread.
static bool LoadUtf8Settings(const std::wstring& iniPath, std::unordered_map<std::string, std::string>& values) {
    values.clear();
    std::string text;
    if (!ReadIniBytes(iniPath, text)) return false;
    size_t off = StripBomPrefix(text);
    bool inSettings = false;
    std::string line;
    auto flush = [&]() {
        std::string trimmed = TrimCopy(line);
        line.clear();
        if (trimmed.empty() || trimmed[0] == ';' || trimmed[0] == '#') return;
        if (trimmed.front() == '[' && trimmed.back() == ']') {
            std::string section = LowerAscii(trimmed.substr(1, trimmed.size() - 2));
            inSettings = (section == "settings");
            return;
        }
        if (!inSettings) return;
        size_t eq = trimmed.find('=');
        if (eq == std::string::npos) return;
        std::string key = LowerAscii(TrimCopy(trimmed.substr(0, eq)));
        std::string value = TrimCopy(trimmed.substr(eq + 1));
        if (!key.empty()) values[key] = value;
    };
    for (size_t i = off; i < text.size(); ++i) {
        if (text[i] == '\n') flush();
        else if (text[i] != '\r') line.push_back(text[i]);
    }
    if (!line.empty()) flush();
    return true;
}

static std::string IniStrMap(const std::unordered_map<std::string, std::string>& values,
                             const char* key, const char* defv) {
    auto it = values.find(LowerAscii(key));
    if (it == values.end()) return defv ? defv : "";
    return TrimCopy(it->second);
}

static int IniIntMap(const std::unordered_map<std::string, std::string>& values,
                     const char* key, int defv) {
    auto it = values.find(LowerAscii(key));
    if (it == values.end() || it->second.empty()) return defv;
    char* end = nullptr;
    long parsed = std::strtol(it->second.c_str(), &end, 10);
    if (end == it->second.c_str()) return defv;
    return static_cast<int>(parsed);
}

static uint32_t IniColorText(std::string text, uint32_t defv) {
    if (!text.empty() && text[0] == '#') text.erase(text.begin());
    if (text.size() != 6) return defv;
    uint32_t value = 0;
    for (char ch : text) {
        int digit = -1;
        if (ch >= '0' && ch <= '9') digit = ch - '0';
        else if (ch >= 'a' && ch <= 'f') digit = ch - 'a' + 10;
        else if (ch >= 'A' && ch <= 'F') digit = ch - 'A' + 10;
        if (digit < 0) return defv;
        value = (value << 4) | static_cast<uint32_t>(digit);
    }
    return value;
}

// GetPrivateProfile treats a UTF-8 BOM as part of the first line, so "[Settings]"
// is ignored and every value falls back to its default. Strip a real BOM and the
// double-encoded BOM left by a bad UTF-8 round trip.
static void StripIniBom(const std::wstring& iniPath) {
    HANDLE in = CreateFileW(iniPath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                            FILE_ATTRIBUTE_NORMAL, nullptr);
    if (in == INVALID_HANDLE_VALUE) return;
    LARGE_INTEGER size{};
    if (!GetFileSizeEx(in, &size) || size.QuadPart <= 0 || size.QuadPart > 4 * 1024 * 1024) {
        CloseHandle(in);
        return;
    }
    std::vector<char> data(static_cast<size_t>(size.QuadPart));
    DWORD read = 0;
    BOOL ok = ReadFile(in, data.data(), static_cast<DWORD>(data.size()), &read, nullptr);
    CloseHandle(in);
    if (!ok) return;
    data.resize(read);

    size_t off = 0;
    bool stripped = false;
    for (;;) {
        if (off + 3 <= data.size() &&
            static_cast<unsigned char>(data[off]) == 0xEF &&
            static_cast<unsigned char>(data[off + 1]) == 0xBB &&
            static_cast<unsigned char>(data[off + 2]) == 0xBF) {
            off += 3;
            stripped = true;
            continue;
        }
        // UTF-8 BOM mis-decoded as Latin-1/Windows-1252 and stored again as UTF-8.
        if (off + 6 <= data.size() &&
            static_cast<unsigned char>(data[off]) == 0xC3 &&
            static_cast<unsigned char>(data[off + 1]) == 0xAF &&
            static_cast<unsigned char>(data[off + 2]) == 0xC2 &&
            static_cast<unsigned char>(data[off + 3]) == 0xBB &&
            static_cast<unsigned char>(data[off + 4]) == 0xC2 &&
            static_cast<unsigned char>(data[off + 5]) == 0xBF) {
            off += 6;
            stripped = true;
            continue;
        }
        break;
    }
    if (!stripped) return;

    HANDLE out = CreateFileW(iniPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                             FILE_ATTRIBUTE_NORMAL, nullptr);
    if (out == INVALID_HANDLE_VALUE) return;
    DWORD written = 0;
    BOOL wrote = TRUE;
    if (off < data.size()) {
        wrote = WriteFile(out, data.data() + off, static_cast<DWORD>(data.size() - off), &written, nullptr)
            && written == data.size() - off;
    }
    CloseHandle(out);
    (void)wrote;
}

static std::string KeyOrEnv(const std::string& iniValue, const wchar_t* envName) {
    if (!iniValue.empty()) return iniValue;
    return ReadEnvUtf8(envName);
}

bool EnsureDefaultIni(const std::wstring& iniPath) {
    DWORD attr = GetFileAttributesW(iniPath.c_str());
    if (attr != INVALID_FILE_ATTRIBUTES) return true;
    // No BOM, and a comment before [Settings]. GetPrivateProfile ignores the
    // section when a BOM is the first bytes of the file.
    static const char kIni[] =
        "; TVCaptionZh — 与 TVCaptionMod2 联动的中文字幕插件\r\n"
        "[Settings]\r\n"
        "; Backend=auto：已填写密钥的官方接口优先，其后是免密钥线路。\r\n"
        "; 零密钥时的顺序：edge -> googleweb -> deeplweb。这些免密钥线路都是非官方的。\r\n"
        "Enable=1\r\n"
        "Translate=1\r\n"
        "; 本插件只显示译文。日文原文由 TVTest 的字幕插件显示。\r\n"
        "; 旧配置里的 DisplayMode=both 或 japanese 也按只显示译文处理。\r\n"
        "DisplayMode=chinese\r\n"
        "; TargetLanguage=zh-CN / zh-TW / en / ko。未写入时，启用插件会先询问翻译语言。\r\n"
        "Backend=auto\r\n"
        "; 手动指定时例如：Backend=deepl  Fallback=azure,edge,googleweb\r\n"
        "Fallback=\r\n"
        "CooldownSec=60\r\n"
        "QuotaCooldownSec=900\r\n"
        "FinalizeMs=450\r\n"
        "MinIntervalMs=350\r\n"
        "GoogleWebMinIntervalMs=900\r\n"
        "TimeoutMs=8000\r\n"
        "DelayMs=450\r\n"
        "ContextLines=3\r\n"
        "CacheSize=2048\r\n"
        "PersistCache=1\r\n"
        "StripSpeaker=1\r\n"
        "StripMusic=1\r\n"
        "StripRuby=1\r\n"
        "FontName=Microsoft YaHei UI\r\n"
        "FontSize=28\r\n"
        "JapaneseFontSize=22\r\n"
        "LineGap=6\r\n"
        "CaptionTimeoutMs=8000\r\n"
        "TextColor=FFFFFF\r\n"
        "BackColor=000000\r\n"
        "BackOpacity=60\r\n"
        "BoxPadding=6\r\n"
        "Outline=1\r\n"
        "MarginBottom=36\r\n"
        "OffsetX=0\r\n"
        "OffsetY=0\r\n"
        "FollowCaption=1\r\n"
        "; AvoidJapanese=1：中文避开 TVCaptionMod2 正在显示的整句日文（含多行和字距）。\r\n"
        "AvoidJapanese=1\r\n"
        "AvoidGap=8\r\n"
        "; PreferPosition=below 或 above。日文在画面上方时，中文仍放在日文下面。\r\n"
        "PreferPosition=below\r\n"
        "ShowStatus=1\r\n"
        "; DebugLog=1 时写入 Plugins\\TVCaptionZh.log，记录字幕、翻译和绘制。\r\n"
        "DebugLog=0\r\n"
        "; AutoScale=1：按当前视频高度缩放字号和间距。ScaleBaseHeight 是窗口模式参考高度。\r\n"
        "AutoScale=1\r\n"
        "ScaleBaseHeight=480\r\n"
        "\r\n"
        "; DeepL。Free 密钥通常以 :fx 结尾，Endpoint=auto 会自动选免费节点。\r\n"
        "DeepLKey=\r\n"
        "DeepLEndpoint=auto\r\n"
        "\r\n"
        "; Azure Translator F0。Region 例如 japaneast / global。\r\n"
        "AzureKey=\r\n"
        "AzureRegion=\r\n"
        "AzureEndpoint=https://api.cognitive.microsofttranslator.com\r\n"
        "\r\n"
        "; Google Gemini（AI Studio 密钥）。免费额度按请求数限制，默认用 Flash-Lite。\r\n"
        "GeminiKey=\r\n"
        "GeminiModel=gemini-3.5-flash-lite\r\n"
        "GeminiBaseUrl=https://generativelanguage.googleapis.com/v1beta/openai/\r\n"
        "\r\n"
        "; Google Cloud Translation 官方 API。Mode=v2 用 API 密钥；v3 还需 ProjectId。\r\n"
        "GoogleCloudKey=\r\n"
        "GoogleCloudProject=\r\n"
        "GoogleCloudMode=v2\r\n"
        "\r\n"
        "; DeepSeek 或其他 OpenAI 兼容接口。\r\n"
        "DeepSeekKey=\r\n"
        "DeepSeekModel=deepseek-flash\r\n"
        "DeepSeekBaseUrl=https://api.deepseek.com\r\n"
        "OpenAIKey=\r\n"
        "OpenAIModel=\r\n"
        "OpenAIBaseUrl=\r\n";
    HANDLE h = CreateFileW(iniPath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return GetLastError() == ERROR_FILE_EXISTS;
    DWORD written = 0;
    BOOL ok = WriteFile(h, kIni, static_cast<DWORD>(sizeof(kIni) - 1), &written, nullptr);
    CloseHandle(h);
    return ok == TRUE;
}

bool LoadPluginConfig(const std::wstring& iniPath, PluginConfig& cfg, bool applyEnv) {
    EnsureDefaultIni(iniPath);
    StripIniBom(iniPath);
    std::unordered_map<std::string, std::string> ini;
    LoadUtf8Settings(iniPath, ini);
    auto IniStr = [&](const char* key, const char* defv) { return IniStrMap(ini, key, defv); };
    auto IniInt = [&](const char* key, int defv) { return IniIntMap(ini, key, defv); };

    cfg.enabled = IniInt("Enable", 1) != 0;
    cfg.translate = IniInt("Translate", 1) != 0;
    cfg.displayMode = IniStr("DisplayMode", "chinese");
    for (char& c : cfg.displayMode) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    // A missing or empty TargetLanguage means the chooser has not been answered.
    cfg.targetLanguage = NormalizeTargetLanguage(IniStr("TargetLanguage", ""));
    cfg.backendSpec = IniStr("Backend", "auto");
    for (char& c : cfg.backendSpec) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    BackendKind backend = BackendKind::Edge;
    if (cfg.backendSpec != "auto") {
        ParseBackendKind(cfg.backendSpec, backend);
    }
    cfg.backend = backend;
    cfg.fallback = ParseBackendList(IniStr("Fallback", ""));
    cfg.cooldownSec = IniInt("CooldownSec", 60);
    cfg.quotaCooldownSec = IniInt("QuotaCooldownSec", 900);
    cfg.finalizeMs = IniInt("FinalizeMs", 450);
    cfg.minIntervalMs = IniInt("MinIntervalMs", 350);
    cfg.googleWebMinIntervalMs = IniInt("GoogleWebMinIntervalMs", 900);
    cfg.timeoutMs = IniInt("TimeoutMs", 8000);
    cfg.delayMs = IniInt("DelayMs", 450);
    cfg.contextLines = IniInt("ContextLines", 3);
    cfg.cacheSize = IniInt("CacheSize", 2048);
    cfg.persistCache = IniInt("PersistCache", 1) != 0;
    cfg.cleanup.stripSpeaker = IniInt("StripSpeaker", 1) != 0;
    cfg.cleanup.stripMusic = IniInt("StripMusic", 1) != 0;
    cfg.cleanup.stripRubyMarks = IniInt("StripRuby", 1) != 0;
    cfg.fontName = Utf8ToWide(IniStr("FontName", "Microsoft YaHei UI"));
    cfg.fontSize = IniInt("FontSize", 28);
    cfg.japaneseFontSize = IniInt("JapaneseFontSize", 22);
    cfg.lineGap = IniInt("LineGap", 6);
    if (cfg.lineGap < 0) cfg.lineGap = 0;
    cfg.captionTimeoutMs = IniInt("CaptionTimeoutMs", 8000);
    cfg.textColor = IniColorText(IniStr("TextColor", ""), 0xFFFFFF);
    cfg.backColor = IniColorText(IniStr("BackColor", ""), 0x000000);
    cfg.backOpacity = IniInt("BackOpacity", 60);
    if (cfg.backOpacity < 0) cfg.backOpacity = 0;
    if (cfg.backOpacity > 100) cfg.backOpacity = 100;
    cfg.boxPadding = IniInt("BoxPadding", 6);
    if (cfg.boxPadding < 0) cfg.boxPadding = 0;
    cfg.outline = IniInt("Outline", 1);
    if (cfg.outline < 0) cfg.outline = 0;
    cfg.marginBottom = IniInt("MarginBottom", 36);
    cfg.offsetX = IniInt("OffsetX", 0);
    cfg.offsetY = IniInt("OffsetY", 0);
    cfg.followCaption = IniInt("FollowCaption", 1) != 0;
    cfg.avoidJapanese = IniInt("AvoidJapanese", 1) != 0;
    cfg.avoidGap = IniInt("AvoidGap", 8);
    if (cfg.avoidGap < 0) cfg.avoidGap = 0;
    cfg.preferPosition = IniStr("PreferPosition", "below");
    for (char& c : cfg.preferPosition) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (cfg.preferPosition != "above") cfg.preferPosition = "below";
    cfg.showStatus = IniInt("ShowStatus", 1) != 0;
    cfg.debugLog = IniInt("DebugLog", 0) != 0;
    cfg.autoScale = IniInt("AutoScale", 1) != 0;
    cfg.scaleBaseHeight = IniInt("ScaleBaseHeight", 480);
    if (cfg.scaleBaseHeight < 120) cfg.scaleBaseHeight = 120;
    if (cfg.scaleBaseHeight > 2160) cfg.scaleBaseHeight = 2160;

    auto secret = [&](const std::string& iniValue, const wchar_t* envName) {
        if (!applyEnv) return iniValue;
        return KeyOrEnv(iniValue, envName);
    };
    cfg.deeplKey = secret(IniStr("DeepLKey", ""), L"DEEPL_API_KEY");
    cfg.deeplEndpoint = IniStr("DeepLEndpoint", "auto");
    if (cfg.deeplEndpoint.empty()) cfg.deeplEndpoint = "auto";

    cfg.azureKey = secret(IniStr("AzureKey", ""), L"AZURE_TRANSLATOR_KEY");
    cfg.azureRegion = secret(IniStr("AzureRegion", ""), L"AZURE_TRANSLATOR_REGION");
    cfg.azureEndpoint = IniStr("AzureEndpoint", "https://api.cognitive.microsofttranslator.com");

    cfg.geminiKey = secret(IniStr("GeminiKey", ""), L"GEMINI_API_KEY");
    cfg.geminiModel = IniStr("GeminiModel", "gemini-3.5-flash-lite");
    cfg.geminiBaseUrl = IniStr("GeminiBaseUrl", "https://generativelanguage.googleapis.com/v1beta/openai/");

    cfg.deepseekKey = secret(IniStr("DeepSeekKey", ""), L"DEEPSEEK_API_KEY");
    cfg.deepseekModel = IniStr("DeepSeekModel", "deepseek-flash");
    cfg.deepseekBaseUrl = IniStr("DeepSeekBaseUrl", "https://api.deepseek.com");

    cfg.openaiKey = secret(IniStr("OpenAIKey", ""), L"OPENAI_API_KEY");
    if (applyEnv && cfg.openaiKey.empty()) {
        std::string shared = ReadEnvUtf8(L"TVCAPTIONZH_API_KEY");
        if (!shared.empty()) cfg.openaiKey = shared;
    }
    cfg.openaiModel = IniStr("OpenAIModel", "");
    cfg.openaiBaseUrl = IniStr("OpenAIBaseUrl", "");

    cfg.googleCloudKey = secret(IniStr("GoogleCloudKey", ""), L"GOOGLE_TRANSLATE_API_KEY");
    cfg.googleCloudProject = secret(IniStr("GoogleCloudProject", ""), L"GOOGLE_CLOUD_PROJECT");
    cfg.googleCloudMode = IniStr("GoogleCloudMode", "v2");
    cfg.googleCloudToken = applyEnv ? ReadEnvUtf8(L"GOOGLE_TRANSLATE_ACCESS_TOKEN") : std::string();
    ClampPluginConfig(cfg);
    return true;
}

static bool ReadIniBytes(const std::wstring& path, std::string& out) {
    HANDLE in = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                            FILE_ATTRIBUTE_NORMAL, nullptr);
    if (in == INVALID_HANDLE_VALUE) return false;
    LARGE_INTEGER size{};
    if (!GetFileSizeEx(in, &size) || size.QuadPart < 0 || size.QuadPart > 4 * 1024 * 1024) {
        CloseHandle(in);
        return false;
    }
    out.assign(static_cast<size_t>(size.QuadPart), '\0');
    DWORD read = 0;
    BOOL ok = out.empty() || ReadFile(in, out.data(), static_cast<DWORD>(out.size()), &read, nullptr);
    CloseHandle(in);
    if (!ok) return false;
    out.resize(read);
    return true;
}

static bool WriteIniBytes(const std::wstring& path, const std::string& text) {
    HANDLE out = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS,
                             FILE_ATTRIBUTE_NORMAL, nullptr);
    if (out == INVALID_HANDLE_VALUE) return false;
    DWORD written = 0;
    BOOL ok = text.empty() || WriteFile(out, text.data(), static_cast<DWORD>(text.size()), &written, nullptr);
    CloseHandle(out);
    return ok && written == text.size();
}

bool SavePluginConfig(const std::wstring& iniPath, const PluginConfig& cfg) {
    if (!EnsureDefaultIni(iniPath)) return false;
    StripIniBom(iniPath);
    std::string original;
    if (!ReadIniBytes(iniPath, original)) return false;
    std::string updated = UpdateIniText(original, ConfigIniPairs(cfg));
    return WriteIniBytes(iniPath, updated);
}

#endif  // _WIN32

}  // namespace tvc

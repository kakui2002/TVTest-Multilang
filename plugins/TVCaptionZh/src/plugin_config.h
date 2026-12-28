#pragma once

#include "caption_cleanup.h"
#include "translate_api.h"

#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace tvc {

struct PluginConfig {
    bool enabled = true;
    bool translate = true;
    std::string displayMode = "chinese";  // translation only; old both/japanese values are treated as chinese
    std::string targetLanguage;  // empty until chosen: zh-CN / zh-TW / en / ko
    // "auto" builds the order at runtime: configured keyed backends first, then no-key routes.
    std::string backendSpec = "auto";
    BackendKind backend = BackendKind::Edge;
    std::vector<BackendKind> fallback;
    int cooldownSec = 60;
    int quotaCooldownSec = 900;

    std::string googleWebNote;  // unused, kept for clarity in comments
    int googleWebMinIntervalMs = 900;
    int minIntervalMs = 350;
    int finalizeMs = 450;
    int timeoutMs = 8000;
    int delayMs = 450;
    int contextLines = 3;
    int cacheSize = 2048;
    bool persistCache = true;

    CleanupOptions cleanup;

    std::string deeplKey;
    std::string deeplEndpoint = "auto";  // auto / free / pro

    std::string azureKey;
    std::string azureRegion;
    std::string azureEndpoint;

    std::string geminiKey;
    std::string geminiModel = "gemini-3.5-flash-lite";
    std::string geminiBaseUrl = "https://generativelanguage.googleapis.com/v1beta/openai/";

    std::string deepseekKey;
    std::string deepseekModel = "deepseek-flash";
    std::string deepseekBaseUrl = "https://api.deepseek.com";

    std::string openaiKey;
    std::string openaiModel;
    std::string openaiBaseUrl;

    std::string googleCloudKey;
    std::string googleCloudProject;
    std::string googleCloudMode = "v2";  // v2 / v3
    std::string googleCloudToken;

    std::wstring fontName = L"Microsoft YaHei UI";
    int fontSize = 28;
    int japaneseFontSize = 22;
    int lineGap = 6;
    int marginBottom = 36;
    int offsetX = 0;
    int offsetY = 0;
    int captionTimeoutMs = 8000;
    uint32_t textColor = 0xFFFFFF;
    uint32_t backColor = 0x000000;
    int backOpacity = 60;
    int boxPadding = 6;
    int outline = 1;
    bool followCaption = true;
    bool avoidJapanese = true;
    int avoidGap = 8;
    std::string preferPosition = "below";  // below / above
    bool showStatus = false;
    bool debugLog = false;
    bool autoScale = true;
    int scaleBaseHeight = 480;

    BackendConfig MakeBackend(BackendKind kind) const;
    bool BackendReady(BackendKind kind) const;
    std::vector<BackendKind> ResolveOrder() const;
};

void ClampPluginConfig(PluginConfig& cfg);
std::vector<std::pair<std::string, std::string>> ConfigIniPairs(const PluginConfig& cfg);
// Rewrites known keys in place. Comments, blank lines, unknown keys, and the
// original newline style stay. Missing keys are appended under [Settings].
// A leading UTF-8 BOM is removed. The result is UTF-8 without a BOM.
std::string UpdateIniText(const std::string& original,
                          const std::vector<std::pair<std::string, std::string>>& values);

#ifdef _WIN32
// applyEnv fills empty key fields from environment variables. The settings
// dialog passes false so an environment secret is not written back to the ini.
bool LoadPluginConfig(const std::wstring& iniPath, PluginConfig& cfg, bool applyEnv = true);
bool SavePluginConfig(const std::wstring& iniPath, const PluginConfig& cfg);
bool EnsureDefaultIni(const std::wstring& iniPath);
std::string ReadEnvUtf8(const wchar_t* name);
#endif

}  // namespace tvc

#pragma once

#include <string>
#include <string_view>
#include <vector>

namespace tvc {

enum class BackendKind {
    Edge,          // unofficial Microsoft Edge translator, no key
    GoogleWeb,     // unofficial Google Translate web endpoint, no key
    DeepLWeb,      // unofficial DeepL anonymous oneshot endpoint, no key
    GoogleCloud,   // official Cloud Translation v2/v3
    DeepL,
    Azure,
    Gemini,
    DeepSeek,
    OpenAI,
};

enum class FailKind {
    Ok,
    Retry,    // timeout, 5xx, 429
    Quota,    // 456 or quota/billing exhaustion
    Auth,     // bad key
    Fatal,    // bad request or unparseable success body
};

struct BackendConfig {
    BackendKind kind = BackendKind::GoogleWeb;
    std::string apiKey;
    std::string baseUrl;
    std::string model;
    std::string region;       // Azure
    std::string projectId;    // Google Cloud v3
    std::string endpointMode; // deepl: auto/free/pro ; googlecloud: v2/v3
    std::string accessToken;  // optional Google Cloud v3 bearer token
    std::string targetLanguage = "zh-CN";  // zh-CN / zh-TW / en / ko
};

struct HttpRequest {
    std::string method = "POST";
    std::string url;
    std::vector<std::pair<std::string, std::string>> headers;
    std::string body;
};

struct TranslateResult {
    bool ok = false;
    FailKind fail = FailKind::Fatal;
    int httpStatus = 0;
    int retryAfterSec = 0;
    std::vector<std::string> texts;
    std::string error;
};

const char* BackendName(BackendKind kind);
bool ParseBackendKind(std::string_view name, BackendKind& out);
std::vector<BackendKind> ParseBackendList(std::string_view csv);

std::string UrlEncode(std::string_view s);
std::string JoinChatCompletionsUrl(std::string_view baseUrl);

HttpRequest BuildTranslateRequest(const BackendConfig& cfg,
                                  const std::vector<std::string>& sources,
                                  std::string_view context);

TranslateResult ParseTranslateResponse(BackendKind kind, int httpStatus,
                                       std::string_view body, size_t expectCount);

FailKind ClassifyFailure(BackendKind kind, int httpStatus, std::string_view body);

// Split an LLM reply into one line per source caption. Returns false on count mismatch.
bool SplitLlmLines(std::string_view reply, size_t expectCount, std::vector<std::string>& out);

std::string NormalizeTargetLanguage(std::string_view language);
std::string BuildSubtitlePrompt(const std::vector<std::string>& sources, std::string_view context,
                                std::string_view targetLanguage = "zh-CN");

bool ParseGoogleWebBody(std::string_view body, std::string& out);
bool ParseGoogleDictBody(std::string_view body, std::string& out);
bool LooksLikeGarbageTranslation(std::string_view source, std::string_view translated);
bool BackendIsNoKey(BackendKind kind);
HttpRequest BuildGoogleDictRequest(std::string_view source, std::string_view targetLanguage = "zh-CN");

}  // namespace tvc

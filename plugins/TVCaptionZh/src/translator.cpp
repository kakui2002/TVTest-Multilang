#include "translator.h"

#include "http_client.h"
#include "translate_api.h"
#include "utf8.h"

#include <chrono>
#include <thread>

namespace tvc {

int64_t NowMs() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

void Translator::Configure(const PluginConfig& cfg, TranslateCache* cache) {
    std::lock_guard<std::mutex> lock(mu_);
    cfg_ = cfg;
    cache_ = cache;
    cooldownUntil_.clear();
    lastCallMs_.clear();
    status_ = {};
}

void Translator::SetLog(LogFn log) {
    std::lock_guard<std::mutex> lock(mu_);
    log_ = std::move(log);
}

void Translator::Log(const std::string& line) {
    LogFn log;
    {
        std::lock_guard<std::mutex> lock(mu_);
        log = log_;
    }
    if (log) log(line);
}

TranslatorStatus Translator::Status() const {
    std::lock_guard<std::mutex> lock(mu_);
    return status_;
}

bool Translator::Cooling(BackendKind kind, int64_t now) const {
    auto it = cooldownUntil_.find(static_cast<int>(kind));
    return it != cooldownUntil_.end() && now < it->second;
}

void Translator::Punish(BackendKind kind, FailKind fail, int retryAfter, int64_t now) {
    int sec = cfg_.cooldownSec;
    if (fail == FailKind::Quota || fail == FailKind::Auth) sec = cfg_.quotaCooldownSec;
    if (retryAfter > sec) sec = retryAfter;
    if (sec < 5) sec = 5;
    cooldownUntil_[static_cast<int>(kind)] = now + static_cast<int64_t>(sec) * 1000;
}

bool Translator::TryBackend(BackendKind kind, const std::string& source, const std::string& context,
                            std::string& out, std::string& error, FailKind& fail, int& retryAfter) {
    int interval = cfg_.minIntervalMs;
    if (kind == BackendKind::GoogleWeb || kind == BackendKind::Edge) interval = cfg_.googleWebMinIntervalMs;
    if (kind == BackendKind::DeepLWeb && interval < 1500) interval = 1500;

    int wait = 0;
    {
        std::lock_guard<std::mutex> lock(mu_);
        int64_t now = NowMs();
        auto it = lastCallMs_.find(static_cast<int>(kind));
        if (it != lastCallMs_.end() && now - it->second < interval) {
            wait = interval - static_cast<int>(now - it->second);
        }
        lastCallMs_[static_cast<int>(kind)] = now + wait;
    }
    if (wait > 0) std::this_thread::sleep_for(std::chrono::milliseconds(wait));

    BackendConfig bc = cfg_.MakeBackend(kind);
    std::vector<std::string> sources{source};
    HttpRequest req = BuildTranslateRequest(bc, sources, context);
    HttpResponse resp = HttpExecute(req, cfg_.timeoutMs);
    retryAfter = resp.retryAfterSec;
    Log(std::string("http ") + BackendName(kind) + " status=" + std::to_string(resp.status) +
        " error=" + (resp.error.empty() ? "-" : resp.error));
    if (resp.status == 0) {
        fail = FailKind::Retry;
        error = resp.error.empty() ? "network error" : resp.error;
        return false;
    }

    TranslateResult parsed = ParseTranslateResponse(kind, resp.status, resp.body, 1);
    if (!parsed.ok && kind == BackendKind::GoogleWeb) {
        HttpResponse alt = HttpExecute(BuildGoogleDictRequest(source, cfg_.targetLanguage), cfg_.timeoutMs);
        Log(std::string("http googleweb-dict status=") + std::to_string(alt.status) +
            " error=" + (alt.error.empty() ? "-" : alt.error));
        std::string text;
        if (alt.status >= 200 && alt.status < 300 && ParseGoogleDictBody(alt.body, text) &&
            !LooksLikeGarbageTranslation(source, text)) {
            out = std::move(text);
            fail = FailKind::Ok;
            return true;
        }
    }
    if (!parsed.ok || parsed.texts.empty() || LooksLikeGarbageTranslation(source, parsed.texts.front())) {
        fail = parsed.ok ? FailKind::Fatal : parsed.fail;
        error = parsed.error.empty() ? "empty or unusable translation" : parsed.error;
        if (parsed.ok) error = "unusable translation";
        return false;
    }
    out = parsed.texts.front();
    fail = FailKind::Ok;
    return true;
}

bool Translator::Translate(const std::string& source, const std::string& context, std::string& out) {
    out.clear();
    if (cfg_.targetLanguage.empty())
        return false;
    if (cache_) {
        std::string key = TranslateCache::MakeKey("any", cfg_.targetLanguage + "\n" + source);
        if (cache_->Get(key, out)) {
            {
                std::lock_guard<std::mutex> lock(mu_);
                if (status_.backend.empty()) status_.backend = "cache";
            }
            Log("translate cache hit");
            return true;
        }
    }

    std::vector<BackendKind> order = cfg_.ResolveOrder();
    std::string lastError = "no backend";
    int failovers = 0;

    auto attempt = [&]() -> bool {
        for (BackendKind kind : order) {
            bool cooling = false;
            {
                std::lock_guard<std::mutex> lock(mu_);
                cooling = Cooling(kind, NowMs());
            }
            if (cooling) {
                Log(std::string("backend skip cooling ") + BackendName(kind));
                continue;
            }
            std::string text, error;
            FailKind fail = FailKind::Fatal;
            int retryAfter = 0;
            Log(std::string("backend attempt ") + BackendName(kind));
            if (TryBackend(kind, source, context, text, error, fail, retryAfter)) {
                if (cache_) cache_->Put(TranslateCache::MakeKey("any", cfg_.targetLanguage + "\n" + source), text);
                std::lock_guard<std::mutex> lock(mu_);
                status_.backend = BackendName(kind);
                status_.failovers = failovers;
                out = std::move(text);
                return true;
            }
            ++failovers;
            lastError = std::string(BackendName(kind)) + ": " + error;
            Log(std::string("backend fail ") + lastError);
            std::lock_guard<std::mutex> lock(mu_);
            Punish(kind, fail, retryAfter, NowMs());
            status_.lastError = lastError;
            status_.failovers = failovers;
        }
        return false;
    };

    if (attempt()) return true;

    std::lock_guard<std::mutex> lock(mu_);
    if (status_.lastError.empty()) status_.lastError = lastError;
    return false;
}

}  // namespace tvc

#pragma once

#include "plugin_config.h"
#include "translate_cache.h"

#include <cstdint>
#include <functional>
#include <mutex>
#include <string>
#include <unordered_map>

namespace tvc {

struct TranslatorStatus {
    std::string backend;
    std::string lastError;
    int failovers = 0;
};

class Translator {
public:
    using LogFn = std::function<void(const std::string&)>;

    void Configure(const PluginConfig& cfg, TranslateCache* cache);
    void SetLog(LogFn log);
    bool Translate(const std::string& source, const std::string& context, std::string& out);
    TranslatorStatus Status() const;

private:
    bool TryBackend(BackendKind kind, const std::string& source, const std::string& context,
                    std::string& out, std::string& error, FailKind& fail, int& retryAfter);
    bool Cooling(BackendKind kind, int64_t now) const;
    void Punish(BackendKind kind, FailKind fail, int retryAfter, int64_t now);

    void Log(const std::string& line);

    PluginConfig cfg_;
    TranslateCache* cache_ = nullptr;
    LogFn log_;
    mutable std::mutex mu_;
    TranslatorStatus status_;
    std::unordered_map<int, int64_t> cooldownUntil_;
    std::unordered_map<int, int64_t> lastCallMs_;
};

int64_t NowMs();

}  // namespace tvc

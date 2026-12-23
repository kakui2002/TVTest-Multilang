#pragma once

#include <list>
#include <mutex>
#include <string>
#include <unordered_map>

namespace tvc {

class TranslateCache {
public:
    explicit TranslateCache(size_t capacity = 2048);
    void SetCapacity(size_t capacity);

    bool Get(const std::string& key, std::string& value);
    void Put(const std::string& key, const std::string& value);
    bool LoadFile(const std::string& path);
    bool SaveFile(const std::string& path) const;
    size_t Size() const;

    static std::string MakeKey(std::string_view backend, std::string_view source);

private:
    size_t capacity_;
    mutable std::mutex mu_;
    std::list<std::pair<std::string, std::string>> order_;
    std::unordered_map<std::string, std::list<std::pair<std::string, std::string>>::iterator> map_;
};

std::string CacheEscape(std::string_view s);
std::string CacheUnescape(std::string_view s);

}  // namespace tvc

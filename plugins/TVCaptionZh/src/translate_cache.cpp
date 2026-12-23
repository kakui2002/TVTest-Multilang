#include "translate_cache.h"

#include <fstream>

namespace tvc {

std::string CacheEscape(std::string_view s) {
    std::string o;
    for (char c : s) {
        if (c == '\\') o += "\\\\";
        else if (c == '\t') o += "\\t";
        else if (c == '\n') o += "\\n";
        else if (c == '\r') o += "\\r";
        else o.push_back(c);
    }
    return o;
}

std::string CacheUnescape(std::string_view s) {
    std::string o;
    for (size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '\\' && i + 1 < s.size()) {
            char e = s[++i];
            if (e == 't') o.push_back('\t');
            else if (e == 'n') o.push_back('\n');
            else if (e == 'r') o.push_back('\r');
            else o.push_back(e);
        } else {
            o.push_back(s[i]);
        }
    }
    return o;
}

TranslateCache::TranslateCache(size_t capacity) : capacity_(capacity ? capacity : 1) {}

void TranslateCache::SetCapacity(size_t capacity) {
    std::lock_guard<std::mutex> lock(mu_);
    capacity_ = capacity ? capacity : 1;
    while (order_.size() > capacity_) {
        map_.erase(order_.back().first);
        order_.pop_back();
    }
}

std::string TranslateCache::MakeKey(std::string_view backend, std::string_view source) {
    std::string k;
    k.reserve(backend.size() + source.size() + 1);
    k.append(backend);
    k.push_back('\n');
    k.append(source);
    return k;
}

bool TranslateCache::Get(const std::string& key, std::string& value) {
    std::lock_guard<std::mutex> lock(mu_);
    auto it = map_.find(key);
    if (it == map_.end()) return false;
    order_.splice(order_.begin(), order_, it->second);
    value = it->second->second;
    return true;
}

void TranslateCache::Put(const std::string& key, const std::string& value) {
    if (key.empty() || value.empty()) return;
    std::lock_guard<std::mutex> lock(mu_);
    auto it = map_.find(key);
    if (it != map_.end()) {
        it->second->second = value;
        order_.splice(order_.begin(), order_, it->second);
        return;
    }
    order_.push_front({key, value});
    map_[key] = order_.begin();
    while (order_.size() > capacity_) {
        map_.erase(order_.back().first);
        order_.pop_back();
    }
}

size_t TranslateCache::Size() const {
    std::lock_guard<std::mutex> lock(mu_);
    return order_.size();
}

bool TranslateCache::LoadFile(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    if (!in) return false;
    std::string line;
    while (std::getline(in, line)) {
        if (line.empty() || line[0] == '#') continue;
        size_t tab = line.find('\t');
        if (tab == std::string::npos) continue;
        Put(CacheUnescape(line.substr(0, tab)), CacheUnescape(line.substr(tab + 1)));
    }
    return true;
}

bool TranslateCache::SaveFile(const std::string& path) const {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out << "# TVCaptionZh cache\n";
    std::lock_guard<std::mutex> lock(mu_);
    for (auto it = order_.rbegin(); it != order_.rend(); ++it) {
        out << CacheEscape(it->first) << '\t' << CacheEscape(it->second) << '\n';
    }
    return true;
}

}  // namespace tvc

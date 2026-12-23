#pragma once

#include <string>

namespace tvc {

class DebugLog {
public:
    void Open(const std::wstring& path, bool enabled);
    void Close();
    bool Enabled() const { return enabled_; }
    void Write(const std::string& line);

private:
    bool enabled_ = false;
    std::wstring path_;
};

}  // namespace tvc

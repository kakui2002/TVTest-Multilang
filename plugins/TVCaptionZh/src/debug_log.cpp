#include "debug_log.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <mutex>
#include <string>

namespace tvc {
namespace {

std::mutex g_mu;

std::string NowStamp() {
    SYSTEMTIME st{};
    GetLocalTime(&st);
    char buf[64];
    wsprintfA(buf, "%04u-%02u-%02u %02u:%02u:%02u.%03u",
              st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond, st.wMilliseconds);
    return buf;
}

}  // namespace

void DebugLog::Open(const std::wstring& path, bool enabled) {
    std::lock_guard<std::mutex> lock(g_mu);
    path_ = path;
    enabled_ = enabled;
    if (!enabled_) return;
    HANDLE h = CreateFileW(path_.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ, nullptr,
                           OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        enabled_ = false;
        return;
    }
    LARGE_INTEGER size{};
    if (GetFileSizeEx(h, &size) && size.QuadPart > 2 * 1024 * 1024) {
        CloseHandle(h);
        h = CreateFileW(path_.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr,
                        CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (h == INVALID_HANDLE_VALUE) {
            enabled_ = false;
            return;
        }
    }
    const char* bom = "\xEF\xBB\xBF";
    DWORD written = 0;
    if (size.QuadPart == 0) WriteFile(h, bom, 3, &written, nullptr);
    CloseHandle(h);
}

void DebugLog::Close() {
    std::lock_guard<std::mutex> lock(g_mu);
    enabled_ = false;
}

void DebugLog::Write(const std::string& line) {
    std::lock_guard<std::mutex> lock(g_mu);
    if (!enabled_ || path_.empty()) return;
    HANDLE h = CreateFileW(path_.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ, nullptr,
                           OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) return;
    std::string row = NowStamp() + " " + line + "\r\n";
    DWORD written = 0;
    WriteFile(h, row.data(), static_cast<DWORD>(row.size()), &written, nullptr);
    CloseHandle(h);
}

}  // namespace tvc

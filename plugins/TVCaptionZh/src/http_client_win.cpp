#include "http_client.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <winhttp.h>

#include <string>
#include <vector>

#pragma comment(lib, "winhttp.lib")

namespace tvc {
namespace {

std::wstring Utf8ToWide(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring out(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), out.data(), n);
    return out;
}

bool CrackUrl(const std::string& url, bool& https, std::wstring& host, INTERNET_PORT& port, std::wstring& path) {
    std::wstring wurl = Utf8ToWide(url);
    URL_COMPONENTS uc{};
    uc.dwStructSize = sizeof(uc);
    uc.dwSchemeLength = static_cast<DWORD>(-1);
    uc.dwHostNameLength = static_cast<DWORD>(-1);
    uc.dwUrlPathLength = static_cast<DWORD>(-1);
    uc.dwExtraInfoLength = static_cast<DWORD>(-1);
    if (!WinHttpCrackUrl(wurl.c_str(), 0, 0, &uc)) return false;
    https = uc.nScheme == INTERNET_SCHEME_HTTPS;
    host.assign(uc.lpszHostName, uc.dwHostNameLength);
    port = uc.nPort;
    path.assign(uc.lpszUrlPath, uc.dwUrlPathLength);
    if (uc.dwExtraInfoLength) path.append(uc.lpszExtraInfo, uc.dwExtraInfoLength);
    if (path.empty()) path = L"/";
    return true;
}

int ParseRetryAfter(HINTERNET req) {
    wchar_t buf[64];
    DWORD len = sizeof(buf);
    if (!WinHttpQueryHeaders(req, WINHTTP_QUERY_RETRY_AFTER, WINHTTP_HEADER_NAME_BY_INDEX, buf, &len, WINHTTP_NO_HEADER_INDEX)) {
        return 0;
    }
    return _wtoi(buf);
}

}  // namespace

HttpResponse HttpExecute(const HttpRequest& req, int timeoutMs) {
    HttpResponse res;
    bool https = true;
    std::wstring host, path;
    INTERNET_PORT port = 0;
    if (!CrackUrl(req.url, https, host, port, path)) {
        res.error = "bad url";
        return res;
    }

    std::wstring userAgent = L"TVCaptionZh/1.0";
    for (const auto& h : req.headers) {
        if (h.first == "User-Agent" && !h.second.empty()) userAgent = Utf8ToWide(h.second);
    }
    HINTERNET session = WinHttpOpen(userAgent.c_str(), WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
                                    WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
    if (!session) {
        res.error = "WinHttpOpen failed";
        return res;
    }
    if (timeoutMs < 1000) timeoutMs = 1000;
    WinHttpSetTimeouts(session, timeoutMs, timeoutMs, timeoutMs, timeoutMs);

    HINTERNET conn = WinHttpConnect(session, host.c_str(), port, 0);
    if (!conn) {
        res.error = "connect failed";
        WinHttpCloseHandle(session);
        return res;
    }

    std::wstring method = Utf8ToWide(req.method);
    DWORD flags = https ? WINHTTP_FLAG_SECURE : 0;
    HINTERNET request = WinHttpOpenRequest(conn, method.c_str(), path.c_str(), nullptr,
                                          WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, flags);
    if (!request) {
        res.error = "open request failed";
        WinHttpCloseHandle(conn);
        WinHttpCloseHandle(session);
        return res;
    }

    std::wstring headers;
    for (const auto& h : req.headers) {
        if (h.first == "User-Agent") continue;
        headers += Utf8ToWide(h.first);
        headers += L": ";
        headers += Utf8ToWide(h.second);
        headers += L"\r\n";
    }

    BOOL sent = WinHttpSendRequest(request,
                                   headers.empty() ? WINHTTP_NO_ADDITIONAL_HEADERS : headers.c_str(),
                                   headers.empty() ? 0 : static_cast<DWORD>(-1),
                                   req.body.empty() ? WINHTTP_NO_REQUEST_DATA : (LPVOID)req.body.data(),
                                   static_cast<DWORD>(req.body.size()),
                                   static_cast<DWORD>(req.body.size()),
                                   0);
    if (!sent || !WinHttpReceiveResponse(request, nullptr)) {
        res.error = "request failed";
        WinHttpCloseHandle(request);
        WinHttpCloseHandle(conn);
        WinHttpCloseHandle(session);
        return res;
    }

    DWORD status = 0;
    DWORD statusLen = sizeof(status);
    WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER,
                        WINHTTP_HEADER_NAME_BY_INDEX, &status, &statusLen, WINHTTP_NO_HEADER_INDEX);
    res.status = static_cast<int>(status);
    res.retryAfterSec = ParseRetryAfter(request);

    std::string body;
    for (;;) {
        DWORD avail = 0;
        if (!WinHttpQueryDataAvailable(request, &avail)) break;
        if (avail == 0) break;
        if (body.size() + avail > 2 * 1024 * 1024) {
            res.error = "response too large";
            res.status = 0;
            WinHttpCloseHandle(request);
            WinHttpCloseHandle(conn);
            WinHttpCloseHandle(session);
            return res;
        }
        std::vector<char> buf(avail);
        DWORD read = 0;
        if (!WinHttpReadData(request, buf.data(), avail, &read) || read == 0) break;
        body.append(buf.data(), read);
    }
    res.body.swap(body);

    WinHttpCloseHandle(request);
    WinHttpCloseHandle(conn);
    WinHttpCloseHandle(session);
    return res;
}

}  // namespace tvc

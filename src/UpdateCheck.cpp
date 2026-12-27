#include "stdafx.h"
#include "TVTest.h"
#include "UpdateCheck.h"
#include "TVTestVersion.h"
#include "AppMain.h"
#include <winhttp.h>

#pragma comment(lib, "winhttp.lib")


namespace TVTest
{

namespace
{

bool ParseVersion(const char *pszText, int *pMajor, int *pMinor)
{
	if (pszText == nullptr)
		return false;
	if (*pszText == 'v' || *pszText == 'V')
		pszText++;
	char *pEnd = nullptr;
	const long Major = std::strtol(pszText, &pEnd, 10);
	if (pEnd == pszText || *pEnd != '.')
		return false;
	pszText = pEnd + 1;
	const long Minor = std::strtol(pszText, &pEnd, 10);
	if (pEnd == pszText)
		return false;
	*pMajor = static_cast<int>(Major);
	*pMinor = static_cast<int>(Minor);
	return true;
}

bool FetchLatestTag(char *pszTag, size_t TagSize)
{
	const HINTERNET hSession = ::WinHttpOpen(
		L"TVTest-Multilang",
		WINHTTP_ACCESS_TYPE_DEFAULT_PROXY,
		WINHTTP_NO_PROXY_NAME,
		WINHTTP_NO_PROXY_BYPASS,
		0);
	if (hSession == nullptr)
		return false;

	bool fOK = false;
	const HINTERNET hConnect = ::WinHttpConnect(hSession, L"api.github.com", INTERNET_DEFAULT_HTTPS_PORT, 0);
	if (hConnect != nullptr) {
		const HINTERNET hRequest = ::WinHttpOpenRequest(
			hConnect, L"GET",
			L"/repos/kakui2002/TVTest-Multilang/releases/latest",
			nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES,
			WINHTTP_FLAG_SECURE);
		if (hRequest != nullptr) {
			if (::WinHttpSendRequest(hRequest, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0)
					&& ::WinHttpReceiveResponse(hRequest, nullptr)) {
				char Buffer[4096];
				DWORD Read = 0;
				std::string Body;
				while (::WinHttpReadData(hRequest, Buffer, sizeof(Buffer), &Read) && Read > 0) {
					Body.append(Buffer, Read);
					if (Body.size() > 64 * 1024)
						break;
				}
				const char *p = std::strstr(Body.c_str(), "\"tag_name\"");
				if (p != nullptr) {
					p = std::strchr(p + 10, '"');
					if (p != nullptr) {
						p++;
						const char *pEnd = std::strchr(p, '"');
						if (pEnd != nullptr && static_cast<size_t>(pEnd - p) + 1 <= TagSize) {
							std::memcpy(pszTag, p, static_cast<size_t>(pEnd - p));
							pszTag[pEnd - p] = '\0';
							fOK = true;
						}
					}
				}
			}
			::WinHttpCloseHandle(hRequest);
		}
		::WinHttpCloseHandle(hConnect);
	}
	::WinHttpCloseHandle(hSession);
	return fOK;
}

}

void MaybeCheckForUpdates(HWND hwndOwner)
{
	CAppMain &App = GetAppClass();
	bool fCheck = false;
	bool fAsked = false;
	{
		CSettings Settings;
		if (Settings.Open(App.GetIniFileName(), CSettings::OpenFlag::Read)) {
			if (Settings.SetSection(TEXT("Settings"))) {
				fAsked = Settings.Read(TEXT("CheckForUpdates"), &fCheck);
			}
		}
	}

	if (!fAsked) {
		LPCTSTR pszAsk = TEXT("起動時に GitHub のリリースを確認しますか？");
		if (IsChineseUI())
			pszAsk = TEXT("启动时检查 GitHub 发布页吗？");
		else if (IsEnglishUI())
			pszAsk = TEXT("Check GitHub releases at startup?");
		const int Answer = ::MessageBox(
			hwndOwner, pszAsk, TEXT("TVTest-Multilang"),
			MB_YESNO | MB_ICONQUESTION | MB_DEFBUTTON2);
		fCheck = Answer == IDYES;
		CSettings Settings;
		if (Settings.Open(App.GetIniFileName(), CSettings::OpenFlag::Write)) {
			if (Settings.SetSection(TEXT("Settings")))
				Settings.Write(TEXT("CheckForUpdates"), fCheck);
			Settings.Close();
		}
	}

	if (!fCheck)
		return;

	char szTag[64];
	if (!FetchLatestTag(szTag, lengthof(szTag)))
		return;

	int Major = 0, Minor = 0;
	if (!ParseVersion(szTag, &Major, &Minor))
		return;
	if (Major < FORK_VERSION_MAJOR || (Major == FORK_VERSION_MAJOR && Minor <= FORK_VERSION_MINOR))
		return;

	TCHAR szTagText[64];
	for (int i = 0; szTag[i] != '\0' && i < lengthof(szTagText) - 1; i++)
		szTagText[i] = static_cast<TCHAR>(static_cast<unsigned char>(szTag[i]));
	szTagText[std::strlen(szTag)] = TEXT('\0');
	TCHAR szMessage[256];
	if (IsChineseUI())
		StringFormat(szMessage, TEXT("有新版本 {}。要打开发布页吗？"), szTagText);
	else if (IsEnglishUI())
		StringFormat(szMessage, TEXT("Version {} is available. Open the releases page?"), szTagText);
	else
		StringFormat(szMessage, TEXT("新しいバージョン {} があります。リリースページを開きますか？"), szTagText);
	if (::MessageBox(hwndOwner, szMessage, TEXT("TVTest-Multilang"), MB_YESNO | MB_ICONINFORMATION) == IDYES) {
		::ShellExecute(
			hwndOwner, TEXT("open"),
			TEXT("https://github.com/kakui2002/TVTest-Multilang/releases"),
			nullptr, nullptr, SW_SHOWNORMAL);
	}
}

}

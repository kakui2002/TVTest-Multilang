#pragma once

#include <windows.h>
#include <shlwapi.h>

#pragma comment(lib, "shlwapi.lib")

// Reads TVTest's UILanguage from TVTest.ini next to the host executable.
// Plugins fall back to Japanese when a translation is missing.

enum class PluginUILanguage {
	Japanese,
	ChineseSimplified,
	English,
};

inline PluginUILanguage GetPluginUILanguage()
{
	static PluginUILanguage Cached = PluginUILanguage::Japanese;
	static bool Loaded = false;
	if (Loaded)
		return Cached;
	Loaded = true;

	wchar_t Path[MAX_PATH];
	const DWORD Length = ::GetModuleFileNameW(nullptr, Path, MAX_PATH);
	if (Length == 0 || Length >= MAX_PATH)
		return Cached;
	::PathRemoveFileSpecW(Path);
	::PathAppendW(Path, L"TVTest.ini");

	wchar_t Value[32] = {};
	::GetPrivateProfileStringW(L"Settings", L"UILanguage", L"ja", Value, 32, Path);
	if (_wcsicmp(Value, L"zh-CN") == 0 || _wcsicmp(Value, L"zh") == 0)
		Cached = PluginUILanguage::ChineseSimplified;
	else if (_wcsicmp(Value, L"en") == 0)
		Cached = PluginUILanguage::English;
	else if (_wcsicmp(Value, L"auto") == 0) {
		const LANGID LangID = ::GetUserDefaultUILanguage();
		if (PRIMARYLANGID(LangID) == LANG_CHINESE)
			Cached = PluginUILanguage::ChineseSimplified;
		else if (PRIMARYLANGID(LangID) == LANG_ENGLISH)
			Cached = PluginUILanguage::English;
	}
	return Cached;
}

inline LPCWSTR PluginTr(LPCWSTR Japanese, LPCWSTR Chinese, LPCWSTR English)
{
	switch (GetPluginUILanguage()) {
	case PluginUILanguage::ChineseSimplified:
		return (Chinese != nullptr && Chinese[0] != L'\0') ? Chinese : Japanese;
	case PluginUILanguage::English:
		return (English != nullptr && English[0] != L'\0') ? English : Japanese;
	case PluginUILanguage::Japanese:
	default:
		return Japanese;
	}
}

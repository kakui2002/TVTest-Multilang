#pragma once

#include <windows.h>
#include <shlwapi.h>
#include <shellapi.h>

#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "shell32.lib")

// Resolves TVTest's UI language for plugin dialogs.
// Order: /uilang, then UILanguage in the active ini, then the Windows UI language.
// Plugins fall back to Japanese when a translation is missing.

enum class PluginUILanguage {
	Japanese,
	ChineseSimplified,
	English,
};

inline bool ParsePluginUILanguage(LPCWSTR pszText, PluginUILanguage *pLanguage, bool *pfAuto)
{
	if (pszText == nullptr || pLanguage == nullptr)
		return false;
	if (pfAuto != nullptr)
		*pfAuto = false;

	if (_wcsicmp(pszText, L"ja") == 0
			|| _wcsicmp(pszText, L"jp") == 0
			|| _wcsicmp(pszText, L"ja-JP") == 0
			|| _wcsicmp(pszText, L"japanese") == 0) {
		*pLanguage = PluginUILanguage::Japanese;
		return true;
	}
	if (_wcsicmp(pszText, L"zh-CN") == 0
			|| _wcsicmp(pszText, L"zh") == 0
			|| _wcsicmp(pszText, L"zh-Hans") == 0
			|| _wcsicmp(pszText, L"chinese") == 0) {
		*pLanguage = PluginUILanguage::ChineseSimplified;
		return true;
	}
	if (_wcsicmp(pszText, L"en") == 0
			|| _wcsicmp(pszText, L"en-US") == 0
			|| _wcsicmp(pszText, L"en-GB") == 0
			|| _wcsicmp(pszText, L"english") == 0) {
		*pLanguage = PluginUILanguage::English;
		return true;
	}
	if (_wcsicmp(pszText, L"auto") == 0) {
		if (pfAuto != nullptr)
			*pfAuto = true;
		return true;
	}
	return false;
}

inline PluginUILanguage GetPluginSystemUILanguage()
{
	const LANGID LangID = ::GetUserDefaultUILanguage();
	const WORD Primary = PRIMARYLANGID(LangID);
	if (Primary == LANG_CHINESE)
		return PluginUILanguage::ChineseSimplified;
	if (Primary == LANG_ENGLISH)
		return PluginUILanguage::English;
	return PluginUILanguage::Japanese;
}

inline bool PluginCommandLineOption(LPCWSTR pszName, LPWSTR pszValue, DWORD ValueChars)
{
	if (pszName == nullptr)
		return false;

	int ArgCount = 0;
	LPWSTR *ppszArgs = ::CommandLineToArgvW(::GetCommandLineW(), &ArgCount);
	if (ppszArgs == nullptr)
		return false;

	bool Found = false;
	for (int i = 1; i < ArgCount; i++) {
		LPCWSTR p = ppszArgs[i];
		if (p[0] != L'/' && p[0] != L'-')
			continue;
		if (_wcsicmp(p + 1, pszName) != 0)
			continue;
		if (pszValue != nullptr && ValueChars > 0) {
			if (i + 1 < ArgCount)
				::lstrcpynW(pszValue, ppszArgs[i + 1], static_cast<int>(ValueChars));
			else
				pszValue[0] = L'\0';
		}
		Found = true;
		break;
	}

	::LocalFree(ppszArgs);
	return Found;
}

inline PluginUILanguage GetPluginUILanguage()
{
	static PluginUILanguage Cached = PluginUILanguage::Japanese;
	static bool Loaded = false;
	if (Loaded)
		return Cached;
	Loaded = true;

	wchar_t CmdLanguage[32] = {};
	if (PluginCommandLineOption(L"uilang", CmdLanguage, 32) && CmdLanguage[0] != L'\0') {
		PluginUILanguage Language = PluginUILanguage::Japanese;
		bool Auto = false;
		if (ParsePluginUILanguage(CmdLanguage, &Language, &Auto)) {
			Cached = Auto ? GetPluginSystemUILanguage() : Language;
			return Cached;
		}
	}

	wchar_t Path[MAX_PATH];
	const DWORD Length = ::GetModuleFileNameW(nullptr, Path, MAX_PATH);
	if (Length == 0 || Length >= MAX_PATH) {
		Cached = GetPluginSystemUILanguage();
		return Cached;
	}
	::PathRemoveFileSpecW(Path);

	wchar_t CmdIni[MAX_PATH] = {};
	if (PluginCommandLineOption(L"ini", CmdIni, MAX_PATH) && CmdIni[0] != L'\0') {
		if (::PathIsRelativeW(CmdIni))
			::PathAppendW(Path, CmdIni);
		else
			::lstrcpynW(Path, CmdIni, MAX_PATH);
	} else {
		// TVTest stores settings beside the executable, using the executable name.
		wchar_t IniName[MAX_PATH];
		const DWORD ExeLength = ::GetModuleFileNameW(nullptr, IniName, MAX_PATH);
		if (ExeLength == 0 || ExeLength >= MAX_PATH) {
			Cached = GetPluginSystemUILanguage();
			return Cached;
		}
		::PathStripPathW(IniName);
		if (!::PathRenameExtensionW(IniName, L".ini")) {
			Cached = GetPluginSystemUILanguage();
			return Cached;
		}
		::PathAppendW(Path, IniName);
	}

	wchar_t Value[32] = {};
	::GetPrivateProfileStringW(L"Settings", L"UILanguage", L"", Value, 32, Path);
	if (Value[0] == L'\0') {
		Cached = GetPluginSystemUILanguage();
		return Cached;
	}

	PluginUILanguage Language = PluginUILanguage::Japanese;
	bool Auto = false;
	if (!ParsePluginUILanguage(Value, &Language, &Auto) || Auto)
		Cached = GetPluginSystemUILanguage();
	else
		Cached = Language;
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

struct PluginLangEntry {
	LPCWSTR Japanese;
	LPCWSTR Chinese;
	LPCWSTR English;
};

#include "PluginLangTable.h"

inline LPCWSTR PluginTranslate(LPCWSTR Japanese)
{
	if (Japanese == nullptr || Japanese[0] == L'\0')
		return Japanese;
	if (GetPluginUILanguage() == PluginUILanguage::Japanese)
		return Japanese;

	for (int i = 0; i < g_PluginLangCount; i++) {
		if (lstrcmpW(g_PluginLangTable[i].Japanese, Japanese) == 0)
			return PluginTr(Japanese, g_PluginLangTable[i].Chinese, g_PluginLangTable[i].English);
	}
	return Japanese;
}

inline void PluginTranslateListItems(HWND hwnd, UINT GetCount, UINT GetText, UINT GetTextLen, UINT DeleteItem, UINT InsertItem, UINT GetCurSel, UINT SetCurSel)
{
	const LRESULT Count = ::SendMessageW(hwnd, GetCount, 0, 0);
	if (Count <= 0 || Count > 512)
		return;
	const LRESULT Sel = ::SendMessageW(hwnd, GetCurSel, 0, 0);
	bool Changed = false;
	for (LRESULT i = 0; i < Count; i++) {
		const LRESULT Len = ::SendMessageW(hwnd, GetTextLen, static_cast<WPARAM>(i), 0);
		if (Len <= 0 || Len >= 1024)
			continue;
		wchar_t Text[1024];
		::SendMessageW(hwnd, GetText, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(Text));
		LPCWSTR Translated = PluginTranslate(Text);
		if (Translated != Text && lstrcmpW(Translated, Text) != 0) {
			::SendMessageW(hwnd, DeleteItem, static_cast<WPARAM>(i), 0);
			::SendMessageW(hwnd, InsertItem, static_cast<WPARAM>(i), reinterpret_cast<LPARAM>(Translated));
			Changed = true;
		}
	}
	if (Changed && Sel >= 0)
		::SendMessageW(hwnd, SetCurSel, static_cast<WPARAM>(Sel), 0);
}

inline BOOL CALLBACK PluginTranslateChildProc(HWND hwnd, LPARAM)
{
	wchar_t Text[1024];
	const int Length = ::GetWindowTextW(hwnd, Text, 1024);
	if (Length > 0) {
		LPCWSTR Translated = PluginTranslate(Text);
		if (Translated != Text)
			::SetWindowTextW(hwnd, Translated);
	}

	wchar_t ClassName[32];
	if (::GetClassNameW(hwnd, ClassName, 32) > 0) {
		if (_wcsicmp(ClassName, L"ComboBox") == 0) {
			PluginTranslateListItems(hwnd, CB_GETCOUNT, CB_GETLBTEXT, CB_GETLBTEXTLEN, CB_DELETESTRING, CB_INSERTSTRING, CB_GETCURSEL, CB_SETCURSEL);
		} else if (_wcsicmp(ClassName, L"ListBox") == 0) {
			PluginTranslateListItems(hwnd, LB_GETCOUNT, LB_GETTEXT, LB_GETTEXTLEN, LB_DELETESTRING, LB_INSERTSTRING, LB_GETCURSEL, LB_SETCURSEL);
		}
	}
	return TRUE;
}

inline void PluginTranslateMenu(HMENU hMenu)
{
	if (hMenu == nullptr || GetPluginUILanguage() == PluginUILanguage::Japanese)
		return;

	const int Count = ::GetMenuItemCount(hMenu);
	for (int i = 0; i < Count; i++) {
		wchar_t Text[512];
		MENUITEMINFOW Info = {};
		Info.cbSize = sizeof(Info);
		Info.fMask = MIIM_STRING | MIIM_SUBMENU;
		Info.dwTypeData = Text;
		Info.cch = 512;
		if (::GetMenuItemInfoW(hMenu, i, TRUE, &Info) && Text[0] != L'\0') {
			LPCWSTR Translated = PluginTranslate(Text);
			if (Translated != Text) {
				Info.fMask = MIIM_STRING;
				Info.dwTypeData = const_cast<LPWSTR>(Translated);
				::SetMenuItemInfoW(hMenu, i, TRUE, &Info);
			}
		}
		if (Info.hSubMenu != nullptr)
			PluginTranslateMenu(Info.hSubMenu);
	}
}

inline void PluginTranslateDialog(HWND hDlg)
{
	if (hDlg == nullptr || GetPluginUILanguage() == PluginUILanguage::Japanese)
		return;

	wchar_t Title[512];
	if (::GetWindowTextW(hDlg, Title, 512) > 0) {
		LPCWSTR Translated = PluginTranslate(Title);
		if (Translated != Title)
			::SetWindowTextW(hDlg, Translated);
	}
	::EnumChildWindows(hDlg, PluginTranslateChildProc, 0);
}

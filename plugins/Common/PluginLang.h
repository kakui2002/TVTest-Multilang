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
		if (Len <= 0 || Len >= 512)
			continue;
		wchar_t Text[512];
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
	wchar_t Text[512];
	const int Length = ::GetWindowTextW(hwnd, Text, 512);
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
		wchar_t Text[256];
		MENUITEMINFOW Info = {};
		Info.cbSize = sizeof(Info);
		Info.fMask = MIIM_STRING | MIIM_SUBMENU;
		Info.dwTypeData = Text;
		Info.cch = 256;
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

	wchar_t Title[256];
	if (::GetWindowTextW(hDlg, Title, 256) > 0) {
		LPCWSTR Translated = PluginTranslate(Title);
		if (Translated != Title)
			::SetWindowTextW(hDlg, Translated);
	}
	::EnumChildWindows(hDlg, PluginTranslateChildProc, 0);
}

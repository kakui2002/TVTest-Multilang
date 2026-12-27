/*
  TVTest
  Copyright(c) 2008-2020 DBCTRADO

  This program is free software; you can redistribute it and/or modify
  it under the terms of the GNU General Public License as published by
  the Free Software Foundation; either version 2 of the License, or
  (at your option) any later version.

  This program is distributed in the hope that it will be useful,
  but WITHOUT ANY WARRANTY; without even the implied warranty of
  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
  GNU General Public License for more details.

  You should have received a copy of the GNU General Public License
  along with this program; if not, write to the Free Software
  Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
*/


#include "stdafx.h"
#include <unordered_map>
#include <vector>
#include "TVTest.h"
#include "Localization.h"
#include "UiStringIds.h"
#include "resource.h"
#include "Common/DebugDef.h"


namespace TVTest
{


namespace
{

UILanguage g_Preference = UILanguage::Auto;
UILanguage g_Resolved = UILanguage::Japanese;
HINSTANCE g_hFallbackInst = nullptr;
HINSTANCE g_hLangPack = nullptr;
std::unordered_map<UINT, String> g_StringCache;
std::unordered_map<String, UINT> g_JapaneseIndex;
bool g_JapaneseIndexBuilt = false;

HINSTANCE FallbackInstance()
{
	if (g_hFallbackInst != nullptr)
		return g_hFallbackInst;
	return ::GetModuleHandle(nullptr);
}

void ClearLanguagePack()
{
	if (g_hLangPack != nullptr) {
		::FreeLibrary(g_hLangPack);
		g_hLangPack = nullptr;
	}
	g_StringCache.clear();
}

bool LoadLanguagePack(LPCTSTR pszFileName)
{
	ClearLanguagePack();
	if (pszFileName == nullptr || pszFileName[0] == _T('\0'))
		return false;

	TCHAR szPath[MAX_PATH];
	const DWORD Length = ::GetModuleFileName(FallbackInstance(), szPath, lengthof(szPath));
	if (Length == 0 || Length >= lengthof(szPath))
		return false;
	if (!::PathRemoveFileSpec(szPath))
		return false;
	if (!::PathAppend(szPath, pszFileName))
		return false;

	g_hLangPack = ::LoadLibraryEx(szPath, nullptr, LOAD_LIBRARY_AS_DATAFILE);
	return g_hLangPack != nullptr;
}

int LoadStringFrom(HINSTANCE hinst, UINT id, LPTSTR pszText, int MaxText)
{
	if (hinst == nullptr || pszText == nullptr || MaxText <= 0)
		return 0;
	return ::LoadString(hinst, id, pszText, MaxText);
}

void BuildJapaneseIndex()
{
	if (g_JapaneseIndexBuilt)
		return;
	g_JapaneseIndexBuilt = true;

	const HINSTANCE hinst = FallbackInstance();
	TCHAR szText[4096];
	for (UINT id = IDS_UI_FIRST; id < IDS_UI_FIRST + IDS_UI_COUNT; id++) {
		const int Length = LoadStringFrom(hinst, id, szText, lengthof(szText));
		if (Length <= 0)
			continue;
		const auto Existing = g_JapaneseIndex.find(szText);
		if (Existing == g_JapaneseIndex.end()) {
			g_JapaneseIndex.emplace(szText, id);
			continue;
		}
		if (Existing->second == 0)
			continue;
		// The same Japanese text can belong to different messages.
		// Keep the mapping only when every translation matches.
		TCHAR szFirst[4096];
		TCHAR szNext[4096];
		const HINSTANCE hPack = g_hLangPack != nullptr ? g_hLangPack : hinst;
		const int FirstLength = LoadStringFrom(hPack, Existing->second, szFirst, lengthof(szFirst));
		const int NextLength = LoadStringFrom(hPack, id, szNext, lengthof(szNext));
		if (FirstLength <= 0 || NextLength <= 0 || ::lstrcmp(szFirst, szNext) != 0)
			Existing->second = 0;
	}
}

UILanguage ResolveLanguage(UILanguage Preference)
{
	if (Preference != UILanguage::Auto)
		return Preference;
	return GetSystemDefaultUILanguage();
}

INT_PTR CALLBACK LanguageChooserProc(HWND hDlg, UINT uMsg, WPARAM wParam, LPARAM lParam)
{
	switch (uMsg) {
	case WM_INITDIALOG:
		{
			const UILanguage DefaultLanguage = static_cast<UILanguage>(lParam);
			int Sel = IDC_LANGUAGESELECT_JA;
			if (DefaultLanguage == UILanguage::ChineseSimplified)
				Sel = IDC_LANGUAGESELECT_ZH;
			else if (DefaultLanguage == UILanguage::English)
				Sel = IDC_LANGUAGESELECT_EN;
			::CheckRadioButton(hDlg, IDC_LANGUAGESELECT_JA, IDC_LANGUAGESELECT_EN, Sel);
			::SetFocus(::GetDlgItem(hDlg, Sel));
		}
		return FALSE;

	case WM_COMMAND:
		switch (LOWORD(wParam)) {
		case IDOK:
			{
				UILanguage Selected = UILanguage::Japanese;
				if (::IsDlgButtonChecked(hDlg, IDC_LANGUAGESELECT_ZH) == BST_CHECKED)
					Selected = UILanguage::ChineseSimplified;
				else if (::IsDlgButtonChecked(hDlg, IDC_LANGUAGESELECT_EN) == BST_CHECKED)
					Selected = UILanguage::English;
				::EndDialog(hDlg, static_cast<INT_PTR>(Selected) + 1);
			}
			return TRUE;

		case IDCANCEL:
			::EndDialog(hDlg, 0);
			return TRUE;
		}
		break;
	}

	return FALSE;
}

}

void SetUILanguagePreference(UILanguage Language)
{
	g_Preference = Language;
}


UILanguage GetUILanguagePreference()
{
	return g_Preference;
}


bool ParseUILanguage(LPCTSTR pszText, UILanguage *pLanguage)
{
	if (pszText == nullptr || pLanguage == nullptr)
		return false;

	if (::lstrcmpi(pszText, TEXT("ja")) == 0
			|| ::lstrcmpi(pszText, TEXT("jp")) == 0
			|| ::lstrcmpi(pszText, TEXT("ja-JP")) == 0
			|| ::lstrcmpi(pszText, TEXT("japanese")) == 0) {
		*pLanguage = UILanguage::Japanese;
		return true;
	}
	if (::lstrcmpi(pszText, TEXT("zh-CN")) == 0
			|| ::lstrcmpi(pszText, TEXT("zh")) == 0
			|| ::lstrcmpi(pszText, TEXT("zh-Hans")) == 0
			|| ::lstrcmpi(pszText, TEXT("chinese")) == 0) {
		*pLanguage = UILanguage::ChineseSimplified;
		return true;
	}
	if (::lstrcmpi(pszText, TEXT("en")) == 0
			|| ::lstrcmpi(pszText, TEXT("en-US")) == 0
			|| ::lstrcmpi(pszText, TEXT("en-GB")) == 0
			|| ::lstrcmpi(pszText, TEXT("english")) == 0) {
		*pLanguage = UILanguage::English;
		return true;
	}
	if (::lstrcmpi(pszText, TEXT("auto")) == 0) {
		*pLanguage = UILanguage::Auto;
		return true;
	}

	return false;
}


LPCTSTR GetUILanguageID(UILanguage Language)
{
	switch (Language) {
	case UILanguage::Japanese:
		return TEXT("ja");
	case UILanguage::ChineseSimplified:
		return TEXT("zh-CN");
	case UILanguage::English:
		return TEXT("en");
	case UILanguage::Auto:
	default:
		return TEXT("auto");
	}
}


UILanguage GetSystemDefaultUILanguage()
{
	const LANGID LangID = ::GetUserDefaultUILanguage();
	const WORD Primary = PRIMARYLANGID(LangID);
	if (Primary == LANG_CHINESE)
		return UILanguage::ChineseSimplified;
	if (Primary == LANG_ENGLISH)
		return UILanguage::English;
	return UILanguage::Japanese;
}


UILanguage ResolveUILanguage(UILanguage Preference)
{
	return ResolveLanguage(Preference);
}


void ApplyResolvedUILanguage(UILanguage Language)
{
	UILanguage Resolved = Language;
	if (Resolved == UILanguage::Auto)
		Resolved = GetSystemDefaultUILanguage();
	if (Resolved != UILanguage::ChineseSimplified && Resolved != UILanguage::English)
		Resolved = UILanguage::Japanese;

	g_Resolved = Resolved;
	ClearLanguagePack();

	LANGID LangID = MAKELANGID(LANG_JAPANESE, SUBLANG_DEFAULT);
	if (Resolved == UILanguage::ChineseSimplified) {
		LoadLanguagePack(TEXT("TVTest_zh-CN.dll"));
		LangID = MAKELANGID(LANG_CHINESE, SUBLANG_CHINESE_SIMPLIFIED);
	} else if (Resolved == UILanguage::English) {
		LoadLanguagePack(TEXT("TVTest_en.dll"));
		LangID = MAKELANGID(LANG_ENGLISH, SUBLANG_DEFAULT);
	}
	::SetThreadUILanguage(LangID);
}


void ApplyUILanguage()
{
	ApplyResolvedUILanguage(ResolveLanguage(g_Preference));
}


UILanguage GetResolvedUILanguage()
{
	return g_Resolved;
}


bool IsChineseUI()
{
	return g_Resolved == UILanguage::ChineseSimplified;
}


bool IsEnglishUI()
{
	return g_Resolved == UILanguage::English;
}


HINSTANCE GetLanguageResourceInstance()
{
	if (g_hLangPack != nullptr)
		return g_hLangPack;
	return FallbackInstance();
}


HINSTANCE GetFallbackResourceInstance()
{
	return FallbackInstance();
}


void SetFallbackResourceInstance(HINSTANCE hinst)
{
	g_hFallbackInst = hinst;
}


LPCTSTR UiString(UINT id)
{
	const auto it = g_StringCache.find(id);
	if (it != g_StringCache.end())
		return it->second.c_str();

	TCHAR szText[4096];
	int Length = 0;
	if (g_hLangPack != nullptr)
		Length = LoadStringFrom(g_hLangPack, id, szText, lengthof(szText));
	if (Length <= 0)
		Length = LoadStringFrom(FallbackInstance(), id, szText, lengthof(szText));
	if (Length <= 0) {
		szText[0] = _T('\0');
	}

	auto Inserted = g_StringCache.emplace(id, szText);
	return Inserted.first->second.c_str();
}


bool UiStringCopy(UINT id, LPTSTR pszText, size_t MaxText)
{
	if (pszText == nullptr || MaxText == 0)
		return false;
	StringCopy(pszText, UiString(id), MaxText);
	return pszText[0] != _T('\0');
}


LPCTSTR Tr(LPCTSTR pszJapanese)
{
	if (pszJapanese == nullptr || pszJapanese[0] == _T('\0'))
		return pszJapanese;
	if (g_Resolved == UILanguage::Japanese)
		return pszJapanese;

	BuildJapaneseIndex();
	const auto it = g_JapaneseIndex.find(pszJapanese);
	if (it == g_JapaneseIndex.end())
		return pszJapanese;

	if (it->second == 0)
		return pszJapanese;

	const LPCTSTR pszTranslated = UiString(it->second);
	if (pszTranslated == nullptr || pszTranslated[0] == _T('\0'))
		return pszJapanese;
	return pszTranslated;
}


LPCTSTR TranslateMultiString(LPCTSTR pszJapanese, LPTSTR pszBuffer, size_t BufferLength)
{
	if (pszJapanese == nullptr || pszBuffer == nullptr || BufferLength == 0)
		return pszJapanese;
	if (g_Resolved == UILanguage::Japanese)
		return pszJapanese;

	size_t OutPos = 0;
	LPCTSTR p = pszJapanese;
	bool fTranslated = false;

	while (*p != _T('\0')) {
		const LPCTSTR pszTranslated = Tr(p);
		if (pszTranslated != p)
			fTranslated = true;
		const size_t Length = ::wcslen(pszTranslated);
		if (OutPos + Length + 2 > BufferLength)
			return pszJapanese;
		::CopyMemory(pszBuffer + OutPos, pszTranslated, (Length + 1) * sizeof(TCHAR));
		OutPos += Length + 1;
		p += ::wcslen(p) + 1;
	}

	if (!fTranslated)
		return pszJapanese;

	pszBuffer[OutPos] = _T('\0');
	return pszBuffer;
}


void TranslateInPlace(LPTSTR pszText, size_t MaxText)
{
	if (pszText == nullptr || MaxText == 0)
		return;

	const LPCTSTR pszTranslated = Tr(pszText);
	if (pszTranslated != pszText)
		StringCopy(pszText, pszTranslated, MaxText);
}


bool GetLanguageTextUI(
	uint32_t LanguageCode, LPTSTR pszText, size_t MaxText,
	LibISDB::LanguageTextType Type)
{
	const bool fOK = LibISDB::GetLanguageText_ja(LanguageCode, pszText, MaxText, Type);
	if (fOK)
		TranslateInPlace(pszText, MaxText);
	return fOK;
}


bool ShowLanguageChooser(HWND hwndOwner, UILanguage DefaultLanguage, UILanguage *pSelected)
{
	if (pSelected == nullptr)
		return false;

	// The chooser is always shown with the built-in Japanese dialog template,
	// whose labels are written in Japanese, Simplified Chinese, and English.
	const INT_PTR Result = ::DialogBoxParam(
		FallbackInstance(),
		MAKEINTRESOURCE(IDD_LANGUAGESELECT),
		hwndOwner,
		LanguageChooserProc,
		static_cast<LPARAM>(DefaultLanguage));
	if (Result <= 0)
		return false;

	*pSelected = static_cast<UILanguage>(Result - 1);
	return true;
}


}	// namespace TVTest

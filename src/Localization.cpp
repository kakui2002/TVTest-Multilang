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
#include "TVTest.h"
#include "Localization.h"
#include "LocalizationTable.h"
#include "Common/DebugDef.h"


namespace TVTest
{


namespace
{

UILanguage g_Preference = UILanguage::ChineseSimplified;
bool g_ChineseUI = true;

UILanguage ResolveLanguage(UILanguage Preference)
{
	if (Preference != UILanguage::Auto)
		return Preference;

	const LANGID LangID = ::GetUserDefaultUILanguage();
	if (PRIMARYLANGID(LangID) == LANG_CHINESE)
		return UILanguage::ChineseSimplified;
	return UILanguage::Japanese;
}

const LocalizationEntry *FindEntry(LPCTSTR pszJapanese)
{
	int Low = 0;
	int High = g_LocalizationEntryCount - 1;

	while (Low <= High) {
		const int Mid = Low + (High - Low) / 2;
		const int Cmp = ::wcscmp(pszJapanese, g_LocalizationTable[Mid].pszJapanese);
		if (Cmp == 0)
			return &g_LocalizationTable[Mid];
		if (Cmp < 0)
			High = Mid - 1;
		else
			Low = Mid + 1;
	}

	return nullptr;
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
	case UILanguage::Auto:
	default:
		return TEXT("auto");
	}
}


UILanguage ResolveUILanguage(UILanguage Preference)
{
	return ResolveLanguage(Preference);
}


void ApplyResolvedUILanguage(UILanguage Language)
{
	const UILanguage Resolved = (Language == UILanguage::ChineseSimplified) ?
		UILanguage::ChineseSimplified : UILanguage::Japanese;
	g_ChineseUI = (Resolved == UILanguage::ChineseSimplified);

	const LANGID LangID = g_ChineseUI ?
		MAKELANGID(LANG_CHINESE, SUBLANG_CHINESE_SIMPLIFIED) :
		MAKELANGID(LANG_JAPANESE, SUBLANG_DEFAULT);
	::SetThreadUILanguage(LangID);
}


void ApplyUILanguage()
{
	ApplyResolvedUILanguage(ResolveLanguage(g_Preference));
}


bool IsChineseUI()
{
	return g_ChineseUI;
}


LPCTSTR Tr(LPCTSTR pszJapanese)
{
	if (pszJapanese == nullptr || !g_ChineseUI || pszJapanese[0] == _T('\0'))
		return pszJapanese;

	const LocalizationEntry *pEntry = FindEntry(pszJapanese);
	if (pEntry != nullptr)
		return pEntry->pszChinese;
	return pszJapanese;
}


LPCTSTR TranslateMultiString(LPCTSTR pszJapanese, LPTSTR pszBuffer, size_t BufferLength)
{
	if (pszJapanese == nullptr || pszBuffer == nullptr || BufferLength == 0)
		return pszJapanese;
	if (!g_ChineseUI)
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


}	// namespace TVTest

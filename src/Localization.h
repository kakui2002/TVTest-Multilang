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


#ifndef TVTEST_LOCALIZATION_H
#define TVTEST_LOCALIZATION_H


#include "LibISDB/LibISDB/TS/TSInformation.hpp"


namespace TVTest
{

	enum class UILanguage {
		Japanese,
		ChineseSimplified,
		English,
		Auto,
	};

	void SetUILanguagePreference(UILanguage Language);
	UILanguage GetUILanguagePreference();
	bool ParseUILanguage(LPCTSTR pszText, UILanguage *pLanguage);
	LPCTSTR GetUILanguageID(UILanguage Language);
	UILanguage ResolveUILanguage(UILanguage Preference);
	void ApplyUILanguage();
	void ApplyResolvedUILanguage(UILanguage Language);
	UILanguage GetResolvedUILanguage();
	bool IsChineseUI();
	bool IsEnglishUI();

	HINSTANCE GetLanguageResourceInstance();
	HINSTANCE GetFallbackResourceInstance();
	void SetFallbackResourceInstance(HINSTANCE hinst);

	// Load a UI string. Missing translations fall back to the Japanese resource in TVTest.exe.
	LPCTSTR UiString(UINT id);
	bool UiStringCopy(UINT id, LPTSTR pszText, size_t MaxText);

	template<size_t MaxOutLength, typename... TArgs> size_t UiStringFormat(
		wchar_t (&OutString)[MaxOutLength], UINT id, TArgs&&... Args)
	{
		return StringVFormat(OutString, MaxOutLength, UiString(id), std::forward<TArgs>(Args)...);
	}

	template<typename... TArgs> size_t UiStringFormat(
		wchar_t *pOutString, size_t MaxOutLength, UINT id, TArgs&&... Args)
	{
		return StringVFormat(pOutString, MaxOutLength, UiString(id), std::forward<TArgs>(Args)...);
	}

	template<typename... TArgs> void UiStringFormat(
		String *pOutString, UINT id, TArgs&&... Args)
	{
		StringVFormat(pOutString, UiString(id), std::forward<TArgs>(Args)...);
	}

	// Translate a Japanese UI string that still comes from a static table.
	// The Japanese text is matched against the built-in string table.
	LPCTSTR Tr(LPCTSTR pszJapanese);

	LPCTSTR TranslateMultiString(LPCTSTR pszJapanese, LPTSTR pszBuffer, size_t BufferLength);
	void TranslateInPlace(LPTSTR pszText, size_t MaxText);

	bool GetLanguageTextUI(
		uint32_t LanguageCode, LPTSTR pszText, size_t MaxText,
		LibISDB::LanguageTextType Type = LibISDB::LanguageTextType::Long);

	// First launch: ask for a language when none is saved. Returns false if the user cancels.
	bool ShowLanguageChooser(HWND hwndOwner, UILanguage DefaultLanguage, UILanguage *pSelected);
	UILanguage GetSystemDefaultUILanguage();

}	// namespace TVTest


#ifndef TVTEST_NO_TR_MACRO
#define TR(text) TVTest::Tr(text)
#endif


#endif	// TVTEST_LOCALIZATION_H

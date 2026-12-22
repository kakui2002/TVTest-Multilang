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
		Auto,
	};

	void SetUILanguagePreference(UILanguage Language);
	UILanguage GetUILanguagePreference();
	bool ParseUILanguage(LPCTSTR pszText, UILanguage *pLanguage);
	LPCTSTR GetUILanguageID(UILanguage Language);
	UILanguage ResolveUILanguage(UILanguage Preference);
	void ApplyUILanguage();
	void ApplyResolvedUILanguage(UILanguage Language);
	bool IsChineseUI();

	// Translate a Japanese UI string. The input pointer is returned unchanged
	// when the current UI language is Japanese or no translation exists.
	LPCTSTR Tr(LPCTSTR pszJapanese);

	// Translate a double-NUL-terminated multi-string (file filters, packed tables).
	// Returns pszJapanese when no translation is applied; otherwise writes to
	// pszBuffer and returns pszBuffer.
	LPCTSTR TranslateMultiString(LPCTSTR pszJapanese, LPTSTR pszBuffer, size_t BufferLength);

	void TranslateInPlace(LPTSTR pszText, size_t MaxText);

	bool GetLanguageTextUI(
		uint32_t LanguageCode, LPTSTR pszText, size_t MaxText,
		LibISDB::LanguageTextType Type = LibISDB::LanguageTextType::Long);

}	// namespace TVTest


#ifndef TVTEST_NO_TR_MACRO
#define TR(text) TVTest::Tr(text)
#endif


#endif	// TVTEST_LOCALIZATION_H

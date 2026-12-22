#ifndef TVTEST_LOCALIZATION_TABLE_H
#define TVTEST_LOCALIZATION_TABLE_H

namespace TVTest
{

	struct LocalizationEntry
	{
		const wchar_t *pszJapanese;
		const wchar_t *pszChinese;
	};

	extern const LocalizationEntry g_LocalizationTable[];
	extern const int g_LocalizationEntryCount;

}

#endif

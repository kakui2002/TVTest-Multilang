#pragma once

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <string>

namespace tvc {

// Modal Simplified Chinese settings dialog. Saves TVCaptionZh.ini on OK or Apply.
// onApplied is called on the UI thread after each successful save.
bool ShowSettingsDialog(HWND owner, HINSTANCE inst, const std::wstring& iniPath,
                        void (*onApplied)(void*), void* ctx);
// Returns true and writes TargetLanguage when the user confirms a choice.
bool ShowLanguageChooser(HWND owner, HINSTANCE inst, const std::wstring& iniPath);

}  // namespace tvc

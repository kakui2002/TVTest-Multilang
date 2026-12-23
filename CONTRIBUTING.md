# Contributing

[English](CONTRIBUTING.md) | [简体中文](CONTRIBUTING.zh-CN.md) | [日本語](CONTRIBUTING.ja.md)

## Translation guide

Japanese is the source language and stays inside `TVTest.exe`.

A language pack is a resource-only DLL placed next to `TVTest.exe`:

| Language | File |
| --- | --- |
| Simplified Chinese | `TVTest_zh-CN.dll` |
| English | `TVTest_en.dll` |

The DLL must contain the same dialog, menu, and string resource IDs as `src/TVTest.rc`. Missing resources fall back to the Japanese resources in the executable.

### Files

- `src/TVTest.rc`: Japanese dialogs, menus, and built-in strings
- `src/UiStrings_ja.rc`: Japanese strings moved out of source files, IDs starting at 40000
- `src/TVTest.zh-CN.rc` and `src/UiStrings_zh-CN.rc`: Simplified Chinese
- `src/TVTest.en.rc` and `src/UiStrings_en.rc`: English
- `src/Lang/TVTestLang.vcxproj` and `src/Lang/TVTest_en.vcxproj`: resource-only DLL projects built with `/NOENTRY`

### Adding a language

1. Copy `src/TVTest.en.rc` to `src/TVTest.<lang>.rc` and translate the quoted UI text.
2. Copy `src/UiStrings_en.rc` to `src/UiStrings_<lang>.rc` and translate the string table. Keep every ID.
3. Add a resource-only DLL project whose output name is `TVTest_<lang>.dll`.
4. Teach `ParseUILanguage` and the language loader in `src/Localization.cpp` about the new ID and file name.
5. Do not add a language menu to the context menu or the menu bar. Language selection belongs on the settings General page, the first-launch chooser, and `/uilang`.

Keep accelerators such as `(&S)`, format placeholders such as `{}` and `{:#04x}`, and resource IDs unchanged.

Do not translate ARIB tables, INI keys, file names, or protocol identifiers.

Chinese dialogs use Microsoft YaHei UI. English dialogs use Segoe UI. After translating, check that labels are not clipped.

## Code

Build `Release|x64` before sending a change. Keep upstream history mergeable: do not rewrite the imported TVTest commits.

# Contributing translations

[English](CONTRIBUTING.md) | [简体中文](CONTRIBUTING.zh-CN.md) | [日本語](CONTRIBUTING.ja.md)

Thank you for helping with TVTest-Multilang. This short guide covers adding or fixing Japanese, Simplified Chinese, and English UI text.

## Languages

- Japanese (`ja`) is built into `TVTest.exe` and is the fallback language.
- Simplified Chinese (`zh-CN`) ships in `TVTest_zh-CN.dll`.
- English (`en`) ships in `TVTest_en.dll`.
- Bundled sample plugins follow the same three languages.

## How to add or fix a translation

1. Find the Japanese source string in the resource scripts or plugin resources. Keep resource IDs, dialog layouts, and accelerators (`&`) unchanged unless the layout must grow for a longer translation.
2. Update the matching Simplified Chinese or English resource for that ID.
3. Preserve format placeholders such as `%s`, `%d`, `%u`, and `%1`, and keep escape sequences such as `\n`.
4. Do not translate identifiers that are stored in INI files, used as command IDs, or compared with broadcast data.
5. Rebuild the language-pack DLL (or plugin) and start TVTest with that language selected.
6. If a string is still Japanese, check that the DLL is next to `TVTest.exe` and that the resource ID matches the Japanese original.

## Pull requests

- Describe the language and the screens you changed.
- Keep translation-only changes separate from unrelated code changes when you can.
- Open a [translation issue](https://github.com/kakui2002/TVTest-Multilang/issues/new?template=translation.yml) for wording problems you cannot patch yourself.

## License

By contributing, you agree that your translation is provided under GPL-2.0-or-later, the same license as this project.

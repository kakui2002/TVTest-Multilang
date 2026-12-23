# TVTest-Multilang

[English](README.md) | [简体中文](README.zh-CN.md) | [日本語](README.ja.md)

TVTest-Multilang is a multilingual fork of [DBCTRADO/TVTest](https://github.com/DBCTRADO/TVTest) 0.10.0. TVTest is a Windows application for researching digital-broadcast playback from MPEG-2 transport streams. This fork keeps the upstream player and adds Japanese, Simplified Chinese, and English user interfaces.

CAS processing is not implemented, so ordinary encrypted television broadcasts cannot be watched with TVTest alone.

## Features

- Japanese, Simplified Chinese, and English UI for the TVTest core
- Japanese resources stay built into `TVTest.exe` and are used as the fallback language
- Language-pack resource DLLs: `TVTest_zh-CN.dll` and `TVTest_en.dll`
- First-run language chooser
- UI language switch on the Settings dialog **General** page
- Bundled sample plugins with Japanese, Simplified Chinese, and English UI
- Upstream TVTest playback, EPG, recording, capture, and plugin support

If a language-pack DLL is missing or a string is untranslated, the UI falls back to the built-in Japanese text.

## Requirements

- Windows 7 / 8.1 / 10 / 11
- For live viewing: a BonDriver that matches the tuner, plus a video decoder (MPEG-2 / H.264 / H.265)
- To build from source:
  - Visual Studio 2019 Update 10 or later (C++20), or Visual Studio 2022 / 2026
  - Windows 11 SDK
  - Git with submodule support

Required third-party libraries are already included in this repository or in the [LibISDB](https://github.com/DBCTRADO/LibISDB) submodule.

## Build

Clone with submodules:

```bat
git clone --recursive https://github.com/kakui2002/TVTest-Multilang.git
cd TVTest-Multilang
```

If the repository was cloned without submodules:

```bat
git submodule update --init --recursive
```

Build LibISDB first, using the same configuration and platform as TVTest:

```bat
msbuild src\LibISDB\Projects\LibISDB.sln /p:Configuration=Release /p:Platform=x64 /m
```

Then build the TVTest solution. Building the whole solution also builds `TVTest_Image.dll`, the language-pack DLL projects, and the other projects in `src\TVTest.sln`:

```bat
msbuild src\TVTest.sln /p:Configuration=Release /p:Platform=x64 /m
```

Optional sample plugins:

```bat
msbuild sdk\Samples\Samples.sln /p:Configuration=Release_static /p:Platform=x64 /m
```

The Help project (`TVTest.chm`) needs HTML Help Workshop or the Visual Studio MFC components.

Typical x64 Release outputs:

- `src\x64\Release\TVTest.exe`
- `src\x64\Release\TVTest_Image.dll`
- `src\x64\Release\TVTest_zh-CN.dll`
- `src\x64\Release\TVTest_en.dll`

GitHub Actions builds the same x64 Release configuration on `windows-latest` and uploads the result as a workflow artifact.

## Install

1. Download a release zip from [Releases](https://github.com/kakui2002/TVTest-Multilang/releases), or copy the files produced by a local build.
2. Place the files in a writable folder. Avoid `Program Files`.
3. Keep these files together:
   - `TVTest.exe`
   - `TVTest_Image.dll`
   - `TVTest_zh-CN.dll` and `TVTest_en.dll` (needed for Chinese and English UI)
   - `TVTest.style.ini`, `TVTest.search.ini`, `TVTest.tuner.ini`, `TVTest_Logo.bmp`
   - `Plugins\` with `*.tvtp` files
   - `Themes\` with `*.httheme` files
4. Copy a matching BonDriver into the same folder as `TVTest.exe`.
5. Start `TVTest.exe`. On first run, choose Japanese, Simplified Chinese, or English.
6. To change the language later, open Settings and use the **General** page.

At minimum, `TVTest.exe` and `TVTest_Image.dll` are required to start. Without the language-pack DLLs, the UI stays in Japanese.

See the upstream manual [doc/TVTest.txt](doc/TVTest.txt) for playback, EPG, and recording details.

## Language and translations

- First launch: language chooser
- Later: Settings → General
- Missing pack or missing string: Japanese fallback

To add or fix translations, see [CONTRIBUTING.md](CONTRIBUTING.md).

## Credits

- Upstream project: [DBCTRADO/TVTest](https://github.com/DBCTRADO/TVTest)
- TVTest author and maintainer: デジタル放送総合技術研究開発機構 ([DBCTRADO](https://github.com/DBCTRADO))
- Original BonTest author: 拡張ツール中の人
- Modified BonTest author: Meru-co
- LibISDB and related libraries: see the upstream README and [doc/TVTest.txt](doc/TVTest.txt)

This repository is an unofficial multilingual fork. Please report fork-specific issues here, and report upstream TVTest issues to [DBCTRADO/TVTest](https://github.com/DBCTRADO/TVTest).

## License

TVTest-Multilang is licensed under the GNU General Public License v2.0 or later (GPL-2.0-or-later), the same license as upstream TVTest.

See [LICENSE](LICENSE) and [doc/License.txt](doc/License.txt).

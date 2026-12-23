# TVTest-Multilang

[English](README.md) | [简体中文](README.zh-CN.md) | [日本語](README.ja.md)

TVTest-Multilang is an independent open-source fork of [DBCTRADO/TVTest](https://github.com/DBCTRADO/TVTest) 0.10.0. It keeps the upstream application and adds a language-pack system for Japanese, Simplified Chinese, and English.

This fork is based on upstream commit `53a17ddecc545a26cf26cf63afe4e0a65d968c6a` (2026-12-05). TVTest was written by DBCTRADO. This repository is not an official upstream release.

## Features

- Japanese, Simplified Chinese, and English UI
- Japanese UI resources stay inside `TVTest.exe` and are the fallback language
- Simplified Chinese and English ship as resource-only DLLs, `TVTest_zh-CN.dll` and `TVTest_en.dll`, next to the executable
- First-run language chooser when no language has been saved
- Later language changes only on the Settings **General** page
- Bundled plugins whose descriptions follow the selected UI language
- Upstream TVTest playback, EPG, recording, capture, and plugin support

A missing language-pack DLL or untranslated string falls back to Japanese. There is no language menu on the context menu or the menu bar.

## Download and install

Download `TVTest-Multilang-*.zip` from [Releases](https://github.com/kakui2002/TVTest-Multilang/releases) and extract it to a writable folder. Avoid `Program Files`. The folder should contain:

- `TVTest.exe`
- `TVTest_Image.dll`
- `TVTest_zh-CN.dll`
- `TVTest_en.dll`
- plugins under `Plugins\`

Copy a matching BonDriver into the same folder as `TVTest.exe`. TVTest writes `TVTest.ini` next to the executable.

CAS processing is not included, so encrypted broadcast television cannot be viewed directly.

## Switching language

1. On first launch, choose 日本語, 简体中文, or English. The default follows the Windows UI language.
2. Later, open Settings and use the **General** page.
3. If the displayed language will change, accept the restart prompt.

You can also start with:

```text
TVTest.exe /uilang en
TVTest.exe /uilang zh-CN
TVTest.exe /uilang ja
TVTest.exe /uilang auto
```

`/uilang` overrides the saved setting.

## Build

Visual Studio 2019 16.11 or later, with the Desktop development with C++ workload.

```bat
git clone --recursive https://github.com/kakui2002/TVTest-Multilang.git
cd TVTest-Multilang
git submodule update --init --recursive
msbuild src\LibISDB\Projects\LibISDB.sln /m /p:Configuration=Release /p:Platform=x64
msbuild src\TVTest.sln /m /p:Configuration=Release /p:Platform=x64
msbuild plugins\Samples.sln /m /p:Configuration=Release /p:Platform=x64
```

Building the whole `src\TVTest.sln` also builds `TVTest_Image.dll` and the language-pack projects. Outputs are written to `src\x64\Release\`, including `TVTest_zh-CN.dll` and `TVTest_en.dll`.

GitHub Actions builds the same x64 Release configuration on `windows-latest` and uploads the zip artifact. Tags named `v*` publish that zip on the matching GitHub Release.

## Plugins

Included from source:

- Upstream SDK samples: AutoSnapShot, DiskRelay, Equalizer, GamePad, HDUSRemocon, LogoList, MemoryCapture, MiniProgramGuide, PacketCounter, SignalGraph, SleepTimer, SpectrumAnalyzer, TSInfo, TunerPanel
- xtne6f TvtPlay and TVCaptionMod2 (source included; UI follows the TVTest language)
- otya128 TVTDataBroadcastingWV2 (MIT; source included; UI follows the TVTest language)

Not included:

- CasProcessor: the original terms limit use to testing or research and restrict redistribution.
- NicoJK: the repository has no explicit redistribution license.
- TVCaptionZh: source is not available yet. Notes and a sample configuration are in `plugins/TVCaptionZh/`.

## Adding a translation

A new language is one more resource DLL, for example `TVTest_fr.dll`. See [CONTRIBUTING.md](CONTRIBUTING.md) for the format.

## Credits

- Upstream project: [DBCTRADO/TVTest](https://github.com/DBCTRADO/TVTest)
- TVTest author and maintainer: デジタル放送総合技術研究開発機構 ([DBCTRADO](https://github.com/DBCTRADO))
- Original BonTest author: 拡張ツール中の人
- Modified BonTest author: Meru-co
- Plugin authors: the TVTest SDK samples, xtne6f, and otya128
- Third-party library authors listed in the upstream README and `doc/`

Please report fork-specific issues here, and report upstream TVTest issues to [DBCTRADO/TVTest](https://github.com/DBCTRADO/TVTest).

## License

GNU General Public License v2.0 or later (GPL-2.0-or-later). See [LICENSE](LICENSE) and [doc/License.txt](doc/License.txt). Upstream copyright notices are kept.

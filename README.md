# TVTest-Multilang

[English](README.md) | [简体中文](README.zh-CN.md) | [日本語](README.ja.md)

TVTest-Multilang v2.0 is an independent open-source fork of [DBCTRADO/TVTest](https://github.com/DBCTRADO/TVTest) 0.10.0. It keeps the upstream application and adds a language-pack system for Japanese, Simplified Chinese, and English.

This release is based on TVTest 0.10.0 (build 261205), upstream commit `53a17ddecc545a26cf26cf63afe4e0a65d968c6a` (2026-12-05). TVTest was written by DBCTRADO. This repository is not an official upstream release.

Installation and usage: [English guide](docs/guide/en.md) | [简体中文指南](docs/guide/zh-CN.md) | [日本語ガイド](docs/guide/ja.md)

Roadmap: [docs/ROADMAP.md](docs/ROADMAP.md)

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

Download `TVTest-Multilang-v2.0-x64.zip` from [Releases](https://github.com/kakui2002/TVTest-Multilang/releases) and extract it to a writable folder. Avoid `Program Files`. The folder should contain:

- `TVTest.exe`
- `TVTest_Image.dll`
- `TVTest_zh-CN.dll`
- `TVTest_en.dll`
- plugins under `Plugins\`
- `Codecs\` with LAV Filters, MPC Video Renderer, and libplacebo
- `install_codecs.cmd` and `uninstall_codecs.cmd`

Copy a matching BonDriver into the same folder as `TVTest.exe`. TVTest writes `TVTest.ini` next to the executable.

Register the bundled filters before the first playback: run `install_codecs.cmd` and accept the administrator prompt. The script registers the x64 LAV Video Decoder, LAV Audio Decoder, LAV Splitter, and MPC Video Renderer with `regsvr32`. If Windows already points that filter at a copy outside this folder, the script leaves the existing registration alone. `uninstall_codecs.cmd` removes only registrations that point back into this package. These scripts do not change Secure Boot or driver signing.

Until the filters are registered, TVTest falls back to another available decoder and to EVR.

Default playback uses LAV Video Decoder for MPEG-2, H.264, and HEVC, with D3D11 hardware decoding for that TVTest session, LAV Audio Decoder, and MPC Video Renderer. The same choices are in `Codecs\presets\TVTest.mpcvr.ini`. Using LAV Audio Decoder means TVTest's built-in dual-mono and S/PDIF controls apply only when the built-in audio decoder is used.

madVR is not included. Its license does not allow this package to bundle it, and it forbids a tool that downloads or places madVR on a PC. After you install and register madVR yourself, TVTest offers madVR in the renderer list.

This package does not include a CAS processor, so encrypted broadcast television cannot be viewed directly. See [CAS processing](#cas-processing).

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
msbuild plugins\TVCaptionZh\TVCaptionZh.vcxproj /m /p:Configuration=Release /p:Platform=x64
```

Building the whole `src\TVTest.sln` also builds `TVTest_Image.dll` and the language-pack projects. Outputs are written to `src\x64\Release\`, including `TVTest_zh-CN.dll` and `TVTest_en.dll`. `TVCaptionZh.tvtp` is written to `plugins\TVCaptionZh\build\x64\Release\`.

GitHub Actions builds the same x64 Release configuration on `windows-latest` and uploads the zip artifact. Tags named `v*` publish that zip on the matching GitHub Release.

## Plugins

Included from source:

- Upstream SDK samples: AutoSnapShot, DiskRelay, Equalizer, GamePad, HDUSRemocon, LogoList, MemoryCapture, MiniProgramGuide, PacketCounter, SignalGraph, SleepTimer, SpectrumAnalyzer, TSInfo, TunerPanel
- xtne6f TvtPlay and TVCaptionMod2 (source included; UI follows the TVTest language)
- otya128 TVTDataBroadcastingWV2 (MIT; source included; UI follows the TVTest language)
- TVCaptionZh (GPL-2.0-or-later; source included; UI follows the TVTest language). It shows only the translation. Japanese originals stay with the caption plugin. The first enable asks for a target language: Simplified Chinese, Traditional Chinese, English, or Korean. The sample `TVCaptionZh.ini` does not preset that language and does not contain API keys.

Not included:

- CasProcessor, TvCas, and B25/B1 CAS modules. See [CAS processing](#cas-processing).
- NicoJK: the repository has no explicit redistribution license.

## CAS processing

A CAS processor plugin is not part of this repository or the release zip. Obtain one separately if you need it:

- [CasProcessor](https://github.com/tsukumijima/CasProcessor)
- [TvCas](https://github.com/tsukumijima/TvCas)
- [DTV-Builds](https://github.com/tsukumijima/DTV-Builds)

You are responsible for complying with the laws that apply where you use that plugin.

## Adding a translation

A new language is one more resource DLL, for example `TVTest_fr.dll`. See [CONTRIBUTING.md](CONTRIBUTING.md) for the format.

## Credits

- TVTest-Multilang authors: 郭知秋, Grok Bot
- Upstream project: [DBCTRADO/TVTest](https://github.com/DBCTRADO/TVTest)
- TVTest author and maintainer: デジタル放送総合技術研究開発機構 ([DBCTRADO](https://github.com/DBCTRADO))
- Original BonTest author: 拡張ツール中の人
- Modified BonTest author: Meru-co
- Plugin authors: the TVTest SDK samples, xtne6f, otya128, and the TVCaptionZh authors
- Third-party library authors listed in the upstream README and `doc/`

Please report fork-specific issues here, and report upstream TVTest issues to [DBCTRADO/TVTest](https://github.com/DBCTRADO/TVTest).

## Codecs and licenses

TVTest-Multilang itself is GNU General Public License v2.0 or later. See [LICENSE](LICENSE) and [doc/License.txt](doc/License.txt). Upstream copyright notices are kept.

The release zip also aggregates separate programs:

- LAV Filters 0.83, GPL-2.0-or-later. License: `Codecs\LAVFilters\COPYING`. Source: https://github.com/Nevcairiel/LAVFilters/tree/0.83
- MPC Video Renderer 0.11.1.2636, GPL-3.0. License: `Codecs\MPCVideoRenderer\LICENSE.txt`. Source: https://github.com/Aleksoid1978/VideoRenderer/tree/0.11.1
- libplacebo 7.387.0, LGPL-2.1-or-later. Unmodified MSYS2 UCRT64 build, loaded at runtime. License and source offer: `Codecs\libplacebo\LICENSE.txt` and `Codecs\libplacebo\SOURCE.txt`.
- madVR is not redistributed here. Obtain it from the official site and follow its own license.

Versions and SHA-256 hashes are in `Codecs\VERSIONS.txt`.

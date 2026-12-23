# TVTest-Multilang

TVTest-Multilang is an independent open-source fork of [TVTest](https://github.com/DBCTRADO/TVTest). It keeps the upstream application and adds a language-pack system for Japanese, Simplified Chinese, and English.

This fork is based on upstream commit `53a17ddecc545a26cf26cf63afe4e0a65d968c6a` (2026-12-05). TVTest was written by DBCTRADO. This repository is not an official upstream release.

中文: [README.md](README.md)  
日本語: [README.ja.md](README.ja.md)

## Differences from upstream

- Japanese UI resources stay inside `TVTest.exe` and are the fallback language.
- Simplified Chinese and English ship as resource-only DLLs, `TVTest_zh-CN.dll` and `TVTest_en.dll`, next to the executable. They use the same resource IDs as the Japanese resources.
- A missing string falls back to Japanese.
- On first launch, when no language has been saved, a small chooser asks for 日本語, 简体中文, or English. The default follows the Windows UI language.
- After that, the language can be changed only on the General page of the settings dialog. The change takes effect after a restart, and TVTest offers to restart.
- `/uilang ja`, `/uilang zh-CN`, `/uilang en`, and `/uilang auto` still work and override the saved setting.
- Crash fixes, safer shutdown paths, and selected hot-path improvements are kept.
- Redistributable plugin sources are included. Plugin descriptions follow the language selected in TVTest.

There is no language menu on the context menu or the menu bar.

## Download and install

Download `TVTest-Multilang-*.zip` from Releases and extract it to a writable folder. The folder should contain:

- `TVTest.exe`
- `TVTest_Image.dll`
- `TVTest_zh-CN.dll`
- `TVTest_en.dll`
- plugins under `Plugins\`

TVTest writes `TVTest.ini` next to the executable.

CAS processing is not included, so encrypted broadcast television cannot be viewed directly.

## Switching language

1. Open Settings.
2. Open the General page.
3. Choose 日本語, 简体中文, English, or follow the system.
4. If the displayed language will change, accept the restart prompt.

You can also start with:

```text
TVTest.exe /uilang en
TVTest.exe /uilang zh-CN
TVTest.exe /uilang ja
```

## Adding a translation

A new language is one more resource DLL, for example `TVTest_fr.dll`. See [CONTRIBUTING.md](CONTRIBUTING.md) for the format.

## Build

Visual Studio 2019 16.11 or later, with the Desktop development with C++ workload.

```bat
git submodule update --init --recursive
msbuild src\LibISDB\Projects\LibISDB.sln /m /p:Configuration=Release /p:Platform=x64
msbuild src\TVTest.sln /m /p:Configuration=Release /p:Platform=x64
msbuild plugins\Samples.sln /m /p:Configuration=Release /p:Platform=x64
```

Outputs are written to `src\x64\Release\`, including `TVTest_zh-CN.dll` and `TVTest_en.dll`.

## Plugins

Included from source:

- Upstream SDK samples: AutoSnapShot, DiskRelay, Equalizer, GamePad, HDUSRemocon, LogoList, MemoryCapture, MiniProgramGuide, PacketCounter, SignalGraph, SleepTimer, SpectrumAnalyzer, TSInfo, TunerPanel
- xtne6f TvtPlay and TVCaptionMod2 (source included; UI follows the TVTest language)
- otya128 TVTDataBroadcastingWV2 (MIT; source included; UI follows the TVTest language)

Not included:

- CasProcessor: the original terms limit use to testing or research and restrict redistribution.
- NicoJK: the repository has no explicit redistribution license.
- TVCaptionZh: source is not available yet. Notes and a sample configuration are in `plugins/TVCaptionZh/`.

## Credits

- DBCTRADO and the TVTest / LibISDB contributors
- Plugin authors: the TVTest SDK samples, xtne6f, and otya128
- Third-party library authors listed in the upstream README and `doc/`

## License

GNU General Public License v2.0 or later. See [LICENSE](LICENSE) and [doc/License.txt](doc/License.txt). Upstream copyright notices are kept.

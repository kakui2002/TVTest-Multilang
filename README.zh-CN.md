# TVTest-Multilang

TVTest-Multilang v2.0 是 [TVTest](https://github.com/DBCTRADO/TVTest) 的独立开源分支，在保留上游功能的基础上加入语言包系统。界面语言为日语、简体中文和英语。

本版本基于 TVTest 0.10.0（build 261205），上游提交 `53a17ddecc545a26cf26cf63afe4e0a65d968c6a`（2026-12-05）。上游作者是 DBCTRADO。本仓库不是上游官方发行版。

[English](README.md) | [简体中文](README.zh-CN.md) | [日本語](README.ja.md)

安装与使用：[简体中文指南](docs/guide/zh-CN.md) | [English guide](docs/guide/en.md) | [日本語ガイド](docs/guide/ja.md)

路线图：[docs/ROADMAP.md](docs/ROADMAP.md)

## 和上游的区别

- 日语界面仍内置在 `TVTest.exe` 中，作为缺省和回退语言。
- 简体中文和英语以资源 DLL 形式提供：`TVTest_zh-CN.dll`、`TVTest_en.dll`。两者与可执行文件放在同一目录，资源 ID 与日语资源相同。
- 缺少的译文回退到日语。
- 第一次启动且尚未保存语言时，会先显示语言选择框。默认选项跟随 Windows 界面语言。
- 之后只能在设置对话框的「常规」页更改语言。语言更改在重新启动后生效，程序会询问是否立即重启。
- 命令行 `/uilang ja`、`/uilang zh-CN`、`/uilang en`、`/uilang auto` 仍然可用，并优先于已保存的设置。
- 保留了针对崩溃、不安全退出和部分热路径的修复。
- 附带可再分发的插件源码，并让插件说明跟随 TVTest 的界面语言。

语言菜单不会出现在右键菜单或菜单栏中。

## 下载和安装

从本仓库的 Releases 下载 `TVTest-Multilang-v2.0-x64.zip`，解压到可写目录。目录中应包含：

- `TVTest.exe`
- `TVTest_Image.dll`
- `TVTest_zh-CN.dll`
- `TVTest_en.dll`
- `Plugins\` 下的插件
- `Codecs\` 中的 LAV Filters、MPC Video Renderer 与 libplacebo
- `install_codecs.cmd` 与 `uninstall_codecs.cmd`

TVTest 会在可执行文件旁边写入 `TVTest.ini`。

第一次播放前请运行 `install_codecs.cmd`，并同意管理员提示。脚本用 `regsvr32` 注册 x64 的 LAV Video Decoder、LAV Audio Decoder、LAV Splitter 和 MPC Video Renderer。若系统已经把该过滤器指向本目录以外的副本，脚本会保留原注册。`uninstall_codecs.cmd` 只卸载指向本软件包的注册。这些脚本不会改动安全启动或驱动签名。

过滤器尚未注册时，TVTest 会改用其他可用解码器，渲染器回退到 EVR。

默认播放使用 LAV Video Decoder 解码 MPEG-2、H.264 和 HEVC，并在该次 TVTest 会话中启用 D3D11 硬件解码，同时使用 LAV Audio Decoder 和 MPC Video Renderer。同样的选择写在 `Codecs\presets\TVTest.mpcvr.ini`。使用 LAV Audio Decoder 时，TVTest 内置的双单声道和 S/PDIF 选项只在内置音频解码器工作时生效。

本软件包不包含 madVR。其许可见证不允许在此再分发，并且禁止制作会下载或把 madVR 放到电脑上的工具。你自行安装并注册 madVR 之后，TVTest 的渲染器列表才会提供 madVR。

本软件包不包含 CAS 处理插件，因此不能直接收看加密的广播电视。见下方「CAS 处理」。

## 切换语言

1. 打开设置。
2. 进入「常规」页。
3. 在语言列表中选择日本語、简体中文、English 或跟随系统。
4. 确定后，如果显示语言会变化，按提示重新启动。

也可以在启动时指定：

```text
TVTest.exe /uilang zh-CN
TVTest.exe /uilang en
TVTest.exe /uilang ja
```

## 添加翻译

新增一种语言时，增加一个资源 DLL 即可，例如 `TVTest_fr.dll`。格式见 [CONTRIBUTING.zh-CN.md](CONTRIBUTING.zh-CN.md)。

## 构建

需要 Visual Studio 2019 16.11 或更高版本，以及“使用 C++ 的桌面开发”工作负载。

```bat
git submodule update --init --recursive
msbuild src\LibISDB\Projects\LibISDB.sln /m /p:Configuration=Release /p:Platform=x64
msbuild src\TVTest.sln /m /p:Configuration=Release /p:Platform=x64
msbuild plugins\Samples.sln /m /p:Configuration=Release /p:Platform=x64
msbuild plugins\TVCaptionZh\TVCaptionZh.vcxproj /m /p:Configuration=Release /p:Platform=x64
```

生成结果在 `src\x64\Release\`。语言包工程会同时生成 `TVTest_zh-CN.dll` 和 `TVTest_en.dll`。`TVCaptionZh.tvtp` 生成在 `plugins\TVCaptionZh\build\x64\Release\`。

## 插件

已从源码纳入并构建：

- 上游 SDK 示例插件：AutoSnapShot、DiskRelay、Equalizer、GamePad、HDUSRemocon、LogoList、MemoryCapture、MiniProgramGuide、PacketCounter、SignalGraph、SleepTimer、SpectrumAnalyzer、TSInfo、TunerPanel
- xtne6f 的 TvtPlay、TVCaptionMod2（源码已纳入，界面跟随 TVTest 语言）
- otya128 的 TVTDataBroadcastingWV2（MIT，源码已纳入，界面跟随 TVTest 语言）
- TVCaptionZh（GPL-2.0-or-later，源码已纳入，界面跟随 TVTest 语言）。本插件只显示译文，日文原文仍由字幕插件显示。第一次启用时会询问翻译目标语言：简体中文、繁体中文、英语或韩语。示例 `TVCaptionZh.ini` 不预设该语言，也不包含 API 密钥。

未纳入：

- CasProcessor、TvCas，以及 B25/B1 等 CAS 模块。见下方「CAS 处理」。
- NicoJK：仓库没有明确的再分发许可。

## CAS 处理

本仓库和发行压缩包都不包含 CAS 处理插件。如需使用，请自行获取：

- [CasProcessor](https://github.com/tsukumijima/CasProcessor)
- [TvCas](https://github.com/tsukumijima/TvCas)
- [DTV-Builds](https://github.com/tsukumijima/DTV-Builds)

使用者须自行遵守所在地适用的法律。

## 致谢

- TVTest-Multilang 作者：郭知秋、Grok Bot
- 上游项目：[DBCTRADO/TVTest](https://github.com/DBCTRADO/TVTest)
- TVTest 作者与维护者：デジタル放送総合技術研究開発機構（[DBCTRADO](https://github.com/DBCTRADO)）
- 原始 BonTest 作者：拡張ツール中の人
- BonTest 改造版作者：Meru-co
- 插件作者：TVTest SDK 示例、xtne6f、otya128、TVCaptionZh 作者
- 各第三方库的原作者，见上游说明与 `doc/`

## 解码器、渲染器与许可证

TVTest-Multilang 本身采用 GNU General Public License v2.0 or later。见 [LICENSE](LICENSE) 与 [doc/License.txt](doc/License.txt)。上游版权声明予以保留。

发行压缩包还聚合了相互独立的程序：

- LAV Filters 0.83，GPL-2.0-or-later。许可证见 `Codecs\LAVFilters\COPYING`。源码：https://github.com/Nevcairiel/LAVFilters/tree/0.83
- MPC Video Renderer 0.11.1.2636，GPL-3.0。许可证见 `Codecs\MPCVideoRenderer\LICENSE.txt`。源码：https://github.com/Aleksoid1978/VideoRenderer/tree/0.11.1
- libplacebo 7.387.0，LGPL-2.1-or-later。使用未经修改的 MSYS2 UCRT64 构建，并在运行时加载。许可证与源码说明见 `Codecs\libplacebo\LICENSE.txt` 和 `Codecs\libplacebo\SOURCE.txt`。
- madVR 不在此再分发。请从官方网站获取，并遵守其自身许可证。

版本与 SHA-256 见 `Codecs\VERSIONS.txt`。

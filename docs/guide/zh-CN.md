# TVTest-Multilang 安装与使用

[English](en.md) | [简体中文](zh-CN.md) | [日本語](ja.md)

本文说明如何安装和使用 TVTest-Multilang。内容按本仓库的发行包来写，包括多语言界面、随包提供的解码器和渲染器，以及本仓库收录的插件。

章节安排参考了 tsukumijima 的文章 [TVTest 0.10.0 最新版本的安装与使用](https://blog.tsukumijima.net/article/tvtest-usage/)。正文、步骤和截图都按 TVTest-Multilang 重新撰写，没有沿用该文的表述或图片。

## 目录

1. [这是什么](#这是什么)
2. [和上游、DTV-Builds 的差别](#和上游dtv-builds-的差别)
3. [下载并核对 SHA-256](#下载并核对-sha-256)
4. [解压到哪里](#解压到哪里)
5. [注册解码器和渲染器](#注册解码器和渲染器)
6. [可选：madVR](#可选madvr)
7. [BonDriver](#bondriver)
8. [读卡器](#读卡器)
9. [CAS 处理插件](#cas-处理插件)
10. [第一次启动和初始设置](#第一次启动和初始设置)
11. [频道扫描](#频道扫描)
12. [设置对话框](#设置对话框)
13. [插件](#插件)
14. [更新时保留设置](#更新时保留设置)
15. [常见问题](#常见问题)
16. [如何提交问题](#如何提交问题)

## 这是什么

TVTest-Multilang 是 [DBCTRADO/TVTest](https://github.com/DBCTRADO/TVTest) 0.10.0 的独立开源分支。它保留上游的收看、节目指南、录像、截图和插件能力，并加上日语、简体中文、英语三套界面。

本分支基于上游提交 `53a17ddecc545a26cf26cf63afe4e0a65d968c6a`。TVTest 的作者是 DBCTRADO。本仓库不是上游官方发行版，也不是 DTV-Builds 的再发布。

发行包面向 Windows x64。日语界面留在 `TVTest.exe` 里。简体中文和英语分别由 `TVTest_zh-CN.dll`、`TVTest_en.dll` 提供。缺少语言包或某条译文时，界面回到日语。

![首次启动时的语言选择](images/first-launch-chooser.png)

## 和上游、DTV-Builds 的差别

和未经修改的上游 TVTest 相比，本分支主要多了这些内容：

- 界面可以在日语、简体中文、英语之间切换。
- 还没有保存过语言时，第一次启动会先显示语言选择。
- 之后只能在设置对话框的「常规」页更改语言。右键菜单和菜单栏里没有语言菜单。
- 收录 TVCaptionZh。它只显示译文，日文原文仍由字幕插件显示。
- 源码里不再保留汇编文件、MASM/NASM 步骤或内联 `__asm`。相关计算改成可移植的 C++ 或编译器内建函数。
- 发行包由 MSVC 的 x64 Release 构建，GitHub Actions 使用同一套工程。

和 [DTV-Builds](https://github.com/tsukumijima/DTV-Builds) 相比：

- 本仓库发布的是 TVTest-Multilang 自己的构建，不是 DTV-Builds 的压缩包。
- 本包附带 LAV Filters 0.83 和 MPC Video Renderer 0.11.1.2636，并用 `install_codecs.cmd` 注册。
- 本包不附带 madVR，也不附带任何 CAS 处理插件、BonDriver 或调谐器驱动。
- NicoJK 没有明确的再分发许可，因此不在本仓库和发行包里。

## 下载并核对 SHA-256

从 [Releases](https://github.com/kakui2002/TVTest-Multilang/releases) 下载 `TVTest-Multilang-x64.zip`。当前 `v0.10.0-ml.2` 的发布说明里写着该压缩包的 SHA-256。下载后先核对，再解压。

在 PowerShell 中：

```powershell
Get-FileHash .\TVTest-Multilang-x64.zip -Algorithm SHA256
```

把输出的哈希和发布说明中的值逐字比较。不一致时不要使用这个文件，重新下载一次。发布说明里的哈希会随每次替换发行包而变化，以你下载的那个版本的说明为准。

`v0.10.0-ml.2` 在撰写本文时的哈希是：

```text
7f0c067f764fc767e8d1fbd1247f700586dce979fb6804f2b7db5cc1ebc33225
```

如果发布页上的值已经更新，以发布页为准。

<!-- TODO: 需要用户补充下载页和哈希核对的截图。 -->

## 解压到哪里

把压缩包解压到当前用户可以写入的文件夹。不要放到 `C:\Program Files` 或 `C:\Program Files (x86)`。这些位置的权限会让 TVTest 无法在程序旁边写入 `TVTest.ini` 和插件配置。

一个清楚的位置是 `C:\DTV\TVTest`。解压后，这个文件夹里应能看到：

- `TVTest.exe`
- `TVTest_Image.dll`
- `TVTest_zh-CN.dll`
- `TVTest_en.dll`
- `Plugins\`
- `Codecs\`
- `install_codecs.cmd` 和 `uninstall_codecs.cmd`

TVTest 会把设置写在 `TVTest.exe` 旁边。整个文件夹可以一起移动，但移动后需要重新运行编解码器注册脚本，因为注册记录的是当时的完整路径。

<!-- TODO: 需要用户补充解压后的文件夹截图。 -->

## 注册解码器和渲染器

第一次播放前，以管理员身份运行解压目录里的 `install_codecs.cmd`，并同意用户账户控制提示。脚本会调用 `Codecs\install_codecs.ps1`，用 `regsvr32` 注册本包中的 x64 组件：

- LAV Video Decoder
- LAV Audio Decoder
- LAV Splitter
- MPC Video Renderer

如果 Windows 已经把同名过滤器指向这个文件夹以外的副本，脚本会保留原来的注册，不会改掉系统里已有的安装。`uninstall_codecs.cmd` 只卸载指向本软件包的注册。这些脚本不改安全启动，也不改驱动签名。

注册完成前，TVTest 会改用其他可用解码器，渲染器回到 EVR。

本包的默认播放选择写在 `Codecs\presets\TVTest.mpcvr.ini`：MPEG-2、H.264、HEVC 使用 LAV Video Decoder，音频使用 LAV Audio Decoder，渲染器使用 MPC Video Renderer。第一次启动前，可以把该文件复制为程序目录下的 `TVTest.ini`。已经有 `TVTest.ini` 时，只合并其中的 `[Settings]` 项，不要整文件覆盖。

使用 LAV Audio Decoder 时，TVTest 内置的双单声道和 S/PDIF 选项只在改回内置音频解码器后生效。

版本、许可证和源码地址见 `Codecs\VERSIONS.txt`。

<!-- TODO: 需要用户补充 install_codecs.cmd 的管理员提示和成功结果截图。 -->

## 可选：madVR

madVR 不在本包内。它的许可不允许在此再分发，也不允许制作会下载或把 madVR 放到电脑上的工具。

`Codecs\download_madvr.cmd` 会先征求同意，然后打开官方网站。请自行下载、安装并注册 madVR。完成后，TVTest 的渲染器列表才会出现 madVR。`Codecs\presets\TVTest.madvr.ini` 用来选择 madVR。没有安装 madVR 时，继续使用 MPC Video Renderer 即可。

## BonDriver

TVTest 通过 BonDriver 接收调谐器或其他来源的传输流。本仓库和发行包都不附带 BonDriver，也不附带调谐器驱动。

建议在程序目录下新建 `BonDriver` 文件夹，把要用的 BonDriver 放进去，避免和 `TVTest.exe` 混在一起。然后打开设置的「常规」页，把 BonDriver 搜索文件夹设为这个 `BonDriver` 目录，并重新启动 TVTest。

按来源准备对应的文件，名称以你实际拿到的驱动为准：

- 地面数字：调谐器官方驱动，或该型号文档指定的 BonDriver。
- BS/CS：同一调谐器的卫星用 BonDriver。有的型号地面和卫星是两个文件。
- 部分 PLEX、Digibest 调谐器可以使用 [px4_drv](https://github.com/nns779/px4_drv) 提供的 WinUSB 驱动和配套 BonDriver。是否适用以该项目的说明为准。本仓库不收录这些驱动。
- 播放本机录像时，TvtPlay 需要能打开文件的 BonDriver，常见的是 `BonDriver_Pipe.dll`。它来自 TvtPlay 的源码，当前发行包只放入了 `TvtPlay.tvtp`。需要播放录像时，请自行构建或取得与 x64 TVTest 匹配的 `BonDriver_Pipe.dll`，放到 BonDriver 搜索目录。

驱动位数必须和 TVTest 一致。本发行包是 64 位，因此 BonDriver 也必须是 64 位。

<!-- TODO: 需要用户补充 BonDriver 文件夹和常规页搜索路径的截图。 -->

## 读卡器

收看加密频道前，Windows 需要能看到读卡器。本指南只说明读卡器是否被系统识别，不说明如何处理加密节目。

使用外接 USB 读卡器时：

1. 把读卡器接到电脑。
2. 打开设备管理器，确认读卡器出现在智能卡读卡器一类设备中，并且没有感叹号。
3. 使用外接读卡器时，不要把替换用的 `WinSCard.dll` 或 `WinSCard.ini` 放到 `TVTest.exe` 旁边。Windows 自带的智能卡接口会处理系统已经识别的读卡器。

部分调谐器带有内置读卡器。Windows 不一定把它当成普通 USB 读卡器。这类设备有时会随驱动提供一份专用的 `WinSCard.dll` 和 `WinSCard.ini`，放到程序目录后，由这份库去访问内置读卡器。是否需要这些文件，以该调谐器或驱动项目自己的说明为准。

如果已经放入专用 `WinSCard.dll`，TVTest 通常只会看到这份库所指向的读卡器。改用外接读卡器时，先移走程序目录里的 `WinSCard.dll` 和 `WinSCard.ini`，再检查设备管理器。

使用 px4_drv 的 WinUSB 驱动时，内置读卡器通常不可用。这时需要单独的外接读卡器。

<!-- TODO: 需要用户补充设备管理器中读卡器条目的截图。截图里不要出现卡片号码。 -->

## CAS 处理插件

本仓库和发行包都不包含 CAS 处理代码或二进制文件，包括 CasProcessor、TvCas，以及 B25/B1 一类模块。没有另行取得的 CAS 处理插件时，不能直接收看加密的广播电视。

如需使用，请自行从这些项目获取，并阅读它们自己的文档：

- [CasProcessor](https://github.com/tsukumijima/CasProcessor)
- [TvCas](https://github.com/tsukumijima/TvCas)
- [DTV-Builds](https://github.com/tsukumijima/DTV-Builds)

使用者须自行遵守所在地适用的法律。本指南不提供解扰步骤。

## 第一次启动和初始设置

启动 `TVTest.exe`。如果还没有保存语言，先选择日本語、简体中文或 English。默认选项跟随 Windows 界面语言。

随后会出现初始设置。按本包的默认播放方式，建议：

- BonDriver：如果已经把驱动放进搜索目录，选择对应的 BonDriver；还没准备好时可以先留空，稍后再选。
- MPEG-2、H.264、H.265 解码器：`LAV Video Decoder`。列表里没有它，说明编解码器还没注册成功。
- 音频：之后可在「音频」页确认是 `LAV Audio Decoder`。
- 渲染器：`MPC Video Renderer`。
- 录像保存文件夹：选一个有足够空间、当前用户可写的目录。

这些项目以后都能在设置对话框里改。确认后进入主窗口。

![主窗口，尚未收到信号时](images/main-window-zh-CN.png)

上图是还没有调谐器和信号时的主窗口。底部状态栏会显示频道、音量和错误计数。

也可以用命令行指定语言，它优先于已保存的设置：

```text
TVTest.exe /uilang zh-CN
TVTest.exe /uilang en
TVTest.exe /uilang ja
TVTest.exe /uilang auto
```

<!-- TODO: 需要用户补充初始设置对话框的截图。 -->

## 频道扫描

选好 BonDriver 并且能收到信号后，打开设置的「频道扫描」页，选择要扫描的调谐空间，开始扫描。扫描会读取各频道的名称和服务，完成后频道列表才能按台名切换。

扫描期间不要切换 BonDriver，也不要拔掉调谐器。信号弱时，部分频道可能扫不到。先看状态栏的信号和错误计数，再重新扫描。

地面波和 BS/CS 如果使用不同的 BonDriver，需要分别扫描。

<!-- TODO: 需要用户补充频道扫描页的截图。 -->

## 设置对话框

在主窗口右键，打开设置。左侧是页面列表。下面按页说明和本发行包有关的项目。没有提到的选项可以先保持默认。

![设置对话框的常规页](images/general-zh-CN.png)

### 常规

这里有防止多个实例、默认 BonDriver、BonDriver 搜索文件夹，以及界面语言。语言列表在页面底部。更改语言后，如果显示语言会变，按提示重新启动。

命令行 `/uilang` 已经指定语言时，这一项会显示为灰色。

### 显示

显示页控制窗口外观、是否显示状态栏和侧边栏，以及全屏时的行为。先保持默认，确认画面正常后再按喜好调整。

### 视频

选择渲染器，以及 MPEG-2、H.264、H.265 解码器。本包注册成功后，解码器选 LAV Video Decoder，渲染器选 MPC Video Renderer。只有在你已经自行安装并注册 madVR 之后，列表里才会出现 madVR。

硬件解码由 LAV Video Decoder 在该次 TVTest 会话中使用 D3D11。若某台电脑的显卡驱动导致花屏，可在 LAV 自己的设置里关闭硬件解码，或暂时改用其他解码器。

<!-- TODO: 需要用户补充视频页的截图。 -->

### 音频

默认音频解码器是 LAV Audio Decoder。TVTest 内置的双单声道、S/PDIF 和部分音频处理，只在使用内置音频解码器时有效。需要这些内置选项时，把音频解码器改回内置解码器。

<!-- TODO: 需要用户补充音频页的截图。 -->

### OSD

OSD 是换台或调节音量时叠在画面上的文字。可以开关显示，并调整显示时间和位置。

### 通知栏、状态栏、侧边栏

通知栏是窗口上方的提示条。状态栏是窗口底部那一行，可选择显示音量、信号、错误计数等项目。侧边栏是指针移到窗口边缘时出现的按钮条，可选择其中的按钮。

### 菜单

右键菜单的项目可以增减和排序。常用的设置、频道、插件入口建议保留。

### 面板

面板是停靠在窗口一侧的信息区，可显示节目信息、插件面板等。按需要打开。

### 主题与配色

本包在 `Themes\` 中附带多套主题。可以先选一套主题，再单独改颜色。改乱之后可以重新选择主题恢复。

### 操作

这里设置鼠标按键和滚轮的动作，例如滚轮调节音量、双击全屏。

### 快捷键

可以为换台、音量、全屏、录像，以及各插件命令指定按键。插件命令要在对应插件启用后才会出现在列表里。

### 遥控器

如果调谐器或接收器能把遥控按键交给 Windows，可以在这里分配。px4_drv 一类非官方驱动通常不提供原厂遥控器。没有遥控器时可以跳过。

### BonDriver 设置

按每个 BonDriver 分别保存选项。一般保持驱动自己的默认值。

### 播放、录制、截图

播放页是收看时的行为。录制页设置保存文件夹、文件名和是否写入字幕等附加数据。TVTest 可以在收看时录像，但不负责按节目指南自动开始预约录像。截图页设置保存位置和格式。PNG 适合保留画质，JPEG 文件更小。

### 频道扫描

见上一节。扫描结果会写入程序目录中的频道设置文件。

### EPG / 节目信息、EPG 节目表

这两页控制节目信息的获取和节目表的显示。节目表需要先完成频道扫描，并且当前 BonDriver 能收到节目信息。

### 插件

列出 `Plugins` 目录中的插件。可以启用、禁用，并打开插件自己的设置。

### TS 处理器

这里选择用于处理传输流的插件。本包没有附带 CAS 处理插件。列表为空是正常的。取得插件后，把它放到 `Plugins`，再回到这一页选择。具体放置方式以该插件自己的文档为准。

### 日志

日志页显示 TVTest 的运行记录。排查无法打开 BonDriver、解码器或插件时，先看这里。

### 字幕与台标

日文字幕由 TVCaptionMod2 一类字幕插件显示。TVCaptionZh 只叠加译文。台标由 TVTest 在收看过程中收集，保存在程序目录的台标数据里。设置里的「插件」页可以打开这些插件；台标相关选项在对应的插件或面板中。

<!-- TODO: 需要用户补充 OSD、状态栏、主题页的截图。 -->

## 插件

发行包的 `Plugins` 目录包含从源码构建的插件。插件说明和对话框跟随 TVTest 的界面语言。

### TvtPlay

TvtPlay 用来播放录像文件，并提供播放控制。启用后，用它打开 TS 文件。播放文件需要 `BonDriver_Pipe.dll` 一类文件 BonDriver，见上文 BonDriver 一节。实时收看和播放录像的操作方式不同，必要时可以分开使用。

### TVCaptionMod2

TVCaptionMod2 显示广播中的日文字幕。需要字幕时保持启用。它的设置窗口跟随 TVTest 语言。

### TVCaptionZh

TVCaptionZh 是翻译插件，只显示译文。日文原文继续由 TVCaptionMod2 显示。

第一次启用且 `Plugins\TVCaptionZh.ini` 里还没有目标语言时，会先询问翻译语言。可选简体中文、繁体中文、英语、韩语。取消则这次不翻译，下次启用时再问。示例配置不预设目标语言。

![首次启用时选择翻译语言](images/tvcaptionzh-chooser-zh-CN.png)

设置窗口也跟随 TVTest 语言。翻译页可以选择目标语言，右侧预览该语言的样例。

![TVCaptionZh 设置窗口](images/tvcaptionzh-settings-zh-CN.png)

没有填写密钥时，插件会依次尝试免密钥线路。这些线路不是官方接口，可能限流或失效。需要更稳定的结果时，再在设置里填写自己的 API 密钥。不要把密钥写进准备分享的配置文件，也不要提交到仓库。

### TVTDataBroadcastingWV2

这是数据广播插件。启用后，可以用插件提供的操作显示数据广播。它自己的字幕显示和 TVCaptionMod2 同时打开时，字幕可能重叠。只看日文字幕时，保留 TVCaptionMod2，并关闭数据广播插件的字幕显示。

数据广播的网络通信默认关闭。打开后，部分节目可能发送收视相关数据。除非你明确需要这项功能，否则保持关闭。

### NicoJK

NicoJK 不包含在本仓库和发行包中，因为其仓库没有明确的再分发许可。需要时请自行确认许可并从其发布页获取。没有它也可以正常收看。

### 其他插件

包内还有上游 SDK 示例插件，例如 AutoSnapShot、LogoList、SignalGraph、TSInfo、SleepTimer。它们不是收看所必需的，可在插件列表里按需启用。

## 更新时保留设置

更新前先退出 TVTest，并备份整个程序文件夹。然后解压新版本。

不要直接覆盖这些由你自己积累的文件：

- `TVTest.ini`
- `TVTest.tuner.ini`，以及扫描得到的频道设置
- 台标数据，例如 `LogoData` 目录和 `LogoData.ini`
- `Plugins\TVCaptionZh.ini`
- `Plugins\TVCaptionMod2.ini`
- 其他你改过的 `Plugins\*.ini`
- 你自己放入的 BonDriver、读卡器库和 CAS 插件

可以替换的是程序本身：`TVTest.exe`、`TVTest_Image.dll`、两个语言包 DLL、`Plugins` 里的 `.tvtp`，以及 `Codecs` 目录。替换 `Codecs` 后，重新运行 `install_codecs.cmd`。

如果新版本附带了更新的示例配置，先比较再决定是否合并，不要用示例文件覆盖已经在用的 ini。

## 常见问题

**启动后立刻退出，或提示缺少 DLL。**  
确认解压完整，并且 `TVTest_zh-CN.dll`、`TVTest_en.dll`、`TVTest_Image.dll` 与 `TVTest.exe` 在同一目录。本包是 64 位程序。

**界面仍是日语。**  
确认对应的语言包 DLL 存在。也可以用 `/uilang zh-CN` 启动。设置里的语言项若是灰色，说明命令行已经指定了语言。

**初始设置里找不到 LAV Video Decoder 或 MPC Video Renderer。**  
重新以管理员身份运行 `install_codecs.cmd`。若系统里已有另一份同名过滤器，脚本会保留那一份；这时在视频页选择实际可用的解码器和渲染器。

**有画面但没有声音，或双单声道选项无效。**  
先确认音频解码器。使用 LAV Audio Decoder 时，内置的双单声道和 S/PDIF 选项不会生效。

**频道列表是空的。**  
确认 BonDriver 搜索目录、驱动位数，以及调谐器驱动已经安装。然后做频道扫描。

**状态栏错误计数持续增加。**  
先检查天线、信号电平和 BonDriver 是否匹配。计数里的加密相关项目在未使用 CAS 处理插件时会增加，这不表示解码器安装失败。

**加密频道无法显示。**  
本包不含 CAS 处理插件。读卡器被系统识别之后，仍需自行取得 CAS 处理插件，并遵守当地法律。

**TVCaptionZh 启用后没有译文。**  
确认已经选择目标语言，TVCaptionMod2 正在显示日文字幕，并且网络可以访问所选用的翻译线路。取消首次语言选择后，插件会保持空闲。

**杀毒软件拦截了刚下载的程序。**  
自行构建的程序有时会被误报。可以核对本页的 SHA-256，并只从本仓库的 Releases 下载。

## 如何提交问题

本分支自己的问题，请使用仓库的 issue 表单：

- [缺陷报告](https://github.com/kakui2002/TVTest-Multilang/issues/new?template=bug_report.yml)
- [功能请求](https://github.com/kakui2002/TVTest-Multilang/issues/new?template=feature_request.yml)
- [翻译问题](https://github.com/kakui2002/TVTest-Multilang/issues/new?template=translation.yml)

请写明版本、Windows 版本、界面语言、使用的 BonDriver 和渲染器，以及日志页里的相关记录。不要附上 API 密钥、卡片信息或私人录像。

只在未经修改的上游 TVTest 中也会出现的问题，请到 [DBCTRADO/TVTest](https://github.com/DBCTRADO/TVTest/issues) 报告。CAS 插件、BonDriver 和调谐器驱动的问题，请到各自的项目报告。

## 致谢

安装说明的章节安排受到 [tsukumijima 的 TVTest 使用指南](https://blog.tsukumijima.net/article/tvtest-usage/) 启发。TVTest 本身由 DBCTRADO 开发。LAV Filters、MPC Video Renderer 和各插件的权利属于它们各自的作者。

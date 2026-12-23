# TVTest-Multilang

[English](README.md) | [简体中文](README.zh-CN.md) | [日本語](README.ja.md)

TVTest-Multilang 是 [DBCTRADO/TVTest](https://github.com/DBCTRADO/TVTest) 0.10.0 的多语言分支。TVTest 是在 Windows 上研究数字广播 MPEG-2 TS 播放实现的程序。本分支保留上游播放器，并提供日语、简体中文和英语界面。

本程序未实现 CAS 处理，因此不能单独观看一般的加密电视广播。

## 功能

- TVTest 本体提供日语、简体中文和英语界面
- 日语资源内置于 `TVTest.exe`，并作为回退语言
- 语言包资源 DLL：`TVTest_zh-CN.dll` 与 `TVTest_en.dll`
- 首次启动时可选择界面语言
- 仅在设置对话框的「常规」页切换界面语言
- 附带示例插件提供日语、简体中文和英语界面
- 保留上游 TVTest 的播放、节目表、录制、截图和插件能力

若缺少语言包 DLL，或某条字符串尚未翻译，界面会回退到内置日语文本。

## 运行与构建要求

- Windows 7 / 8.1 / 10 / 11
- 实际收看需要与调谐器匹配的 BonDriver，以及视频解码器（MPEG-2 / H.264 / H.265）
- 从源码构建需要：
  - Visual Studio 2019 Update 10 或更高版本（C++20），或 Visual Studio 2022 / 2026
  - Windows 11 SDK
  - 支持子模块的 Git

所需第三方库已包含在本仓库或 [LibISDB](https://github.com/DBCTRADO/LibISDB) 子模块中。

## 构建

请连同子模块一起克隆：

```bat
git clone --recursive https://github.com/kakui2002/TVTest-Multilang.git
cd TVTest-Multilang
```

若克隆时未包含子模块：

```bat
git submodule update --init --recursive
```

先构建 LibISDB，配置和平台需与 TVTest 一致：

```bat
msbuild src\LibISDB\Projects\LibISDB.sln /p:Configuration=Release /p:Platform=x64 /m
```

再构建 TVTest 解决方案。构建整个解决方案会同时生成 `TVTest_Image.dll`、语言包 DLL 工程，以及 `src\TVTest.sln` 中的其他项目：

```bat
msbuild src\TVTest.sln /p:Configuration=Release /p:Platform=x64 /m
```

可选：构建示例插件：

```bat
msbuild sdk\Samples\Samples.sln /p:Configuration=Release_static /p:Platform=x64 /m
```

Help 工程（`TVTest.chm`）需要 HTML Help Workshop，或 Visual Studio 的 MFC 组件。

x64 Release 的典型输出：

- `src\x64\Release\TVTest.exe`
- `src\x64\Release\TVTest_Image.dll`
- `src\x64\Release\TVTest_zh-CN.dll`
- `src\x64\Release\TVTest_en.dll`

GitHub Actions 会在 `windows-latest` 上按相同的 x64 Release 配置构建，并上传工作流产物。

## 安装

1. 从 [Releases](https://github.com/kakui2002/TVTest-Multilang/releases) 下载发布 zip，或复制本地构建产物。
2. 将文件放到可写目录，避免放在 `Program Files`。
3. 请把下列文件放在一起：
   - `TVTest.exe`
   - `TVTest_Image.dll`
   - `TVTest_zh-CN.dll` 与 `TVTest_en.dll`（中文和英语界面需要）
   - `TVTest.style.ini`、`TVTest.search.ini`、`TVTest.tuner.ini`、`TVTest_Logo.bmp`
   - `Plugins\` 中的 `*.tvtp`
   - `Themes\` 中的 `*.httheme`
4. 将匹配的 BonDriver 复制到 `TVTest.exe` 所在目录。
5. 启动 `TVTest.exe`。首次运行时选择日语、简体中文或英语。
6. 之后如需更改语言，打开设置，在「常规」页切换。

至少需要 `TVTest.exe` 和 `TVTest_Image.dll` 才能启动。没有语言包 DLL 时，界面保持日语。

播放、节目表和录制说明见上游手册 [doc/TVTest.txt](doc/TVTest.txt)。

## 语言与翻译

- 首次启动：语言选择
- 之后：设置 → 常规
- 缺少语言包或某条译文：回退到日语

添加或修正翻译请参阅 [CONTRIBUTING.zh-CN.md](CONTRIBUTING.zh-CN.md)。

## 致谢

- 上游项目：[DBCTRADO/TVTest](https://github.com/DBCTRADO/TVTest)
- TVTest 作者与维护者：デジタル放送総合技術研究開発機構（[DBCTRADO](https://github.com/DBCTRADO)）
- 原始 BonTest 作者：拡張ツール中の人
- BonTest 改造版作者：Meru-co
- LibISDB 及相关库：见上游 README 与 [doc/TVTest.txt](doc/TVTest.txt)

本仓库是非官方多语言分支。分支特有问题请在本仓库反馈；上游 TVTest 问题请提交到 [DBCTRADO/TVTest](https://github.com/DBCTRADO/TVTest)。

## 许可证

TVTest-Multilang 采用与上游 TVTest 相同的 GNU General Public License v2.0 or later（GPL-2.0-or-later）。

详见 [LICENSE](LICENSE) 与 [doc/License.txt](doc/License.txt)。

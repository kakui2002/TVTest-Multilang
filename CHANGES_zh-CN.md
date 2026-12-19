# TVTest 简体中文版变更说明

本次修改基于上游 TVTest `develop`（`53a17dde`，2026-12-05）及其子模块：

- `src/LibISDB`：`0d8a8ff54c9b3723eec89fe3d9a014ef7eff7b07`
- `src/LibISDB/Thirdparty/fdk-aac`：`c41c3c7516ea8d0d78a53b96b30bed3a29745cc6`

许可文件保持上游原文，见 `doc/License.txt`。

## 如何构建和选择界面语言

与上游相同：先构建 `src/LibISDB/Projects/LibISDB.sln`，再构建 `src/TVTest.sln`。推荐配置为 `Release|x64`。

同一次构建会同时写入日文资源和简体中文资源，不需要单独的中文工程。默认界面语言是简体中文。对话框字体为 Microsoft YaHei UI 9pt；若系统没有该字体，界面字体回退到 Microsoft YaHei。

选择语言：

- 设置对话框的「常规」页可以选择「简体中文」「日本語」或「自动 (跟随系统)」
- 命令行：`TVTest.exe /uilang zh-CN`、`/uilang ja` 或 `/uilang auto`
- INI 的 `[Settings]` 节：`UILanguage=zh-CN`、`UILanguage=ja` 或 `UILanguage=auto`
- `auto` 在系统 UI 语言为中文时使用简体中文，否则使用日文
- 命令行优先于 INI 和设置对话框。本次启动若带有有效的 `/uilang`，常规页的语言选项会禁用，并显示「※已由命令行指定」

在常规页更改语言并确定后，新的选择会立即写入 INI 的 `UILanguage`。菜单、对话框和已缓存的界面文字不能在运行中干净地全部重载，因此显示语言要到重新启动后才切换。若新选择解析出的显示语言与当前不同，程序会用新语言询问是否立即重新启动。选择「是」时，会先按正常关闭流程确认并退出，再以原来的命令行参数重新启动，并去掉 `/uilang` 及其参数，使刚保存的 INI 设置生效。选择「否」时，当前窗口继续使用原来的显示语言，下次启动再使用新设置。若解析后的显示语言没有变化，则只保存设置，不提示重新启动。

语言选择只放在设置对话框的常规页，没有加入右键菜单或菜单栏。

INI 节名、命令 ID、注册表键、文件名，以及与广播数据比较的字符串仍保持原文。

重新生成中文资源和运行时对照表：

```text
python tools/l10n/generate_zh_cn.py
```

用语与已确认的译文一致，例如节目表、频道、频道扫描、录制、设置、字幕、调谐器、解码器、数据包、静音、缩放。

## 缺陷修复

- `src/ProgramSearch.cpp`：节目搜索关键字写入固定缓冲区前限制长度，并截断从设置读入的超长关键字，避免缓冲区溢出。
- `src/Capture.cpp`：复制截图到剪贴板时检查两次 `GlobalLock`，失败时释放内存并返回。
- `src/Image.cpp`：`CalcDIBBitsSize` 拒绝非正宽度、零位深和乘法溢出。
- `src/Plugin.cpp`：插件事件信息的视频、音频、内容、事件组和事件列表长度限制在 `BYTE` 可表示的 255 以内；截图消息在 DIB 大小为 0 时返回空指针。
- `src/ChannelScan.cpp`：频道扫描等待时间和重试次数限制在界面允许的范围内；BonDriver 或分析过滤器不存在时不再解引用空指针。
- `src/AppMain.cpp`：`GetModuleFileName` 失败或路径被截断时不再使用不完整的模块路径。
- `src/EpgDataLoader.cpp`、`src/EpgDataStore.cpp`：EPG 文件读取在中止事件已触发时提前返回；退出时等待加载线程的时限由 10 秒延长到 30 秒，再执行最后的强制结束。

### 已看到但未改动的问题

- `SetDlgItemInt64` 的有符号和无符号分支写反了，但当前没有调用者。
- `CAppTerminator` 仍可能在超时后调用 `TerminateThread`。这是退出卡住时的最后手段。
- INI 互斥等待超时后仍继续执行。原作者注释掉了失败返回，改动会改变现有保存行为。
- 插件 API 的列表长度字段是 `BYTE`，不能在不破坏 ABI 的情况下加宽。
- 节目表存在多次复制。这是现有绘制流程，未改以免影响显示结果。
- EPG 加载线程在加载等待后仍可能被强制结束。正常路径会先设置中止事件并等待线程自行退出。

## 简体中文界面

- `src/TVTest.zh-CN.rc` 由 `src/TVTest.rc` 生成，语言为简体中文，并在 `TVTest.rc` 末尾引入。
- 代码中的日文界面字符串通过 `TR()` 在运行时按日文原文查找中文。对照表在 `src/LocalizationTable.cpp`。
- 内嵌空字符的文件过滤器使用 `TranslateMultiString`，避免 `wcslen` 在第一个空字符处截断。
- 静态表保留日文原文，在使用处再翻译，避免静态初始化早于语言设置。
- 收藏夹提供者名称、默认收藏夹名等会写入 INI 或用于比较的字符串保持日文，只在显示时翻译。
- 帮助文件仍为上游日文。日志中的调试输出、ARIB 字符表、节目名中的 `[新]`/`[再]`、地面波调谐空间判断用的「地」、节目信息 OSD 对广播文本「内容」「概要」的判断，以及禁则字符表，均未翻译。

## 性能

- 渲染器、视频解码器、音频设备、音频渲染器、媒体流类型和时钟设置都未变化时，跳过 DirectShow 图的拆除和重建。同一视频格式内换台时，预期能减少最明显的等待。菜单中的“重建视图”仍会强制重建。AAC 解码器变更仍通过现有接口立即生效。
- 连续换台时，任务栏跳转列表改为 500 毫秒后更新一次，减少重复的 COM 写入。关闭窗口前会把尚未执行的更新做完。
- 再次选中同一服务且节目列表已有内容时，不再先清空列表。
- 启动时恢复已启用插件改为按文件名查找，减少重复扫描。

这些改动没有在 Windows 上测量耗时。实际收益取决于解码器、渲染器和 BonDriver。

## 验证情况

当前环境是 Linux，没有 Visual Studio 和 MSVC，因此没有生成 `TVTest.exe`。

已完成的检查：

- 运行时对照表 1149 条，键唯一，并按 `wcscmp` 顺序排列；日文和中文的格式说明符一致。
- 用 MinGW `windres` 编译了 `src/TVTest.rc`，生成的资源同时包含日文和简体中文文本，以及 Meiryo UI 与 Microsoft YaHei UI。常规页的「言語(&G):」和「语言(&G):」都在资源中。
- `src/LocalizationTable.cpp` 通过了 MinGW 的语法检查。其余改动的源文件依赖 MSVC、DirectShow BaseClasses 和 Windows SDK，未能在此环境完成编译。

仍需在 Windows 上用 Visual Studio 做一次 `Release|x64` 构建，并实际确认中文界面、`/uilang ja`、常规页语言切换、重新启动提示、换台和设置变更后的播放重建。

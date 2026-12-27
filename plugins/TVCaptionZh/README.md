# TVCaptionZh

TVCaptionZh 是 TVTest 的 64 位翻译插件。日文字幕仍由 TVCaptionMod2 等字幕插件显示，本插件只在整句日文旁边画出译文，避开全部行。译文可以是简体中文、繁体中文、英语或韩语。译文是白字，背后是半透明深色框。很长的译文最多折成两行。旧配置里的 `DisplayMode=both` 或 `japanese` 也按只显示译文处理。

默认不用注册、不用填写密钥。插件按顺序尝试可用的翻译线路；某一条超时、报错、被限流，或返回空结果、乱码时，会自动换下一条，并让失败的线路冷却一段时间后再试。

免密钥线路都是非官方接口，随时可能改地址、限流或停用。需要更稳定的结果时，再填写官方接口的密钥。

## 安装

适用于 Windows 11 x64、TVTest 0.10.0 64 位。把下面两个文件放到 TVTest 的 `Plugins` 目录，和现有的 `TVCaptionMod2.tvtp` 放在一起：

- `TVCaptionZh.tvtp`
- 如需预先改配置，可同时放入 `TVCaptionZh.ini`。不放也可以，插件第一次启用时会自动生成。

然后：

1. 启动 TVTest。可执行文件可以改名，例如 `TVTest_CN.exe` 或 `TVTest_CN2.exe`。
2. 打开插件列表，确认 `TVCaptionMod2` 仍处于启用状态。
3. 启用 `TVCaptionZh`。
4. 若 `TVCaptionZh.ini` 还没有保存翻译目标语言，会先出现语言选择框。可选简体中文、繁体中文、英语或韩语。取消则本次不翻译，下次启用时再问。
5. 收看带字幕的节目。白字译文出现在当前这句日文的旁边，顶部出现状态，例如 `译:edge`。

TVCaptionMod2 使用 `Method=3`、`EnOsdCompositor=1` 时，本插件会把译文画进同一个字幕合成器。合成器没有真正工作时，改用跟随视频区域的分层窗口。窗口、最大化和全屏都会重新查找当前的视频窗口。全屏时 TVTest 会另开一个全屏窗口，译文和状态行都画在这个窗口的视频区域上。同一时刻只使用合成器和分层窗口其中一条路径。切换窗口、全屏、大小或绘制路径时，会删掉上一条路径留下的字幕和状态，字幕超时也会清掉当前这条路径上的译文。TVTest 不在最前面时，字幕不会盖住其他程序。

本插件不会替换 TVCaptionMod2，也不会改它的文件。

在 TVTest 的插件列表里选中 `TVCaptionZh`，点设置按钮，会打开设置窗口。窗口语言跟随 TVTest 的界面语言，支持日语、简体中文和英语。插件命令「设置」也可以打开同一个窗口，可把它放到插件菜单或快捷键上。窗口里用复选框、下拉框、数字框、滑块、字体选择和颜色选择修改配置。翻译页可以选择目标语言，右侧预览会显示该语言的样例。密钥显示为密码框。确定或应用后写入 `Plugins\TVCaptionZh.ini`，并立即生效，不必重新启动 TVTest，也不必关闭再启用插件。取消则不保存。恢复默认只把窗口里的值改回默认，仍需再按确定或应用。

设置窗口按一般、翻译、显示、详细分页。诊断日志 `DebugLog` 在详细页。配置文件仍是 UTF-8，第一行保持注释，不以 BOM 开头。窗口没有列出的键和原有注释会保留。密钥框留空时，插件仍可读取对应的环境变量；窗口显示的是配置文件里的值，避免把环境变量里的密钥写进文件。交付的示例配置不预设 `TargetLanguage`，也不包含 API 密钥。

可执行文件改名为 `TVTest_CN.exe` 或 `TVTest_CN2.exe`、进入全屏，以及和 TVCaptionMod2 一起使用时，设置窗口都可以打开。

## 零密钥时怎么工作

`Backend=auto` 且没有填写任何密钥时，顺序是：

1. `edge`：Microsoft Edge 翻译接口
2. `googleweb`：Google 翻译网页接口；这一条失败时，会再试一次 Chrome 词典使用的 Google 接口
3. `deeplweb`：DeepL 网页匿名接口，放在最后，因为更容易遇到 429

只要其中一条返回了可用的译文，就显示这一条的结果。同一句字幕会按目标语言写入缓存，重复出现时不再请求网络。

填写了密钥之后，已配置的官方接口排在免密钥线路前面。`auto` 的完整顺序是：

`deepl` → `azure` → `googlecloud` → `gemini` → `deepseek` → `openai` → `edge` → `googleweb` → `deeplweb`

没有密钥、或 OpenAI 兼容接口缺少地址和模型名的项目会被跳过。

如果把 `Backend` 改成某一个名字，例如 `Backend=deepl`，就只使用这一条，除非同时填写 `Fallback`。要保持自动切换，请维持 `Backend=auto`。

## 失败时如何切换

下面这些情况会立刻换下一条线路，并让当前线路进入冷却：

- 网络错误或超时
- HTTP 429、408、425、5xx
- HTTP 403。免密钥线路上的 403 按限流或拦截处理
- HTTP 456、402，或响应里明确写着额度用尽
- 密钥无效（401，以及官方接口上的 403）
- 返回空文本、HTML、验证码页，或明显不是译文的内容。例如 DeepL 旧接口返回的“请更新版本”提示会被丢掉

冷却时间：

- 普通失败：`CooldownSec`，默认 60 秒
- 额度用尽或密钥错误：`QuotaCooldownSec`，默认 900 秒
- 如果响应带了 `Retry-After`，并且比上述时间更长，就按响应里的时间冷却

冷却中的线路会被跳过。冷却结束后才会再次尝试。所有线路都在冷却时，这一句字幕暂时不显示中文，状态行保留最近一次失败原因。

为减少限流，Edge 和 Google 网页接口默认至少间隔 900 毫秒，DeepL 网页接口至少间隔 1500 毫秒。只有字幕文本稳定下来之后才会送去翻译，中间闪过的半句不会反复请求。

## 状态行

画面顶部默认显示当前线路和最近一次失败，例如：

```text
译:googleweb  上次失败: edge: HTTP 429
```

同一内容也会写到 TVTest 的日志窗口。不需要这行提示时，在设置窗口里关掉状态行，或把 `ShowStatus=0`。

## 已接入的免密钥线路

这些线路在 2026-12-19 从构建环境实际请求过，日语「今日はいい天気です」能得到简体中文：

| 配置名 | 实际接口 | 结果 |
| --- | --- | --- |
| `edge` | `POST https://edge.microsoft.com/translate/translatetext?from=ja&to=zh-Hans` | 可用，返回「今天天气不错」。旧的 `edge.microsoft.com/translate/auth` 已是 404，因此没有使用令牌流程。 |
| `googleweb` | `POST https://translate.googleapis.com/translate_a/single?client=gtx` | 可用，返回「今天天气很好」。 |
| `googleweb` 的备用请求 | `GET https://clients5.google.com/translate_a/t?client=dict-chrome-ex` | 可用，作为 Google 网页接口失败后的同线路重试。 |
| `deeplweb` | `POST https://oneshot-free.www.deepl.com/v1/translate` | 可用，返回「今天天气很好」。请求量一大就容易 429，所以放在最后。 |

下面这些评估过，但没有接入：

| 候选 | 原因 |
| --- | --- |
| DeepL `www2.deepl.com/jsonrpc` | HTTP 200，但正文是“You're using an older version of DeepL”，不是译文。 |
| Lingva 公共实例 | `lingva.ml` 返回 Cloudflare 验证页；`lingva.lunar.icu` 证书过期；另一个实例返回 404。需要验证码或立刻失败的实例不能用。 |
| SimplyTranslate | 连接超时。 |
| Yandex 公开翻译接口 | HTTP 403，`Session is invalid`。 |
| 有道公开网页接口 | 旧接口返回 `errorCode 50`，`webtranslate` 返回 500，当前请求需要页面签名。 |
| Papago | 网页能打开，但公开翻译地址返回 404，没有不抓取页面令牌就能稳定调用的接口。 |
| MyMemory 匿名接口 | 返回 429，提示当天免费次数已用完。匿名日额度也撑不住连续字幕。 |
| Bing 翻译网页 | 页面能打开，但没有确认到可稳定调用的公开翻译接口。微软线路使用上面的 Edge 接口。 |

非官方接口没有服务承诺。某一天全部免密钥线路都失败时，状态行会留下错误，日文字幕不受影响。这时可以改用下面的官方免费额度。

## 官方接口和免费额度

密钥可以在设置窗口的「密钥」页填写，也可以写在 `TVCaptionZh.ini` 里，或放在环境变量中。ini 里的非空值优先。不要把密钥发到别处。

注册时是否要信用卡，以各服务当前页面为准。按目前常见情况：

- Gemini：在 Google AI Studio 创建密钥，通常不用绑卡。免费额度按每分钟、每天的请求数限制，字幕场景请保持默认的 Flash-Lite。
- DeepL API Free：密钥通常以 `:fx` 结尾。`DeepLEndpoint=auto` 会自动走免费节点。注册 DeepL API 时通常需要验证支付方式，免费额度本身不按翻译字符收费，但有每月上限。
- Azure Translator F0：需要密钥和区域，例如 `japaneast`。F0 每月有字符额度，创建资源时通常需要 Azure 账号验证。
- Google Cloud Translation：v2 使用 API 密钥；v3 还要项目 ID。官方说明里，每月前 50 万字符通常免费，开通时通常要启用结算。
- DeepSeek 或其他 OpenAI 兼容接口：按用量计费，没有必须使用的免费档。DeepSeek 默认模型是 `deepseek-flash`。

粗略用量：连续剧字幕如果每小时大约几千到一两万字，并且打开了缓存和去重，官方免费额度通常够看不少时间。具体能看多久取决于节目字幕密度，以及是否反复切换同一句。Gemini 免费档更容易先碰到每分钟请求上限，碰到后插件会冷却并改走后面的线路。

DeepSeek 按时段计价，价格会变。若使用付费接口，请以 DeepSeek 当前价目为准，并继续依赖缓存，避免同一句重复计费。

### 配置示例

DeepL API Free：

```ini
Backend=auto
DeepLKey=你的密钥:fx
DeepLEndpoint=auto
```

Azure F0：

```ini
AzureKey=你的密钥
AzureRegion=japaneast
```

Gemini：

```ini
GeminiKey=你的密钥
GeminiModel=gemini-3.5-flash-lite
```

Google Cloud Translation v2：

```ini
GoogleCloudKey=你的密钥
GoogleCloudMode=v2
```

对应环境变量：

- `DEEPL_API_KEY`
- `AZURE_TRANSLATOR_KEY`、`AZURE_TRANSLATOR_REGION`
- `GEMINI_API_KEY`
- `GOOGLE_TRANSLATE_API_KEY`、`GOOGLE_CLOUD_PROJECT`、`GOOGLE_TRANSLATE_ACCESS_TOKEN`
- `DEEPSEEK_API_KEY`
- `OPENAI_API_KEY` 或 `TVCAPTIONZH_API_KEY`

## 常用配置

```ini
Enable=1
Translate=1
DisplayMode=chinese
JapaneseFontSize=22
TextColor=FFFFFF
BackColor=000000
BackOpacity=60
BoxPadding=6
Outline=1
LineGap=6
CaptionTimeoutMs=8000
Backend=auto
Fallback=
CooldownSec=60
QuotaCooldownSec=900
DelayMs=450
FinalizeMs=450
TimeoutMs=8000
ContextLines=3
CacheSize=2048
PersistCache=1
ShowStatus=1
```

`DisplayMode` 固定为只显示译文。旧配置里的 `both` 或 `japanese` 也会按只显示译文处理。日文原文继续交给 TVCaptionMod2。

`TargetLanguage` 为 `zh-CN`、`zh-TW`、`en` 或 `ko`。示例配置不预设这一项。启用插件时若尚未保存，会先显示语言选择框。

`JapaneseFontSize` 默认 22，用于避开日文字幕时估算日文区域。`FontSize` 默认 28，用于译文。很长的译文会在画面宽度内最多折成两行。`LineGap` 是两行之间的间距，默认 6。`CaptionTimeoutMs` 默认 8000，超时后字幕清除。

`AutoScale=1` 时，`FontSize`、`JapaneseFontSize`、`BoxPadding`、`AvoidGap`、`MarginBottom`、`LineGap` 和描边宽度会按当前视频高度缩放。`ScaleBaseHeight=480` 表示这些配置值对应视频高度约 480 像素的窗口模式。全屏 1080 高时大约放大到 2.25 倍，和 TVCaptionMod2 的日文字幕一起变大。窗口大小、最大化或全屏变化后会重新计算。`AutoScale=0` 时保持配置里的像素值。缩放结果会限制在可读的范围内。

`FollowCaption=1` 且 `AvoidJapanese=1`（默认）时，中文跟随当前这句日文的位置，并避开它。`FollowCaption=0` 时，中文改回靠近底边的 `MarginBottom`，不再跟着日文移动。

TVCaptionMod2 正在显示日文时，`AvoidJapanese=1`（默认）会按字幕平面坐标算出当前这句的外接矩形。矩形覆盖这一句的全部行，行高和字距使用解码得到的字号加间隔，再按 TVCaptionMod2 的方式映射到实际视频区域：高清默认 960x540，平面为 1920x1080、720x480 或 320x180 时按对应尺寸映射。同时读取 `TVCaptionMod2.ini` 里的 `ViewYAdjust`、`ViewXAdjust`、`FontSizeAdjust`。译文框默认放在这个矩形下方，间距 `AvoidGap=8`。下方不够时改放到上方。日文在画面上方时，译文放在日文下面。最后把译文框限制在视频区域内。合成器路径和分层窗口路径使用同一套位置。`PreferPosition=below` 或 `above`。`AvoidJapanese=0` 时回到靠近底边的 `MarginBottom`。

字幕颜色：`TextColor=FFFFFF`，`BackColor=000000`，`BackOpacity=60`（百分比），`BoxPadding=6`，`Outline=1`。状态行仍用原来的样式。

`Translate=0` 时不再请求翻译。`Enable=0` 时，即使 TVTest 里启用了本插件，也不显示字幕。这两项都可以在设置窗口的「常规」页修改。

缓存默认写在插件旁边的 `TVCaptionZh.cache`。

诊断日志默认关闭。在设置窗口的「高级」页打开，或把 `DebugLog=1` 后，插件会写入 `Plugins\TVCaptionZh.log`。日志会记录码流回调是否注册成功、工作线程是否启动、字幕队列的入队和出队、当前服务的视频 PID 和字幕 PID、PAT 和 PMT、选用的字幕 PID、字幕 PES、抽出的文本、每条翻译线路的 HTTP 状态和错误，以及每次绘制的文字。回调包数和解复用进度大约每 30 秒记一次。不需要时把 `DebugLog=0`。日志超过约 2 MB 时会重新开始写。

字幕 PID 优先使用 TVTest 当前服务的 `SubtitlePID`。如果这个值还是 0，就按当前视频 PID 找到对应的 PMT，再取 component tag `0x30`–`0x37` 或ワンセグ的 `0x87`。

配置文件不要用 UTF-8 BOM 开头。Windows 的配置读取会把 BOM 当成第一行的一部分，`[Settings]` 就会失效，所有项目都退回默认值。交付的配置文件第一行是注释，插件读取前也会去掉 BOM。

## 构建

在本目录 `plugins/TVCaptionZh/` 中构建。路径都是相对路径，不依赖仓库里的其他目录。

Visual Studio 2022 打开 `TVCaptionZh.sln`，选择 `Release|x64` 后生成。也可以运行：

```bat
scripts\build-msvc.bat
```

生成的插件是 `build\x64\Release\TVCaptionZh.tvtp`。设置窗口在 `src\TVCaptionZh.rc` 和 `src\resource.h` 里，界面跟随 TVTest 的日语、简体中文或英语。

也可以用 CMake 和 Visual Studio 的 x64 工具链：

```bat
cmake -S . -B build -A x64
cmake --build build --config Release
```

插件依赖 Windows 自带的 `WINHTTP`、`GDI32`、`USER32`、`SHELL32`、`COMCTL32`、`COMDLG32`、`KERNEL32`。`TVTestPlugin.h` 已放在 `third_party\TVTestPlugin.h`，该头文件允许自由再分发。字幕解码使用同目录下的 libaribcaption，不必另外下载 TVTest SDK。

Linux 上可先做不联网的单元测试：

```sh
cmake -S . -B build-native -DCMAKE_CXX_COMPILER=g++
cmake --build build-native
./build-native/tvcaptionzh_tests
```

## 许可

TVCaptionZh 作者：郭知秋、Grok Bot。

TVCaptionZh 按 GNU 通用公共许可证第 2 版或（由你选择）任何更新版本发布。完整条款见 `LICENSE`。

本目录同时包含这些第三方代码：

- libaribcaption 1.1.2，MIT 许可证，版权所有 (c) 2022 magicxqq。只使用字幕解码，不构建渲染器。许可证全文在 `third_party/libaribcaption/LICENSE`。
- libaribcaption 内的 MD5 实现由 Alexander Peslyak 置于公有领域；若公有领域声明不被承认，则按该文件中的宽松许可再分发。
- `third_party/TVTestPlugin.h` 来自 TVTest 插件接口。头文件写明可以自由再分发和修改。
- 若启用 libaribcaption 的渲染器，其中的 tinyxml2 使用 zlib 许可证。当前插件构建关闭了渲染器，因此不会编译 tinyxml2。

TVCaptionMod2 不包含在本目录中，也不被本插件修改。

## 已经核对和仍需你在电视上确认的部分

已经核对：

- 单元测试覆盖字幕清理、翻译响应解析、失败分类、`auto` 顺序、缓存、字幕定稿、`chinese` / `japanese` / `both` 三种显示文本、多行日文避让和平面坐标映射，以及保存配置时保留注释和未显示的键。
- 上述免密钥接口在 2026-12-19 能返回简体中文，或按上一节的原因被排除。
- 交付的插件是 x64 DLL，并导出 TVTest 需要的 `TVTGetVersion`、`TVTGetPluginInfo`、`TVTInitialize`、`TVTFinalize`。

还没有在你的 Windows 电脑和 TVTest 里实机收看。请在实际节目里确认：

- TVCaptionMod2 保持启用时，日文字幕仍在，白字译文出现在半透明深色框里，并且不盖住这句日文的任何一行。
- 状态行显示完整的线路名，例如 `译:edge`，而不只是 `译`。
- TVCaptionMod2 保持启用时，日文字幕仍在，译文出现在附近。
- 换台后字幕会换成新节目的内容。
- 插件列表的设置按钮能打开中文设置窗口，改字号或显示模式并点应用后，不必重启 TVTest 就能看到变化。
- `Plugins\TVCaptionZh.log` 里能看到 `pes caption`、`extract`、`translate` 和 `draw`。
- 中文和日文的出现时间是否需要微调 `DelayMs`。

第三方许可见 `NOTICE` 和上面的许可一节。字幕解码使用 libaribcaption，许可证为 MIT。TVCaptionZh 自身的许可证是 GPL-2.0-or-later。

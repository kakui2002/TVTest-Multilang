# Changelog

## 2.1 - 2026-12-29

TVTest-Multilang v2.1

<details>
<summary>简体中文</summary>

本版主题是精简。

- 去掉不再绘制的设置页和标题栏位图，以及四条不再读取的界面文字。
- 软件包不再附带重复的标志图片。
- 插件读到的宿主版本为 2.1。插件接口版本仍为 0.0.15。

</details>

<details>
<summary>日本語</summary>

この版の主題は整理です。

- 描画されなくなった設定画面とタイトルバーのビットマップと、読まれなくなった画面文言 4 件を外しました。
- パッケージから重複したロゴ画像を外しました。
- プラグインが読むホストのバージョンは 2.1 です。プラグインインターフェースのバージョンは 0.0.15 のままです。

</details>

<details>
<summary>English</summary>

This release is slimming.

- Removed unused settings and title-bar bitmaps, and four interface strings the program no longer reads.
- The package no longer includes the duplicate logo image.
- Plugins read host version 2.1. The plugin interface version stays 0.0.15.

</details>

## 2.0 - 2026-12-27

TVTest-Multilang v2.0

<details>
<summary>简体中文</summary>

本版主题是代码优化与缺陷修复。

- 增加可选的 libplacebo 渲染器，运行时动态加载未经修改的库，优先 Direct3D 11。
- 所选渲染器打不开时，播放回退到 EVR。
- 插件读到的宿主版本为 2.0。插件接口版本仍为 0.0.15。

</details>

<details>
<summary>日本語</summary>

この版の主題は最適化と不具合修正です。

- 任意の libplacebo レンダラーを追加し、改変していないライブラリを実行時に読み込み、Direct3D 11 を優先します。
- 選んだレンダラーを開けないときは、再生を EVR に戻します。
- プラグインが読むホストのバージョンは 2.0 です。プラグインインターフェースのバージョンは 0.0.15 のままです。

</details>

<details>
<summary>English</summary>

This release is optimization and bug fixes.

- Adds an optional libplacebo renderer that loads the unmodified library at runtime and prefers Direct3D 11.
- If the selected renderer cannot open, playback falls back to EVR.
- Plugins read host version 2.0. The plugin interface version stays 0.0.15.

</details>

## 1.9 - 2026-12-27

TVTest-Multilang v1.9

<details>
<summary>简体中文</summary>

本版主题是精简。

- 删除未使用的中文对照表，以及软件包里的 madVR 辅助文件和编解码器说明文档。
- 插件读到的宿主版本为 1.9。插件接口版本仍为 0.0.15。

</details>

<details>
<summary>日本語</summary>

この版の主題は整理です。

- 使っていない中国語対訳表と、パッケージ内の madVR 補助ファイルおよびコーデック説明文書を外しました。
- プラグインが読むホストのバージョンは 1.9 です。プラグインインターフェースのバージョンは 0.0.15 のままです。

</details>

<details>
<summary>English</summary>

This release is slimming.

- Removed the unused Chinese translation table, and dropped the madVR helper files and codec notes from the package.
- Plugins read host version 1.9. The plugin interface version stays 0.0.15.

</details>

## 1.8 - 2026-12-27

TVTest-Multilang v1.8

<details>
<summary>简体中文</summary>

本版主题是代码优化和修 bug。

- 程序加入的下拉框和列表选项按界面语言显示。
- 英文设置页的长复选框标签不再被裁切。
- 时钟隐藏时不再每秒更新状态栏时钟。
- 窗口缩放时视频区域保持显示比例，状态栏项目居中。
- 插件读到的宿主版本为 1.8。插件接口版本仍为 0.0.15。

</details>

<details>
<summary>日本語</summary>

この版の主題は、コードの最適化と不具合修正です。

- プログラムが追加するコンボボックスとリストの項目を、表示言語で出します。
- 英語の設定ページで、長いチェックボックスのラベルが切れないようにしました。
- 時計が非表示のときは、ステータスバーの時計を毎秒更新しません。
- ウィンドウの大きさを変えても映像領域の表示比率を保ち、ステータスバーの項目を中央に置きます。
- プラグインが読むホストのバージョンは 1.8 です。プラグインインターフェースのバージョンは 0.0.15 のままです。

</details>

<details>
<summary>English</summary>

This release is code optimization and bug fixes.

- Combo-box and list items added in code follow the UI language.
- Long check-box labels on the English settings pages are no longer clipped.
- The status-bar clock is not updated every second while it is hidden.
- Resizing keeps the video area at the display aspect, and status-bar items are centered.
- Plugins read host version 1.8. The plugin interface version stays 0.0.15.

</details>

## 1.7 - 2026-12-27

TVTest-Multilang v1.7

<details>
<summary>简体中文</summary>

- 修正浅色主题状态栏文字对比度。
- 设置页的复选框、单选按钮和分组框改为平面卡片样式，并支持深色模式。
- 插件读到的宿主版本为 1.7。插件接口版本仍为 0.0.15。

</details>

<details>
<summary>日本語</summary>

- ライトテーマのステータスバー文字のコントラストを直しました。
- 設定ページのチェックボックス、ラジオボタン、グループボックスを平面のカードにし、ダークモードに対応しました。
- プラグインが読むホストのバージョンは 1.7 です。プラグインインターフェースのバージョンは 0.0.15 のままです。

</details>

<details>
<summary>English</summary>

- Fixed light-theme status-bar text contrast.
- Settings check boxes, radio buttons, and group boxes use flat cards, including dark mode.
- Plugins read host version 1.7. The plugin interface version stays 0.0.15.

</details>

## 1.6 - 2026-12-27

TVTest-Multilang v1.6

<details>
<summary>简体中文</summary>

- 首次设置可在完成后打开频道扫描。
- 插件读到的宿主版本为 1.6。插件接口版本仍为 0.0.15。

</details>

<details>
<summary>日本語</summary>

- 初期設定のあと、チャンネルスキャンを開けます。
- プラグインが読むホストのバージョンは 1.6 です。プラグインインターフェースのバージョンは 0.0.15 のままです。

</details>

<details>
<summary>English</summary>

- Initial setup can open channel scan when it finishes.
- Plugins read host version 1.6. The plugin interface version stays 0.0.15.

</details>

## 1.5 - 2026-12-27

TVTest-Multilang v1.5

<details>
<summary>简体中文</summary>

- 主窗口控件使用同一套间距、Segoe UI、平整的深色和浅色主题，以及圆角悬停。
- 侧栏内置命令改用 Lucide 风格线框图标。
- 未保存面板宽度时，默认按约 38.2% / 61.8% 分割。视频保持 16:9。
- 插件读到的宿主版本为 1.5。插件接口版本仍为 0.0.15。

</details>

<details>
<summary>日本語</summary>

- メインウィンドウの操作部で、同じ余白、Segoe UI、平坦なダークとライト、角丸のホバーを使います。
- サイドバーの組み込みコマンドは Lucide 風の線アイコンです。
- パネル幅が未保存の場合、既定分割はおよそ 38.2% / 61.8% です。映像は 16:9 のままです。
- プラグインが読むホストのバージョンは 1.5 です。プラグインインターフェースのバージョンは 0.0.15 のままです。

</details>

<details>
<summary>English</summary>

- Main-window chrome shares one spacing scale, Segoe UI, flat dark and light themes, and rounded hover states.
- Built-in side-bar commands use Lucide-style stroke icons.
- When no panel width is saved, the default split is about 38.2% / 61.8%. The video stays 16:9.
- Plugins read host version 1.5. The plugin interface version stays 0.0.15.

</details>

## 1.4 - 2026-12-27

TVTest-Multilang v1.4

<details>
<summary>简体中文</summary>

- 第一次启动时询问是否检查 GitHub 发布页。默认不检查。
- 插件读到的宿主版本为 1.4。插件接口版本仍为 0.0.15。

</details>

<details>
<summary>日本語</summary>

- 初回に、起動時へ GitHub のリリースを確認するか尋ねます。既定では確認しません。
- プラグインが読むホストのバージョンは 1.4 です。プラグインインターフェースのバージョンは 0.0.15 のままです。

</details>

<details>
<summary>English</summary>

- On the first start, ask whether to check GitHub releases. The default is not to check.
- Plugins read host version 1.4. The plugin interface version stays 0.0.15.

</details>

## 1.3 - 2026-12-27

TVTest-Multilang v1.3

<details>
<summary>简体中文</summary>

TVTest-Multilang v1.3 基于 TVTest 0.10.0（build 261205）。作者：郭知秋、Grok Bot。

- TVCaptionZh 的设置窗口和语言选择窗口在显示器缩放变化时更新字体、预览和窗口大小。
- 插件读到的宿主版本为 1.3。插件接口版本仍为 0.0.15。

</details>

<details>
<summary>日本語</summary>

TVTest-Multilang v1.3 は TVTest 0.10.0（build 261205）を基にしています。作者：郭知秋、Grok Bot。

- TVCaptionZh の設定ウィンドウと言語選択ウィンドウは、ディスプレイの拡大率が変わったときにフォント、プレビュー、ウィンドウサイズを更新します。
- プラグインが読むホストのバージョンは 1.3 です。プラグインインターフェースのバージョンは 0.0.15 のままです。

</details>

<details>
<summary>English</summary>

TVTest-Multilang v1.3 is based on TVTest 0.10.0 (build 261205). Authors: 郭知秋, Grok Bot.

- TVCaptionZh settings and language-chooser windows update their font, preview, and window size when the display scale changes.
- Plugins read host version 1.3. The plugin interface version stays 0.0.15.

</details>

## 1.2 - 2026-12-27

TVTest-Multilang v1.2

<details>
<summary>简体中文</summary>

TVTest-Multilang v1.2 基于 TVTest 0.10.0（build 261205）。作者：郭知秋、Grok Bot。TVTest 原作者 DBCTRADO 及上游贡献者的版权与 GPL-2.0 声明保持不变。后续计划见 `docs/ROADMAP.md`。

- 崩溃时除了 `.exception.log`，还会在程序旁边写出 `.exception.dmp`。
- CI 会检查程序版本、语言包字符串，以及各插件的接口版本仍为 0.0。
- 插件读到的宿主版本为 1.2。插件接口版本仍为 0.0.15。

</details>

<details>
<summary>日本語</summary>

TVTest-Multilang v1.2 は TVTest 0.10.0（build 261205）を基にしています。作者：郭知秋、Grok Bot。TVTest の原作者 DBCTRADO および上流の貢献者の著作権表示と GPL-2.0 の表示はそのまま残しています。今後の予定は `docs/ROADMAP.md` にあります。

- クラッシュ時に `.exception.log` に加えて、プログラムと同じ場所へ `.exception.dmp` を書き出します。
- CI でプログラムのバージョン、言語パックの文字列、各プラグインのインターフェースバージョンが 0.0 のままであることを確認します。
- プラグインが読むホストのバージョンは 1.2 です。プラグインインターフェースのバージョンは 0.0.15 のままです。

</details>

<details>
<summary>English</summary>

TVTest-Multilang v1.2 is based on TVTest 0.10.0 (build 261205). Authors: 郭知秋, Grok Bot. The original TVTest copyright and GPL-2.0 notices for DBCTRADO and upstream contributors are unchanged. Later plans are in `docs/ROADMAP.md`.

- On a crash, write `.exception.dmp` beside the program, in addition to `.exception.log`.
- CI checks the program version, language-pack strings, and that each plugin still reports interface version 0.0.
- Plugins read host version 1.2. The plugin interface version stays 0.0.15.

</details>

## 1.1 - 2026-12-27

TVTest-Multilang v1.1

<details>
<summary>简体中文</summary>

TVTest-Multilang v1.1 基于 TVTest 0.10.0（build 261205）。作者：郭知秋、Grok Bot。TVTest 原作者 DBCTRADO 及上游贡献者的版权与 GPL-2.0 声明保持不变。

- 插件通过 `GetVersion` 和 `GetHostInfo` 读到的宿主版本改为 1.1，不再报告 TVTest 0.10.0。插件接口版本仍为 0.0.15，现有插件可以继续加载。
- 可执行文件改名后，插件会读取与主程序相同的 ini，界面语言保持一致。
- 没有 BOM 的 UTF-8 ini 会按 UTF-8 读取；无法按 UTF-8 解码时仍按系统 ANSI 代码页读取。写出时仍使用带单个 BOM 的 UTF-16 LE。
- 同一段日文对应不同译文时，不再误用其中一条译文。日期参数“日”仍显示为日期单位。
- TVCaptionZh 在无法取得绘图设备、字体或位图时跳过绘制，避免空指针。
- 不再把运行时不用的 `LocalizationTable.cpp` 编进 `TVTest.exe`。语言包 DLL 仍提供译文。

</details>

<details>
<summary>日本語</summary>

TVTest-Multilang v1.1 は TVTest 0.10.0（build 261205）を基にしています。作者：郭知秋、Grok Bot。TVTest の原作者 DBCTRADO および上流の貢献者の著作権表示と GPL-2.0 の表示はそのまま残しています。

- プラグインが `GetVersion` と `GetHostInfo` で読むホストのバージョンを 1.1 にしました。TVTest 0.10.0 は返しません。プラグインインターフェースのバージョンは 0.0.15 のままなので、既存のプラグインは読み込めます。
- 実行ファイル名を変えた場合も、プラグインは本体と同じ ini を読み、表示言語が一致します。
- BOM のない UTF-8 の ini を UTF-8 として読みます。UTF-8 として読めない場合は、従来どおりシステムの ANSI コードページで読みます。書き出しは単一 BOM 付きの UTF-16 LE のままです。
- 同じ日本語が別の訳文に対応する場合、片方の訳文を誤って使わないようにしました。日付パラメータの「日」は日付の単位として表示します。
- TVCaptionZh は、描画用のデバイス、フォント、ビットマップを作れないときは描画を省略し、空ポインタを参照しません。
- 実行時に使わない `LocalizationTable.cpp` を `TVTest.exe` に含めなくしました。訳文は言語パック DLL が提供します。

</details>

<details>
<summary>English</summary>

TVTest-Multilang v1.1 is based on TVTest 0.10.0 (build 261205). Authors: 郭知秋, Grok Bot. The original TVTest copyright and GPL-2.0 notices for DBCTRADO and upstream contributors are unchanged.

- Plugins now read host version 1.1 from `GetVersion` and `GetHostInfo`, instead of TVTest 0.10.0. The plugin interface version stays 0.0.15, so existing plugins still load.
- If the executable is renamed, plugins read the same ini file as the main program, so the UI language stays consistent.
- A UTF-8 ini file without a BOM is read as UTF-8. If it is not valid UTF-8, it is still read with the system ANSI code page. Writes stay UTF-16 LE with a single BOM.
- When the same Japanese text has different translations, the lookup no longer picks one of them at random. The date parameter "日" still shows the date unit.
- TVCaptionZh skips drawing when it cannot create a device context, font, or bitmap, instead of using a null pointer.
- `LocalizationTable.cpp`, which runtime code does not use, is no longer compiled into `TVTest.exe`. Translations still come from the language-pack DLLs.

</details>

## 1.0 - 2026-12-27

TVTest-Multilang v1.0

<details>
<summary>简体中文</summary>

TVTest-Multilang v1.0 是本分支的第一个正式版本，基于 TVTest 0.10.0（build 261205）。作者：郭知秋、Grok Bot。TVTest 原作者 DBCTRADO 及上游贡献者的版权与 GPL-2.0 声明保持不变。

- 关于对话框、启动日志和可执行文件版本资源显示 v1.0，并注明基于 TVTest 0.10.0。
- 插件界面语言跟随 `/uilang`、`/ini` 和首次启动时选择的语言。接受首次语言选择后立即写入 `UILanguage`。
- 按 UTF-8 读取 `TVCaptionZh.ini`，包括字体名等非 ASCII 值。
- TVCaptionZh 只显示译文。未知或日语目标不会再被当成简体中文；首次启用时的语言选择不再预选。
- 插件启动失败时释放 TVCaptionZh 的字幕窗口；无法创建叠加位图时跳过绘制。
- 读取 TVTest 的 ini 时接受 UTF-8 BOM 或多余的 UTF-16 BOM，写出时仍使用带单个 BOM 的 UTF-16 LE。
- 从插件翻译表中去掉误收入的源码片段，并翻译其余 TVCaptionZh 日志和状态文字。
- 加宽常规页的语言标签和若干 TVCaptionZh 设置控件，减少译文被裁切。
- 修正未使用的 `SetDlgItemInt64` 有符号/无符号转换。
- TVCaptionZh 的日文日志保持日文；字幕代数变化后丢弃过期译文；OpenAI 线路需要密钥才会启用。
- CyberLink 解码器提示只在默认渲染器时出现；渲染器未选择时不再写入无效值。
- 恢复节目表收藏夹着色用的日文标签，并补上残留的中日文界面字符串。
- 发行包加入 `HDUSRemocon_KeyHook.dll`、TVTDataBroadcastingWV2 网页资源和用法指南。

本软件包附带 LAV Filters 0.83 和 MPC Video Renderer 0.11.1.2636。不包含 CAS 处理插件。请另行获取 CasProcessor、TvCas 或 DTV-Builds，并遵守当地法律。

</details>

<details>
<summary>日本語</summary>

TVTest-Multilang v1.0 は、このフォークの最初の正式リリースです。TVTest 0.10.0（build 261205）を基にしています。作者：郭知秋、Grok Bot。TVTest の原作者 DBCTRADO および上流の貢献者の著作権表示と GPL-2.0 の表示はそのまま残しています。

- バージョン情報、起動ログ、実行ファイルのバージョンリソースに v1.0 を表示し、基盤が TVTest 0.10.0 であることを示します。
- プラグインの表示言語は `/uilang`、`/ini`、初回起動時の言語選択に従います。初回の言語選択を確定した時点で `UILanguage` を保存します。
- `TVCaptionZh.ini` を UTF-8 として読み、フォント名などの非 ASCII 値も正しく扱います。
- TVCaptionZh は訳文だけを表示します。不明な言語や日本語は簡体字中国語に置き換えません。初回有効化時の言語選択はあらかじめ選ばれていません。
- プラグインの起動に失敗した場合は TVCaptionZh の字幕ウィンドウを解放し、重ね合わせ用ビットマップを作れないときは描画を省略します。
- TVTest の ini を読むとき、UTF-8 BOM や余分な UTF-16 BOM を受け付けます。書き出しは単一 BOM 付きの UTF-16 LE のままです。
- プラグイン翻訳表に紛れ込んだソース断片を削除し、残っていた TVCaptionZh のログと状態文字列を翻訳します。
- 一般ページの言語ラベルと、いくつかの TVCaptionZh 設定コントロールを広げ、訳文が切れにくくします。
- 未使用の `SetDlgItemInt64` の符号付き/符号なし変換を修正します。
- TVCaptionZh の日本語ログを日本語のままにし、字幕の世代が変わった翻訳結果を捨て、OpenAI 経路はキーがあるときだけ使います。
- CyberLink デコーダの注意はデフォルトレンダラのときだけ出し、レンダラ未選択では無効な値を書きません。
- 番組表のブックマーク着色に使う日本語ラベルを戻し、残っていた中国語/日本語の UI 文字列を翻訳します。
- 配布物に `HDUSRemocon_KeyHook.dll`、TVTDataBroadcastingWV2 の Web リソース、使い方ガイドを含めます。

このパッケージは LAV Filters 0.83 と MPC Video Renderer 0.11.1.2636 を同梱します。CAS 処理プラグインは含みません。CasProcessor、TvCas、または DTV-Builds を別途入手し、現地の法令に従ってください。

</details>

<details>
<summary>English</summary>

TVTest-Multilang v1.0 is the first official release of this fork. It is based on TVTest 0.10.0 (build 261205). Authors: 郭知秋, Grok Bot. The original TVTest copyright and GPL-2.0 notices for DBCTRADO and upstream contributors are unchanged.

- Show v1.0 in About, the startup log, and the executable version resource, and keep the upstream base visible as TVTest 0.10.0.
- Make plugin UI language follow `/uilang`, `/ini`, and the first-run language choice. Save `UILanguage` as soon as the first-run chooser is accepted.
- Read `TVCaptionZh.ini` as UTF-8, including non-ASCII values such as the font name.
- Keep TVCaptionZh translation-only. An unknown or Japanese target no longer becomes Simplified Chinese, and the first-enable chooser no longer preselects a language.
- Release TVCaptionZh overlay windows if plugin startup fails, and skip caption drawing when the overlay bitmap cannot be created.
- Accept a UTF-8 BOM or an extra UTF-16 BOM when reading TVTest ini files, while still writing UTF-16 LE with a single BOM.
- Remove leftover source fragments from the plugin translation table, and translate the remaining TVCaptionZh log and status strings.
- Widen the General-page language label and several TVCaptionZh settings controls so translated text is less likely to clip.
- Correct the unused `SetDlgItemInt64` signed/unsigned conversion.
- Keep TVCaptionZh Japanese log text Japanese, ignore a translation after the caption generation changes, and require an OpenAI key before that backend is used.
- Fix the CyberLink decoder warning so it only appears for the default renderer, and ignore an empty renderer selection.
- Restore the Japanese favorites label used for program-guide coloring, and translate leftover Chinese/Japanese UI strings.
- Package `HDUSRemocon_KeyHook.dll`, TVTDataBroadcastingWV2 web resources, and the usage guides in the release zip.

This package bundles LAV Filters 0.83 and MPC Video Renderer 0.11.1.2636. It does not include a CAS processor plugin. Obtain CasProcessor, TvCas, or a DTV-Builds package separately, and follow local law.

</details>

## 0.10.0-ml.2 - 2026-12-23

- Bundle unmodified x64 LAV Filters 0.83 and MPC Video Renderer 0.11.1.2636, with licenses and source links.
- Default playback to LAV Video Decoder with D3D11 hardware decoding, LAV Audio Decoder, and MPC Video Renderer.
- Offer madVR in the renderer list only when it is installed. madVR itself is not bundled.
- Add elevated register and unregister scripts that leave an existing system-wide filter registration unchanged.
- Translate the remaining channel-scan wait labels and the initial-settings warning title.
- Include TVCaptionZh from source. The plugin shows only the translation, asks for a target language on first enable, and follows the TVTest UI language.
- Document that a CAS processor plugin must be obtained separately. This package does not include CasProcessor, TvCas, or B25/B1 modules.

## 0.10.0-ml.1 - 2026-12-22

- Import TVTest at `53a17ddecc545a26cf26cf63afe4e0a65d968c6a` with upstream history.
- Keep the crash, shutdown, and hot-path fixes from the Simplified Chinese patch set.
- Add a language-pack system: Japanese stays in `TVTest.exe`; Simplified Chinese and English ship as `TVTest_zh-CN.dll` and `TVTest_en.dll`.
- Move hard-coded UI strings into string resources. Missing translations fall back to Japanese.
- Show a first-launch language chooser. Later changes are made only on the settings General page, and `/uilang` remains available.
- Include redistributable plugin sources and make plugin descriptions follow the selected UI language.
- Translate plugin dialogs, menus, messages, and command names for Simplified Chinese and English, with Japanese fallback.
- Build TvtPlay, TVCaptionMod2, and TVTDataBroadcastingWV2 from the vendored sources.
- Add Chinese, English, and Japanese documentation, issue forms, and a Windows CI build.

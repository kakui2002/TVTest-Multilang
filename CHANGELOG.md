# Changelog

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

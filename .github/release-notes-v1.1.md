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

本软件包附带 LAV Filters 0.83 和 MPC Video Renderer 0.11.1.2636。不包含 CAS 处理插件。请另行获取 CasProcessor、TvCas 或 DTV-Builds，并遵守当地法律。

`TVTest-Multilang-v1.1-x64.zip` 的 SHA-256：SHA256_PLACEHOLDER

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

このパッケージは LAV Filters 0.83 と MPC Video Renderer 0.11.1.2636 を同梱します。CAS 処理プラグインは含みません。CasProcessor、TvCas、または DTV-Builds を別途入手し、現地の法令に従ってください。

`TVTest-Multilang-v1.1-x64.zip` の SHA-256: SHA256_PLACEHOLDER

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

This package bundles LAV Filters 0.83 and MPC Video Renderer 0.11.1.2636. It does not include a CAS processor plugin. Obtain CasProcessor, TvCas, or a DTV-Builds package separately, and follow local law.

SHA-256 of TVTest-Multilang-v1.1-x64.zip: SHA256_PLACEHOLDER

</details>

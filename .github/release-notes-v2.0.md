TVTest-Multilang v2.0

<details>
<summary>简体中文</summary>

TVTest-Multilang v2.0 基于 TVTest 0.10.0（build 261205）。作者：郭知秋、Grok Bot。TVTest 原作者 DBCTRADO 及上游贡献者的版权与 GPL-2.0 声明保持不变。

本版主题是代码优化与缺陷修复，并加入 libplacebo 渲染器。

- 新增 libplacebo 渲染器选项。程序在运行时动态加载未经修改的 MSYS2 UCRT64 libplacebo 7.387.0，优先使用 Direct3D 11，只有 Direct3D 11 无法启动时才使用 Vulkan。
- 默认渲染器仍是原有选择。libplacebo 的 DLL 缺失或初始化失败时，播放回退到 EVR。
- 软件包附带 libplacebo 及其运行库 DLL，并附上 LGPL-2.1 许可证和源码说明。
- 插件读到的宿主版本为 2.0。插件接口版本仍为 0.0.15。

本软件包附带 LAV Filters 0.83、MPC Video Renderer 0.11.1.2636 和 libplacebo 7.387.0。不包含 CAS 处理插件，也不包含 madVR。

`TVTest-Multilang-v2.0-x64.zip` 的 SHA-256：SHA256_PLACEHOLDER

</details>

<details>
<summary>日本語</summary>

TVTest-Multilang v2.0 は TVTest 0.10.0（build 261205）を基にしています。作者：郭知秋、Grok Bot。TVTest の原作者 DBCTRADO および上流の貢献者の著作権表示と GPL-2.0 の表示はそのまま残しています。

この版の主題は最適化と不具合修正で、libplacebo レンダラーを追加します。

- libplacebo レンダラーを選べるようにしました。実行時に、改変していない MSYS2 UCRT64 の libplacebo 7.387.0 を動的に読み込みます。Direct3D 11 を優先し、Direct3D 11 を開始できないときだけ Vulkan を使います。
- 既定のレンダラーは従来の選択のままです。libplacebo の DLL が無いか初期化に失敗した場合、再生は EVR に戻ります。
- パッケージに libplacebo とその実行用 DLL を含め、LGPL-2.1 のライセンスとソースの案内を付けます。
- プラグインが読むホストのバージョンは 2.0 です。プラグインインターフェースのバージョンは 0.0.15 のままです。

このパッケージは LAV Filters 0.83、MPC Video Renderer 0.11.1.2636、libplacebo 7.387.0 を同梱します。CAS 処理プラグインと madVR は含みません。

`TVTest-Multilang-v2.0-x64.zip` の SHA-256: SHA256_PLACEHOLDER

</details>

<details>
<summary>English</summary>

TVTest-Multilang v2.0 is based on TVTest 0.10.0 (build 261205). Authors: 郭知秋, Grok Bot. The original TVTest copyright and GPL-2.0 notices for DBCTRADO and upstream contributors are unchanged.

This release is optimization and bug fixes, and it adds a libplacebo renderer.

- Adds a libplacebo renderer option. TVTest loads the unmodified MSYS2 UCRT64 libplacebo 7.387.0 at runtime, prefers Direct3D 11, and uses Vulkan only if Direct3D 11 cannot start.
- The default renderer stays the existing choice. If the libplacebo DLL is missing or initialization fails, playback falls back to EVR.
- The package includes libplacebo and the runtime DLLs it loads, plus the LGPL-2.1 license and a source offer.
- Plugins read host version 2.0. The plugin interface version stays 0.0.15.

This package includes LAV Filters 0.83, MPC Video Renderer 0.11.1.2636, and libplacebo 7.387.0. It does not include CAS plugins or madVR.

SHA-256 of TVTest-Multilang-v2.0-x64.zip: SHA256_PLACEHOLDER

</details>

# TVTest-Multilang roadmap

<details>
<summary>简体中文</summary>

本路线图说明 TVTest-Multilang 在 v1.2 到 v1.9 以及 v2.0 的计划范围。每个版本仍基于 TVTest 0.10.0（build 261205），并继续修 bug、优化和精简。插件接口版本保持 0.0.15。语言只在首次启动选择和设置的常规页更改。不捆绑 CAS 处理插件，也不捆绑 madVR。

v1.2 已公开发布。之后每个周一 10:00 JST 由工作流按版本号从低到高公开发布一个草稿，开发继续提前进行，并始终至少保留两个未发布草稿。计划日期：v1.3 为 2027-01-04，v1.4 为 2027-01-11，v1.5 为 2027-01-18，v1.6 为 2027-01-25，v1.7 为 2027-02-01，v1.8 为 2027-02-08，v1.9 为 2027-02-15，v2.0（libplacebo）为 2027-02-22。

## v1.2

- 崩溃时在现有 `.exception.log` 之外写出 minidump，便于事后查看。
- 在 CI 中加入自动冒烟测试：检查程序版本、语言包 DLL，以及各插件的接口版本。
- 继续修 bug、优化和精简。

## v1.3

- 修正高 DPI 和每显示器 DPI：窗口在不同缩放的显示器之间移动时，字体、工具栏和对话框保持正确大小。
- 继续修 bug、优化和精简。

## v1.4

- 可选的更新检查：启动后询问是否查看 GitHub Releases，默认不联网检查。
- 继续修 bug、优化和精简。

## v1.5

- 全面重做界面。每个控件都要说明存在的理由，减少重复操作。
- 交互保持干净：布局清楚、间距足够、字体一致、动画轻而短、默认值合理、控件为圆角现代样式，并提供深色模式。
- 在确实有助于阅读和平衡的地方，用黄金比 φ≈1.618 做布局：侧栏与内容约 38.2% / 61.8%，对话框和窗口的默认比例，以及由 φ 推出的间距和字号（例如 8px × φ^n，再对齐到像素）。控件区和视频区的比例同样从基准单位按 DPI 换算并取整。16:9 视频区域保持 16:9，不为了黄金比牺牲可用性。细则见 `docs/design-v1.5.md`。
- 素材只使用 GPL-2.0 兼容许可，例如 MIT、Apache、CC0、OFL。可用 Lucide、Phosphor、Fluent UI System Icons、Inter。允许并且鼓励修改这些开源图标、字体和声音，以接近 Apple 风格：例如调整 Lucide、Phosphor、Fluent 图标的线宽、圆角、比例、填充和颜色，使其接近 SF Symbols 的样式，并调整字体的字重和间距。修改须遵守各许可证：保留原声明；若 OFL 字体带有保留字体名称，修改后的字体必须改名。不使用 Apple SF Symbols、SF 字体或其他不可再分发的素材，也不描摹或复制 Apple 的实际图形。来源和许可证写入 NOTICE。

## v1.6

- 首次运行设置向导：选择调谐器、扫描频道、确认解码器。语言选择仍只出现在首次启动选择和常规页。
- 继续修 bug、优化和精简。

## v1.7

- 从原版 TVTest 导入设置和频道。
- 继续修 bug、优化和精简。

## v1.8

- 在 zip 之外提供安装程序。zip 仍然发布。
- 继续修 bug、优化和精简。

## v1.9

- ARM64 构建。
- 收尾修 bug、优化和精简，为 v2.0 做准备。

## v2.0

- 基于 libplacebo 的 DirectShow 渲染器。这是单独的后续工作，不并入 v1.x。

</details>

<details>
<summary>日本語</summary>

このロードマップは、TVTest-Multilang の v1.2 から v1.9、および v2.0 の予定範囲です。各バージョンは TVTest 0.10.0（build 261205）を基にし、不具合修正、最適化、整理を続けます。プラグインインターフェースのバージョンは 0.0.15 のままです。言語は初回起動時の選択と設定の一般ページだけで変更します。CAS 処理プラグインと madVR は同梱しません。

v1.2 は公開済みです。以降は毎週月曜 10:00 JST に、ワークフローがバージョンの低い下書きを一つ公開します。開発は先行し、未公開の下書きを常に二つ以上残します。予定日は、v1.3 が 2027-01-04、v1.4 が 2027-01-11、v1.5 が 2027-01-18、v1.6 が 2027-01-25、v1.7 が 2027-02-01、v1.8 が 2027-02-08、v1.9 が 2027-02-15、v2.0（libplacebo）が 2027-02-22 です。

## v1.2

- クラッシュ時に、既存の `.exception.log` に加えて minidump を書き出します。
- CI に自動スモークテストを追加します。プログラムのバージョン、言語パック DLL、各プラグインのインターフェースバージョンを確認します。
- 不具合修正、最適化、整理を続けます。

## v1.3

- 高 DPI とモニターごとの DPI を修正します。拡大率の違うモニターへ移動しても、フォント、ツールバー、ダイアログの大きさを正しく保ちます。
- 不具合修正、最適化、整理を続けます。

## v1.4

- 任意の更新確認です。起動後に GitHub Releases を見るか尋ね、既定では通信しません。
- 不具合修正、最適化、整理を続けます。

## v1.5

- UI を全面的に作り直します。各コントロールの存在理由を説明できること、操作の重複を減らすことを条件にします。
- 見た目と操作は簡潔にします。配置、余白、書体を揃え、短い控えめなアニメーション、妥当な初期値、角の丸い現代的なコントロール、ダークモードを入れます。
- 読みやすさと釣り合いに本当に役立つところでは、黄金比 φ≈1.618 を配置の原則にします。サイドバーと本文はおよそ 38.2% / 61.8%、ダイアログとウィンドウの既定比率、φ から作る余白と文字サイズ（例: 8px × φ^n をピクセルに丸める）です。操作パネルと映像領域の比率も基準単位から DPI に合わせて丸めます。16:9 の映像領域は 16:9 のままにし、黄金比のために使い勝手を落としません。詳細は `docs/design-v1.5.md` にあります。
- 素材は GPL-2.0 と互換のライセンスだけを使います。MIT、Apache、CC0、OFL などです。Lucide、Phosphor、Fluent UI System Icons、Inter を使えます。Apple 風の見た目にするため、これらのオープンソースのアイコン、フォント、音声を改変してよいし、そうすることを勧めます。たとえば Lucide、Phosphor、Fluent のアイコンの線幅、角の丸み、比率、塗り、色を SF Symbols 風に整え、フォントのウェイトと字間を調整します。改変は各ライセンスの条件に従います。表示は残し、OFL フォントに Reserved Font Name がある場合は、改変後のフォント名を変えます。Apple の SF Symbols、SF フォント、再配布できない素材は使いません。Apple の実際の図案をトレースしたり複製したりしません。出典とライセンスは NOTICE に記録します。

## v1.6

- 初回セットアップウィザードです。チューナー、チャンネルスキャン、デコーダーを確認します。言語の選択は、初回起動時の選択と一般ページだけに残します。
- 不具合修正、最適化、整理を続けます。

## v1.7

- オリジナルの TVTest から設定とチャンネルを取り込みます。
- 不具合修正、最適化、整理を続けます。

## v1.8

- zip に加えてインストーラーを用意します。zip の配布は続けます。
- 不具合修正、最適化、整理を続けます。

## v1.9

- ARM64 ビルドです。
- 不具合修正、最適化、整理を仕上げ、v2.0 に備えます。

## v2.0

- libplacebo を使う DirectShow レンダラーです。v1.x には含めず、別の作業として進めます。

</details>

<details>
<summary>English</summary>

This roadmap is the planned scope for TVTest-Multilang v1.2 through v1.9, and for v2.0. Each release stays based on TVTest 0.10.0 (build 261205) and continues bug fixes, optimization, and slimming. The plugin interface version stays 0.0.15. Language changes stay on the first-run chooser and the Settings General page. A CAS processor and madVR are not bundled.

v1.2 is published. After that, a workflow each Monday at 10:00 JST publishes the lowest unpublished draft. Development continues ahead, and at least two drafts stay queued. Planned dates: v1.3 on 2027-01-04, v1.4 on 2027-01-11, v1.5 on 2027-01-18, v1.6 on 2027-01-25, v1.7 on 2027-02-01, v1.8 on 2027-02-08, v1.9 on 2027-02-15, and v2.0 (libplacebo) on 2027-02-22.

## v1.2

- Write a minidump on crash, in addition to the existing `.exception.log`.
- Add automated smoke tests in CI: program version, language-pack DLLs, and each plugin's interface version.
- Continue bug fixes, optimization, and slimming.

## v1.3

- Fix HiDPI and per-monitor DPI so fonts, toolbars, and dialogs stay the right size when the window moves between monitors with different scaling.
- Continue bug fixes, optimization, and slimming.

## v1.4

- Optional update check: after startup, ask whether to look at GitHub Releases. The default is not to check the network.
- Continue bug fixes, optimization, and slimming.

## v1.5

- Redesign the UI. Every control has to justify its existence, and duplicate actions should be removed.
- Keep the interaction clean: clear layout, enough spacing, consistent type, short subtle animation, sensible defaults, rounded modern controls, and dark mode.
- Where it genuinely helps readability and balance, use the golden ratio (φ ≈ 1.618) as a layout principle: panel or sidebar versus content at about 38.2% / 61.8%, default dialog and window aspect ratios, and a spacing and type scale derived from φ (for example 8px × φ^n, rounded to the pixel grid). Control-panel versus video-area proportions follow the same base units, scaled for DPI and rounded to device pixels. The 16:9 video area stays 16:9. Do not force φ where it would hurt usability. Details are in `docs/design-v1.5.md`.
- Use only GPL-2.0-compatible assets, such as MIT, Apache, CC0, or OFL. Lucide, Phosphor, Fluent UI System Icons, and Inter are acceptable. Modifying those open-source icons, fonts, and sounds to reach an Apple-like look is allowed and encouraged: for example, adjust stroke weight, corner radii, proportions, fills, and colors of Lucide, Phosphor, or Fluent icons toward an SF Symbols style, and tune font weights and spacing. Follow each license's modification terms: keep the notices, and if an OFL font has a Reserved Font Name, rename the modified font. Do not use Apple SF Symbols, SF fonts, or other assets that cannot be redistributed, and do not trace or copy Apple's actual artwork. Record sources and licenses in NOTICE.

## v1.6

- First-run setup wizard for the tuner, channel scan, and decoder. Language choice stays on the first-run chooser and the General page.
- Continue bug fixes, optimization, and slimming.

## v1.7

- Import settings and channels from original TVTest.
- Continue bug fixes, optimization, and slimming.

## v1.8

- Provide an installer in addition to the zip. The zip remains available.
- Continue bug fixes, optimization, and slimming.

## v1.9

- ARM64 build.
- Finish remaining bug fixes, optimization, and slimming before v2.0.

## v2.0

- A libplacebo-based DirectShow renderer. This is later, separate work, and is not part of v1.x.

</details>

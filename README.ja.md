# TVTest-Multilang

TVTest-Multilang v2.0 は [TVTest](https://github.com/DBCTRADO/TVTest) の独立したオープンソースフォークです。上流の機能を保ったまま、日本語・簡体字中国語・英語の言語パックを追加しています。

このリリースは TVTest 0.10.0（build 261205）、上流コミット `53a17ddecc545a26cf26cf63afe4e0a65d968c6a`（2026-12-05）を基にしています。TVTest の作者は DBCTRADO です。このリポジトリは上流の公式リリースではありません。

[English](README.md) | [简体中文](README.zh-CN.md) | [日本語](README.ja.md)

インストールと使い方: [日本語ガイド](docs/guide/ja.md) | [简体中文指南](docs/guide/zh-CN.md) | [English guide](docs/guide/en.md)

ロードマップ: [docs/ROADMAP.md](docs/ROADMAP.md)

## 上流との違い

- 日本語 UI は `TVTest.exe` に内蔵され、欠落時のフォールバックになります。
- 簡体字中国語と英語は、実行ファイルと同じフォルダのリソース DLL `TVTest_zh-CN.dll` と `TVTest_en.dll` で提供します。リソース ID は日本語リソースと同じです。
- 訳のない文字列は日本語に戻ります。
- 言語がまだ保存されていない初回起動では、日本語 / 简体中文 / English の選択ダイアログを表示します。既定値は Windows の UI 言語です。
- その後の言語変更は、設定ダイアログの「一般」ページだけで行えます。表示言語の変更は再起動後に反映され、すぐに再起動するか尋ねます。
- `/uilang ja`、`/uilang zh-CN`、`/uilang en`、`/uilang auto` は引き続き使え、保存済み設定より優先されます。
- クラッシュ修正、安全でない終了経路の修正、一部のホットパス改善を含みます。
- 再配布できるプラグインのソースを含め、プラグインの説明は TVTest の表示言語に従います。

右クリックメニューやメニューバーに言語メニューは追加していません。

## ダウンロードとインストール

Releases から `TVTest-Multilang-v2.0-x64.zip` を入手し、書き込み可能なフォルダへ展開します。次のファイルが必要です。

- `TVTest.exe`
- `TVTest_Image.dll`
- `TVTest_zh-CN.dll`
- `TVTest_en.dll`
- `Plugins\` 内のプラグイン
- `Codecs\` 内の LAV Filters、MPC Video Renderer、libplacebo
- `install_codecs.cmd` と `uninstall_codecs.cmd`

TVTest は実行ファイルと同じ場所に `TVTest.ini` を書き込みます。

最初の再生の前に `install_codecs.cmd` を実行し、管理者の確認を許可してください。スクリプトは `regsvr32` で x64 の LAV Video Decoder、LAV Audio Decoder、LAV Splitter、MPC Video Renderer を登録します。Windows がすでにそのフィルタをこのフォルダ以外のコピーへ向けている場合、既存の登録はそのまま残します。`uninstall_codecs.cmd` は、このパッケージを指している登録だけを解除します。これらのスクリプトはセキュアブートやドライバ署名を変更しません。

フィルタが未登録のあいだ、TVTest は利用できる別のデコーダを使い、レンダラは EVR に戻します。

既定の再生は、MPEG-2、H.264、HEVC に LAV Video Decoder を使い、その TVTest のセッションで D3D11 ハードウェアデコードを有効にし、LAV Audio Decoder と MPC Video Renderer を使います。同じ選択は `Codecs\presets\TVTest.mpcvr.ini` にあります。LAV Audio Decoder を使う場合、TVTest 内蔵のデュアルモノラルと S/PDIF の設定は、内蔵音声デコーダを使っているときだけ働きます。

このパッケージに madVR は含めていません。そのライセンスはこのパッケージでの再配布を認めておらず、madVR をダウンロードしたり PC へ配置したりするツールも禁じています。madVR を自分でインストールして登録したあと、TVTest のレンダラ一覧に madVR が出ます。

このパッケージに CAS 処理プラグインは含まれていないため、暗号化されたテレビ放送をそのまま視聴することはできません。詳しくは下の「CAS 処理」を参照してください。

## 言語の切り替え

1. 設定を開きます。
2. 「一般」ページを開きます。
3. 日本語、简体中文、English、またはシステムに従う、を選びます。
4. 表示言語が変わる場合は、再起動の確認に従います。

起動時に指定することもできます。

```text
TVTest.exe /uilang ja
TVTest.exe /uilang zh-CN
TVTest.exe /uilang en
```

## 翻訳の追加

新しい言語は、`TVTest_fr.dll` のようなリソース DLL を 1 つ追加するだけです。形式は [CONTRIBUTING.ja.md](CONTRIBUTING.ja.md) を参照してください。

## ビルド

Visual Studio 2019 16.11 以降と、「C++ によるデスクトップ開発」ワークロードが必要です。

```bat
git submodule update --init --recursive
msbuild src\LibISDB\Projects\LibISDB.sln /m /p:Configuration=Release /p:Platform=x64
msbuild src\TVTest.sln /m /p:Configuration=Release /p:Platform=x64
msbuild plugins\Samples.sln /m /p:Configuration=Release /p:Platform=x64
msbuild plugins\TVCaptionZh\TVCaptionZh.vcxproj /m /p:Configuration=Release /p:Platform=x64
```

出力は `src\x64\Release\` です。言語パックのプロジェクトが `TVTest_zh-CN.dll` と `TVTest_en.dll` も生成します。`TVCaptionZh.tvtp` は `plugins\TVCaptionZh\build\x64\Release\` に出力されます。

## プラグイン

ソースから取り込んだもの:

- 上流 SDK サンプル: AutoSnapShot、DiskRelay、Equalizer、GamePad、HDUSRemocon、LogoList、MemoryCapture、MiniProgramGuide、PacketCounter、SignalGraph、SleepTimer、SpectrumAnalyzer、TSInfo、TunerPanel
- xtne6f の TvtPlay と TVCaptionMod2（ソースを収録。画面は TVTest の言語に合わせる）
- otya128 の TVTDataBroadcastingWV2（MIT。ソースを収録。画面は TVTest の言語に合わせる）
- TVCaptionZh（GPL-2.0-or-later。ソースを収録。画面は TVTest の言語に合わせる）。このプラグインは訳文だけを表示し、日本語原文は字幕プラグインが表示します。初回の有効化で翻訳先を尋ねます。選択肢は簡体字中国語、繁体字中国語、英語、韓国語です。同梱の `TVCaptionZh.ini` はその言語をあらかじめ書かず、API キーも含みません。

含めていないもの:

- CasProcessor、TvCas、および B25/B1 などの CAS モジュール。下の「CAS 処理」を参照してください。
- NicoJK: リポジトリに明示的な再配布ライセンスがありません。

## CAS 処理

このリポジトリとリリースの zip に、CAS 処理プラグインは含まれていません。必要な場合は、利用者が別途入手してください。

- [CasProcessor](https://github.com/tsukumijima/CasProcessor)
- [TvCas](https://github.com/tsukumijima/TvCas)
- [DTV-Builds](https://github.com/tsukumijima/DTV-Builds)

そのプラグインを使う場所で適用される法令の遵守は、利用者の責任です。

## クレジット

- TVTest-Multilang の作者：郭知秋、Grok Bot
- 上流プロジェクト: [DBCTRADO/TVTest](https://github.com/DBCTRADO/TVTest)
- TVTest の作者およびメンテナ: デジタル放送総合技術研究開発機構（[DBCTRADO](https://github.com/DBCTRADO)）
- オリジナル BonTest の作者: 拡張ツール中の人 氏
- BonTest 改造版の作者: Meru-co 氏
- プラグイン作者: TVTest SDK サンプル、xtne6f、otya128、TVCaptionZh の作者
- 上流 README と `doc/` に記載された第三者ライブラリの作者

## デコーダ、レンダラ、ライセンス

TVTest-Multilang 自体は GNU General Public License v2.0 or later です。[LICENSE](LICENSE) と [doc/License.txt](doc/License.txt) を参照してください。上流の著作権表示は保持しています。

リリースの zip には、別個のプログラムも同梱しています。

- LAV Filters 0.83、GPL-2.0-or-later。ライセンスは `Codecs\LAVFilters\COPYING`。ソース: https://github.com/Nevcairiel/LAVFilters/tree/0.83
- MPC Video Renderer 0.11.1.2636、GPL-3.0。ライセンスは `Codecs\MPCVideoRenderer\LICENSE.txt`。ソース: https://github.com/Aleksoid1978/VideoRenderer/tree/0.11.1
- libplacebo 7.387.0、LGPL-2.1-or-later。改変していない MSYS2 UCRT64 ビルドを実行時に読み込みます。ライセンスとソースの案内は `Codecs\libplacebo\LICENSE.txt` と `Codecs\libplacebo\SOURCE.txt` です。
- madVR はここでは再配布しません。公式サイトから入手し、そのライセンスに従ってください。

バージョンと SHA-256 は `Codecs\VERSIONS.txt` にあります。

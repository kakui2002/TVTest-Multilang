# TVTest-Multilang

[English](README.md) | [简体中文](README.zh-CN.md) | [日本語](README.ja.md)

TVTest-Multilang は [DBCTRADO/TVTest](https://github.com/DBCTRADO/TVTest) 0.10.0 の多言語フォークです。TVTest は、Windows 上でデジタル放送の MPEG-2 TS 再生実装を研究するためのプログラムです。本フォークは上流の視聴機能を維持しつつ、日本語・簡体字中国語・英語の UI を追加します。

CAS 処理は実装されていないため、一般の暗号化されたテレビ放送を TVTest 単体で視聴することはできません。

## 機能

- TVTest 本体の日本語 / 簡体字中国語 / 英語 UI
- 日本語リソースは `TVTest.exe` に内蔵され、フォールバック言語として使われます
- 言語パックのリソース DLL: `TVTest_zh-CN.dll` と `TVTest_en.dll`
- 初回起動時の言語選択
- 設定ダイアログの「一般」ページでのみ UI 言語を切り替え
- 付属サンプルプラグインの日本語 / 簡体字中国語 / 英語 UI
- 上流 TVTest の再生、番組表、録画、キャプチャ、プラグイン機能

言語パック DLL が無い場合や、未翻訳の文字列がある場合は、内蔵の日本語テキストにフォールバックします。

## 動作環境とビルド要件

- Windows 7 / 8.1 / 10 / 11
- 実際の視聴には、チューナーに対応した BonDriver と映像デコーダ（MPEG-2 / H.264 / H.265）が必要です
- ソースからビルドする場合:
  - Visual Studio 2019 Update 10 以降（C++20）、または Visual Studio 2022 / 2026
  - Windows 11 SDK
  - サブモジュールに対応した Git

必要なサードパーティライブラリは、本リポジトリまたは [LibISDB](https://github.com/DBCTRADO/LibISDB) サブモジュールに含まれています。

## ビルド

サブモジュール込みで clone します。

```bat
git clone --recursive https://github.com/kakui2002/TVTest-Multilang.git
cd TVTest-Multilang
```

サブモジュール無しで clone した場合:

```bat
git submodule update --init --recursive
```

先に LibISDB を、TVTest と同じ構成 / プラットフォームでビルドします。

```bat
msbuild src\LibISDB\Projects\LibISDB.sln /p:Configuration=Release /p:Platform=x64 /m
```

続いて TVTest のソリューションをビルドします。ソリューション全体をビルドすると、`TVTest_Image.dll`、言語パック DLL プロジェクト、および `src\TVTest.sln` 内の他プロジェクトもビルドされます。

```bat
msbuild src\TVTest.sln /p:Configuration=Release /p:Platform=x64 /m
```

任意: サンプルプラグインのビルド

```bat
msbuild sdk\Samples\Samples.sln /p:Configuration=Release_static /p:Platform=x64 /m
```

Help プロジェクト（`TVTest.chm`）には HTML Help Workshop、または Visual Studio の MFC コンポーネントが必要です。

x64 Release の代表的な出力:

- `src\x64\Release\TVTest.exe`
- `src\x64\Release\TVTest_Image.dll`
- `src\x64\Release\TVTest_zh-CN.dll`
- `src\x64\Release\TVTest_en.dll`

GitHub Actions は `windows-latest` 上で同じ x64 Release 構成をビルドし、成果物をアップロードします。

## インストール

1. [Releases](https://github.com/kakui2002/TVTest-Multilang/releases) からリリース zip を入手するか、ローカルビルドの成果物をコピーします。
2. 書き込み可能なフォルダへ配置します。`Program Files` は避けてください。
3. 次のファイルを同じ場所に置きます。
   - `TVTest.exe`
   - `TVTest_Image.dll`
   - `TVTest_zh-CN.dll` と `TVTest_en.dll`（中国語 / 英語 UI に必要）
   - `TVTest.style.ini`、`TVTest.search.ini`、`TVTest.tuner.ini`、`TVTest_Logo.bmp`
   - `Plugins\` の `*.tvtp`
   - `Themes\` の `*.httheme`
4. 対応する BonDriver を `TVTest.exe` と同じフォルダへコピーします。
5. `TVTest.exe` を起動します。初回起動時に日本語、簡体字中国語、英語のいずれかを選びます。
6. 後から言語を変える場合は、設定を開き「一般」ページで切り替えます。

起動には少なくとも `TVTest.exe` と `TVTest_Image.dll` が必要です。言語パック DLL が無い場合、UI は日本語のままです。

再生、番組表、録画の詳細は上流マニュアル [doc/TVTest.txt](doc/TVTest.txt) を参照してください。

## 言語と翻訳

- 初回起動: 言語選択
- 以降: 設定 → 一般
- パック欠落や未翻訳文字列: 日本語へフォールバック

翻訳の追加や修正は [CONTRIBUTING.ja.md](CONTRIBUTING.ja.md) を参照してください。

## クレジット

- 上流プロジェクト: [DBCTRADO/TVTest](https://github.com/DBCTRADO/TVTest)
- TVTest の作者およびメンテナ: デジタル放送総合技術研究開発機構（[DBCTRADO](https://github.com/DBCTRADO)）
- オリジナル BonTest の作者: 拡張ツール中の人 氏
- BonTest 改造版の作者: Meru-co 氏
- LibISDB および関連ライブラリ: 上流 README と [doc/TVTest.txt](doc/TVTest.txt) を参照

本リポジトリは非公式の多言語フォークです。フォーク固有の問題は本リポジトリへ、上流 TVTest の問題は [DBCTRADO/TVTest](https://github.com/DBCTRADO/TVTest) へ報告してください。

## ライセンス

TVTest-Multilang は上流 TVTest と同じ GNU General Public License v2.0 or later（GPL-2.0-or-later）で提供されます。

詳細は [LICENSE](LICENSE) および [doc/License.txt](doc/License.txt) を参照してください。

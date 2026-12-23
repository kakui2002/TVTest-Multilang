# 貢献について

[English](CONTRIBUTING.md) | [简体中文](CONTRIBUTING.zh-CN.md) | [日本語](CONTRIBUTING.ja.md)

## 翻訳ガイド

日本語がソース言語で、`TVTest.exe` に残します。

言語パックは `TVTest.exe` と同じフォルダに置くリソース専用 DLL です。

| 言語 | ファイル |
| --- | --- |
| 簡体字中国語 | `TVTest_zh-CN.dll` |
| 英語 | `TVTest_en.dll` |

DLL には `src/TVTest.rc` と同じダイアログ、メニュー、文字列リソース ID が必要です。欠けているリソースは実行ファイル内の日本語リソースにフォールバックします。

### ファイル

- `src/TVTest.rc`: 日本語のダイアログ、メニュー、組み込み文字列
- `src/UiStrings_ja.rc`: ソースから移した日本語文字列。ID は 40000 から
- `src/TVTest.zh-CN.rc` と `src/UiStrings_zh-CN.rc`: 簡体字中国語
- `src/TVTest.en.rc` と `src/UiStrings_en.rc`: 英語
- `src/Lang/TVTestLang.vcxproj` と `src/Lang/TVTest_en.vcxproj`: `/NOENTRY` でビルドするリソース専用 DLL プロジェクト

### 既存訳の修正

1. 対象言語の `.rc` でリソース ID を探します。
2. 引用符内の UI テキストだけを変更します。訳文が明らかに長くない限り、リソース ID、レイアウト、アクセスキーは変えません。
3. `(&S)` のようなアクセスキーと、`{}`、`{:#04x}` のような書式指定子は維持します。
4. 言語パック DLL を再ビルドし、`TVTest.exe` と同じフォルダへ置いて、その言語で起動して確認します。

### 言語の追加

1. `src/TVTest.en.rc` を `src/TVTest.<lang>.rc` にコピーし、UI テキストを翻訳します。
2. `src/UiStrings_en.rc` を `src/UiStrings_<lang>.rc` にコピーし、文字列テーブルを翻訳します。すべての ID を残します。
3. 出力名が `TVTest_<lang>.dll` のリソース専用 DLL プロジェクトを追加します。
4. `src/Localization.cpp` の `ParseUILanguage` と言語ローダーに、新しい ID とファイル名を追加します。
5. 右クリックメニューやメニューバーに言語メニューは追加しません。言語選択は設定の「一般」ページ、初回起動時の選択、`/uilang` に置きます。

ARIB テーブル、INI キー、ファイル名、プロトコル識別子は翻訳しないでください。

中国語ダイアログは Microsoft YaHei UI、英語ダイアログは Segoe UI を使います。翻訳後、ラベルが切れていないか確認してください。

プラグインの説明も TVTest の表示言語に従います。プラグイン訳を直すときは、プラグインのリソース ID を変えないでください。

## コード

変更を送る前に `Release|x64` をビルドしてください。上流履歴をマージ可能なまま保ち、取り込んだ TVTest のコミットは書き換えないでください。

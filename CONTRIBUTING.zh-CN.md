# 参与贡献

[English](CONTRIBUTING.md) | [简体中文](CONTRIBUTING.zh-CN.md) | [日本語](CONTRIBUTING.ja.md)

## 翻译说明

日语是源语言，保留在 `TVTest.exe` 中。

语言包是放在 `TVTest.exe` 旁边的纯资源 DLL：

| 语言 | 文件 |
| --- | --- |
| 简体中文 | `TVTest_zh-CN.dll` |
| 英语 | `TVTest_en.dll` |

DLL 必须包含与 `src/TVTest.rc` 相同的对话框、菜单和字符串资源 ID。缺少的资源会回退到可执行文件中的日语资源。

### 文件

- `src/TVTest.rc`：日语对话框、菜单和内置字符串
- `src/UiStrings_ja.rc`：从源文件移出的日语字符串，ID 从 40000 起
- `src/TVTest.zh-CN.rc` 与 `src/UiStrings_zh-CN.rc`：简体中文
- `src/TVTest.en.rc` 与 `src/UiStrings_en.rc`：英语
- `src/Lang/TVTestLang.vcxproj` 与 `src/Lang/TVTest_en.vcxproj`：使用 `/NOENTRY` 构建的纯资源 DLL 工程

### 修正现有译文

1. 在对应语言的 `.rc` 文件中找到资源 ID。
2. 只改引号中的界面文本。除非译文明显更长，否则不要改资源 ID、布局和加速键。
3. 保留 `(&S)` 这类加速键，以及 `{}`、`{:#04x}` 这类格式占位符。
4. 重新构建语言包 DLL，把它放到 `TVTest.exe` 旁边，并用该语言启动检查。

### 添加新语言

1. 将 `src/TVTest.en.rc` 复制为 `src/TVTest.<lang>.rc`，翻译界面文本。
2. 将 `src/UiStrings_en.rc` 复制为 `src/UiStrings_<lang>.rc`，翻译字符串表，并保留每一个 ID。
3. 增加输出名为 `TVTest_<lang>.dll` 的纯资源 DLL 工程。
4. 在 `src/Localization.cpp` 的 `ParseUILanguage` 和语言加载逻辑中加入新的 ID 与文件名。
5. 不要在右键菜单或菜单栏加入语言菜单。语言选择只放在设置「常规」页、首次启动选择框和 `/uilang`。

不要翻译 ARIB 表、INI 键、文件名或协议标识符。

中文对话框使用 Microsoft YaHei UI，英语对话框使用 Segoe UI。翻译后请检查标签是否被裁切。

插件说明也应跟随 TVTest 的界面语言。修正插件译文时，保持插件资源 ID 不变。

## 代码

提交前请构建 `Release|x64`。保持上游历史可合并：不要改写已导入的 TVTest 提交。

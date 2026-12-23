# 参与翻译

[English](CONTRIBUTING.md) | [简体中文](CONTRIBUTING.zh-CN.md) | [日本語](CONTRIBUTING.ja.md)

感谢协助 TVTest-Multilang。本文简要说明如何添加或修正日语、简体中文和英语界面文本。

## 语言

- 日语（`ja`）内置于 `TVTest.exe`，并作为回退语言。
- 简体中文（`zh-CN`）位于 `TVTest_zh-CN.dll`。
- 英语（`en`）位于 `TVTest_en.dll`。
- 附带示例插件使用相同的三种语言。

## 如何添加或修正翻译

1. 在资源脚本或插件资源中找到日语原文。除非译文明显更长、必须调整布局，否则不要改资源 ID、对话框布局和加速键（`&`）。
2. 更新同一 ID 对应的简体中文或英语资源。
3. 保留 `%s`、`%d`、`%u`、`%1` 等格式占位符，以及 `\n` 等转义序列。
4. 不要翻译写入 INI、用作命令 ID，或与广播数据比较的标识符。
5. 重新构建语言包 DLL（或插件），并用该语言启动 TVTest 检查。
6. 若仍显示日语，请确认 DLL 与 `TVTest.exe` 位于同一目录，且资源 ID 与日语原文一致。

## 拉取请求

- 请写明语言以及改动的界面。
- 尽量把纯翻译改动与无关代码改动分开。
- 若无法自行修补措辞问题，请提交[翻译问题](https://github.com/kakui2002/TVTest-Multilang/issues/new?template=translation.yml)。

## 许可证

提交贡献即表示你同意该译文按本项目相同的 GPL-2.0-or-later 提供。

# Changelog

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

# Changelog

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

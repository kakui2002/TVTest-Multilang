# Changelog

## 1.0 - 2026-12-27

TVTest-Multilang v1.0 is the first official release of this fork. It is based on TVTest 0.10.0 (build 261205).

- Show the project version as v1.0 in About, the startup log, and the executable version resource, and keep the upstream base visible as TVTest 0.10.0.
- Make plugin UI language follow `/uilang`, `/ini`, and the first-run language choice. Save `UILanguage` as soon as the first-run chooser is accepted.
- Read `TVCaptionZh.ini` as UTF-8, including non-ASCII values such as the font name.
- Keep TVCaptionZh translation-only. An unknown or Japanese target no longer becomes Simplified Chinese, and the first-enable chooser no longer preselects a language.
- Release TVCaptionZh overlay windows if plugin startup fails, and skip caption drawing when the overlay bitmap cannot be created.
- Accept a UTF-8 BOM or an extra UTF-16 BOM when reading TVTest ini files, while still writing UTF-16 LE with a single BOM.
- Remove leftover source fragments from the plugin translation table, and translate the remaining TVCaptionZh log and status strings.
- Widen the General-page language label and several TVCaptionZh settings controls so translated text is less likely to clip.
- Correct the unused `SetDlgItemInt64` signed/unsigned conversion.
- Keep TVCaptionZh Japanese log text Japanese, ignore a translation after the caption generation changes, and require an OpenAI key before that backend is used.
- Fix the CyberLink decoder warning so it only appears for the default renderer, and ignore an empty renderer selection.
- Restore the Japanese favorites label used for program-guide coloring, and translate leftover Chinese/Japanese UI strings.
- Package `HDUSRemocon_KeyHook.dll`, TVTDataBroadcastingWV2 web resources, and the usage guides in the release zip.
- Credit the TVTest-Multilang authors as 郭知秋 and Grok Bot in About, the READMEs, and version resources, while keeping the upstream TVTest copyright notices.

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

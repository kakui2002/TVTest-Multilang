# TVTest-Multilang installation and usage

[English](en.md) | [简体中文](zh-CN.md) | [日本語](ja.md)

This guide describes how to install and use TVTest-Multilang. It follows the release package from this repository, including the multilingual interface, the bundled decoder and renderer, and the plugins built here.

The chapter order is inspired by tsukumijima's article [TVTest 0.10.0 最新版本的安装与使用](https://blog.tsukumijima.net/article/tvtest-usage/). The text, steps, and screenshots were written for TVTest-Multilang. They do not reuse that article's wording or images.

The Simplified Chinese guide is the most complete edition: [zh-CN.md](zh-CN.md).

## Contents

1. [What this is](#what-this-is)
2. [Differences from upstream and DTV-Builds](#differences-from-upstream-and-dtv-builds)
3. [Download and check the SHA-256](#download-and-check-the-sha-256)
4. [Where to extract](#where-to-extract)
5. [Register the decoder and renderer](#register-the-decoder-and-renderer)
6. [Optional: madVR](#optional-madvr)
7. [BonDriver](#bondriver)
8. [Card reader](#card-reader)
9. [CAS processor plugin](#cas-processor-plugin)
10. [First launch and initial settings](#first-launch-and-initial-settings)
11. [Channel scan](#channel-scan)
12. [Settings dialog](#settings-dialog)
13. [Plugins](#plugins)
14. [Updating without losing settings](#updating-without-losing-settings)
15. [Troubleshooting](#troubleshooting)
16. [Filing an issue](#filing-an-issue)

## What this is

TVTest-Multilang is an independent open-source fork of [DBCTRADO/TVTest](https://github.com/DBCTRADO/TVTest) 0.10.0. It keeps upstream viewing, the program guide, recording, capture, and plugin support, and adds Japanese, Simplified Chinese, and English UI languages.

The fork is based on upstream commit `53a17ddecc545a26cf26cf63afe4e0a65d968c6a`. TVTest was written by DBCTRADO. This repository is not an official upstream release, and it is not a rebuild of DTV-Builds.

The release package is for Windows x64. Japanese UI resources stay in `TVTest.exe`. Simplified Chinese and English come from `TVTest_zh-CN.dll` and `TVTest_en.dll`. A missing language-pack DLL or an untranslated string falls back to Japanese.

![Language chooser on first launch](images/first-launch-chooser.png)

## Differences from upstream and DTV-Builds

Compared with unmodified upstream TVTest, this fork adds:

- A UI that can switch among Japanese, Simplified Chinese, and English.
- A language chooser on first launch, when no language has been saved.
- Later language changes only on the Settings **General** page. There is no language menu on the context menu or the menu bar.
- TVCaptionZh, which shows only the translation. Japanese captions stay with the caption plugin.
- No assembly sources, MASM/NASM build steps, or inline `__asm`. Those calculations are portable C++ or compiler intrinsics.
- An MSVC x64 Release build. GitHub Actions uses the same projects.

Compared with [DTV-Builds](https://github.com/tsukumijima/DTV-Builds):

- This repository publishes its own TVTest-Multilang build, not the DTV-Builds archive.
- The package includes LAV Filters 0.83 and MPC Video Renderer 0.11.1.2636, registered by `install_codecs.cmd`.
- The package does not include madVR, a CAS processor plugin, a BonDriver, or a tuner driver.
- NicoJK is omitted because its repository has no explicit redistribution license.

## Download and check the SHA-256

Download `TVTest-Multilang-x64.zip` from [Releases](https://github.com/kakui2002/TVTest-Multilang/releases). The `v0.10.0-ml.2` release notes list the SHA-256 of that zip. Check the hash before you extract the file.

In PowerShell:

```powershell
Get-FileHash .\TVTest-Multilang-x64.zip -Algorithm SHA256
```

Compare the printed hash with the release notes, character by character. If they differ, do not use the file. Download it again. The hash changes whenever the release asset is replaced, so use the notes for the version you downloaded.

At the time of writing, the `v0.10.0-ml.2` hash is:

```text
7f0c067f764fc767e8d1fbd1247f700586dce979fb6804f2b7db5cc1ebc33225
```

If the release page shows a newer value, use the release page.

<!-- TODO: Add a user screenshot of the release page and the hash check. -->

## Where to extract

Extract the zip to a folder the current user can write. Do not use `C:\Program Files` or `C:\Program Files (x86)`. Those locations can prevent TVTest from writing `TVTest.ini` and plugin settings next to the program.

A clear location is `C:\DTV\TVTest`. After extraction, that folder should contain:

- `TVTest.exe`
- `TVTest_Image.dll`
- `TVTest_zh-CN.dll`
- `TVTest_en.dll`
- `Plugins\`
- `Codecs\`
- `install_codecs.cmd` and `uninstall_codecs.cmd`

TVTest writes its settings beside `TVTest.exe`. You can move the whole folder, but run the codec registration script again afterward, because the registration stores the full path that was used at the time.

<!-- TODO: Add a user screenshot of the extracted folder. -->

## Register the decoder and renderer

Before the first playback, run `install_codecs.cmd` from the extracted folder as administrator and accept the User Account Control prompt. The script calls `Codecs\install_codecs.ps1` and registers these x64 components from this package with `regsvr32`:

- LAV Video Decoder
- LAV Audio Decoder
- LAV Splitter
- MPC Video Renderer

If Windows already points a filter of the same name at a copy outside this folder, the script leaves that registration alone. `uninstall_codecs.cmd` removes only registrations that point back into this package. These scripts do not change Secure Boot or driver signing.

Until the filters are registered, TVTest falls back to another available decoder and to EVR.

The default playback choices are in `Codecs\presets\TVTest.mpcvr.ini`: LAV Video Decoder for MPEG-2, H.264, and HEVC, LAV Audio Decoder for audio, and MPC Video Renderer. Before the first launch, you can copy that file to `TVTest.ini` in the program folder. If `TVTest.ini` already exists, merge only the `[Settings]` keys. Do not replace the whole file.

While LAV Audio Decoder is in use, TVTest's built-in dual-mono and S/PDIF controls apply only after you switch back to the built-in audio decoder.

Versions, licenses, and source links are in `Codecs\VERSIONS.txt`.

<!-- TODO: Add a user screenshot of the install_codecs.cmd administrator prompt and the success result. -->

## Optional: madVR

madVR is not in this package. Its license does not allow redistribution here, and it forbids a tool that downloads or places madVR on a PC.

`Codecs\download_madvr.cmd` asks for consent and then opens the official site. Download, install, and register madVR yourself. After that, TVTest offers madVR in the renderer list. `Codecs\presets\TVTest.madvr.ini` selects madVR. If madVR is not installed, keep using MPC Video Renderer.

## BonDriver

TVTest receives a transport stream through a BonDriver. This repository and the release zip do not include a BonDriver or a tuner driver.

Create a `BonDriver` folder under the program folder and put the drivers you use there, so they are not mixed with `TVTest.exe`. Then open the Settings **General** page, set the BonDriver search folder to that `BonDriver` directory, and restart TVTest.

Prepare the file that matches the source. Use the names from the driver you actually obtained:

- Terrestrial: the tuner vendor's driver, or the BonDriver named by that model's documentation.
- BS/CS: the satellite BonDriver for the same tuner. Some models use separate files for terrestrial and satellite.
- Some PLEX and Digibest tuners can use the WinUSB driver and matching BonDriver from [px4_drv](https://github.com/nns779/px4_drv). Check that project's own notes. This repository does not include those drivers.
- Playing a local recording with TvtPlay needs a BonDriver that can open a file, commonly `BonDriver_Pipe.dll`. That file comes from the TvtPlay sources. The current release includes `TvtPlay.tvtp` only. To play recordings, build or obtain a `BonDriver_Pipe.dll` that matches x64 TVTest and put it in the BonDriver search folder.

The driver architecture must match TVTest. This package is 64-bit, so the BonDriver must be 64-bit too.

<!-- TODO: Add a user screenshot of the BonDriver folder and the General-page search path. -->

## Card reader

Before an encrypted channel can be handled, Windows needs to see the card reader. This section only covers whether the reader is recognized. It does not describe how encrypted programs are processed.

For an external USB reader:

1. Connect the reader to the PC.
2. Open Device Manager and confirm that the reader appears under smart card readers, with no warning icon.
3. While you use an external reader, do not place a replacement `WinSCard.dll` or `WinSCard.ini` next to `TVTest.exe`. The smart card interface that ships with Windows talks to readers that Windows already recognizes.

Some tuners have an internal reader. Windows does not always treat that reader as an ordinary USB device. Those products sometimes ship a dedicated `WinSCard.dll` and `WinSCard.ini` with the driver. After those files are placed in the program folder, that library talks to the internal reader. Whether you need them is defined by the tuner or driver project's own documentation.

If a dedicated `WinSCard.dll` is present, TVTest usually sees only the reader that library points to. To switch to an external reader, move `WinSCard.dll` and `WinSCard.ini` out of the program folder, then check Device Manager again.

With the px4_drv WinUSB driver, the internal reader is usually unavailable. Use a separate external reader in that case.

<!-- TODO: Add a user screenshot of the card reader entry in Device Manager. Do not include a card number. -->

## CAS processor plugin

This repository and the release zip do not include CAS processing code or binaries, including CasProcessor, TvCas, and B25/B1 modules. Without a separately obtained CAS processor plugin, encrypted broadcast television cannot be viewed directly.

If you need one, obtain it yourself from these projects and follow their own documentation:

- [CasProcessor](https://github.com/tsukumijima/CasProcessor)
- [TvCas](https://github.com/tsukumijima/TvCas)
- [DTV-Builds](https://github.com/tsukumijima/DTV-Builds)

You are responsible for complying with the laws that apply where you use that plugin. This guide does not give descrambling steps.

## First launch and initial settings

Start `TVTest.exe`. If no language has been saved, choose 日本語, 简体中文, or English. The default follows the Windows UI language.

The initial settings dialog appears next. For this package's default playback, the useful choices are:

- BonDriver: select the matching BonDriver if it is already in the search folder. You can leave this empty and choose it later.
- MPEG-2, H.264, and H.265 decoders: `LAV Video Decoder`. If that name is missing, the filters are not registered yet.
- Audio: confirm `LAV Audio Decoder` later on the Audio page.
- Renderer: `MPC Video Renderer`.
- Recording folder: a writable folder with enough free space.

You can change these later in the settings dialog. Confirm the dialog to open the main window.

![Main window before a signal is available](images/main-window-en.png)

The picture above is the main window before a tuner and a signal are available. The status bar at the bottom shows the channel, volume, and error counts.

You can also set the language on the command line. That overrides the saved setting:

```text
TVTest.exe /uilang en
TVTest.exe /uilang zh-CN
TVTest.exe /uilang ja
TVTest.exe /uilang auto
```

<!-- TODO: Add a user screenshot of the initial settings dialog. -->

## Channel scan

After a BonDriver is selected and a signal is present, open the **Channel Scan** settings page, choose the tuning space, and start the scan. The scan reads channel names and services. After it finishes, the channel list can switch by station name.

Do not change the BonDriver or unplug the tuner during the scan. A weak signal can leave some channels out. Check the signal and error counts on the status bar, then scan again.

If terrestrial and BS/CS use different BonDrivers, scan each one.

<!-- TODO: Add a user screenshot of the channel scan page. -->

## Settings dialog

Right-click the main window and open Settings. The list on the left is the page list. The notes below cover the items that matter for this package. Options that are not mentioned can stay at their defaults.

![General page of the settings dialog](images/general-en.png)

### General

This page has the multiple-instance option, the default BonDriver, the BonDriver search folder, and the UI language. The language list is at the bottom. After a language change, accept the restart prompt if the displayed language will change.

If `/uilang` already set the language, this control is disabled.

### Display

The Display page controls the window appearance, whether the status bar and side bar are shown, and full-screen behavior. Leave the defaults until the picture is stable, then adjust them.

### Video

Choose the renderer and the MPEG-2, H.264, and H.265 decoders. After this package is registered, select LAV Video Decoder and MPC Video Renderer. madVR appears in the list only after you have installed and registered it yourself.

LAV Video Decoder uses D3D11 hardware decoding for that TVTest session. If a graphics driver causes a broken picture, turn hardware decoding off in LAV's own settings, or temporarily choose another decoder.

<!-- TODO: Add a user screenshot of the Video page. -->

### Audio

The default audio decoder is LAV Audio Decoder. TVTest's built-in dual-mono, S/PDIF, and some audio processing apply only with the built-in audio decoder. Switch back to the built-in decoder if you need those controls.

<!-- TODO: Add a user screenshot of the Audio page. -->

### OSD

The OSD is the text drawn over the picture when you change the channel or the volume. You can turn it on or off and change how long it stays and where it appears.

### Notification bar, status bar, and side bar

The notification bar is the strip at the top of the window. The status bar is the line at the bottom; you can choose items such as volume, signal, and error counts. The side bar is the button strip that appears when the pointer reaches the window edge.

### Menu

You can add, remove, and reorder context-menu items. Keep Settings, the channel list, and the plugin entries if you use them often.

### Panel

The panel is the information area docked to the window. It can show program information and plugin panels.

### Theme and colors

The package includes several themes under `Themes\`. Choose a theme first, then change individual colors if needed. Selecting the theme again restores its colors.

### Controls

This page sets mouse button and wheel actions, such as wheel volume and double-click full screen.

### Keyboard shortcuts

You can assign keys for channel changes, volume, full screen, recording, and plugin commands. A plugin command appears in the list after that plugin is enabled.

### Remote control

If a tuner or receiver can deliver remote-control buttons to Windows, assign them here. Unofficial drivers such as px4_drv usually do not provide the vendor remote. Skip this page if you have no remote.

### BonDriver settings

Options are stored separately for each BonDriver. The driver's own defaults are usually enough.

### Playback, recording, and capture

The Play page covers viewing behavior. The Record page sets the save folder, the file name, and whether extra data such as captions is written. TVTest can record while you watch. It does not start a timed recording from the program guide by itself. The Capture page sets the save location and format. PNG keeps more detail; JPEG makes a smaller file.

### Channel scan

See the previous section. Scan results are stored in the channel settings files in the program folder.

### EPG / program information and the program guide

These pages control how program information is acquired and how the guide is shown. The guide needs a finished channel scan, and the current BonDriver must be able to receive program information.

### Plugins

This page lists plugins in the `Plugins` folder. You can enable or disable them and open a plugin's own settings.

### TS processor

This page selects the plugin that processes the transport stream. This package does not include a CAS processor plugin, so an empty list is expected. After you obtain a plugin, place it in `Plugins` and select it here. Follow that plugin's own documentation for where its files go.

### Log

The Log page shows TVTest's runtime messages. Check it first when a BonDriver, decoder, or plugin fails to open.

### Captions and logos

Japanese captions are shown by a caption plugin such as TVCaptionMod2. TVCaptionZh draws only the translation. TVTest collects station logos while you watch and stores them in the program folder. Open these plugins from the Plugins page. Logo options are in the matching plugin or panel.

<!-- TODO: Add user screenshots of the OSD, status bar, and theme pages. -->

## Plugins

The `Plugins` folder in the release contains plugins built from source. Plugin descriptions and dialogs follow the TVTest UI language.

### TvtPlay

TvtPlay plays recorded files and provides playback controls. Enable it, then open a TS file with it. File playback needs a file BonDriver such as `BonDriver_Pipe.dll`; see the BonDriver section. Live viewing and file playback behave differently, so some people keep them separate.

### TVCaptionMod2

TVCaptionMod2 shows the Japanese captions in the broadcast. Leave it enabled when you want those captions. Its settings window follows the TVTest language.

### TVCaptionZh

TVCaptionZh is a translation plugin. It shows only the translation. Japanese originals stay with TVCaptionMod2.

The first time you enable it, if `Plugins\TVCaptionZh.ini` has no target language yet, the plugin asks which language to translate into. The choices are Simplified Chinese, Traditional Chinese, English, and Korean. If you cancel, that enable stays idle, and the plugin asks again the next time you enable it. The sample configuration does not preset a target language.

![Choosing the translation language on first enable](images/tvcaptionzh-chooser-en.png)

The settings window also follows the TVTest language. The Translation page selects the target language, and the preview on the right shows sample text in that language.

![TVCaptionZh settings window](images/tvcaptionzh-settings-en.png)

With no key filled in, the plugin tries keyless backends in order. Those backends are unofficial and may rate-limit or stop working. For more stable results, enter your own API key in the settings. Do not put a key in a configuration file you plan to share, and do not commit a key to the repository.

### TVTDataBroadcastingWV2

This is the data-broadcast plugin. After it is enabled, use the plugin's controls to show data broadcasting. If its own caption display and TVCaptionMod2 are both on, captions can overlap. For Japanese captions only, keep TVCaptionMod2 and turn off caption display in the data-broadcast plugin.

Network communication for data broadcasting is off by default. If you turn it on, some programs may send viewing-related data. Leave it off unless you specifically need that feature.

### NicoJK

NicoJK is not included in this repository or the release zip, because its repository has no explicit redistribution license. If you need it, check the license yourself and obtain it from its own release page. Viewing works without it.

### Other plugins

The package also includes upstream SDK samples such as AutoSnapShot, LogoList, SignalGraph, TSInfo, and SleepTimer. They are not required for viewing. Enable them from the plugin list when you want them.

## Updating without losing settings

Quit TVTest and back up the whole program folder before you update. Then extract the new version.

Do not overwrite files that you have built up yourself:

- `TVTest.ini`
- `TVTest.tuner.ini` and the channel settings produced by a scan
- Logo data, such as the `LogoData` folder and `LogoData.ini`
- `Plugins\TVCaptionZh.ini`
- `Plugins\TVCaptionMod2.ini`
- Other `Plugins\*.ini` files you have edited
- BonDrivers, card-reader libraries, and CAS plugins that you added

You can replace the program files: `TVTest.exe`, `TVTest_Image.dll`, the two language-pack DLLs, the `.tvtp` files in `Plugins`, and the `Codecs` folder. After replacing `Codecs`, run `install_codecs.cmd` again.

If a new version ships an updated sample configuration, compare it before merging. Do not replace an ini you already use with the sample file.

## Troubleshooting

**The program exits immediately, or Windows reports a missing DLL.**  
Confirm that extraction finished and that `TVTest_zh-CN.dll`, `TVTest_en.dll`, and `TVTest_Image.dll` are in the same folder as `TVTest.exe`. This package is a 64-bit program.

**The UI stays in Japanese.**  
Confirm that the matching language-pack DLL is present. You can also start with `/uilang en`. If the language control in Settings is disabled, the command line already selected the language.

**Initial settings do not list LAV Video Decoder or MPC Video Renderer.**  
Run `install_codecs.cmd` again as administrator. If the system already has another copy of the same filter, the script keeps that copy. In that case, choose the decoder and renderer that are actually available on the Video page.

**There is a picture but no sound, or the dual-mono option does nothing.**  
Check the audio decoder first. With LAV Audio Decoder, the built-in dual-mono and S/PDIF controls do not apply.

**The channel list is empty.**  
Check the BonDriver search folder, the driver architecture, and that the tuner driver is installed. Then run a channel scan.

**The error count on the status bar keeps rising.**  
Check the antenna, the signal level, and that the BonDriver matches the tuner. The encryption-related count rises when no CAS processor plugin is in use. That does not mean the decoder failed to install.

**An encrypted channel does not display.**  
This package does not include a CAS processor plugin. After Windows recognizes the card reader, you still need to obtain a CAS processor plugin yourself and follow local law.

**TVCaptionZh is enabled but shows no translation.**  
Confirm that a target language was chosen, that TVCaptionMod2 is showing Japanese captions, and that the network can reach the selected translation backend. If you cancel the first language choice, the plugin stays idle.

**Antivirus software blocks the downloaded program.**  
A locally built program is sometimes flagged by mistake. Check the SHA-256 on this page, and download only from this repository's Releases.

## Filing an issue

For problems in this fork, use the repository issue forms:

- [Bug report](https://github.com/kakui2002/TVTest-Multilang/issues/new?template=bug_report.yml)
- [Feature request](https://github.com/kakui2002/TVTest-Multilang/issues/new?template=feature_request.yml)
- [Translation issue](https://github.com/kakui2002/TVTest-Multilang/issues/new?template=translation.yml)

Include the version, the Windows version, the UI language, the BonDriver, the renderer, and the relevant lines from the Log page. Do not attach API keys, card information, or private recordings.

A problem that also happens in unmodified upstream TVTest belongs on [DBCTRADO/TVTest](https://github.com/DBCTRADO/TVTest/issues). Problems with a CAS plugin, a BonDriver, or a tuner driver belong to those projects.

## Credits

The chapter order was inspired by [tsukumijima's TVTest usage guide](https://blog.tsukumijima.net/article/tvtest-usage/). TVTest itself is developed by DBCTRADO. LAV Filters, MPC Video Renderer, and each plugin remain the work of their own authors.

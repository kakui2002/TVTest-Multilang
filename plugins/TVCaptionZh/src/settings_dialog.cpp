#include "settings_dialog.h"

#include "plugin_config.h"
#include "resource.h"
#include "translate_api.h"
#include "utf8.h"
#include "PluginLang.h"

#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>

#include <string>
#include <vector>

namespace tvc {
namespace {

constexpr int kTabCount = 4;

int TabForControl(int id) {
    if (id == IDC_TAB || id == IDC_APPLY || id == IDC_DEFAULTS || id == IDC_STATUS || id == IDOK || id == IDCANCEL
        || id == IDC_PREVIEW || id == IDC_LBL_PREVIEW) return -1;
    if (id == IDC_ENABLE || id == IDC_TRANSLATE || id == IDC_SHOWSTATUS || id == IDC_TARGETLANG
        || id == IDC_FOLLOW || id == IDC_AVOID || id == IDC_PREFER || id == IDC_AUTOSCALE
        || id == IDC_SCALEBASE || id == IDC_SPIN_SCALEBASE
        || (id >= IDC_LBL_GENERAL && id < IDC_LBL_DISPLAY)) return 0;
    if ((id >= IDC_ORDERMODE && id <= IDC_STRIPRUBY) || (id >= IDC_LBL_TRANSLATE && id < IDC_LBL_KEYS)
        || (id >= IDC_SPIN_COOLDOWN && id <= IDC_SPIN_CACHESIZE)) return 1;
    if ((id >= IDC_FONTNAME && id <= IDC_CAPTIONTIMEOUT) || (id >= IDC_LBL_DISPLAY && id < IDC_LBL_TRANSLATE)
        || (id >= IDC_SPIN_FONTSIZE && id <= IDC_SPIN_CAPTIONTIMEOUT)) return 2;
    if ((id >= IDC_DEEPLKEY && id <= IDC_OABASE) || (id >= IDC_LBL_KEYS && id < IDC_LBL_ADVANCED)
        || id == IDC_DEBUGLOG || id == IDC_OPENLOG || id == IDC_OPENINI
        || (id >= IDC_LBL_ADVANCED && id < IDC_LBL_ADVANCED + 8)) return 3;
    return -1;
}

struct Item {
    HWND hwnd = nullptr;
    int tab = -1;
};

struct Dlg {
    HWND hwnd = nullptr;
    HWND owner = nullptr;
    HINSTANCE inst = nullptr;
    std::wstring iniPath;
    void (*onApplied)(void*) = nullptr;
    void* ctx = nullptr;
    HFONT font = nullptr;
    HWND tooltip = nullptr;
    HBRUSH textBrush = nullptr;
    HBRUSH backBrush = nullptr;
    UINT dpi = 96;
    int tab = 0;
    bool saved = false;
    bool closed = false;
    PluginConfig cfg;
    uint32_t textColor = 0xFFFFFF;
    uint32_t backColor = 0x000000;
    std::wstring fontName = L"Microsoft YaHei UI";
    std::vector<Item> items;
    std::vector<BackendKind> order;
};

Dlg* g_dlg = nullptr;

UINT QueryDpi(HWND hwnd) {
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (user32) {
        using Fn = UINT(WINAPI*)(HWND);
        auto fn = reinterpret_cast<Fn>(GetProcAddress(user32, "GetDpiForWindow"));
        if (fn && hwnd) {
            UINT dpi = fn(hwnd);
            if (dpi >= 96) return dpi;
        }
    }
    HDC dc = GetDC(hwnd);
    int dpi = dc ? GetDeviceCaps(dc, LOGPIXELSX) : 96;
    if (dc) ReleaseDC(hwnd, dc);
    return dpi >= 96 ? static_cast<UINT>(dpi) : 96;
}

HFONT MakeUiFont(UINT dpi) {
    int height = -MulDiv(9, static_cast<int>(dpi), 72);
    const wchar_t* face = L"Yu Gothic UI";
    switch (GetPluginUILanguage()) {
    case PluginUILanguage::ChineseSimplified:
        face = L"Microsoft YaHei UI";
        break;
    case PluginUILanguage::English:
        face = L"Segoe UI";
        break;
    default:
        break;
    }
    HFONT font = CreateFontW(height, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                             OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                             DEFAULT_PITCH | FF_DONTCARE, face);
    if (!font) {
        font = CreateFontW(height, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                           OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                           DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    }
    return font;
}

std::wstring Utf8ToWideLocal(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring out(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), out.data(), n);
    return out;
}

std::string WideToUtf8Local(const std::wstring& w) {
    if (w.empty()) return {};
    int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), nullptr, 0, nullptr, nullptr);
    std::string out(static_cast<size_t>(n), '\0');
    WideCharToMultiByte(CP_UTF8, 0, w.c_str(), static_cast<int>(w.size()), out.data(), n, nullptr, nullptr);
    return out;
}

std::wstring WindowText(HWND hwnd) {
    int n = GetWindowTextLengthW(hwnd);
    std::wstring out(static_cast<size_t>(n), L'\0');
    if (n > 0) GetWindowTextW(hwnd, out.data(), n + 1);
    return out;
}

void SetText(HWND hwnd, const std::wstring& text) { SetWindowTextW(hwnd, text.c_str()); }

int ReadInt(HWND hwnd, int fallback) {
    BOOL ok = FALSE;
    int value = GetDlgItemInt(GetParent(hwnd), GetDlgCtrlID(hwnd), &ok, TRUE);
    return ok ? value : fallback;
}

void ApplyFont(Dlg* d, HWND hwnd) {
    if (d->font) SendMessageW(hwnd, WM_SETFONT, reinterpret_cast<WPARAM>(d->font), TRUE);
}

void SetCheck(Dlg* d, int id, bool on) {
    CheckDlgButton(d->hwnd, id, on ? BST_CHECKED : BST_UNCHECKED);
}

bool GetCheck(Dlg* d, int id) { return IsDlgButtonChecked(d->hwnd, id) == BST_CHECKED; }

void SetSpin(Dlg* d, int id, int value) { SetDlgItemInt(d->hwnd, id, value, TRUE); }

void ComboReset(HWND combo) { SendMessageW(combo, CB_RESETCONTENT, 0, 0); }

void ComboAdd(HWND combo, const wchar_t* text) { SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text)); }

void ComboSel(HWND combo, int index) { SendMessageW(combo, CB_SETCURSEL, index, 0); }

int ComboIndex(HWND combo) { return static_cast<int>(SendMessageW(combo, CB_GETCURSEL, 0, 0)); }

const wchar_t* BackendLabel(BackendKind kind) {
    switch (kind) {
    case BackendKind::DeepL: return PluginTranslate(L"DeepL 公式 API");
    case BackendKind::Azure: return L"Azure Translator";
    case BackendKind::GoogleCloud: return L"Google Cloud Translation";
    case BackendKind::Gemini: return L"Google Gemini";
    case BackendKind::DeepSeek: return L"DeepSeek";
    case BackendKind::OpenAI: return PluginTranslate(L"OpenAI 互換 API");
    case BackendKind::Edge: return PluginTranslate(L"Edge 翻訳（キー不要）");
    case BackendKind::GoogleWeb: return PluginTranslate(L"Google ウェブ翻訳（キー不要）");
    case BackendKind::DeepLWeb: return PluginTranslate(L"DeepL ウェブ翻訳（キー不要）");
    }
    return PluginTranslate(L"Edge 翻訳（キー不要）");
}

std::vector<BackendKind> AutoOrder() {
    return {BackendKind::DeepL, BackendKind::Azure, BackendKind::GoogleCloud, BackendKind::Gemini,
            BackendKind::DeepSeek, BackendKind::OpenAI, BackendKind::Edge, BackendKind::GoogleWeb,
            BackendKind::DeepLWeb};
}

std::vector<BackendKind> ManualOrder(const PluginConfig& cfg) {
    std::vector<BackendKind> order;
    auto add = [&](BackendKind kind) {
        for (BackendKind existing : order) if (existing == kind) return;
        order.push_back(kind);
    };
    if (cfg.backendSpec != "auto") add(cfg.backend);
    for (BackendKind kind : cfg.fallback) add(kind);
    for (BackendKind kind : AutoOrder()) add(kind);
    return order;
}

void FillOrderList(Dlg* d) {
    HWND list = GetDlgItem(d->hwnd, IDC_ORDERLIST);
    SendMessageW(list, LB_RESETCONTENT, 0, 0);
    bool automatic = ComboIndex(GetDlgItem(d->hwnd, IDC_ORDERMODE)) == 0;
    const std::vector<BackendKind>& order = automatic ? AutoOrder() : d->order;
    if (!automatic) d->order = order;
    for (BackendKind kind : (automatic ? AutoOrder() : d->order)) {
        int index = static_cast<int>(SendMessageW(list, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>(BackendLabel(kind))));
        SendMessageW(list, LB_SETITEMDATA, index, static_cast<LPARAM>(kind));
    }
    EnableWindow(list, automatic ? FALSE : TRUE);
    EnableWindow(GetDlgItem(d->hwnd, IDC_ORDERUP), automatic ? FALSE : TRUE);
    EnableWindow(GetDlgItem(d->hwnd, IDC_ORDERDOWN), automatic ? FALSE : TRUE);
}

void MoveOrder(Dlg* d, int delta) {
    HWND list = GetDlgItem(d->hwnd, IDC_ORDERLIST);
    int sel = static_cast<int>(SendMessageW(list, LB_GETCURSEL, 0, 0));
    int next = sel + delta;
    if (sel < 0 || next < 0 || next >= static_cast<int>(d->order.size())) return;
    std::swap(d->order[static_cast<size_t>(sel)], d->order[static_cast<size_t>(next)]);
    FillOrderList(d);
    SendMessageW(list, LB_SETCURSEL, next, 0);
}

void RefreshColorBrushes(Dlg* d) {
    if (d->textBrush) DeleteObject(d->textBrush);
    if (d->backBrush) DeleteObject(d->backBrush);
    d->textBrush = CreateSolidBrush(RGB((d->textColor >> 16) & 255, (d->textColor >> 8) & 255, d->textColor & 255));
    d->backBrush = CreateSolidBrush(RGB((d->backColor >> 16) & 255, (d->backColor >> 8) & 255, d->backColor & 255));
    wchar_t buf[16];
    wsprintfW(buf, L"%06X", d->textColor & 0xFFFFFFu);
    SetText(GetDlgItem(d->hwnd, IDC_TEXTCOLOR), buf);
    wsprintfW(buf, L"%06X", d->backColor & 0xFFFFFFu);
    SetText(GetDlgItem(d->hwnd, IDC_BACKCOLOR), buf);
    InvalidateRect(GetDlgItem(d->hwnd, IDC_TEXTCOLOR), nullptr, TRUE);
    InvalidateRect(GetDlgItem(d->hwnd, IDC_BACKCOLOR), nullptr, TRUE);
}

void ShowTab(Dlg* d, int tab) {
    d->tab = tab;
    for (const Item& item : d->items) {
        if (item.tab < 0) continue;
        ShowWindow(item.hwnd, item.tab == tab ? SW_SHOW : SW_HIDE);
    }
    InvalidateRect(d->hwnd, nullptr, TRUE);
}

void FillControls(Dlg* d, const PluginConfig& cfg) {
    d->cfg = cfg;
    d->textColor = cfg.textColor;
    d->backColor = cfg.backColor;
    d->fontName = cfg.fontName.empty() ? L"Microsoft YaHei UI" : cfg.fontName;
    d->order = ManualOrder(cfg);

    SetCheck(d, IDC_ENABLE, cfg.enabled);
    SetCheck(d, IDC_TRANSLATE, cfg.translate);
    SetCheck(d, IDC_SHOWSTATUS, cfg.showStatus);
    int target = -1;
    if (cfg.targetLanguage == "zh-CN") target = 0;
    else if (cfg.targetLanguage == "zh-TW") target = 1;
    else if (cfg.targetLanguage == "en") target = 2;
    else if (cfg.targetLanguage == "ko") target = 3;
    ComboSel(GetDlgItem(d->hwnd, IDC_TARGETLANG), target);
    SetCheck(d, IDC_FOLLOW, cfg.followCaption);
    SetCheck(d, IDC_AVOID, cfg.avoidJapanese);
    ComboSel(GetDlgItem(d->hwnd, IDC_PREFER), cfg.preferPosition == "above" ? 1 : 0);
    SetCheck(d, IDC_AUTOSCALE, cfg.autoScale);
    SetSpin(d, IDC_SCALEBASE, cfg.scaleBaseHeight);

    SetText(GetDlgItem(d->hwnd, IDC_FONTNAME), d->fontName);
    SetSpin(d, IDC_FONTSIZE, cfg.fontSize);
    SetSpin(d, IDC_JAFONTSIZE, cfg.japaneseFontSize);
    RefreshColorBrushes(d);
    SendMessageW(GetDlgItem(d->hwnd, IDC_OPACITY), TBM_SETPOS, TRUE, cfg.backOpacity);
    SetDlgItemInt(d->hwnd, IDC_OPACITYVAL, cfg.backOpacity, FALSE);
    SetSpin(d, IDC_PADDING, cfg.boxPadding);
    SetSpin(d, IDC_OUTLINE, cfg.outline);
    SetSpin(d, IDC_LINEGAP, cfg.lineGap);
    SetSpin(d, IDC_MARGIN, cfg.marginBottom);
    SetSpin(d, IDC_OFFSETX, cfg.offsetX);
    SetSpin(d, IDC_OFFSETY, cfg.offsetY);
    SetSpin(d, IDC_AVOIDGAP, cfg.avoidGap);
    SetSpin(d, IDC_CAPTIONTIMEOUT, cfg.captionTimeoutMs);

    ComboSel(GetDlgItem(d->hwnd, IDC_ORDERMODE), cfg.backendSpec == "auto" ? 0 : 1);
    FillOrderList(d);
    SetSpin(d, IDC_COOLDOWN, cfg.cooldownSec);
    SetSpin(d, IDC_QUOTACOOLDOWN, cfg.quotaCooldownSec);
    SetSpin(d, IDC_FINALIZE, cfg.finalizeMs);
    SetSpin(d, IDC_MININTERVAL, cfg.minIntervalMs);
    SetSpin(d, IDC_GOOGLEINTERVAL, cfg.googleWebMinIntervalMs);
    SetSpin(d, IDC_TIMEOUT, cfg.timeoutMs);
    SetSpin(d, IDC_DELAY, cfg.delayMs);
    SetSpin(d, IDC_CONTEXT, cfg.contextLines);
    SetSpin(d, IDC_CACHESIZE, cfg.cacheSize);
    SetCheck(d, IDC_PERSIST, cfg.persistCache);
    SetCheck(d, IDC_STRIPSPEAKER, cfg.cleanup.stripSpeaker);
    SetCheck(d, IDC_STRIPMUSIC, cfg.cleanup.stripMusic);
    SetCheck(d, IDC_STRIPRUBY, cfg.cleanup.stripRubyMarks);

    SetText(GetDlgItem(d->hwnd, IDC_DEEPLKEY), Utf8ToWideLocal(cfg.deeplKey));
    int deepl = 0;
    if (cfg.deeplEndpoint == "free") deepl = 1;
    else if (cfg.deeplEndpoint == "pro") deepl = 2;
    ComboSel(GetDlgItem(d->hwnd, IDC_DEEPLENDPOINT), deepl);
    SetText(GetDlgItem(d->hwnd, IDC_AZUREKEY), Utf8ToWideLocal(cfg.azureKey));
    SetText(GetDlgItem(d->hwnd, IDC_AZUREREGION), Utf8ToWideLocal(cfg.azureRegion));
    SetText(GetDlgItem(d->hwnd, IDC_AZUREENDPOINT), Utf8ToWideLocal(cfg.azureEndpoint));
    SetText(GetDlgItem(d->hwnd, IDC_GEMINIKEY), Utf8ToWideLocal(cfg.geminiKey));
    SetText(GetDlgItem(d->hwnd, IDC_GEMINIMODEL), Utf8ToWideLocal(cfg.geminiModel));
    SetText(GetDlgItem(d->hwnd, IDC_GEMINIBASE), Utf8ToWideLocal(cfg.geminiBaseUrl));
    SetText(GetDlgItem(d->hwnd, IDC_GCKEY), Utf8ToWideLocal(cfg.googleCloudKey));
    SetText(GetDlgItem(d->hwnd, IDC_GCPROJECT), Utf8ToWideLocal(cfg.googleCloudProject));
    ComboSel(GetDlgItem(d->hwnd, IDC_GCMODE), cfg.googleCloudMode == "v3" ? 1 : 0);
    SetText(GetDlgItem(d->hwnd, IDC_DSKEY), Utf8ToWideLocal(cfg.deepseekKey));
    SetText(GetDlgItem(d->hwnd, IDC_DSMODEL), Utf8ToWideLocal(cfg.deepseekModel));
    SetText(GetDlgItem(d->hwnd, IDC_DSBASE), Utf8ToWideLocal(cfg.deepseekBaseUrl));
    SetText(GetDlgItem(d->hwnd, IDC_OAKEY), Utf8ToWideLocal(cfg.openaiKey));
    SetText(GetDlgItem(d->hwnd, IDC_OAMODEL), Utf8ToWideLocal(cfg.openaiModel));
    SetText(GetDlgItem(d->hwnd, IDC_OABASE), Utf8ToWideLocal(cfg.openaiBaseUrl));
    SetCheck(d, IDC_DEBUGLOG, cfg.debugLog);
}

std::string EditUtf8(Dlg* d, int id) { return TrimCopy(WideToUtf8Local(WindowText(GetDlgItem(d->hwnd, id)))); }

bool ReadControls(Dlg* d, PluginConfig& cfg) {
    cfg = d->cfg;
    cfg.enabled = GetCheck(d, IDC_ENABLE);
    cfg.translate = GetCheck(d, IDC_TRANSLATE);
    cfg.showStatus = GetCheck(d, IDC_SHOWSTATUS);
    cfg.displayMode = "chinese";
    const int target = ComboIndex(GetDlgItem(d->hwnd, IDC_TARGETLANG));
    if (target == 0) cfg.targetLanguage = "zh-CN";
    else if (target == 1) cfg.targetLanguage = "zh-TW";
    else if (target == 2) cfg.targetLanguage = "en";
    else if (target == 3) cfg.targetLanguage = "ko";
    else cfg.targetLanguage.clear();
    cfg.followCaption = GetCheck(d, IDC_FOLLOW);
    cfg.avoidJapanese = GetCheck(d, IDC_AVOID);
    cfg.preferPosition = ComboIndex(GetDlgItem(d->hwnd, IDC_PREFER)) == 1 ? "above" : "below";
    cfg.autoScale = GetCheck(d, IDC_AUTOSCALE);
    cfg.scaleBaseHeight = ReadInt(GetDlgItem(d->hwnd, IDC_SCALEBASE), cfg.scaleBaseHeight);

    cfg.fontName = WindowText(GetDlgItem(d->hwnd, IDC_FONTNAME));
    cfg.fontSize = ReadInt(GetDlgItem(d->hwnd, IDC_FONTSIZE), cfg.fontSize);
    cfg.japaneseFontSize = ReadInt(GetDlgItem(d->hwnd, IDC_JAFONTSIZE), cfg.japaneseFontSize);
    cfg.textColor = d->textColor;
    cfg.backColor = d->backColor;
    cfg.backOpacity = static_cast<int>(SendMessageW(GetDlgItem(d->hwnd, IDC_OPACITY), TBM_GETPOS, 0, 0));
    cfg.boxPadding = ReadInt(GetDlgItem(d->hwnd, IDC_PADDING), cfg.boxPadding);
    cfg.outline = ReadInt(GetDlgItem(d->hwnd, IDC_OUTLINE), cfg.outline);
    cfg.lineGap = ReadInt(GetDlgItem(d->hwnd, IDC_LINEGAP), cfg.lineGap);
    cfg.marginBottom = ReadInt(GetDlgItem(d->hwnd, IDC_MARGIN), cfg.marginBottom);
    cfg.offsetX = ReadInt(GetDlgItem(d->hwnd, IDC_OFFSETX), cfg.offsetX);
    cfg.offsetY = ReadInt(GetDlgItem(d->hwnd, IDC_OFFSETY), cfg.offsetY);
    cfg.avoidGap = ReadInt(GetDlgItem(d->hwnd, IDC_AVOIDGAP), cfg.avoidGap);
    cfg.captionTimeoutMs = ReadInt(GetDlgItem(d->hwnd, IDC_CAPTIONTIMEOUT), cfg.captionTimeoutMs);

    if (ComboIndex(GetDlgItem(d->hwnd, IDC_ORDERMODE)) == 0 || d->order.empty()) {
        cfg.backendSpec = "auto";
        cfg.backend = BackendKind::Edge;
    } else {
        cfg.backend = d->order.front();
        cfg.backendSpec = BackendName(cfg.backend);
        cfg.fallback.assign(d->order.begin() + 1, d->order.end());
    }
    cfg.cooldownSec = ReadInt(GetDlgItem(d->hwnd, IDC_COOLDOWN), cfg.cooldownSec);
    cfg.quotaCooldownSec = ReadInt(GetDlgItem(d->hwnd, IDC_QUOTACOOLDOWN), cfg.quotaCooldownSec);
    cfg.finalizeMs = ReadInt(GetDlgItem(d->hwnd, IDC_FINALIZE), cfg.finalizeMs);
    cfg.minIntervalMs = ReadInt(GetDlgItem(d->hwnd, IDC_MININTERVAL), cfg.minIntervalMs);
    cfg.googleWebMinIntervalMs = ReadInt(GetDlgItem(d->hwnd, IDC_GOOGLEINTERVAL), cfg.googleWebMinIntervalMs);
    cfg.timeoutMs = ReadInt(GetDlgItem(d->hwnd, IDC_TIMEOUT), cfg.timeoutMs);
    cfg.delayMs = ReadInt(GetDlgItem(d->hwnd, IDC_DELAY), cfg.delayMs);
    cfg.contextLines = ReadInt(GetDlgItem(d->hwnd, IDC_CONTEXT), cfg.contextLines);
    cfg.cacheSize = ReadInt(GetDlgItem(d->hwnd, IDC_CACHESIZE), cfg.cacheSize);
    cfg.persistCache = GetCheck(d, IDC_PERSIST);
    cfg.cleanup.stripSpeaker = GetCheck(d, IDC_STRIPSPEAKER);
    cfg.cleanup.stripMusic = GetCheck(d, IDC_STRIPMUSIC);
    cfg.cleanup.stripRubyMarks = GetCheck(d, IDC_STRIPRUBY);

    cfg.deeplKey = EditUtf8(d, IDC_DEEPLKEY);
    int deepl = ComboIndex(GetDlgItem(d->hwnd, IDC_DEEPLENDPOINT));
    cfg.deeplEndpoint = deepl == 1 ? "free" : deepl == 2 ? "pro" : "auto";
    cfg.azureKey = EditUtf8(d, IDC_AZUREKEY);
    cfg.azureRegion = EditUtf8(d, IDC_AZUREREGION);
    cfg.azureEndpoint = EditUtf8(d, IDC_AZUREENDPOINT);
    cfg.geminiKey = EditUtf8(d, IDC_GEMINIKEY);
    cfg.geminiModel = EditUtf8(d, IDC_GEMINIMODEL);
    cfg.geminiBaseUrl = EditUtf8(d, IDC_GEMINIBASE);
    cfg.googleCloudKey = EditUtf8(d, IDC_GCKEY);
    cfg.googleCloudProject = EditUtf8(d, IDC_GCPROJECT);
    cfg.googleCloudMode = ComboIndex(GetDlgItem(d->hwnd, IDC_GCMODE)) == 1 ? "v3" : "v2";
    cfg.deepseekKey = EditUtf8(d, IDC_DSKEY);
    cfg.deepseekModel = EditUtf8(d, IDC_DSMODEL);
    cfg.deepseekBaseUrl = EditUtf8(d, IDC_DSBASE);
    cfg.openaiKey = EditUtf8(d, IDC_OAKEY);
    cfg.openaiModel = EditUtf8(d, IDC_OAMODEL);
    cfg.openaiBaseUrl = EditUtf8(d, IDC_OABASE);
    cfg.debugLog = GetCheck(d, IDC_DEBUGLOG);
    ClampPluginConfig(cfg);
    return true;
}

bool SaveFromDialog(Dlg* d) {
    PluginConfig cfg;
    ReadControls(d, cfg);
    if (!SavePluginConfig(d->iniPath, cfg)) {
        MessageBoxW(d->hwnd, PluginTranslate(L"TVCaptionZh.ini に書き込めません。"), L"TVCaptionZh", MB_OK | MB_ICONERROR);
        return false;
    }
    d->cfg = cfg;
    d->saved = true;
    SetText(GetDlgItem(d->hwnd, IDC_STATUS), PluginTranslate(L"保存しました。設定は反映済みです。"));
    if (d->onApplied) d->onApplied(d->ctx);
    return true;
}

void PickFont(Dlg* d) {
    LOGFONTW lf{};
    lf.lfHeight = -MulDiv(12, static_cast<int>(d->dpi), 72);
    wcsncpy_s(lf.lfFaceName, d->fontName.c_str(), _TRUNCATE);
    CHOOSEFONTW cf{};
    cf.lStructSize = sizeof(cf);
    cf.hwndOwner = d->hwnd;
    cf.lpLogFont = &lf;
    cf.Flags = CF_SCREENFONTS | CF_INITTOLOGFONTSTRUCT | CF_FORCEFONTEXIST;
    if (!ChooseFontW(&cf)) return;
    d->fontName = lf.lfFaceName;
    SetText(GetDlgItem(d->hwnd, IDC_FONTNAME), d->fontName);
}

void PickColor(Dlg* d, bool text) {
    static COLORREF custom[16]{};
    CHOOSECOLORW cc{};
    cc.lStructSize = sizeof(cc);
    cc.hwndOwner = d->hwnd;
    uint32_t current = text ? d->textColor : d->backColor;
    cc.rgbResult = RGB((current >> 16) & 255, (current >> 8) & 255, current & 255);
    cc.lpCustColors = custom;
    cc.Flags = CC_FULLOPEN | CC_RGBINIT;
    if (!ChooseColorW(&cc)) return;
    uint32_t picked = (GetRValue(cc.rgbResult) << 16) | (GetGValue(cc.rgbResult) << 8) | GetBValue(cc.rgbResult);
    if (text) d->textColor = picked;
    else d->backColor = picked;
    RefreshColorBrushes(d);
}

void OpenSibling(Dlg* d, const wchar_t* ext) {
    std::wstring path = d->iniPath;
    size_t dot = path.find_last_of(L'.');
    if (dot != std::wstring::npos) path.resize(dot);
    path += ext;
    if (wcscmp(ext, L".log") == 0) {
        size_t slash = path.find_last_of(L"\\/");
        std::wstring dir = slash == std::wstring::npos ? path : path.substr(0, slash);
        ShellExecuteW(d->hwnd, L"open", dir.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
        return;
    }
    EnsureDefaultIni(d->iniPath);
    ShellExecuteW(d->hwnd, L"open", path.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
}

BOOL CALLBACK BindChild(HWND hwnd, LPARAM lp) {
    auto* d = reinterpret_cast<Dlg*>(lp);
    int id = GetDlgCtrlID(hwnd);
    d->items.push_back({hwnd, TabForControl(id)});
    ApplyFont(d, hwnd);
    return TRUE;
}

void ApplyDialogFont(HWND hwnd, HFONT font) {
    SendMessageW(hwnd, WM_SETFONT, reinterpret_cast<WPARAM>(font), TRUE);
    EnumChildWindows(hwnd, [](HWND child, LPARAM value) -> BOOL {
        SendMessageW(child, WM_SETFONT, value, TRUE);
        return TRUE;
    }, reinterpret_cast<LPARAM>(font));
}

void ApplyDpiChange(HWND hwnd, HFONT* font, UINT* dpi, WPARAM wParam, LPARAM lParam) {
    const UINT next = HIWORD(wParam) >= 96 ? HIWORD(wParam) : 96;
    *dpi = next;
    if (*font) DeleteObject(*font);
    *font = MakeUiFont(next);
    ApplyDialogFont(hwnd, *font);
    const RECT* suggested = reinterpret_cast<RECT*>(lParam);
    if (suggested) {
        SetWindowPos(hwnd, nullptr, suggested->left, suggested->top,
                     suggested->right - suggested->left, suggested->bottom - suggested->top,
                     SWP_NOZORDER | SWP_NOACTIVATE);
    }
    InvalidateRect(hwnd, nullptr, TRUE);
}

void SetSpinRange(Dlg* d, int spinId, int minv, int maxv) {
    HWND spin = GetDlgItem(d->hwnd, spinId);
    if (spin) SendMessageW(spin, UDM_SETRANGE32, static_cast<WPARAM>(minv), static_cast<LPARAM>(maxv));
}

void InitResourceDialog(Dlg* d) {
    HWND tab = GetDlgItem(d->hwnd, IDC_TAB);
    const wchar_t* titles[kTabCount] = {L"一般", L"翻訳", L"表示", L"詳細"};
    for (int i = 0; i < kTabCount; ++i) {
        TCITEMW item{};
        item.mask = TCIF_TEXT;
        item.pszText = const_cast<wchar_t*>(titles[i]);
        SendMessageW(tab, TCM_INSERTITEMW, i, reinterpret_cast<LPARAM>(&item));
    }
    EnumChildWindows(d->hwnd, BindChild, reinterpret_cast<LPARAM>(d));

    HWND target = GetDlgItem(d->hwnd, IDC_TARGETLANG);
    ComboAdd(target, L"簡体字中国語");
    ComboAdd(target, L"繁体字中国語");
    ComboAdd(target, L"英語");
    ComboAdd(target, L"韓国語");
    HWND prefer = GetDlgItem(d->hwnd, IDC_PREFER);
    ComboAdd(prefer, L"日本語の下を優先する");
    ComboAdd(prefer, L"日本語の上を優先する");
    HWND orderMode = GetDlgItem(d->hwnd, IDC_ORDERMODE);
    ComboAdd(orderMode, L"自動: キーがある公式 API を優先する");
    ComboAdd(orderMode, L"順序を手動で指定する");
    HWND deepl = GetDlgItem(d->hwnd, IDC_DEEPLENDPOINT);
    ComboAdd(deepl, L"自動");
    ComboAdd(deepl, L"無料");
    ComboAdd(deepl, L"プロ");
    HWND gc = GetDlgItem(d->hwnd, IDC_GCMODE);
    ComboAdd(gc, L"v2");
    ComboAdd(gc, L"v3");

    HWND opacity = GetDlgItem(d->hwnd, IDC_OPACITY);
    SendMessageW(opacity, TBM_SETRANGE, TRUE, MAKELPARAM(0, 100));
    SendMessageW(opacity, TBM_SETTICFREQ, 10, 0);

    SetSpinRange(d, IDC_SPIN_SCALEBASE, 120, 2160);
    SetSpinRange(d, IDC_SPIN_FONTSIZE, 8, 96);
    SetSpinRange(d, IDC_SPIN_JAFONTSIZE, 8, 96);
    SetSpinRange(d, IDC_SPIN_PADDING, 0, 64);
    SetSpinRange(d, IDC_SPIN_OUTLINE, 0, 8);
    SetSpinRange(d, IDC_SPIN_LINEGAP, 0, 64);
    SetSpinRange(d, IDC_SPIN_MARGIN, 0, 400);
    SetSpinRange(d, IDC_SPIN_OFFSETX, -800, 800);
    SetSpinRange(d, IDC_SPIN_OFFSETY, -800, 800);
    SetSpinRange(d, IDC_SPIN_AVOIDGAP, 0, 200);
    SetSpinRange(d, IDC_SPIN_CAPTIONTIMEOUT, 0, 120000);
    SetSpinRange(d, IDC_SPIN_COOLDOWN, 0, 86400);
    SetSpinRange(d, IDC_SPIN_QUOTACOOLDOWN, 0, 86400);
    SetSpinRange(d, IDC_SPIN_FINALIZE, 0, 10000);
    SetSpinRange(d, IDC_SPIN_MININTERVAL, 0, 60000);
    SetSpinRange(d, IDC_SPIN_GOOGLEINTERVAL, 0, 60000);
    SetSpinRange(d, IDC_SPIN_TIMEOUT, 500, 60000);
    SetSpinRange(d, IDC_SPIN_DELAY, 0, 10000);
    SetSpinRange(d, IDC_SPIN_CONTEXT, 0, 20);
    SetSpinRange(d, IDC_SPIN_CACHESIZE, 16, 100000);
}

INT_PTR CALLBACK DlgProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    Dlg* d = g_dlg;
    if (msg == WM_INITDIALOG) {
        d = reinterpret_cast<Dlg*>(lParam);
        d->hwnd = hwnd;
        g_dlg = d;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(d));
    } else if (!d) {
        d = reinterpret_cast<Dlg*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }
    if (!d || d->hwnd != hwnd) return FALSE;

    switch (msg) {
    case WM_INITDIALOG: {
        d->dpi = QueryDpi(d->owner ? d->owner : hwnd);
        d->font = MakeUiFont(d->dpi);
        InitResourceDialog(d);
        PluginConfig loaded;
        LoadPluginConfig(d->iniPath, loaded, false);
        FillControls(d, loaded);
        ShowTab(d, 0);
        PluginTranslateDialog(hwnd);
        HWND tab = GetDlgItem(hwnd, IDC_TAB);
        for (int i = 0; i < kTabCount; ++i) {
            wchar_t title[64] = {};
            TCITEMW item{};
            item.mask = TCIF_TEXT;
            item.pszText = title;
            item.cchTextMax = 64;
            if (SendMessageW(tab, TCM_GETITEMW, i, reinterpret_cast<LPARAM>(&item))) {
                item.pszText = const_cast<wchar_t*>(PluginTranslate(title));
                SendMessageW(tab, TCM_SETITEMW, i, reinterpret_cast<LPARAM>(&item));
            }
        }
        bool topmost = false;
        if (d->owner && (GetWindowLongPtrW(d->owner, GWL_EXSTYLE) & WS_EX_TOPMOST)) topmost = true;
        HWND fg = GetForegroundWindow();
        if (fg && (GetWindowLongPtrW(fg, GWL_EXSTYLE) & WS_EX_TOPMOST)) topmost = true;
        if (topmost) SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
        return TRUE;
    }
    case WM_DPICHANGED:
        ApplyDpiChange(hwnd, &d->font, &d->dpi, wParam, lParam);
        return TRUE;
    case WM_NOTIFY: {
        auto* hdr = reinterpret_cast<NMHDR*>(lParam);
        if (hdr && hdr->idFrom == IDC_TAB && hdr->code == TCN_SELCHANGE) {
            int sel = static_cast<int>(SendMessageW(hdr->hwndFrom, TCM_GETCURSEL, 0, 0));
            ShowTab(d, sel < 0 ? 0 : sel);
        }
        return TRUE;
    }
    case WM_DRAWITEM: {
        auto* draw = reinterpret_cast<DRAWITEMSTRUCT*>(lParam);
        if (!draw || draw->CtlID != IDC_PREVIEW) return FALSE;
        PluginConfig preview;
        ReadControls(d, preview);
        FillRect(draw->hDC, &draw->rcItem, reinterpret_cast<HBRUSH>(GetStockObject(DKGRAY_BRUSH)));
        const wchar_t* sample = L"今天天气很好。";
        if (preview.targetLanguage == "zh-TW") sample = L"今天天氣很好。";
        else if (preview.targetLanguage == "en") sample = L"The weather is fine today.";
        else if (preview.targetLanguage == "ko") sample = L"오늘 날씨가 좋습니다.";
        else if (preview.targetLanguage.empty()) sample = PluginTranslate(L"翻訳先の言語を選んでください。");
        HFONT font = CreateFontW(-MulDiv(preview.fontSize > 0 ? preview.fontSize : 22, static_cast<int>(d->dpi), 72),
                                 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                                 OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                                 DEFAULT_PITCH | FF_DONTCARE,
                                 preview.fontName.empty() ? L"Yu Gothic UI" : preview.fontName.c_str());
        HGDIOBJ old = SelectObject(draw->hDC, font);
        SetBkMode(draw->hDC, TRANSPARENT);
        RECT text = draw->rcItem;
        InflateRect(&text, -preview.boxPadding - 8, -preview.boxPadding - 8);
        const int outline = preview.outline;
        SetTextColor(draw->hDC, RGB(0, 0, 0));
        for (int dx = -outline; dx <= outline; ++dx) {
            for (int dy = -outline; dy <= outline; ++dy) {
                if (dx == 0 && dy == 0) continue;
                RECT shifted = text;
                OffsetRect(&shifted, dx, dy);
                DrawTextW(draw->hDC, sample, -1, &shifted, DT_CENTER | DT_VCENTER | DT_WORDBREAK | DT_NOPREFIX);
            }
        }
        SetTextColor(draw->hDC, RGB((preview.textColor >> 16) & 255, (preview.textColor >> 8) & 255, preview.textColor & 255));
        DrawTextW(draw->hDC, sample, -1, &text, DT_CENTER | DT_VCENTER | DT_WORDBREAK | DT_NOPREFIX);
        SelectObject(draw->hDC, old);
        DeleteObject(font);
        return TRUE;
    }
    case WM_HSCROLL: {
        if (reinterpret_cast<HWND>(lParam) == GetDlgItem(hwnd, IDC_OPACITY)) {
            int pos = static_cast<int>(SendMessageW(GetDlgItem(hwnd, IDC_OPACITY), TBM_GETPOS, 0, 0));
            SetDlgItemInt(hwnd, IDC_OPACITYVAL, pos, FALSE);
        }
        return TRUE;
    }
    case WM_CTLCOLORSTATIC: {
        HWND ctl = reinterpret_cast<HWND>(lParam);
        HDC dc = reinterpret_cast<HDC>(wParam);
        if (ctl == GetDlgItem(hwnd, IDC_TEXTCOLOR) && d->textBrush) {
            SetBkMode(dc, TRANSPARENT);
            SetTextColor(dc, d->textColor == 0 ? RGB(255, 255, 255) : RGB(0, 0, 0));
            return reinterpret_cast<INT_PTR>(d->textBrush);
        }
        if (ctl == GetDlgItem(hwnd, IDC_BACKCOLOR) && d->backBrush) {
            SetBkMode(dc, TRANSPARENT);
            SetTextColor(dc, d->backColor == 0xFFFFFF ? RGB(0, 0, 0) : RGB(255, 255, 255));
            return reinterpret_cast<INT_PTR>(d->backBrush);
        }
        return FALSE;
    }
    case WM_COMMAND: {
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);
        if (id == IDC_ORDERMODE && code == CBN_SELCHANGE) {
            if (ComboIndex(GetDlgItem(hwnd, IDC_ORDERMODE)) == 1 && d->order.empty()) d->order = ManualOrder(d->cfg);
            FillOrderList(d);
            return TRUE;
        }
        if (id == IDC_ORDERUP) { MoveOrder(d, -1); return TRUE; }
        if (id == IDC_ORDERDOWN) { MoveOrder(d, 1); return TRUE; }
        if (id == IDC_FONTBTN) { PickFont(d); return TRUE; }
        if (id == IDC_TEXTCOLORBTN || (id == IDC_TEXTCOLOR && code == STN_CLICKED)) { PickColor(d, true); return TRUE; }
        if (id == IDC_BACKCOLORBTN || (id == IDC_BACKCOLOR && code == STN_CLICKED)) { PickColor(d, false); return TRUE; }
        if (id == IDC_OPENLOG) { OpenSibling(d, L".log"); return TRUE; }
        if (id == IDC_OPENINI) { OpenSibling(d, L".ini"); return TRUE; }
        if (id == IDC_DEFAULTS) {
            PluginConfig defaults;
            ClampPluginConfig(defaults);
            FillControls(d, defaults);
            SetText(GetDlgItem(hwnd, IDC_STATUS), PluginTranslate(L"既定値を入れました。まだ保存していません。"));
            return TRUE;
        }
        if (id == IDC_APPLY) {
            SaveFromDialog(d);
            return TRUE;
        }
        if (id == IDOK) {
            if (SaveFromDialog(d)) EndDialog(hwnd, IDOK);
            return TRUE;
        }
        if (id == IDCANCEL) {
            EndDialog(hwnd, IDCANCEL);
            return TRUE;
        }
        return FALSE;
    }
    case WM_CLOSE:
        EndDialog(hwnd, IDCANCEL);
        return TRUE;
    case WM_DESTROY:
        if (d->font) DeleteObject(d->font);
        if (d->textBrush) DeleteObject(d->textBrush);
        if (d->backBrush) DeleteObject(d->backBrush);
        d->font = nullptr;
        d->textBrush = nullptr;
        d->backBrush = nullptr;
        d->closed = true;
        return TRUE;
    default:
        break;
    }
    return FALSE;
}

}  // namespace

struct Chooser {
    HWND hwnd = nullptr;
    HINSTANCE inst = nullptr;
    std::wstring iniPath;
    HFONT font = nullptr;
    std::string choice;
};

INT_PTR CALLBACK ChooserProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    Chooser* c = reinterpret_cast<Chooser*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (msg == WM_INITDIALOG) {
        c = reinterpret_cast<Chooser*>(lParam);
        c->hwnd = hwnd;
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(c));
        UINT dpi = QueryDpi(hwnd);
        c->font = MakeUiFont(dpi);
        ApplyDialogFont(hwnd, c->font);
        PluginTranslateDialog(hwnd);
        EnableWindow(GetDlgItem(hwnd, IDOK), FALSE);
        return TRUE;
    }
    if (!c) return FALSE;
    if (msg == WM_DPICHANGED) {
        UINT dpi = 96;
        ApplyDpiChange(hwnd, &c->font, &dpi, wParam, lParam);
        return TRUE;
    }
    if (msg == WM_COMMAND) {
        const int id = LOWORD(wParam);
        if (id == IDC_LANG_ZHCN || id == IDC_LANG_ZHTW || id == IDC_LANG_EN || id == IDC_LANG_KO) {
            EnableWindow(GetDlgItem(hwnd, IDOK), TRUE);
            return TRUE;
        }
        if (id == IDOK) {
            if (IsDlgButtonChecked(hwnd, IDC_LANG_ZHTW) == BST_CHECKED) c->choice = "zh-TW";
            else if (IsDlgButtonChecked(hwnd, IDC_LANG_EN) == BST_CHECKED) c->choice = "en";
            else if (IsDlgButtonChecked(hwnd, IDC_LANG_KO) == BST_CHECKED) c->choice = "ko";
            else if (IsDlgButtonChecked(hwnd, IDC_LANG_ZHCN) == BST_CHECKED) c->choice = "zh-CN";
            else return TRUE;
            EndDialog(hwnd, IDOK);
            return TRUE;
        }
        if (id == IDCANCEL) {
            EndDialog(hwnd, IDCANCEL);
            return TRUE;
        }
    }
    if (msg == WM_DESTROY && c->font) {
        DeleteObject(c->font);
        c->font = nullptr;
    }
    return FALSE;
}

bool ShowLanguageChooser(HWND owner, HINSTANCE inst, const std::wstring& iniPath) {
    DPI_AWARENESS_CONTEXT previous = SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    Chooser chooser;
    chooser.inst = inst;
    chooser.iniPath = iniPath;
    const INT_PTR result = DialogBoxParamW(inst, MAKEINTRESOURCEW(IDD_LANGCHOOSER), owner, ChooserProc,
                                           reinterpret_cast<LPARAM>(&chooser));
    if (previous) SetThreadDpiAwarenessContext(previous);
    if (result != IDOK || chooser.choice.empty()) return false;

    PluginConfig cfg;
    LoadPluginConfig(iniPath, cfg, false);
    cfg.targetLanguage = chooser.choice;
    return SavePluginConfig(iniPath, cfg);
}

bool ShowSettingsDialog(HWND owner, HINSTANCE inst, const std::wstring& iniPath,
                        void (*onApplied)(void*), void* ctx) {
    INITCOMMONCONTROLSEX icc{};
    icc.dwSize = sizeof(icc);
    icc.dwICC = ICC_TAB_CLASSES | ICC_UPDOWN_CLASS | ICC_BAR_CLASSES | ICC_STANDARD_CLASSES;
    InitCommonControlsEx(&icc);

    Dlg dlg;
    dlg.owner = owner;
    dlg.inst = inst;
    dlg.iniPath = iniPath;
    dlg.onApplied = onApplied;
    dlg.ctx = ctx;
    EnsureDefaultIni(iniPath);

    DPI_AWARENESS_CONTEXT previous = SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    INT_PTR result = DialogBoxParamW(inst, MAKEINTRESOURCEW(IDD_SETTINGS), owner, DlgProc,
                                     reinterpret_cast<LPARAM>(&dlg));
    if (previous) SetThreadDpiAwarenessContext(previous);
    if (result == -1) return false;
    if (g_dlg == &dlg) g_dlg = nullptr;
    return dlg.saved;
}

}  // namespace tvc

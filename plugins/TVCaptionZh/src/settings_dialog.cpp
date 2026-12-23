#include "settings_dialog.h"

#include "plugin_config.h"
#include "resource.h"
#include "translate_api.h"
#include "utf8.h"

#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>

#include <string>
#include <vector>

namespace tvc {
namespace {

constexpr int kTabCount = 5;

int TabForControl(int id) {
    if (id == IDC_TAB || id == IDC_APPLY || id == IDC_DEFAULTS || id == IDC_STATUS || id == IDOK || id == IDCANCEL) return -1;
    if (id >= IDC_ENABLE && id <= IDC_SCALEBASE) return 0;
    if (id >= IDC_LBL_GENERAL && id < IDC_LBL_DISPLAY) return 0;
    if (id == IDC_SPIN_SCALEBASE) return 0;
    if (id >= IDC_FONTNAME && id <= IDC_CAPTIONTIMEOUT) return 1;
    if (id >= IDC_LBL_DISPLAY && id < IDC_LBL_TRANSLATE) return 1;
    if (id >= IDC_SPIN_FONTSIZE && id <= IDC_SPIN_CAPTIONTIMEOUT) return 1;
    if (id >= IDC_ORDERMODE && id <= IDC_STRIPRUBY) return 2;
    if (id >= IDC_LBL_TRANSLATE && id < IDC_LBL_KEYS) return 2;
    if (id >= IDC_SPIN_COOLDOWN && id <= IDC_SPIN_CACHESIZE) return 2;
    if (id >= IDC_DEEPLKEY && id <= IDC_OABASE) return 3;
    if (id >= IDC_LBL_KEYS && id < IDC_LBL_ADVANCED) return 3;
    if (id >= IDC_DEBUGLOG && id <= IDC_OPENINI) return 4;
    if (id >= IDC_LBL_ADVANCED && id < IDC_LBL_ADVANCED + 8) return 4;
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
    HFONT font = CreateFontW(height, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                             OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                             DEFAULT_PITCH | FF_DONTCARE, L"Microsoft YaHei UI");
    if (!font) {
        font = CreateFontW(height, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET,
                           OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
                           DEFAULT_PITCH | FF_DONTCARE, L"Microsoft YaHei");
    }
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
    case BackendKind::DeepL: return L"DeepL 官方接口";
    case BackendKind::Azure: return L"Azure Translator";
    case BackendKind::GoogleCloud: return L"Google Cloud Translation";
    case BackendKind::Gemini: return L"Google Gemini";
    case BackendKind::DeepSeek: return L"DeepSeek";
    case BackendKind::OpenAI: return L"OpenAI 兼容接口";
    case BackendKind::Edge: return L"Edge 翻译（免密钥）";
    case BackendKind::GoogleWeb: return L"Google 网页翻译（免密钥）";
    case BackendKind::DeepLWeb: return L"DeepL 网页翻译（免密钥）";
    }
    return L"Edge 翻译（免密钥）";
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
    int mode = 0;
    if (cfg.displayMode == "both") mode = 1;
    else if (cfg.displayMode == "japanese") mode = 2;
    ComboSel(GetDlgItem(d->hwnd, IDC_DISPLAYMODE), mode);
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
    int mode = ComboIndex(GetDlgItem(d->hwnd, IDC_DISPLAYMODE));
    cfg.displayMode = mode == 1 ? "both" : mode == 2 ? "japanese" : "chinese";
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
        MessageBoxW(d->hwnd, L"无法写入 TVCaptionZh.ini。", L"TVCaptionZh", MB_OK | MB_ICONERROR);
        return false;
    }
    d->cfg = cfg;
    d->saved = true;
    SetText(GetDlgItem(d->hwnd, IDC_STATUS), L"已保存，设置已生效。");
    if (d->onApplied) d->onApplied(d->ctx);
    return true;
}

void PickFont(Dlg* d) {
    LOGFONTW lf{};
    lf.lfHeight = -MulDiv(12, static_cast<int>(d->dpi), 72);
    wcsncpy(lf.lfFaceName, d->fontName.c_str(), LF_FACESIZE - 1);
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

void SetSpinRange(Dlg* d, int spinId, int minv, int maxv) {
    HWND spin = GetDlgItem(d->hwnd, spinId);
    if (spin) SendMessageW(spin, UDM_SETRANGE32, static_cast<WPARAM>(minv), static_cast<LPARAM>(maxv));
}

void InitResourceDialog(Dlg* d) {
    HWND tab = GetDlgItem(d->hwnd, IDC_TAB);
    const wchar_t* titles[kTabCount] = {L"常规", L"显示", L"翻译", L"密钥", L"高级"};
    for (int i = 0; i < kTabCount; ++i) {
        TCITEMW item{};
        item.mask = TCIF_TEXT;
        item.pszText = const_cast<wchar_t*>(titles[i]);
        SendMessageW(tab, TCM_INSERTITEMW, i, reinterpret_cast<LPARAM>(&item));
    }
    EnumChildWindows(d->hwnd, BindChild, reinterpret_cast<LPARAM>(d));

    HWND mode = GetDlgItem(d->hwnd, IDC_DISPLAYMODE);
    ComboAdd(mode, L"只显示中文，日文由 TVCaptionMod2 显示");
    ComboAdd(mode, L"同时显示日文和中文（请关闭 TVCaptionMod2）");
    ComboAdd(mode, L"只显示日文");
    HWND prefer = GetDlgItem(d->hwnd, IDC_PREFER);
    ComboAdd(prefer, L"优先放在日文下方");
    ComboAdd(prefer, L"优先放在日文上方");
    HWND orderMode = GetDlgItem(d->hwnd, IDC_ORDERMODE);
    ComboAdd(orderMode, L"自动：有密钥的官方接口优先");
    ComboAdd(orderMode, L"手动指定顺序");
    HWND deepl = GetDlgItem(d->hwnd, IDC_DEEPLENDPOINT);
    ComboAdd(deepl, L"自动");
    ComboAdd(deepl, L"免费");
    ComboAdd(deepl, L"专业");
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
        bool topmost = false;
        if (d->owner && (GetWindowLongPtrW(d->owner, GWL_EXSTYLE) & WS_EX_TOPMOST)) topmost = true;
        HWND fg = GetForegroundWindow();
        if (fg && (GetWindowLongPtrW(fg, GWL_EXSTYLE) & WS_EX_TOPMOST)) topmost = true;
        if (topmost) SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
        return TRUE;
    }
    case WM_NOTIFY: {
        auto* hdr = reinterpret_cast<NMHDR*>(lParam);
        if (hdr && hdr->idFrom == IDC_TAB && hdr->code == TCN_SELCHANGE) {
            int sel = static_cast<int>(SendMessageW(hdr->hwndFrom, TCM_GETCURSEL, 0, 0));
            ShowTab(d, sel < 0 ? 0 : sel);
        }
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
            SetText(GetDlgItem(hwnd, IDC_STATUS), L"已填入默认值，尚未保存。");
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

    INT_PTR result = DialogBoxParamW(inst, MAKEINTRESOURCEW(IDD_SETTINGS), owner, DlgProc,
                                     reinterpret_cast<LPARAM>(&dlg));
    if (result == -1) return false;
    if (g_dlg == &dlg) g_dlg = nullptr;
    return dlg.saved;
}

}  // namespace tvc

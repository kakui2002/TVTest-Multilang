#include "PluginLang.h"
#include "caption_cleanup.h"
#include "caption_extract.h"
#include "caption_gate.h"
#include "caption_place.h"
#include "debug_log.h"
#include "display_text.h"
#include "osd_client.h"
#include "overlay.h"
#include "plugin_config.h"
#include "settings_dialog.h"
#include "translator.h"
#include "translate_cache.h"
#include "ts_demux.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include <objbase.h>
#ifndef min
#define min(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef max
#define max(a, b) ((a) > (b) ? (a) : (b))
#endif
#define TVTEST_PLUGIN_VERSION TVTEST_PLUGIN_VERSION_(0, 0, 14)
#include "../third_party/TVTestPlugin.h"
#undef min
#undef max

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <chrono>
#include <condition_variable>
#include <cstring>
#include <deque>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace {

HINSTANCE g_inst = nullptr;
TVTest::CTVTestApp* g_app = nullptr;

std::wstring ModuleDir() {
    wchar_t path[MAX_PATH];
    const DWORD length = GetModuleFileNameW(g_inst, path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) return {};
    std::wstring p(path);
    size_t slash = p.find_last_of(L"\\/");
    if (slash != std::wstring::npos) p.resize(slash + 1);
    return p;
}

std::wstring ModuleBase() {
    wchar_t path[MAX_PATH];
    const DWORD length = GetModuleFileNameW(g_inst, path, MAX_PATH);
    if (length == 0 || length >= MAX_PATH) return {};
    std::wstring p(path);
    size_t dot = p.find_last_of(L'.');
    if (dot != std::wstring::npos) p.resize(dot);
    return p;
}

std::wstring Utf8ToWide(const std::string& s) {
    if (s.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), nullptr, 0);
    std::wstring out(static_cast<size_t>(n), L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.c_str(), static_cast<int>(s.size()), out.data(), n);
    return out;
}

tvc::DebugLog g_debug;

void Log(const std::wstring& text) {
    if (g_app) g_app->AddLog(text.c_str());
}

void Debug(const std::string& line) {
    g_debug.Write(line);
}

struct Packet {
    uint8_t data[188];
};

class Plugin {
public:
    bool Enable(bool on) {
        if (on) return Start();
        Stop();
        return true;
    }

    bool Start() {
        if (running_) return true;
        iniPath_ = ModuleBase() + L".ini";
        cachePath_ = ModuleBase() + L".cache";
        tvc::LoadPluginConfig(iniPath_, cfg_);
        if (cfg_.targetLanguage.empty()) {
            HWND owner = g_app ? g_app->GetAppWindow() : nullptr;
            if (!tvc::ShowLanguageChooser(owner, g_inst, iniPath_)) {
                Log(PluginTranslate(L"TVCaptionZh: 翻訳言語が選ばれていないため、翻訳は待機します。"));
                return true;
            }
            tvc::LoadPluginConfig(iniPath_, cfg_);
        }
        if (!cfg_.enabled) {
            Log(PluginTranslate(L"TVCaptionZh: 設定で Enable=0 のため、字幕を表示しません。プラグイン設定で再度オンにできます。"));
            return true;
        }
        logPath_ = ModuleBase() + L".log";
        g_debug.Open(logPath_, cfg_.debugLog);
        Debug("enable display=" + cfg_.displayMode + " backend=" + cfg_.backendSpec);
        cache_.SetCapacity(static_cast<size_t>(cfg_.cacheSize > 0 ? cfg_.cacheSize : 2048));
        if (cfg_.persistCache) cache_.LoadFile(WideToUtf8(cachePath_));
        translator_.Configure(cfg_, &cache_);
        translator_.SetLog([](const std::string& line) { Debug(line); });
        gate_.SetFinalizeMs(cfg_.finalizeMs);
        context_.SetLimit(cfg_.contextLines);
        if (!extractor_.Ready()) {
            Log(PluginTranslate(L"TVCaptionZh: 字幕デコーダを初期化できません。"));
            ReleasePartialStart();
            return false;
        }
        if (!overlay_.Create(g_inst) || !status_.Create(g_inst)) {
            Log(PluginTranslate(L"TVCaptionZh: 字幕ウィンドウを作成できません。"));
            ReleasePartialStart();
            return false;
        }
        WNDCLASSW wc{};
        wc.lpfnWndProc = MsgProc;
        wc.hInstance = g_inst;
        wc.lpszClassName = L"TVCaptionZhMsg";
        RegisterClassW(&wc);
        hwndMsg_ = CreateWindowExW(0, L"TVCaptionZhMsg", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, g_inst, this);
        if (!hwndMsg_) {
            Log(PluginTranslate(L"TVCaptionZh: メッセージウィンドウを作成できません。"));
            ReleasePartialStart();
            return false;
        }
        running_ = true;
        reset_ = false;
        startedTick_ = GetTickCount64();
        zeroCallbackLogged_ = false;
        callbackPackets_ = 0;
        dequeuedPackets_ = 0;
        callbackSyncErrors_ = 0;
        callbackScrambled_ = 0;
        queueDrops_ = 0;
        lastCallbackLog_ = 0;
        lastCallbackLogTick_ = 0;
        hostVideoPid_ = -1;
        hostSubtitlePid_ = -1;
        lastHostLog_.clear();
        worker_ = std::thread([this] { Worker(); });
        translatorThread_ = std::thread([this] { TranslateLoop(); });
        bool callbackOk = g_app && g_app->SetStreamCallback(0, StreamCallback, this);
        Debug(std::string("stream callback register ") + (callbackOk ? "ok" : "FAILED"));
        if (!callbackOk) Log(PluginTranslate(L"TVCaptionZh: ストリームコールバックを登録できないため、字幕データを受信できません。"));
        SetTimer(hwndMsg_, 1, 80, nullptr);
        Debug(osd_.Available() ? "osd compositor present" : "osd compositor absent, using overlay window");
        PollHostService();
        Log(PluginTranslate(L"TVCaptionZh: 有効にしました。日本語字幕は引き続き TVCaptionMod2 が表示します。"));
        return true;
    }

    void ReleasePartialStart() {
        ClearRenderers();
        overlay_.Destroy();
        status_.Destroy();
        if (hwndMsg_) {
            KillTimer(hwndMsg_, 1);
            DestroyWindow(hwndMsg_);
            hwndMsg_ = nullptr;
        }
        g_debug.Close();
    }

    void Stop() {
        if (!running_) {
            ReleasePartialStart();
            return;
        }
        running_ = false;
        if (g_app) g_app->SetStreamCallback(TVTest::STREAM_CALLBACK_REMOVE, StreamCallback);
        cv_.notify_all();
        tcv_.notify_all();
        if (worker_.joinable()) worker_.join();
        if (translatorThread_.joinable()) translatorThread_.join();
        ClearRenderers();
        overlay_.Destroy();
        status_.Destroy();
        if (hwndMsg_) {
            KillTimer(hwndMsg_, 1);
            DestroyWindow(hwndMsg_);
        }
        hwndMsg_ = nullptr;
        if (cfg_.persistCache) cache_.SaveFile(WideToUtf8(cachePath_));
        Debug("disable");
        g_debug.Close();
    }

    void ApplySavedSettings() {
        bool hostOn = g_app && g_app->IsPluginEnabled();
        if (running_) Stop();
        if (hostOn) Start();
        else Log(PluginTranslate(L"TVCaptionZh: 設定を保存しました。プラグインを有効にすると反映されます。"));
        if (hostOn) Log(PluginTranslate(L"TVCaptionZh: 設定を適用しました。"));
    }

    void ToggleTranslate() {
        cfg_.translate = !cfg_.translate;
        Log(cfg_.translate ? PluginTranslate(L"TVCaptionZh: 翻訳をオンにしました") : PluginTranslate(L"TVCaptionZh: 翻訳をオフにしました"));
    }

    static BOOL CALLBACK StreamCallback(BYTE* data, void* client) {
        auto* self = static_cast<Plugin*>(client);
        if (self && self->running_ && data) self->Enqueue(data);
        return TRUE;  // never drop packets belonging to other plugins
    }

private:
    static std::string WideToUtf8(const std::wstring& w) {
        if (w.empty()) return {};
        int n = WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, nullptr, 0, nullptr, nullptr);
        std::string out(static_cast<size_t>(n > 0 ? n - 1 : 0), '\0');
        if (n > 1) WideCharToMultiByte(CP_UTF8, 0, w.c_str(), -1, out.data(), n, nullptr, nullptr);
        return out;
    }

    void Enqueue(const BYTE* data) {
        callbackPackets_.fetch_add(1);
        if (data[0] != 0x47) callbackSyncErrors_.fetch_add(1);
        if (((data[3] >> 6) & 0x3) != 0) callbackScrambled_.fetch_add(1);
        std::lock_guard<std::mutex> lock(mu_);
        if (queue_.size() > 16384) {
            queue_.pop_front();
            queueDrops_.fetch_add(1);
        }
        Packet p;
        memcpy(p.data, data, 188);
        queue_.push_back(p);
        cv_.notify_one();
    }

    void HandlePes(tvc::TsDemux& demux, const tvc::CaptionPes& pes) {
        Debug(std::string(pes.superimpose ? "pes superimpose" : "pes caption") +
              " bytes=" + std::to_string(pes.payload.size()) +
              " pts=" + std::to_string(pes.ptsMs) +
              " pid=" + std::to_string(demux.CaptionPid()) +
              " count=" + std::to_string(demux.Stats().pesCaption));
        tvc::ExtractedCaption cap;
        if (!extractor_.Decode(pes.payload.data(), pes.payload.size(), pes.ptsMs, pes.superimpose, cap)) {
            Debug("decode produced no caption");
            return;
        }
        if (pes.superimpose) return;  // keep superimpose on TVCaptionMod2 only
        std::string cleaned = tvc::CleanupCaptionText(cap.text, cfg_.cleanup);
        Debug("extract clear=" + std::string(cap.clear ? "1" : "0") + " text=" + cleaned);
        std::lock_guard<std::mutex> lock(stateMu_);
        captionBottom_ = cap.bottomY;
        planeHeight_ = cap.planeHeight > 0 ? cap.planeHeight : 540;
        layout_ = cap.layout;
        // ClearScreen is set on ordinary captions: erase the previous line, then show this one.
        // Only an empty statement is a real clear. Text must still be queued for translation.
        if (!tvc::CaptionShouldTranslate(cap.clear, cleaned)) {
            pendingJa_.clear();
            japanese_.clear();
            chinese_.clear();
            chineseSource_.clear();
            layout_ = {};
            lastCaptionTick_ = 0;
            captionTimedOut_ = false;
            generation_++;
            gate_.Reset();
            Debug(cap.clear ? "caption clear" : "caption skip empty");
            return;
        }
        Debug("layout rows=" + std::to_string(layout_.rowCount) +
              " pitch=" + std::to_string(layout_.linePitch) +
              " plane=" + std::to_string(layout_.planeWidth) + "x" + std::to_string(layout_.planeHeight) +
              " box=" + std::to_string(layout_.bounds.left) + "," + std::to_string(layout_.bounds.top) +
              "-" + std::to_string(layout_.bounds.right) + "," + std::to_string(layout_.bounds.bottom));
        pendingJa_ = cleaned;
        pendingPts_ = cap.ptsMs;
        pendingTick_ = GetTickCount64();
        lastCaptionTick_ = pendingTick_;
        captionTimedOut_ = false;
        bool offered = gate_.Offer(cleaned, tvc::NowMs());
        Debug(std::string("translate queue ") + (offered ? "enqueue" : "duplicate") + " text=" + cleaned);
        tcv_.notify_one();
    }

    void LogDemuxStats(const tvc::TsDemux& demux, const char* why) {
        const auto& st = demux.Stats();
        Debug(std::string("demux ") + why +
              " packets=" + std::to_string(st.packets) +
              " syncErr=" + std::to_string(st.syncErrors) +
              " tei=" + std::to_string(st.transportErrors) +
              " scrambled=" + std::to_string(st.scrambled) +
              " scrambledCaption=" + std::to_string(st.scrambledCaption) +
              " pat=" + std::to_string(st.patSections) +
              " pmt=" + std::to_string(st.pmtSections) +
              " pmtPid=" + std::to_string(demux.PmtPid()) +
              " captionPid=" + std::to_string(demux.CaptionPid()) +
              " superPid=" + std::to_string(demux.SuperimposePid()) +
              " pes=" + std::to_string(st.pesCaption) +
              " pesReject=" + std::to_string(st.pesRejected) +
              " drops=" + std::to_string(queueDrops_.load()));
    }

    void Worker() {
        Debug("worker thread start");
        tvc::TsDemux demux;
        demux.SetLog([](const std::string& line) { Debug(line); });
        ULONGLONG lastStatsTick = GetTickCount64();
        ULONGLONG lastPacketTick = GetTickCount64();
        bool firstDequeue = true;
        while (running_) {
            Packet p{};
            bool have = false;
            {
                std::unique_lock<std::mutex> lock(mu_);
                cv_.wait_for(lock, std::chrono::milliseconds(50), [&] { return !queue_.empty() || !running_; });
                if (!running_) break;
                if (!queue_.empty()) {
                    p = queue_.front();
                    queue_.pop_front();
                    have = true;
                }
            }
            demux.SetHostPids(hostVideoPid_.load(), hostSubtitlePid_.load());
            if (reset_.exchange(false)) {
                demux.Reset();
                demux.SetHostPids(hostVideoPid_.load(), hostSubtitlePid_.load());
                extractor_.Reset();
                gate_.Reset();
                context_.Clear();
                std::lock_guard<std::mutex> lock(stateMu_);
                japanese_.clear();
                chinese_.clear();
                chineseSource_.clear();
                pendingJa_.clear();
                layout_ = {};
                lastCaptionTick_ = 0;
                captionTimedOut_ = false;
                generation_++;
                Debug("demux reset");
                lastStatsTick = GetTickCount64();
            }
            if (!have) {
                if (demux.HasPendingPes() && GetTickCount64() - lastPacketTick >= 400) {
                    demux.FlushPending([&](const tvc::CaptionPes& pes) { HandlePes(demux, pes); });
                }
                continue;
            }
            lastPacketTick = GetTickCount64();
            dequeuedPackets_.fetch_add(1);
            if (firstDequeue) {
                firstDequeue = false;
                Debug("queue dequeue first packet");
            }
            demux.Feed(p.data, [&](const tvc::CaptionPes& pes) { HandlePes(demux, pes); });
            if (GetTickCount64() - lastStatsTick >= 30000) {
                LogDemuxStats(demux, "progress");
                lastStatsTick = GetTickCount64();
            }
            if (demux.LastPcrMs() >= 0) lastPcrMs_ = demux.LastPcrMs();
        }
        LogDemuxStats(demux, "stop");
    }

    void TranslateLoop() {
        Debug("translate thread start");
        while (running_) {
            std::string finalText;
            bool ready = false;
            {
                std::lock_guard<std::mutex> lock(stateMu_);
                ready = gate_.TakeFinal(tvc::NowMs(), finalText);
            }
            if (ready) Debug("translate queue dequeue text=" + finalText);
            if (ready && cfg_.translate && !cfg_.targetLanguage.empty() && !tvc::CaptionTextIsSkippable(finalText)) {
                uint64_t gen = 0;
                std::string ctx;
                {
                    std::lock_guard<std::mutex> lock(stateMu_);
                    gen = generation_;
                    ctx = context_.Join();
                }
                std::string zh;
                Debug("translate request " + finalText);
                bool ok = translator_.Translate(finalText, ctx, zh);
                auto st = translator_.Status();
                Debug(std::string(ok ? "translate ok " : "translate fail ") + st.backend + " " +
                      (ok ? zh : st.lastError));
                std::lock_guard<std::mutex> lock(stateMu_);
                context_.Push(finalText);
                if (ok && !captionTimedOut_ && gen == generation_
                        && (pendingJa_ == finalText || japanese_ == finalText)) {
                    chinese_ = zh;
                    chineseSource_ = finalText;
                    chineseGen_ = gen;
                }
            } else {
                std::unique_lock<std::mutex> lock(tcvMu_);
                tcv_.wait_for(lock, std::chrono::milliseconds(40), [&] { return !running_; });
            }
        }
    }

    tvc::Mod2View ReadMod2View() const {
        tvc::Mod2View view;
        std::wstring path = ModuleDir() + L"TVCaptionMod2.ini";
        int index = GetPrivateProfileIntW(L"Settings", L"SettingsIndex", 0, path.c_str());
        auto readInt = [&](const wchar_t* key, int fallback) {
            int value = GetPrivateProfileIntW(L"Settings", key, fallback, path.c_str());
            if (index > 0) {
                wchar_t section[32];
                wsprintfW(section, L"Settings%d", index);
                value = GetPrivateProfileIntW(section, key, value, path.c_str());
            }
            return value;
        };
        view.viewXAdjust = readInt(L"ViewXAdjust", 0);
        view.viewYAdjust = readInt(L"ViewYAdjust", 0);
        view.fontSizeAdjust = readInt(L"FontSizeAdjust", 100);
        view.centering = readInt(L"Centering", 0) != 0;
        view.shrinkSD = readInt(L"ShrinkSDScale", 0) != 0;
        return view;
    }

    static bool Mod2Drawing() {
        HWND hwnd = nullptr;
        while ((hwnd = FindWindowExW(HWND_MESSAGE, hwnd, L"TVTest TVCaption2", nullptr)) != nullptr) {
            DWORD pid = 0;
            GetWindowThreadProcessId(hwnd, &pid);
            if (pid == GetCurrentProcessId()) return true;
        }
        return false;
    }

    static void Blit(std::vector<uint32_t>& dst, int dstW, int dstH, const std::vector<uint32_t>& src,
                     int srcW, int srcH, int x, int y) {
        for (int row = 0; row < srcH; ++row) {
            int dy = y + row;
            if (dy < 0 || dy >= dstH) continue;
            for (int col = 0; col < srcW; ++col) {
                int dx = x + col;
                if (dx < 0 || dx >= dstW) continue;
                uint32_t p = src[static_cast<size_t>(row) * srcW + col];
                if ((p >> 24) == 0) continue;
                dst[static_cast<size_t>(dy) * dstW + dx] = p;
            }
        }
    }

    void DrawFrame() {
        if (!running_) return;
        HWND app = g_app ? g_app->GetAppWindow() : nullptr;
        ViewInfo view;
        bool haveView = FindView(view);
        HWND visible = haveView ? view.owner : app;
        if (!g_app || !g_app->GetPreview() || !visible || IsIconic(visible) || !IsWindowVisible(visible)) {
            ClearRenderers();
            lastDrawLog_.clear();
            lastViewKey_.clear();
            return;
        }
        std::string ja, zh, statusLine;
        tvc::StatementLayout layout;
        {
            std::lock_guard<std::mutex> lock(stateMu_);
            ULONGLONG now = GetTickCount64();
            if (cfg_.captionTimeoutMs > 0 && lastCaptionTick_ != 0 &&
                now - lastCaptionTick_ >= static_cast<ULONGLONG>(cfg_.captionTimeoutMs)) {
                pendingJa_.clear();
                japanese_.clear();
                chinese_.clear();
                chineseSource_.clear();
                layout_ = {};
                lastCaptionTick_ = 0;
                captionTimedOut_ = true;
                generation_++;
                Debug("caption timeout");
            }
            bool due = pendingJa_.empty() ||
                       (now - pendingTick_ >= static_cast<ULONGLONG>(cfg_.delayMs));
            if (!pendingJa_.empty() && due) {
                if (japanese_ != pendingJa_) {
                    japanese_ = pendingJa_;
                    if (chineseSource_ != japanese_) chinese_.clear();
                    generation_++;
                }
            }
            ja.clear();
            zh = (chineseGen_ == generation_) ? tvc::JoinOneLine(chinese_) : std::string();
            layout = layout_;
            if (!cfg_.translate) zh.clear();
            if (!due) zh.clear();
        }
        auto st = translator_.Status();
        const ULONGLONG now = GetTickCount64();
        if (cfg_.showStatus) {
            const std::string backend = st.backend.empty() ? std::string("-") : st.backend;
            if (backend != lastStatusBackend_) {
                lastStatusBackend_ = backend;
                statusShownUntil_ = now + 2500;
            }
            if (now < statusShownUntil_) {
                statusLine = WideToUtf8(PluginTranslate(L"訳:")) + backend;
                if (!st.lastError.empty()) statusLine += WideToUtf8(PluginTranslate(L"  前回の失敗: ")) + st.lastError;
            }
            if (statusLine != lastStatusLog_) {
                lastStatusLog_ = statusLine;
                if (!statusLine.empty()) {
                    Log(L"TVCaptionZh: " + Utf8ToWide(statusLine));
                    Debug("status " + statusLine);
                }
            }
        }

        RECT surface{};
        // The compositor window can exist while TVCaptionMod2 is disabled. In that
        // state textures are accepted but not painted, so require Mod2 to be drawing.
        bool useOsd = Mod2Drawing() && osd_.Available() && osd_.SurfaceRect(surface);
        RECT video = haveView ? view.video : RECT{};
        bool haveVideo = haveView && video.right > video.left && video.bottom > video.top;
        if (useOsd && haveView) {
            // Keep overlay coordinates on the same video image the compositor paints.
            video = VideoRectForSurface(view, surface);
            haveVideo = video.right > video.left && video.bottom > video.top;
        }
        if (!useOsd && !haveVideo) {
            ClearRenderers();
            lastViewKey_.clear();
            return;
        }
        std::string viewKey = std::string(useOsd ? "osd" : "wnd") + (view.fullscreen ? "F" : "W") +
                              std::to_string(reinterpret_cast<uintptr_t>(view.owner)) + "|" +
                              std::to_string(video.left) + "," + std::to_string(video.top) + "," +
                              std::to_string(video.right) + "," + std::to_string(video.bottom) + "|" +
                              std::to_string(surface.left) + "," + std::to_string(surface.top) + "," +
                              std::to_string(surface.right) + "," + std::to_string(surface.bottom);
        if (viewKey != lastViewKey_) {
            // A resize, fullscreen toggle, or path switch must drop the previous image
            // before the new one is drawn. Otherwise the old compositor texture or
            // layered window stays on screen beside the new caption.
            ClearRenderers();
            lastViewKey_ = viewKey;
        }

        if (useOsd) {
            overlay_.Dismiss();
            status_.Dismiss();
        } else {
            osd_.ClearAll();
            HWND owner = haveView ? view.owner : app;
            overlay_.SetOwner(owner);
            status_.SetOwner(owner);
        }

        int areaW = useOsd ? (surface.right - surface.left) : (video.right - video.left);
        int areaH = useOsd ? (surface.bottom - surface.top) : (video.bottom - video.top);
        tvc::CaptionMetrics metrics = ScaledMetrics(areaH);
        int maxW = areaW - 16;
        if (maxW < 40) maxW = 40;

        std::vector<uint32_t> jaPx, zhPx, block;
        int jaW = 0, jaH = 0, zhW = 0, zhH = 0;
        tvc::CaptionStyle style;
        style.textColor = cfg_.textColor;
        style.backColor = cfg_.backColor;
        style.backOpacity = cfg_.backOpacity;
        style.boxPadding = metrics.boxPadding;
        style.outline = metrics.outline;
        if (!ja.empty()) tvc::RenderCaptionLine(Utf8ToWide(ja), metrics.japaneseFontSize, cfg_.fontName, maxW, style, jaPx, jaW, jaH);
        if (!zh.empty()) tvc::RenderCaptionBlock(Utf8ToWide(zh), metrics.fontSize, cfg_.fontName, maxW, 2, style, zhPx, zhW, zhH);
        int blockW = (std::max)(jaW, zhW);
        int blockH = jaH + zhH + ((jaH > 0 && zhH > 0) ? metrics.lineGap : 0);
        if (blockW > 0 && blockH > 0) {
            block.assign(static_cast<size_t>(blockW) * blockH, 0);
            if (jaH > 0) Blit(block, blockW, blockH, jaPx, jaW, jaH, (blockW - jaW) / 2, 0);
            if (zhH > 0) Blit(block, blockW, blockH, zhPx, zhW, zhH, (blockW - zhW) / 2, jaH + (jaH > 0 ? metrics.lineGap : 0));
        }

        int x = 0, y = 0;
        tvc::CaptionRect jaVideo;
        if (blockW > 0) {
            tvc::PlaceRequest place;
            place.areaW = areaW;
            place.areaH = areaH;
            place.blockW = blockW;
            place.blockH = blockH;
            place.avoidGap = metrics.avoidGap;
            place.preferAbove = cfg_.preferPosition == "above";
            place.marginBottom = metrics.marginBottom;
            place.offsetX = cfg_.offsetX;
            place.offsetY = cfg_.offsetY;
            bool avoid = cfg_.followCaption && cfg_.avoidJapanese && Mod2Drawing();
            place.avoidJapanese = avoid;
            if (avoid) {
                jaVideo = tvc::MapStatementToVideo(layout, areaW, areaH, ReadMod2View());
                place.japanese = jaVideo;
            }
            tvc::PlaceResult placed = tvc::PlaceCaption(place);
            x = placed.x;
            y = placed.y;
        }

        std::string drawKey = ja + "|" + zh + "|" + statusLine + "|" + (useOsd ? "osd" : "wnd") + "|" +
                              std::to_string(x) + "," + std::to_string(y) + "|" +
                              std::to_string(areaW) + "x" + std::to_string(areaH);
        if (drawKey != lastDrawLog_) {
            lastDrawLog_ = drawKey;
            Debug(std::string("draw ") + (useOsd ? "compositor" : "overlay") +
                  (view.fullscreen ? " fullscreen" : " windowed") +
                  " ja=" + ja + " zh=" + zh +
                  " place=" + std::to_string(x) + "," + std::to_string(y) +
                  " avoid=" + std::to_string(jaVideo.left) + "," + std::to_string(jaVideo.top) +
                  "-" + std::to_string(jaVideo.right) + "," + std::to_string(jaVideo.bottom) +
                  " rows=" + std::to_string(layout.rowCount) +
                  " area=" + std::to_string(areaW) + "x" + std::to_string(areaH) +
                  " font=" + std::to_string(metrics.fontSize));
        }

        if (block.empty()) {
            // Timeout or a cleared caption must disappear from whichever path drew it.
            osd_.ClearTexture(0);
            overlay_.Dismiss();
        } else if (useOsd) {
            if (!osd_.SetTexture(0, block, blockW, blockH, x, y)) {
                Debug("osd texture failed, falling back to overlay");
                useOsd = false;
                osd_.ClearAll();
            }
        }
        if (!useOsd) {
            if (!haveVideo) {
                overlay_.Hide();
            } else if (block.empty()) {
                overlay_.Hide();
            } else {
                int videoW = video.right - video.left;
                int videoH = video.bottom - video.top;
                if (videoW != areaW || videoH != areaH) {
                    tvc::CaptionMetrics overlayMetrics = ScaledMetrics(videoH);
                    tvc::PlaceRequest place;
                    place.areaW = videoW;
                    place.areaH = videoH;
                    place.blockW = blockW;
                    place.blockH = blockH;
                    place.avoidGap = overlayMetrics.avoidGap;
                    place.preferAbove = cfg_.preferPosition == "above";
                    place.marginBottom = overlayMetrics.marginBottom;
                    place.offsetX = cfg_.offsetX;
                    place.offsetY = cfg_.offsetY;
                    bool avoid = cfg_.followCaption && cfg_.avoidJapanese && Mod2Drawing();
                    place.avoidJapanese = avoid;
                    if (avoid) place.japanese = tvc::MapStatementToVideo(layout, videoW, videoH, ReadMod2View());
                    tvc::PlaceResult placed = tvc::PlaceCaption(place);
                    x = placed.x;
                    y = placed.y;
                }
                // Same video-relative placement as the compositor path.
                int ox = video.left + x;
                int oy = video.top + y;
                overlay_.SetOwner(haveView ? view.owner : app);
                overlay_.ShowBitmap(ox, oy, block, blockW, blockH);
                osd_.ClearAll();
            }
        }

        if (!cfg_.showStatus || statusLine.empty()) {
            osd_.ClearTexture(1);
            status_.Dismiss();
            return;
        }
        std::vector<uint32_t> stPx;
        int stW = 0, stH = 0;
        int statusFont = (std::max)(12, metrics.fontSize * 2 / 5);
        if (!tvc::RenderStatusLine(Utf8ToWide(statusLine), statusFont, cfg_.fontName,
                                   maxW, stPx, stW, stH)) {
            return;
        }
        int statusPad = (std::max)(8, metrics.avoidGap);
        if (useOsd) osd_.SetTexture(1, stPx, stW, stH, statusPad, statusPad);
        else if (haveVideo) {
            status_.SetOwner(view.owner);
            status_.ShowBitmap(video.left + statusPad, video.top + statusPad, stPx, stW, stH);
        } else status_.Hide();
    }

    static LRESULT CALLBACK MsgProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
        if (msg == WM_NCCREATE) {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
        }
        auto* self = reinterpret_cast<Plugin*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (msg == WM_TIMER && self) {
            self->PollHostService();
            self->PollCallbackLog();
            self->DrawFrame();
            return 0;
        }
        return DefWindowProcW(hwnd, msg, wp, lp);
    }

    void PollHostService() {
        if (!g_app) return;
        int index = g_app->GetService();
        TVTest::ServiceInfo si{};
        int video = -1;
        int subtitle = -1;
        WORD serviceId = 0;
        std::string name;
        if (index >= 0 && g_app->GetServiceInfo(index, &si)) {
            video = si.VideoPID;
            subtitle = si.SubtitlePID;
            serviceId = si.ServiceID;
            name = WideToUtf8(si.szServiceName);
        }
        hostVideoPid_ = video > 0 ? video : -1;
        hostSubtitlePid_ = subtitle > 0 ? subtitle : -1;
        std::string line = "service index=" + std::to_string(index) +
                           " id=" + std::to_string(serviceId) +
                           " video=" + std::to_string(video) +
                           " subtitle=" + std::to_string(subtitle) +
                           " name=" + name;
        if (line != lastHostLog_) {
            lastHostLog_ = line;
            Debug(line);
        }
    }

    void PollCallbackLog() {
        uint64_t n = callbackPackets_.load();
        if (n == 0) {
            if (!zeroCallbackLogged_ && startedTick_ != 0 && GetTickCount64() - startedTick_ >= 2000) {
                zeroCallbackLogged_ = true;
                Debug("callback packets=0 after 2s; TVTest has not delivered TS packets");
            }
            return;
        }
        ULONGLONG now = GetTickCount64();
        if (lastCallbackLog_ == 0) {
            Debug("queue enqueue first packet");
            lastCallbackLog_ = n;
            lastCallbackLogTick_ = now;
            return;
        }
        if (now - lastCallbackLogTick_ >= 30000) {
            size_t depth = 0;
            {
                std::lock_guard<std::mutex> lock(mu_);
                depth = queue_.size();
            }
            Debug("callback packets=" + std::to_string(n) +
                  " enqueue=" + std::to_string(n) +
                  " dequeue=" + std::to_string(dequeuedPackets_.load()) +
                  " queue=" + std::to_string(depth) +
                  " syncErr=" + std::to_string(callbackSyncErrors_.load()) +
                  " scrambled=" + std::to_string(callbackScrambled_.load()) +
                  " drops=" + std::to_string(queueDrops_.load()));
            lastCallbackLog_ = n;
            lastCallbackLogTick_ = now;
        }
    }

    struct ViewInfo {
        HWND owner = nullptr;
        HWND container = nullptr;
        RECT video{};
        bool fullscreen = false;
    };

    static bool ClassEndsWith(HWND hwnd, const wchar_t* suffix) {
        wchar_t name[128];
        if (!hwnd || !GetClassNameW(hwnd, name, 128)) return false;
        size_t n = wcslen(name);
        size_t m = wcslen(suffix);
        return n >= m && wcscmp(name + (n - m), suffix) == 0;
    }

    static HWND FindProcessWindowBySuffix(const wchar_t* suffix) {
        struct Param { const wchar_t* suffix; HWND found; } param{suffix, nullptr};
        EnumWindows([](HWND hwnd, LPARAM lp) -> BOOL {
            auto* p = reinterpret_cast<Param*>(lp);
            DWORD pid = 0;
            GetWindowThreadProcessId(hwnd, &pid);
            if (pid != GetCurrentProcessId() || !IsWindowVisible(hwnd)) return TRUE;
            if (ClassEndsWith(hwnd, p->suffix)) {
                p->found = hwnd;
                return FALSE;
            }
            return TRUE;
        }, reinterpret_cast<LPARAM>(&param));
        return param.found;
    }

    static HWND FindChildBySuffix(HWND parent, const wchar_t* suffix) {
        if (!parent) return nullptr;
        struct Param { const wchar_t* suffix; HWND found; } param{suffix, nullptr};
        EnumChildWindows(parent, [](HWND hwnd, LPARAM lp) -> BOOL {
            auto* p = reinterpret_cast<Param*>(lp);
            if (ClassEndsWith(hwnd, p->suffix)) {
                p->found = hwnd;
                return FALSE;
            }
            return TRUE;
        }, reinterpret_cast<LPARAM>(&param));
        return param.found;
    }

    static RECT ClientScreenRect(HWND hwnd) {
        RECT rc{};
        if (!hwnd || !GetClientRect(hwnd, &rc)) return {};
        POINT tl{rc.left, rc.top};
        POINT br{rc.right, rc.bottom};
        ClientToScreen(hwnd, &tl);
        ClientToScreen(hwnd, &br);
        return {tl.x, tl.y, br.x, br.y};
    }

    RECT Letterbox(const RECT& container) const {
        RECT video = container;
        int width = container.right - container.left;
        int height = container.bottom - container.top;
        if (width <= 0 || height <= 0) return video;
        int aspectX = 16;
        int aspectY = 9;
        double cropX = 1.0;
        TVTest::VideoInfo info{};
        info.Size = sizeof(info);
        if (g_app && g_app->GetVideoInfo(&info)) {
            if (info.Height == 480 && info.YAspect * 4 == 3 * info.XAspect) {
                aspectX = 4;
                aspectY = 3;
            }
            if (info.Width > 0) {
                cropX = static_cast<double>(info.SourceRect.right - info.SourceRect.left) / info.Width;
            }
        }
        if (cropX <= 0.0) cropX = 1.0;
        if (aspectX * cropX * height < aspectY * width) {
            int videoW = static_cast<int>(aspectX * cropX * height / aspectY);
            video.left = container.left + (width - videoW) / 2;
            video.right = video.left + videoW;
        } else {
            int videoH = static_cast<int>(aspectY * width / (aspectX * cropX));
            video.top = container.top + (height - videoH) / 2;
            video.bottom = video.top + videoH;
        }
        return video;
    }

    bool FindView(ViewInfo& out) {
        out = {};
        if (!g_app) return false;
        HWND app = g_app->GetAppWindow();
        out.fullscreen = g_app->GetFullscreen();
        HWND root = app;
        if (out.fullscreen) {
            HWND full = FindProcessWindowBySuffix(L" Fullscreen");
            if (full) root = full;
        }
        if (!root) return false;
        HWND container = FindChildBySuffix(root, L" Video Container");
        if (!container && root != app) container = FindChildBySuffix(app, L" Video Container");
        if (!container) container = root;
        out.owner = root;
        out.container = container;
        out.video = Letterbox(ClientScreenRect(container));
        videoHost_ = root;
        std::string line = std::string("view ") + (out.fullscreen ? "fullscreen" : "windowed") +
                           " video=" + std::to_string(out.video.left) + "," + std::to_string(out.video.top) +
                           "-" + std::to_string(out.video.right) + "," + std::to_string(out.video.bottom);
        if (line != lastViewLog_) {
            lastViewLog_ = line;
            Debug(line);
        }
        return out.video.right > out.video.left && out.video.bottom > out.video.top;
    }

    static RECT VideoRectForSurface(const ViewInfo& view, const RECT& surface) {
        int sw = surface.right - surface.left;
        int sh = surface.bottom - surface.top;
        RECT container = ClientScreenRect(view.container);
        int cw = container.right - container.left;
        int ch = container.bottom - container.top;
        // EVR/VMR report the video rect in the container client area.
        if (surface.left >= 0 && surface.top >= 0 && surface.right <= cw + 2 && surface.bottom <= ch + 2 &&
            sw > 0 && sh > 0) {
            return {container.left + surface.left, container.top + surface.top,
                    container.left + surface.right, container.top + surface.bottom};
        }
        // Some renderers return screen coordinates.
        if (surface.left >= container.left - 2 && surface.top >= container.top - 2 &&
            surface.right <= container.right + 2 && surface.bottom <= container.bottom + 2) {
            return surface;
        }
        return view.video;
    }

    tvc::CaptionMetrics ScaledMetrics(int videoHeight) const {
        tvc::CaptionMetrics base;
        base.fontSize = cfg_.fontSize;
        base.japaneseFontSize = cfg_.japaneseFontSize;
        base.boxPadding = cfg_.boxPadding;
        base.avoidGap = cfg_.avoidGap;
        base.marginBottom = cfg_.marginBottom;
        base.lineGap = cfg_.lineGap;
        base.outline = cfg_.outline;
        return tvc::ScaleCaptionMetrics(base, cfg_.autoScale, videoHeight, cfg_.scaleBaseHeight);
    }

public:
    void ClearRenderers() {
        osd_.ClearAll();
        overlay_.Dismiss();
        status_.Dismiss();
    }

    void OnViewChanged(const char* why) {
        if (!running_) return;
        ClearRenderers();
        lastDrawLog_.clear();
        lastViewLog_.clear();
        lastViewKey_.clear();
        Debug(std::string("view change ") + why);
        DrawFrame();
    }

private:

    tvc::PluginConfig cfg_;
    tvc::TranslateCache cache_{2048};
    tvc::Translator translator_;
    tvc::CaptionExtractor extractor_;
    tvc::CaptionGate gate_;
    tvc::ContextWindow context_;
    tvc::Overlay overlay_;
    tvc::Overlay status_;
    tvc::OsdClient osd_;
    std::wstring iniPath_;
    std::wstring cachePath_;
    std::wstring logPath_;

    std::atomic<bool> running_{false};
    std::atomic<bool> reset_{false};
    std::atomic<int> hostVideoPid_{-1};
    std::atomic<int> hostSubtitlePid_{-1};
    std::atomic<uint64_t> callbackPackets_{0};
    std::atomic<uint64_t> dequeuedPackets_{0};
    std::atomic<uint64_t> callbackSyncErrors_{0};
    std::atomic<uint64_t> callbackScrambled_{0};
    std::atomic<uint64_t> queueDrops_{0};
    uint64_t lastCallbackLog_ = 0;
    ULONGLONG lastCallbackLogTick_ = 0;
    ULONGLONG startedTick_ = 0;
    bool zeroCallbackLogged_ = false;
    std::string lastHostLog_;
    std::thread worker_;
    std::thread translatorThread_;
    std::mutex mu_;
    std::condition_variable cv_;
    std::deque<Packet> queue_;
    std::mutex tcvMu_;
    std::condition_variable tcv_;
    std::mutex stateMu_;
    std::string pendingJa_;
    std::string japanese_;
    std::string chinese_;
    std::string chineseSource_;
    std::string lastStatusLog_;
    std::string lastStatusBackend_;
    ULONGLONG statusShownUntil_ = 0;
    std::string lastDrawLog_;
    uint64_t generation_ = 1;
    uint64_t chineseGen_ = 0;
    int64_t pendingPts_ = -1;
    int64_t lastPcrMs_ = -1;
    ULONGLONG pendingTick_ = 0;
    ULONGLONG lastCaptionTick_ = 0;
    bool captionTimedOut_ = false;
    int captionBottom_ = 0;
    int planeHeight_ = 540;
    tvc::StatementLayout layout_;
    HWND hwndMsg_ = nullptr;
    HWND videoHost_ = nullptr;
    std::string lastViewLog_;
    std::string lastViewKey_;

public:
    void RequestReset() { reset_ = true; }
};

Plugin g_plugin;

constexpr int kCmdSettings = 1;

void OpenSettingsDialog(HWND owner) {
    if (!owner && g_app) owner = g_app->GetAppWindow();
    std::wstring ini = ModuleBase() + L".ini";
    tvc::ShowSettingsDialog(owner, g_inst, ini, [](void*) { g_plugin.ApplySavedSettings(); }, nullptr);
}

}  // namespace

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) g_inst = inst;
    return TRUE;
}

extern "C" TVTEST_EXPORT(DWORD) TVTGetVersion() {
    return TVTEST_PLUGIN_VERSION;
}

extern "C" TVTEST_EXPORT(BOOL) TVTGetPluginInfo(TVTest::PluginInfo* info) {
    info->Type = TVTest::PLUGIN_TYPE_NORMAL;
    info->Flags = TVTest::PLUGIN_FLAG_HASSETTINGS;
    info->pszPluginName = PluginTranslate(L"TVCaptionZh（字幕翻訳）");
    info->pszCopyright = L"TVCaptionZh; caption decoding uses libaribcaption (MIT)";
    info->pszDescription = PluginTranslate(L"日本語字幕を選んだ言語に翻訳して表示します");
    return TRUE;
}

extern "C" TVTEST_EXPORT(BOOL) TVTInitialize(TVTest::PluginParam* param) {
    g_app = new TVTest::CTVTestApp(param);
    TVTest::PluginCommandInfo command{};
    command.Size = sizeof(command);
    command.ID = kCmdSettings;
    command.pszText = L"Settings";
    command.pszName = PluginTranslate(L"設定");
    command.pszDescription = PluginTranslate(L"TVCaptionZh の設定を開く");
    g_app->RegisterPluginCommand(&command);
    g_app->SetEventCallback([](UINT event, LPARAM l1, LPARAM, void*) -> LRESULT {
        switch (event) {
        case TVTest::EVENT_PLUGINENABLE:
            return g_plugin.Enable(l1 != 0) ? TRUE : FALSE;
        case TVTest::EVENT_PLUGINSETTINGS:
            OpenSettingsDialog(reinterpret_cast<HWND>(l1));
            return TRUE;
        case TVTest::EVENT_COMMAND:
            if (l1 == kCmdSettings) {
                OpenSettingsDialog(g_app ? g_app->GetAppWindow() : nullptr);
                return TRUE;
            }
            return FALSE;
        case TVTest::EVENT_CHANNELCHANGE:
        case TVTest::EVENT_SERVICECHANGE:
        case TVTest::EVENT_SERVICEUPDATE:
            g_plugin.RequestReset();
            break;
        case TVTest::EVENT_FULLSCREENCHANGE:
            g_plugin.OnViewChanged(l1 ? "fullscreen" : "windowed");
            break;
        case TVTest::EVENT_PREVIEWCHANGE:
            g_plugin.OnViewChanged(l1 ? "preview on" : "preview off");
            break;
        default:
            break;
        }
        return 0;
    }, nullptr);
    return TRUE;
}

extern "C" TVTEST_EXPORT(BOOL) TVCaptionZhShowSettings(HWND owner) {
    if (!g_inst) return FALSE;
    std::wstring ini = ModuleBase() + L".ini";
    return tvc::ShowSettingsDialog(owner, g_inst, ini, nullptr, nullptr) ? TRUE : FALSE;
}

extern "C" TVTEST_EXPORT(BOOL) TVCaptionZhShowLanguageChooser(HWND owner) {
    if (!g_inst) return FALSE;
    std::wstring ini = ModuleBase() + L".ini";
    return tvc::ShowLanguageChooser(owner, g_inst, ini) ? TRUE : FALSE;
}

extern "C" TVTEST_EXPORT(BOOL) TVTFinalize() {
    g_plugin.Enable(false);
    delete g_app;
    g_app = nullptr;
    return TRUE;
}

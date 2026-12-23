#include "caption_cleanup.h"
#include "caption_gate.h"
#include "caption_place.h"
#include "display_text.h"
#include "plugin_config.h"
#include "translate_api.h"
#include "translate_cache.h"
#include "ts_demux.h"

#include <cstdint>
#include <cstring>
#include <iostream>
#include <string>
#include <utility>
#include <vector>

static int g_fails = 0;

#define CHECK(cond) do { \
    if (!(cond)) { \
        std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << " " << #cond << "\n"; \
        ++g_fails; \
    } \
} while (0)

int main() {
    using namespace tvc;

    CleanupOptions opt;
    std::string cleaned = CleanupCaptionText("（田中）今日は♪晴れです\n《きょう》", opt);
    CHECK(cleaned.find("田中") == std::string::npos);
    CHECK(cleaned.find("今日は") != std::string::npos);
    CHECK(cleaned.find("♪") == std::string::npos);
    CHECK(!CaptionTextIsSkippable(cleaned));
    CHECK(CaptionTextIsSkippable("♪♪"));
    CHECK(CaptionShouldTranslate(true, "軽う済んでよかったな"));
    CHECK(!CaptionShouldTranslate(true, ""));
    CHECK(!CaptionShouldTranslate(false, "♪♪"));
    {
        // A 2-row statement whose stored box only covered the first row must grow
        // by the full row count and the line pitch, including spacing.
        StatementLayout layout;
        layout.planeWidth = 960;
        layout.planeHeight = 540;
        layout.rowCount = 2;
        layout.linePitch = 60;  // 36px glyph + 24px vertical spacing
        layout.charPitch = 48;  // wide character spacing
        layout.textTop = 400;
        layout.lastRowTop = 400;  // first row only
        layout.bounds = {180, 400, 780, 460};
        ExpandStatementBounds(layout);
        CHECK(layout.bounds.top == 400);
        CHECK(layout.bounds.bottom == 520);

        layout.lastRowTop = 460;
        layout.bounds.bottom = 500;  // second row present but short of pitch
        ExpandStatementBounds(layout);
        CHECK(layout.bounds.bottom == 520);

        Mod2View view;
        CaptionRect mapped = MapStatementToVideo(layout, 1920, 1080, view);
        CHECK(mapped.top == 800);
        CHECK(mapped.bottom == 1040);
        CHECK(mapped.left == 360);
        CHECK(mapped.right == 1560);

        layout.planeWidth = 1920;
        layout.planeHeight = 1080;
        layout.bounds = {360, 800, 1560, 1040};
        CaptionRect mappedHd = MapStatementToVideo(layout, 1920, 1080, view);
        CHECK(mappedHd.top == 800);
        CHECK(mappedHd.bottom == 1040);

        PlaceRequest place;
        place.areaW = 1920;
        place.areaH = 1080;
        place.blockW = 640;
        place.blockH = 44;
        place.avoidJapanese = true;
        place.avoidGap = 8;
        place.japanese = mapped;
        PlaceResult bottomJa = PlaceCaption(place);
        CHECK(bottomJa.y + place.blockH <= mapped.top - place.avoidGap);
        CHECK(bottomJa.y >= 0);

        place.japanese = {200, 40, 1700, 160};
        PlaceResult topJa = PlaceCaption(place);
        CHECK(topJa.y >= place.japanese.bottom + place.avoidGap);
        CHECK(topJa.y + place.blockH <= place.areaH);

        place.preferAbove = true;
        place.japanese = {200, 400, 1700, 520};
        PlaceResult preferAbove = PlaceCaption(place);
        CHECK(preferAbove.y + place.blockH <= place.japanese.top - place.avoidGap);
    }

    {
        CHECK(ScaleMetric(28, 480, 480, 12, 96) == 28);
        CHECK(ScaleMetric(28, 1080, 480, 12, 96) == 63);
        CHECK(ScaleMetric(8, 1080, 480, 2, 36) == 18);
        CaptionMetrics base;
        CaptionMetrics scaled = ScaleCaptionMetrics(base, true, 1080, 480);
        CHECK(scaled.fontSize == 63);
        CHECK(scaled.japaneseFontSize == 50);
        CHECK(scaled.avoidGap == 18);
        CHECK(scaled.boxPadding == 14);
        CaptionMetrics fixed = ScaleCaptionMetrics(base, false, 1080, 480);
        CHECK(fixed.fontSize == 28);
        CHECK(ScaleMetric(28, 120, 480, 12, 96) == 12);
    }

    CHECK(BuildDisplayText("chinese", "今日は", "今天") == "今天");
    CHECK(BuildDisplayText("japanese", "今日は", "今天") == "今日は");
    CHECK(BuildDisplayText("both", "今日は", "今天") == "今日は\n今天");
    CHECK(BuildDisplayText("both", "今日は", "") == "今日は");
    CHECK(BuildDisplayText("both", "", "今天") == "今天");
    CHECK(JoinOneLine("軽う済んで\nよかったな") == "軽う済んで よかったな");
    CHECK(BuildDisplayText("both", "上の行\n下の行", "上面\n下面") == "上の行 下の行\n上面 下面");

    std::string web;
    CHECK(ParseGoogleWebBody("[[[\"今天天气很好\",\"今日はいい天気です\",null,null,3]],null,\"ja\"]", web));
    CHECK(web == "今天天气很好");

    std::string dict;
    CHECK(ParseGoogleDictBody("[\"今天天气很好\"]", dict));
    CHECK(dict == "今天天气很好");

    CHECK(LooksLikeGarbageTranslation("今日はいい天気です", "今日はいい天気です"));
    CHECK(LooksLikeGarbageTranslation("こんにちは", "You're using an older version of DeepL."));
    CHECK(!LooksLikeGarbageTranslation("今日はいい天気です", "今天天气很好"));

    BackendConfig edge;
    edge.kind = BackendKind::Edge;
    HttpRequest er = BuildTranslateRequest(edge, {"今日は"}, "");
    CHECK(er.url.find("edge.microsoft.com/translate/translatetext") != std::string::npos);
    CHECK(er.url.find("zh-Hans") != std::string::npos);
    CHECK(er.body.find("今日は") != std::string::npos);

    BackendConfig dw;
    dw.kind = BackendKind::DeepLWeb;
    HttpRequest dr = BuildTranslateRequest(dw, {"今日は"}, "");
    CHECK(dr.url.find("oneshot-free.www.deepl.com") != std::string::npos);
    bool sawNone = false;
    for (auto& h : dr.headers) if (h.first == "Authorization" && h.second == "None") sawNone = true;
    CHECK(sawNone);

    BackendConfig dl;
    dl.kind = BackendKind::DeepL;
    dl.apiKey = "abc:fx";
    dl.endpointMode = "auto";
    HttpRequest dlr = BuildTranslateRequest(dl, {"今日は"}, "前文");
    CHECK(dlr.url.find("api-free.deepl.com") != std::string::npos);
    CHECK(dlr.body.find("ZH-HANS") != std::string::npos);
    CHECK(dlr.body.find("前文") != std::string::npos);

    BackendConfig az;
    az.kind = BackendKind::Azure;
    az.apiKey = "k";
    az.region = "japaneast";
    HttpRequest ar = BuildTranslateRequest(az, {"今日は"}, "");
    CHECK(ar.url.find("to=zh-Hans") != std::string::npos);

    BackendConfig gc;
    gc.kind = BackendKind::GoogleCloud;
    gc.apiKey = "k";
    gc.endpointMode = "v2";
    HttpRequest gr = BuildTranslateRequest(gc, {"今日は"}, "");
    CHECK(gr.url.find("language/translate/v2") != std::string::npos);
    CHECK(gr.body.find("zh-CN") != std::string::npos);

    BackendConfig gm;
    gm.kind = BackendKind::Gemini;
    HttpRequest mr = BuildTranslateRequest(gm, {"今日は"}, "前の字幕");
    CHECK(mr.url.find("generativelanguage.googleapis.com/v1beta/openai/chat/completions") != std::string::npos);
    CHECK(mr.body.find("gemini-3.5-flash-lite") != std::string::npos);

    BackendConfig ds;
    ds.kind = BackendKind::DeepSeek;
    HttpRequest sr = BuildTranslateRequest(ds, {"今日は"}, "");
    CHECK(sr.body.find("deepseek-flash") != std::string::npos);
    CHECK(sr.body.find("disabled") != std::string::npos);

    TranslateResult edgeParsed = ParseTranslateResponse(
        BackendKind::Edge, 200,
        "[{\"translations\":[{\"text\":\"今天天气很好\",\"to\":\"zh-Hans\"}]}]", 1);
    CHECK(edgeParsed.ok);
    CHECK(edgeParsed.texts.size() == 1 && edgeParsed.texts[0] == "今天天气很好");

    TranslateResult limited = ParseTranslateResponse(BackendKind::DeepL, 456, "{\"message\":\"quota\"}", 1);
    CHECK(!limited.ok);
    CHECK(limited.fail == FailKind::Quota);
    TranslateResult rate = ParseTranslateResponse(BackendKind::Edge, 429, "slow down", 1);
    CHECK(rate.fail == FailKind::Retry);
    CHECK(ClassifyFailure(BackendKind::Edge, 403, "blocked") == FailKind::Retry);
    CHECK(ClassifyFailure(BackendKind::GoogleWeb, 403, "") == FailKind::Retry);
    CHECK(ClassifyFailure(BackendKind::DeepL, 403, "forbidden") == FailKind::Auth);
    CHECK(LooksLikeGarbageTranslation("今日は", "MYMEMORY WARNING: YOU USED ALL AVAILABLE FREE TRANSLATIONS"));

    PluginConfig cfg;
    auto order = cfg.ResolveOrder();
    CHECK(order.size() >= 3);
    CHECK(order[0] == BackendKind::Edge);
    CHECK(order[1] == BackendKind::GoogleWeb);
    CHECK(order[2] == BackendKind::DeepLWeb);
    cfg.deeplKey = "abc:fx";
    order = cfg.ResolveOrder();
    CHECK(order[0] == BackendKind::DeepL);
    CHECK(order[1] == BackendKind::Edge);
    cfg.azureKey = "k";
    cfg.geminiKey = "g";
    order = cfg.ResolveOrder();
    CHECK(order[0] == BackendKind::DeepL);
    CHECK(order[1] == BackendKind::Azure);
    CHECK(order[2] == BackendKind::Gemini);
    CHECK(order[3] == BackendKind::Edge);

    TranslateCache cache(2);
    cache.Put("a", "1");
    cache.Put("b", "2");
    cache.Put("c", "3");
    std::string v;
    CHECK(!cache.Get("a", v));
    CHECK(cache.Get("c", v) && v == "3");

    CaptionGate gate;
    gate.SetFinalizeMs(100);
    CHECK(gate.Offer("途中", 0));
    CHECK(gate.Offer("確定した字幕", 20));
    std::string fin;
    CHECK(!gate.TakeFinal(50, fin));
    CHECK(gate.TakeFinal(130, fin));
    CHECK(fin == "確定した字幕");

    // PAT + PMT smoke: reset and feed a non-TS byte should be ignored.
    TsDemux demux;
    uint8_t junk[188]{};
    demux.Feed(junk, [](const CaptionPes&) {});
    CHECK(demux.CaptionPid() == -1);

    auto packet = [](int pid, bool start, const std::vector<uint8_t>& payload, int scramble) {
        std::vector<uint8_t> ts(188, 0xFF);
        ts[0] = 0x47;
        ts[1] = static_cast<uint8_t>((start ? 0x40 : 0) | ((pid >> 8) & 0x1F));
        ts[2] = static_cast<uint8_t>(pid & 0xFF);
        ts[3] = static_cast<uint8_t>(0x10 | ((scramble & 0x3) << 6));
        size_t n = payload.size() < 184 ? payload.size() : 184;
        std::memcpy(ts.data() + 4, payload.data(), n);
        return ts;
    };
    auto sectionPayload = [](const std::vector<uint8_t>& section) {
        std::vector<uint8_t> payload;
        payload.push_back(0);  // pointer_field
        payload.insert(payload.end(), section.begin(), section.end());
        return payload;
    };
    auto patSection = [](const std::vector<std::pair<int, int>>& programs) {
        std::vector<uint8_t> sec(8, 0);
        sec[0] = 0x00;
        sec[3] = 0x00;
        sec[4] = 0x01;
        sec[5] = 0xC1;
        for (auto [program, pid] : programs) {
            sec.push_back(static_cast<uint8_t>(program >> 8));
            sec.push_back(static_cast<uint8_t>(program & 0xFF));
            sec.push_back(static_cast<uint8_t>(0xE0 | ((pid >> 8) & 0x1F)));
            sec.push_back(static_cast<uint8_t>(pid & 0xFF));
        }
        sec.insert(sec.end(), 4, 0);  // CRC placeholder
        int sectionLength = static_cast<int>(sec.size()) - 3;
        sec[1] = static_cast<uint8_t>(0xB0 | ((sectionLength >> 8) & 0x0F));
        sec[2] = static_cast<uint8_t>(sectionLength & 0xFF);
        return sec;
    };
    auto pmtSection = [](int program, int pcr, const std::vector<std::vector<uint8_t>>& streams) {
        std::vector<uint8_t> sec(12, 0);
        sec[0] = 0x02;
        sec[3] = static_cast<uint8_t>(program >> 8);
        sec[4] = static_cast<uint8_t>(program & 0xFF);
        sec[5] = 0xC1;
        sec[8] = static_cast<uint8_t>(0xE0 | ((pcr >> 8) & 0x1F));
        sec[9] = static_cast<uint8_t>(pcr & 0xFF);
        sec[10] = 0xF0;
        sec[11] = 0x00;
        for (const auto& es : streams) sec.insert(sec.end(), es.begin(), es.end());
        sec.insert(sec.end(), 4, 0);
        int sectionLength = static_cast<int>(sec.size()) - 3;
        sec[1] = static_cast<uint8_t>(0xB0 | ((sectionLength >> 8) & 0x0F));
        sec[2] = static_cast<uint8_t>(sectionLength & 0xFF);
        return sec;
    };
    auto esVideo = [](int pid) {
        return std::vector<uint8_t>{0x1B, static_cast<uint8_t>(0xE0 | ((pid >> 8) & 0x1F)),
                                    static_cast<uint8_t>(pid & 0xFF), 0xF0, 0x00};
    };
    auto esCaption = [](int pid, int componentTag, int dataComponent) {
        std::vector<uint8_t> es{0x06, static_cast<uint8_t>(0xE0 | ((pid >> 8) & 0x1F)),
                                static_cast<uint8_t>(pid & 0xFF), 0xF0, 0x08,
                                0x52, 0x01, static_cast<uint8_t>(componentTag),
                                0xFD, 0x03, static_cast<uint8_t>(dataComponent >> 8),
                                static_cast<uint8_t>(dataComponent & 0xFF), 0x00};
        return es;
    };

    // ISDB-T PAT often lists the 1seg service first. Caption selection must follow the
    // video PID of the service being watched, and must accept the 1seg caption tag.
    {
        TsDemux multi;
        auto pat = packet(0, true, sectionPayload(patSection({{0x0738, 0x1FC8}, {1024, 0x0100}})), 0);
        auto pmt1 = packet(0x1FC8, true, sectionPayload(pmtSection(0x0738, 0x1F41, {
            esVideo(0x1F41), esCaption(0x1F40, 0x87, 0x0008)})), 0);
        auto pmtFull = packet(0x0100, true, sectionPayload(pmtSection(1024, 0x01F1, {
            esVideo(0x0111), esCaption(0x0130, 0x30, 0x0008), esCaption(0x0138, 0x38, 0x0008)})), 0);
        multi.SetHostPids(0x0111, 0);
        multi.Feed(pat.data(), [](const CaptionPes&) {});
        multi.Feed(pmt1.data(), [](const CaptionPes&) {});
        multi.Feed(pmtFull.data(), [](const CaptionPes&) {});
        CHECK(multi.CaptionPid() == 0x0130);
        CHECK(multi.SuperimposePid() == 0x0138);
        CHECK(multi.PmtPid() == 0x0100);

        TsDemux oneSeg;
        oneSeg.SetHostPids(0x1F41, 0);
        oneSeg.Feed(pat.data(), [](const CaptionPes&) {});
        oneSeg.Feed(pmt1.data(), [](const CaptionPes&) {});
        oneSeg.Feed(pmtFull.data(), [](const CaptionPes&) {});
        CHECK(oneSeg.CaptionPid() == 0x1F40);
    }

    // TVTest SubtitlePID is enough even before PMT parsing.
    {
        TsDemux host;
        host.SetHostPids(0x0111, 0x0130);
        CHECK(host.CaptionPid() == 0x0130);

        std::vector<uint8_t> pes{
            0x00, 0x00, 0x01, 0xBD, 0x00, 0x10,
            0x80, 0x80, 0x05, 0x21, 0x00, 0x01, 0x00, 0x01,
            0x80, 0xFF, 0xF0, 0x00, 0x00, 0x00, 0x00, 0x00};
        // PES_packet_length 0x10 covers the 16 bytes after the length field.
        int got = 0;
        auto ts = packet(0x0130, true, pes, 0);
        host.Feed(ts.data(), [&](const CaptionPes& out) {
            ++got;
            CHECK(!out.payload.empty());
            CHECK(out.payload[0] == 0x80);
        });
        CHECK(got == 1);
        CHECK(host.Stats().pesCaption == 1);

        auto scrambled = packet(0x0130, true, pes, 2);
        host.Feed(scrambled.data(), [&](const CaptionPes&) { ++got; });
        CHECK(got == 1);
        CHECK(host.Stats().scrambled == 1);
        CHECK(host.Stats().scrambledCaption == 1);
    }

    {
        std::string original =
            "\xEF\xBB\xBF; keep this comment\r\n"
            "[Settings]\r\n"
            "FontSize=28\r\n"
            "CustomKeep=yes\r\n"
            "; DebugLog stays commented until saved\r\n";
        auto updated = UpdateIniText(original, {{"FontSize", "32"}, {"DebugLog", "1"}, {"FontSize", "32"}});
        CHECK(updated.find("\xEF\xBB\xBF") == std::string::npos);
        CHECK(updated.find("; keep this comment") != std::string::npos);
        CHECK(updated.find("CustomKeep=yes") != std::string::npos);
        CHECK(updated.find("FontSize=32") != std::string::npos);
        CHECK(updated.find("FontSize=28") == std::string::npos);
        CHECK(updated.find("DebugLog=1") != std::string::npos);
        CHECK(updated.find("[Settings]") != std::string::npos);

        PluginConfig cfg;
        cfg.fontSize = 30;
        cfg.displayMode = "both";
        cfg.debugLog = true;
        auto pairs = ConfigIniPairs(cfg);
        bool sawFont = false;
        bool sawDebug = false;
        bool sawMode = false;
        for (const auto& pair : pairs) {
            if (pair.first == "FontSize" && pair.second == "30") sawFont = true;
            if (pair.first == "DebugLog" && pair.second == "1") sawDebug = true;
            if (pair.first == "DisplayMode" && pair.second == "both") sawMode = true;
            CHECK(pair.first != "GoogleCloudToken");
        }
        CHECK(sawFont && sawDebug && sawMode);
        CHECK(pairs.size() >= 50);
    }

    if (g_fails) {
        std::cerr << g_fails << " checks failed\n";
        return 1;
    }
    std::cout << "all checks passed\n";
    return 0;
}

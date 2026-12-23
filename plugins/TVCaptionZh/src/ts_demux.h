#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace tvc {

struct CaptionPes {
    std::vector<uint8_t> payload;  // PES payload starting at ARIB data_identifier
    int64_t ptsMs = -1;            // -1 if absent
    bool superimpose = false;
};

struct DemuxStats {
    uint64_t packets = 0;
    uint64_t syncErrors = 0;
    uint64_t transportErrors = 0;
    uint64_t scrambled = 0;
    uint64_t scrambledCaption = 0;
    uint64_t patSections = 0;
    uint64_t pmtSections = 0;
    uint64_t pesCaption = 0;
    uint64_t pesSuper = 0;
    uint64_t pesRejected = 0;
};

// Minimal MPEG-TS demux for ARIB caption PIDs. Feed 188-byte packets.
class TsDemux {
public:
    using PesCallback = std::function<void(const CaptionPes&)>;
    using LogFn = std::function<void(const std::string&)>;

    void Reset();
    void SetLog(LogFn log);
    // videoPid / subtitlePid come from TVTest GetServiceInfo. 0 or negative means unknown.
    void SetHostPids(int videoPid, int subtitlePid);
    void Feed(const uint8_t packet[188], const PesCallback& onPes);
    // Emit a buffered PES whose length was not known, for example after the stream goes idle.
    void FlushPending(const PesCallback& onPes);

    int64_t LastPcrMs() const { return lastPcrMs_; }
    int CaptionPid() const { return captionPid_; }
    int SuperimposePid() const { return superPid_; }
    int PmtPid() const { return pmtPid_; }
    const DemuxStats& Stats() const { return stats_; }
    bool HasPendingPes() const { return captionPes_.active || superPes_.active; }

private:
    struct PesBuf {
        std::vector<uint8_t> bytes;
        bool active = false;
    };

    struct EsInfo {
        int pid = -1;
        int streamType = 0;
        int componentTag = -1;
        int dataComponent = -1;
    };

    struct PmtInfo {
        int pmtPid = -1;
        int program = -1;
        int pcrPid = -1;
        std::vector<EsInfo> es;
        bool parsed = false;
        std::string lastLog;
    };

    void Log(const std::string& line);
    void ParsePat(const uint8_t* sec, int len);
    void ParsePmt(int pid, const uint8_t* sec, int len);
    void Reselect();
    void FeedPes(PesBuf& buf, const uint8_t* payload, int len, bool start, bool super, const PesCallback& onPes);
    void EmitPes(PesBuf& buf, bool super, const PesCallback& onPes);
    bool PesComplete(const PesBuf& buf) const;

    LogFn log_;
    int hostVideoPid_ = -1;
    int hostSubtitlePid_ = -1;
    int pmtPid_ = -1;
    int pcrPid_ = -1;
    int captionPid_ = -1;
    int superPid_ = -1;
    int64_t lastPcrMs_ = -1;
    std::string lastPatLog_;
    std::string lastChoiceLog_;
    std::vector<int> pmtPids_;
    std::vector<PmtInfo> pmts_;
    std::vector<uint8_t> patBuf_;
    std::vector<std::vector<uint8_t>> pmtBufs_;
    PesBuf captionPes_;
    PesBuf superPes_;
    DemuxStats stats_;
};

}  // namespace tvc

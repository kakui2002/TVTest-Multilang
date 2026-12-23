#include "ts_demux.h"

#include <cstdio>
#include <cstring>

namespace tvc {
namespace {

int PidOf(const uint8_t* p) {
    return ((p[1] & 0x1F) << 8) | p[2];
}

int PayloadOffset(const uint8_t* p, int& payloadLen) {
    int afc = (p[3] >> 4) & 0x3;
    int off = 4;
    if (afc == 2 || afc == 0) {
        payloadLen = 0;
        return off;
    }
    if (afc == 3) {
        int afl = p[4];
        off = 5 + afl;
        if (off > 188) {
            payloadLen = 0;
            return 188;
        }
    }
    payloadLen = 188 - off;
    return off;
}

bool ReadPcrMs(const uint8_t* p, int64_t& pcrMs) {
    int afc = (p[3] >> 4) & 0x3;
    if (afc != 2 && afc != 3) return false;
    int afl = p[4];
    if (afl < 7) return false;
    if ((p[5] & 0x10) == 0) return false;
    uint64_t base = (static_cast<uint64_t>(p[6]) << 25) |
                    (static_cast<uint64_t>(p[7]) << 17) |
                    (static_cast<uint64_t>(p[8]) << 9) |
                    (static_cast<uint64_t>(p[9]) << 1) |
                    (static_cast<uint64_t>(p[10]) >> 7);
    pcrMs = static_cast<int64_t>(base / 90);  // 90 kHz -> ms
    return true;
}

int SectionLength(const std::vector<uint8_t>& buf) {
    if (buf.size() < 3) return -1;
    return 3 + (((buf[1] & 0x0F) << 8) | buf[2]);
}

bool Is1SegPmtPid(int pid) {
    return pid >= 0x1FC8 && pid <= 0x1FCF;
}

bool IsCaptionTag(int tag) {
    return (tag >= 0x30 && tag <= 0x37) || tag == 0x87;
}

bool IsSuperTag(int tag) {
    return (tag >= 0x38 && tag <= 0x3F) || tag == 0x88;
}

bool CaptionDataOk(int dataComponent) {
    return dataComponent < 0 || dataComponent == 0x0008 || dataComponent == 0x0012;
}

std::string HexPid(int pid) {
    char buf[16];
    if (pid < 0) return "-";
    std::snprintf(buf, sizeof(buf), "0x%04x", pid);
    return buf;
}

std::string HexByte(int value) {
    char buf[16];
    if (value < 0) return "-";
    std::snprintf(buf, sizeof(buf), "0x%02x", value);
    return buf;
}

std::string HexWord(int value) {
    char buf[16];
    if (value < 0) return "-";
    std::snprintf(buf, sizeof(buf), "0x%04x", value);
    return buf;
}

struct Choice {
    int pmtPid = -1;
    int pcrPid = -1;
    int captionPid = -1;
    int superPid = -1;
    const char* source = "none";
};

}  // namespace

void TsDemux::Reset() {
    pmtPid_ = pcrPid_ = captionPid_ = superPid_ = -1;
    lastPcrMs_ = -1;
    lastPatLog_.clear();
    lastChoiceLog_.clear();
    pmtPids_.clear();
    pmts_.clear();
    patBuf_.clear();
    pmtBufs_.clear();
    captionPes_ = {};
    superPes_ = {};
    stats_ = {};
    if (hostSubtitlePid_ > 0) {
        captionPid_ = hostSubtitlePid_;
    }
}

void TsDemux::SetLog(LogFn log) {
    log_ = std::move(log);
}

void TsDemux::SetHostPids(int videoPid, int subtitlePid) {
    int video = videoPid > 0 ? videoPid : -1;
    int subtitle = subtitlePid > 0 ? subtitlePid : -1;
    if (video == hostVideoPid_ && subtitle == hostSubtitlePid_) return;
    hostVideoPid_ = video;
    hostSubtitlePid_ = subtitle;
    Log("host pids video=" + HexPid(hostVideoPid_) + " subtitle=" + HexPid(hostSubtitlePid_));
    Reselect();
}

void TsDemux::Log(const std::string& line) {
    if (log_) log_(line);
}

void TsDemux::ParsePat(const uint8_t* sec, int len) {
    if (len < 8) return;
    stats_.patSections++;
    int end = len - 4;  // drop CRC
    std::vector<int> programs;
    std::vector<int> pids;
    std::string line = "pat";
    for (int i = 8; i + 4 <= end; i += 4) {
        int program = (sec[i] << 8) | sec[i + 1];
        int pid = ((sec[i + 2] & 0x1F) << 8) | sec[i + 3];
        if (program == 0) continue;
        programs.push_back(program);
        pids.push_back(pid);
        line += " program=" + std::to_string(program) + " pmt=" + HexPid(pid);
    }
    if (line != lastPatLog_) {
        lastPatLog_ = line;
        Log(line);
    }
    if (pids == pmtPids_) {
        Reselect();
        return;
    }
    pmtPids_ = pids;
    pmts_.assign(pids.size(), PmtInfo{});
    pmtBufs_.assign(pids.size(), {});
    for (size_t i = 0; i < pids.size(); ++i) {
        pmts_[i].pmtPid = pids[i];
        pmts_[i].program = programs[i];
    }
    Reselect();
}

void TsDemux::ParsePmt(int pid, const uint8_t* sec, int len) {
    if (len < 12) return;
    stats_.pmtSections++;
    PmtInfo* slot = nullptr;
    for (auto& pmt : pmts_) {
        if (pmt.pmtPid == pid) {
            slot = &pmt;
            break;
        }
    }
    if (!slot) {
        // PAT has not listed this PID yet. Keep it so a late PAT can still match.
        PmtInfo extra;
        extra.pmtPid = pid;
        pmts_.push_back(extra);
        pmtBufs_.push_back({});
        pmtPids_.push_back(pid);
        slot = &pmts_.back();
    }

    slot->program = (sec[3] << 8) | sec[4];
    slot->pcrPid = ((sec[8] & 0x1F) << 8) | sec[9];
    int progInfoLen = ((sec[10] & 0x0F) << 8) | sec[11];
    int i = 12 + progInfoLen;
    int end = len - 4;
    slot->es.clear();
    std::string line = "pmt pid=" + HexPid(pid) + " program=" + std::to_string(slot->program) +
                       " pcr=" + HexPid(slot->pcrPid);
    while (i + 5 <= end) {
        int streamType = sec[i];
        int epid = ((sec[i + 1] & 0x1F) << 8) | sec[i + 2];
        int esInfoLen = ((sec[i + 3] & 0x0F) << 8) | sec[i + 4];
        int d = i + 5;
        int dend = d + esInfoLen;
        if (dend > end) break;
        EsInfo es;
        es.pid = epid;
        es.streamType = streamType;
        while (d + 2 <= dend) {
            int tag = sec[d];
            int dlen = sec[d + 1];
            if (d + 2 + dlen > dend) break;
            if (tag == 0x52 && dlen >= 1) es.componentTag = sec[d + 2];
            if (tag == 0xFD && dlen >= 2) es.dataComponent = (sec[d + 2] << 8) | sec[d + 3];
            d += 2 + dlen;
        }
        slot->es.push_back(es);
        line += " es=" + HexPid(es.pid) + "/" + HexByte(es.streamType) +
                "/tag=" + HexByte(es.componentTag) + "/dc=" + HexWord(es.dataComponent);
        i = dend;
    }
    slot->parsed = true;
    if (line != slot->lastLog) {
        slot->lastLog = line;
        Log(line);
    }
    Reselect();
}

void TsDemux::Reselect() {
    Choice choice;

    auto captionOf = [](const PmtInfo& pmt, int& caption, int& super) {
        caption = -1;
        super = -1;
        int dataCaption = -1;
        for (const auto& es : pmt.es) {
            if (es.streamType != 0x06) continue;
            if (IsCaptionTag(es.componentTag) && CaptionDataOk(es.dataComponent) && caption < 0) {
                caption = es.pid;
            } else if (IsSuperTag(es.componentTag) && super < 0) {
                super = es.pid;
            } else if (es.componentTag < 0 && es.dataComponent == 0x0008 && dataCaption < 0) {
                dataCaption = es.pid;
            }
        }
        if (caption < 0) caption = dataCaption;
    };

    auto containsVideo = [&](const PmtInfo& pmt) {
        if (hostVideoPid_ <= 0) return false;
        for (const auto& es : pmt.es) {
            if (es.pid == hostVideoPid_) return true;
        }
        return false;
    };

    const PmtInfo* matched = nullptr;
    if (hostVideoPid_ > 0) {
        for (const auto& pmt : pmts_) {
            if (pmt.parsed && containsVideo(pmt)) {
                matched = &pmt;
                break;
            }
        }
    }
    if (!matched) {
        for (const auto& pmt : pmts_) {
            if (!pmt.parsed || Is1SegPmtPid(pmt.pmtPid)) continue;
            int caption = -1, super = -1;
            captionOf(pmt, caption, super);
            if (caption >= 0) {
                matched = &pmt;
                break;
            }
        }
    }
    if (!matched) {
        for (const auto& pmt : pmts_) {
            if (!pmt.parsed) continue;
            int caption = -1, super = -1;
            captionOf(pmt, caption, super);
            if (caption >= 0) {
                matched = &pmt;
                break;
            }
        }
    }

    if (matched) {
        int caption = -1, super = -1;
        captionOf(*matched, caption, super);
        choice.pmtPid = matched->pmtPid;
        choice.pcrPid = matched->pcrPid;
        choice.captionPid = caption;
        choice.superPid = super;
        choice.source = containsVideo(*matched) ? "video-pmt" : (Is1SegPmtPid(matched->pmtPid) ? "1seg-pmt" : "fullseg-pmt");
    }

    // TVTest already knows the caption PID of the service being watched.
    if (hostSubtitlePid_ > 0) {
        choice.captionPid = hostSubtitlePid_;
        choice.source = matched ? "host-subtitle+pmt" : "host-subtitle";
        if (choice.superPid < 0 && matched) {
            int caption = -1, super = -1;
            captionOf(*matched, caption, super);
            choice.superPid = super;
        }
    }

    if (choice.captionPid != captionPid_) {
        captionPes_ = {};
    }
    if (choice.superPid != superPid_) {
        superPes_ = {};
    }
    pmtPid_ = choice.pmtPid;
    pcrPid_ = choice.pcrPid;
    captionPid_ = choice.captionPid;
    superPid_ = choice.superPid;

    std::string line = std::string("caption pid=") + HexPid(captionPid_) +
                       " super=" + HexPid(superPid_) +
                       " pmt=" + HexPid(pmtPid_) +
                       " source=" + choice.source +
                       " hostVideo=" + HexPid(hostVideoPid_) +
                       " hostSubtitle=" + HexPid(hostSubtitlePid_);
    if (line != lastChoiceLog_) {
        lastChoiceLog_ = line;
        Log(line);
    }
}

bool TsDemux::PesComplete(const PesBuf& buf) const {
    if (!buf.active || buf.bytes.size() < 6) return false;
    int pesLen = (buf.bytes[4] << 8) | buf.bytes[5];
    if (pesLen <= 0) return false;
    return buf.bytes.size() >= static_cast<size_t>(6 + pesLen);
}

void TsDemux::EmitPes(PesBuf& buf, bool super, const PesCallback& onPes) {
    if (!buf.active || buf.bytes.size() < 9) {
        if (buf.active) stats_.pesRejected++;
        buf = {};
        return;
    }
    int pesLen = (buf.bytes[4] << 8) | buf.bytes[5];
    if (pesLen > 0 && buf.bytes.size() > static_cast<size_t>(6 + pesLen)) {
        buf.bytes.resize(static_cast<size_t>(6 + pesLen));
    }
    const uint8_t* p = buf.bytes.data();
    size_t n = buf.bytes.size();
    if (!(p[0] == 0x00 && p[1] == 0x00 && p[2] == 0x01)) {
        stats_.pesRejected++;
        Log(std::string("pes reject bad start super=") + (super ? "1" : "0") +
            " bytes=" + std::to_string(n) +
            " b0=" + HexByte(n > 0 ? p[0] : -1));
        buf = {};
        return;
    }
    int headerDataLen = p[8];
    size_t payloadOff = 9 + static_cast<size_t>(headerDataLen);
    if (payloadOff > n) {
        stats_.pesRejected++;
        buf = {};
        return;
    }
    CaptionPes pes;
    pes.superimpose = super;
    pes.payload.assign(p + payloadOff, p + n);
    if ((p[7] & 0x80) && headerDataLen >= 5) {
        const uint8_t* t = p + 9;
        uint64_t pts = (static_cast<uint64_t>(t[0] >> 1) & 0x07) << 30;
        pts |= static_cast<uint64_t>(t[1]) << 22;
        pts |= (static_cast<uint64_t>(t[2]) >> 1) << 15;
        pts |= static_cast<uint64_t>(t[3]) << 7;
        pts |= static_cast<uint64_t>(t[4]) >> 1;
        pes.ptsMs = static_cast<int64_t>(pts / 90);
    }
    if (!pes.payload.empty() && onPes) {
        if (super) stats_.pesSuper++;
        else stats_.pesCaption++;
        onPes(pes);
    } else {
        stats_.pesRejected++;
    }
    buf = {};
}

void TsDemux::FeedPes(PesBuf& buf, const uint8_t* payload, int len, bool start, bool super, const PesCallback& onPes) {
    if (start) {
        if (buf.active) EmitPes(buf, super, onPes);
        buf.active = true;
        buf.bytes.assign(payload, payload + len);
    } else if (buf.active) {
        buf.bytes.insert(buf.bytes.end(), payload, payload + len);
        if (buf.bytes.size() > 64 * 1024) {
            stats_.pesRejected++;
            buf = {};
            return;
        }
    }
    if (PesComplete(buf)) EmitPes(buf, super, onPes);
}

void TsDemux::FlushPending(const PesCallback& onPes) {
    if (captionPes_.active) EmitPes(captionPes_, false, onPes);
    if (superPes_.active) EmitPes(superPes_, true, onPes);
}

void TsDemux::Feed(const uint8_t packet[188], const PesCallback& onPes) {
    stats_.packets++;
    if (packet[0] != 0x47) {
        stats_.syncErrors++;
        return;
    }
    if (packet[1] & 0x80) {
        stats_.transportErrors++;
        return;
    }
    int scramble = (packet[3] >> 6) & 0x3;
    int pid = PidOf(packet);
    if (scramble != 0) {
        stats_.scrambled++;
        if (pid == captionPid_ || pid == superPid_ || pid == 0) stats_.scrambledCaption++;
        return;
    }

    int payloadLen = 0;
    int off = PayloadOffset(packet, payloadLen);
    bool start = (packet[1] & 0x40) != 0;

    int64_t pcr = 0;
    if (pcrPid_ >= 0 && pid == pcrPid_ && ReadPcrMs(packet, pcr)) lastPcrMs_ = pcr;
    else if (pcrPid_ < 0 && ReadPcrMs(packet, pcr)) lastPcrMs_ = pcr;

    if (payloadLen <= 0) return;
    const uint8_t* payload = packet + off;

    if (pid == 0) {
        // Section assembly needs the PAT/PMT distinction and the PID for PMT.
        // Handle PAT here so a completed section can be parsed with its table id.
        std::vector<uint8_t>& buf = patBuf_;
        if (start) {
            int pointer = payload[0];
            if (1 + pointer > payloadLen) return;
            if (pointer > 0 && !buf.empty()) {
                buf.insert(buf.end(), payload + 1, payload + 1 + pointer);
                int need = SectionLength(buf);
                if (need > 0 && static_cast<int>(buf.size()) >= need && buf[0] == 0x00) ParsePat(buf.data(), need);
            }
            buf.assign(payload + 1 + pointer, payload + payloadLen);
        } else if (!buf.empty()) {
            buf.insert(buf.end(), payload, payload + payloadLen);
        } else {
            return;
        }
        int need = SectionLength(buf);
        if (need > 0 && static_cast<int>(buf.size()) >= need) {
            if (buf[0] == 0x00) ParsePat(buf.data(), need);
            buf.clear();
        }
        if (buf.size() > 4096) buf.clear();
        return;
    }

    for (size_t i = 0; i < pmtPids_.size(); ++i) {
        if (pid != pmtPids_[i]) continue;
        if (i >= pmtBufs_.size()) pmtBufs_.resize(pmtPids_.size());
        std::vector<uint8_t>& buf = pmtBufs_[i];
        if (start) {
            int pointer = payload[0];
            if (1 + pointer > payloadLen) return;
            if (pointer > 0 && !buf.empty()) {
                buf.insert(buf.end(), payload + 1, payload + 1 + pointer);
                int need = SectionLength(buf);
                if (need > 0 && static_cast<int>(buf.size()) >= need && buf[0] == 0x02) ParsePmt(pid, buf.data(), need);
            }
            buf.assign(payload + 1 + pointer, payload + payloadLen);
        } else if (!buf.empty()) {
            buf.insert(buf.end(), payload, payload + payloadLen);
        } else {
            return;
        }
        int need = SectionLength(buf);
        if (need > 0 && static_cast<int>(buf.size()) >= need) {
            if (buf[0] == 0x02) ParsePmt(pid, buf.data(), need);
            buf.clear();
        }
        if (buf.size() > 4096) buf.clear();
        return;
    }

    if (captionPid_ >= 0 && pid == captionPid_) {
        FeedPes(captionPes_, payload, payloadLen, start, false, onPes);
        return;
    }
    if (superPid_ >= 0 && pid == superPid_) {
        FeedPes(superPes_, payload, payloadLen, start, true, onPes);
    }
}

}  // namespace tvc

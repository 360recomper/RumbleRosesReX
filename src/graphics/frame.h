#pragma once
#include "host.h"
#include <string_view>

namespace rrxx::graphics {
struct LiveMode {
    Request selected{};
    bool fallback{}, disabled{};
    bool select(Request next) {
        if (selected.mode == next.mode && selected.nr == next.nr) return false;
        selected = next;
        fallback = disabled = false;
        return true;
    }
    Request effective() const {
        return disabled ? Request{} : Request{selected.mode,selected.nr && !fallback};
    }
    void fail(bool neural) {
        if (neural && !fallback) fallback = true;
        else disabled = true;
    }
};
inline bool outputReady(bool transport, bool verified) { return transport || verified; }
struct Warmup {
    unsigned fast{};
    bool sample(int64_t ms) {
        // First evaluations can be fast for a short burst while the host is still starting.
        constexpr unsigned stable = 30;
        if (fast < stable) fast = ms <= 12 ? fast+1 : 0;
        return fast == stable;
    }
};
struct Timeline {
    uint64_t sequence{}, serial{}, delivered{}, generation{1};
    bool pending{}, reset{true}, cold{true};
    bool begin(uint64_t frame) {
        if (pending || frame <= serial) return false;
        reset = reset || frame != serial+1;
        pending = true;
        serial = frame;
        ++sequence;
        return true;
    }
    bool finish(uint64_t current, uint64_t n, uint64_t fence, bool alive, uint64_t epoch = 1) {
        if (!pending || generation != epoch || n != sequence) return false;
        pending = false;
        bool ok = completed(n,fence,alive);
        reset = !ok || cold || current != serial;
        if (ok) cold = false;
        if (!reset) ++delivered;
        return !reset;
    }
};
inline bool proven(std::string_view log, Model m) {
    if (!log.contains("DLSSFeatureDx12::InitDLSS _CreateFeature result: NVSDK_NGX_Result_Success")) return false;
    if (m == Model::None) return true;
    if (!log.contains("DLSS-NR GPU window:")) return false;
    if (m == Model::Fp16) return log.contains(fp16Hash) &&
        log.contains("NR compatibility: CreateFeature(18) result=0x00000001");
    return !log.contains("NR compatibility:") &&
           log.contains("NR diagnostic CreateFeature(18): result=0x00000001");
}
}

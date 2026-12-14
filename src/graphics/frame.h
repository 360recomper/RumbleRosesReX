#pragma once
#include "host.h"
#include <string_view>

namespace rrxx::graphics {
inline bool rebuildProfile(const RRXXTuning& a, const RRXXTuning& b, bool neural) {
    return a.preset != b.preset || (neural && (a.scale != b.scale || a.style != b.style ||
           a.skin != b.skin || a.detail != b.detail || a.tone != b.tone || a.intensity != b.intensity));
}
struct LiveMode {
    Request selected{};
    bool fallback{}, disabled{};
    bool select(Request next) {
        if (selected.mode == next.mode && selected.nr == next.nr) {
            selected.tuning = next.tuning;
            return false;
        }
        selected = next;
        fallback = disabled = false;
        return true;
    }
    Request effective() const {
        return disabled ? Request{} : Request{selected.mode,selected.nr && !fallback,selected.tuning};
    }
    void fail(bool neural) {
        if (neural && !fallback) fallback = true;
        else disabled = true;
    }
};
inline bool outputReady(bool transport, bool verified) { return transport || verified; }
struct Warmup {
    unsigned fast{};
    bool sample(int64_t ms, bool verified = true) {
        // First evaluations can be fast for a short burst while the host is still starting.
        constexpr unsigned stable = 30;
        if (!verified) fast = 0;
        else if (fast < stable) fast = ms <= 12 ? fast+1 : 0;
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
inline bool proven(std::string_view log, Model m, size_t profileStart = 0) {
    if (profileStart > log.size()) return false;
    auto recent = log.substr(profileStart);
    constexpr auto dlaa = "DLSSFeatureDx12::InitDLSS _CreateFeature result: NVSDK_NGX_Result_Success";
    if (m == Model::None) return recent.contains(dlaa);
    // A tuning change can reuse the same model, but it must produce new neural timings.
    if (!log.contains(dlaa) || !recent.contains("DLSS-NR GPU window: 256 samples,")) return false;
    if (m == Model::Fp16) return log.contains(fp16Hash) &&
        log.contains("NR compatibility: CreateFeature(18) result=0x00000001");
    return !log.contains("NR compatibility:") &&
           log.contains("NR diagnostic CreateFeature(18): result=0x00000001");
}
}

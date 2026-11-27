#pragma once

#include "utils/math/Smoothing.h"
#include "utils/types/StdTypes.h"

#include <algorithm>
#include <vector>

namespace swish::gpuprof {

constexpr u64 valid_mask(u32 validBits) {
    if (validBits == 0) return 0;
    if (validBits >= 64) return ~u64{0};
    return (u64{1} << validBits) - 1;
}

constexpr u64 elapsed_ticks(u64 begin, u64 end, u32 validBits) {
    const u64 m = valid_mask(validBits);
    return ((end & m) - (begin & m)) & m;
}

// Ticks -> milliseconds. periodNs is nanoseconds per tick (timestampPeriod).
constexpr double ticks_to_ms(u64 ticks, float periodNs) {
    return static_cast<double>(ticks) * static_cast<double>(periodNs) * 1.0e-6;
}

// q in [0,1]: 0.5 = median, 0.95 = p95. Takes a copy because nth_element reorders. Empty input gives 0.
inline float quantile_ms(std::vector<float> samples, float q) {
    if (samples.empty()) return 0.0f;
    const usize k = std::min(samples.size() - 1, static_cast<usize>(q * static_cast<float>(samples.size())));
    std::nth_element(samples.begin(), samples.begin() + static_cast<std::ptrdiff_t>(k), samples.end());
    return samples[k];
}

// ── slot indexing ─────────────────────────────────────────────────────
constexpr u32 boundary_count(u32 passCount) { return passCount + 1; }
constexpr u32 ring_slot(u64 frame, u32 ringSize) { return ringSize == 0 ? 0 : static_cast<u32>(frame % ringSize); }
// First query index of `slot`'s slice in the pool (pool size = ringSize * boundary_count).
constexpr u32 slot_base(u32 slot, u32 passCount) { return slot * boundary_count(passCount); }
// Query index of boundary `b` (0..passCount) of `slot`.
constexpr u32 query_index(u32 slot, u32 passCount, u32 b) { return slot_base(slot, passCount) + b; }
constexpr u32 pool_query_count(u32 ringSize, u32 passCount) { return ringSize * boundary_count(passCount); }
// Frames between recording a slot and reading it back (see "Ring" above).
constexpr u32 readback_latency_frames(u32 ringSize) { return ringSize; }

// Per-pass milliseconds from N+1 boundary timestamps. `ms` is resized to passCount; returns the total in ms
// (boundary N minus boundary 0). `ts` must hold passCount + 1 values.
inline double pass_times_ms(const u64* ts, u32 passCount, u32 validBits, float periodNs, std::vector<float>& ms) {
    ms.assign(passCount, 0.0f);
    for (u32 i = 0; i < passCount; ++i)
        ms[i] = static_cast<float>(ticks_to_ms(elapsed_ticks(ts[i], ts[i + 1], validBits), periodNs));
    return ticks_to_ms(elapsed_ticks(ts[0], ts[passCount], validBits), periodNs);
}

// Exponential smoothing of one displayed value. The first sample seeds the filter (no ramp from zero).
inline float smooth_ms(float previous, float sample, bool first, float k, float dt) {
    if (first) return sample;
    return util::math::exp_smooth(previous, sample, k, dt);
}

}  // namespace swish::gpuprof

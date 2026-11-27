# 01 GPU baseline: notes

*Largely AI-generated (Claude), 2026-11-27. Written from reading the code as it is in the working tree. Nothing was compiled or run.*

## What `m_capLeft` means

`m_capLeft` is **"how many frames of timing are still left to record in the current capture"**. It is a countdown.

- `0` means no capture is running (idle). `capturing()` just checks `m_capLeft > 0`.
- `start_capture(300)` should set it to 300.
- Each time `collect()` reads one finished frame back from the GPU, it saves that frame's numbers and does `--m_capLeft`.
- When it hits 0, `finish_capture()` prints the median and p95 table and the profiler goes idle again.

Think of it as the "N" in "capture N frames".

## Current state of the code (needs fixing before it builds)

The release build passes only because `GpuProfiler.*` is compiled only with `SWISH_DEBUG_UI`. `make debug` will fail until these are fixed.

| Where | Problem | Fix |
|---|---|---|
| `GpuProfiler.h` `start_capture` | `m_capleft - frames;` is a subtraction that does nothing, and the name is spelled `m_capleft` (lowercase l) | `m_capLeft = frames;` |
| `GpuProfiler.h` | `m_capLeft` and `m_cap` are used but never declared | add `u32 m_capLeft = 0;` and `std::vector<std::vector<float>> m_cap;` |
| `GpuProfiler.h` | `finish_capture()` is called but never declared | add `void finish_capture() const;` and write it in the `.cpp` |
| `TimestampMath.h` `elapsed_ticks` | VK-30 part 1 (half-range clamp) is not applied yet | see Hint 3 in the README |
| `DebugUI.h` | `startGpuCapture` is added, but no button or `Renderer.cpp` wiring yet | README solution step 5 |

## Table 1: variables and what they represent

| Variable | Where | Type | What it represents |
|---|---|---|---|
| `m_capLeft` | `GpuProfiler` (new) | `u32` | Frames still to record in the current capture. 0 = idle |
| `m_cap` | `GpuProfiler` (new) | `vector<vector<float>>` | Saved samples, indexed `[pass][sample]`. Has `passCount + 1` rows: the last row is the whole-frame total |
| `frames` (argument of `start_capture`) | `GpuProfiler` (new) | `u32` | How many frames to capture (the README uses 300) |
| `m_passCount` | `GpuProfiler` | `u32` | Number of passes (21, from `PassList.def`). Fixes the pool size and the number of rows |
| `m_pool` | `GpuProfiler` | `VkQueryPool` | The GPU's table of timestamp slots |
| `m_validBits` | `GpuProfiler` | `u32` | How many low bits of a timestamp are real (`timestampValidBits`). Used to wrap the maths |
| `m_periodNs` | `GpuProfiler` | `float` | Nanoseconds per tick (`timestampPeriod`) |
| `m_sync2` | `GpuProfiler` | `bool` | Use `vkCmdWriteTimestamp2` (true) or the older `vkCmdWriteTimestamp` |
| `m_pending[slot]` | `GpuProfiler` | `array<bool, 2>` | This slot has recorded queries that have not been read back yet |
| `m_raw` | `GpuProfiler` | `vector<u64>` | Scratch buffer for the raw tick values from `vkGetQueryPoolResults` |
| `m_snap` | `GpuProfiler` | `GpuProfileSnapshot` | What the debug UI reads: the latest numbers |
| `snap.names[i]` | snapshot | `string` | Name of pass `i`, in `PassList.def` order |
| `snap.ms[i]` | snapshot | `float` | Pass `i` time in ms, last frame read back |
| `snap.smoothedMs[i]` | snapshot | `float` | Same, smoothed so the display does not jitter |
| `snap.totalMs` / `smoothedTotalMs` | snapshot | `float` | Whole frame (boundary N minus boundary 0), raw and smoothed |
| `snap.frames` | snapshot | `u32` | Read-backs done so far. 0 = nothing to show yet |
| `kSmoothRate` | `GpuProfiler.cpp` | `float` | 4 per second, about a 250 ms time constant for the display |
| `MAX_FRAMES_IN_FLIGHT` | `RendererConfig.h` | `u32` | 2. How many frames the CPU may record ahead of the GPU |
| `slot` | `collect` and callbacks | `u32` | `frame % 2`: which of the 2 query slices a frame uses |
| `count` | `collect` | `u32` | `passCount + 1` timestamps to read |
| `ms` | `collect` (local) | `vector<float>` | The per-pass times of this one frame, before saving or smoothing |
| `total` | `collect` (local) | `double` | Whole-frame time of this one frame |
| `first` | `collect` (local) | `bool` | True on the first read-back, so smoothing starts at the sample |
| `dt` | `collect` | `float` | Frame delta in seconds, used by smoothing |

## Table 2: maths definitions

| Name | Formula or meaning | Where | Note |
|---|---|---|---|
| Boundary count | `passCount + 1` | `boundary_count` | Timestamps are fence posts: N passes need N+1 posts |
| Pass cost | `ts[i+1] - ts[i]` | `pass_times_ms` | Time between the stamp before pass i and the stamp after it |
| Frame total | `ts[N] - ts[0]` | `pass_times_ms` | Should be roughly the sum of the pass costs |
| Valid mask | `(1 << validBits) - 1` (all ones if 64 bits) | `valid_mask` | Keeps only the real bits of the counter |
| Elapsed ticks | `((end & m) - (begin & m)) & m` | `elapsed_ticks` | Subtraction that survives counter wraparound |
| Half-range clamp (not applied yet) | if `d >= 2^(validBits-1)` return 0 | README Hint 3 | A "negative by one tick" result would otherwise wrap to about 2^validBits ticks (the VK-30 bug) |
| Ticks to ms | `ticks * periodNs * 1e-6` | `ticks_to_ms` | 1 ms = 1,000,000 ns |
| Slot | `frame % ringSize` | `ring_slot` | Which query slice a frame uses |
| Slice start | `slot * (passCount + 1)` | `slot_base` | First query index of that slice |
| Query index | `slot_base + boundary` | `query_index` | The exact query for one boundary |
| Pool size | `ringSize * (passCount + 1)` | `pool_query_count` | Total queries in the pool |
| Read-back latency | `ringSize` frames (the README calls it N-2) | `readback_latency_frames` | A slot is read after its fence is waited, 2 frames later |
| Smoothing | `x += (target - x) * (1 - e^(-k*dt))` | `exp_smooth`, `smooth_ms` | `k` in 1/s, `dt` in s. Same look at any frame rate |
| Quantile index (new) | `k = min(n - 1, floor(q * n))` | `quantile_ms` | `q = 0.5` gives the median, `q = 0.95` gives p95 |
| Median | the value at sorted position `n/2` | `quantile_ms(…, 0.5)` | Ignores one huge spike. The mean would not |
| p95 | the value at sorted position `0.95 * n` | `quantile_ms(…, 0.95)` | 95% of frames were this fast or faster |
| `nth_element` | partial sort, O(n) | `quantile_ms` | Puts the k-th value in place without sorting everything. That is why `quantile_ms` takes a copy |

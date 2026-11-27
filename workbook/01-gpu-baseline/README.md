# 01. GPU baseline table

> **Kind:** 🔧 tools · **Effort:** 0.5-1 day (estimate) · **Needs:** nothing · **Audit ids:** VK-30
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

**Subtask:** [01a Colored logs](../01a-patterns-colored-logs/README.md): color the `[GpuProfiler]` and other log lines so you can tell them apart while measuring.

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `src/renderer/GpuProfiler/GpuProfiler.cpp:89-113` and find the line that turns query ticks into milliseconds.
> - [ ] **Measure:** write down the `[GpuProfiler]` startup line, window size, SSAA scale, camera, time of day and spawn.
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** a fair per-pass number (median and p95 over N frames), plus the two VK-30 fixes.
> - [ ] **Done-check:** `tasks/perf-todo.md` has ms per pass at rain 0 and 1.0 on both machines; two runs agree within 5 percent.
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

Before you make the renderer faster or add rain effects, you need to know what each step of a frame costs today.
The GPU can stamp the time at chosen points in its work, like a runner pressing the lap button on a stopwatch at
every corner of the track. One lap is one render pass. This task turns those lap times into a table of
milliseconds per pass, once with no rain and once with full rain, and writes it into the perf plan.

## Why it matters

[tasks/perf-todo.md](../../tasks/perf-todo.md) has an empty table at lines 57-65. Every later task in this
workbook says "measure first", and there is nothing to compare against yet. Without the table you cannot say
whether lit rain (task 07) cost 0.2 ms or 2 ms, or whether a "fix" helped at all.

## What exists today

The profiler is **not** an empty stub. It is wired end to end and shows live numbers. What is missing is a fair
way to take a number off it, and two known bugs.

| File | What is there now |
|---|---|
| [src/renderer/GpuProfiler/GpuProfiler.h:17-20](../../src/renderer/GpuProfiler/GpuProfiler.h) | `TODO(stub)` list: no split of multi-workload passes, no min/max/p95 history, no CPU-clock check on MoltenVK |
| [src/renderer/GpuProfiler/GpuProfiler.h:38-46](../../src/renderer/GpuProfiler/GpuProfiler.h) | `GpuProfileSnapshot`: `names`, `ms` (last frame), `smoothedMs`, totals, `frames` |
| [src/renderer/GpuProfiler/GpuProfiler.cpp:16-58](../../src/renderer/GpuProfiler/GpuProfiler.cpp) | `init`: checks `timestampValidBits` and `timestampPeriod`, creates one query pool, logs one line |
| [src/renderer/GpuProfiler/GpuProfiler.cpp:68-87](../../src/renderer/GpuProfiler/GpuProfiler.cpp) | `write_boundary`, `on_record_begin` (reset slice, boundary 0), `on_pass_recorded` (boundary i+1) |
| [src/renderer/GpuProfiler/GpuProfiler.cpp:89-113](../../src/renderer/GpuProfiler/GpuProfiler.cpp) | `collect`: `vkGetQueryPoolResults` with no wait flag, converts to ms, exponential smoothing (`kSmoothRate = 4`, line 13) |
| [src/renderer/GpuProfiler/TimestampMath.h:40-43](../../src/renderer/GpuProfiler/TimestampMath.h) | `elapsed_ticks`: modular subtraction. VK-30 part 1 lives here |
| [src/renderer/GpuProfiler/TimestampMath.h:51-59](../../src/renderer/GpuProfiler/TimestampMath.h) | Slot indexing for the ring, and `readback_latency_frames` |
| [src/renderer/Passes/PassRegistry.h:21-26](../../src/renderer/Passes/PassRegistry.h) | `IPassObserver`: the two callbacks the profiler implements |
| [src/renderer/Passes/PassRegistry.cpp:42-55](../../src/renderer/Passes/PassRegistry.cpp) | `record_all`: calls the observer before the first pass and after every pass (debug only) |
| [src/renderer/Passes/PassList.def:13-33](../../src/renderer/Passes/PassList.def) | The 21 pass names, in frame order. These are the row names the profiler reports |
| [src/renderer/Renderer/Renderer.cpp:107-108](../../src/renderer/Renderer/Renderer.cpp) | `m_gpuProfiler.init(...)` and `m_passes.set_observer(&m_gpuProfiler)` |
| [src/renderer/Renderer/Renderer_Frame.cpp:51](../../src/renderer/Renderer/Renderer_Frame.cpp) | `m_gpuProfiler.collect(m_currentFrame, deltaTime)` right after the fence wait |
| [src/debug/DebugUI.cpp:479-514](../../src/debug/DebugUI.cpp) | "GPU profiler" table in the Render tools section: pass, smoothed ms, last ms |
| [src/debug/DebugUI.h:56-64](../../src/debug/DebugUI.h) | `RenderToolsView`: the borrowed views and the two action callbacks the panel uses |
| [tests/utils/test_renderer_TimestampMath.cpp](../../tests/utils/test_renderer_TimestampMath.cpp) | Unit tests for the arithmetic (tag `[gpuprof]`) |
| [tasks/perf-todo.md:51-65](../../tasks/perf-todo.md) | "Step 0: measure first" and the empty table |

Three things in the code do not match the empty table:

1. The table has rows "G-buffer" and "Shadow". The profiler has one row, `Geometry`, that covers both (the
   producer records the shadow atlas and the G-buffer in one `record` call).
2. "SSAO + blur" is two rows (`Ssao`, `AoBlur`). "Windshield" is `Glass` plus `WindshieldRain`.
3. The profiler only exists in the debug build (`SWISH_DEBUG_UI`). You cannot time the release build with it.

## Measure first

This task *is* the measurement, so "before" means the conditions:

- Write down the startup log line `[GpuProfiler] N passes, ... ns/tick, ... valid bits` on each machine.
- Write down the swapchain extent, the SSAA scale, the camera, the time of day and the spawn point you will use.
- Watch the panel for a minute. Note how much "last ms" jumps and whether you ever see an absurd value (VK-30).
- Prediction to write down: which three passes are the most expensive at rain 0, and which rows grow at rain 1.0.

## Your task

1. Read the profiler and explain to yourself, on paper, how a timestamp query becomes a millisecond number.
2. Fix the two VK-30 problems, with a unit test for the arithmetic one.
3. Add a way to take a **fair** number: collect N frames of per-pass times and report the median (and p95) per
   pass, printed as Markdown table rows you can paste.
4. Decide a measurement protocol (fixed camera, time of day, spawn, window size, warm-up) and write it at the
   top of the table in `tasks/perf-todo.md`.
5. Fill the table at rain 0 and rain 1.0, on the Mac (MoltenVK) and on the Arch box (RTX 3060). Change the row
   names to the real pass names.

Splitting `Geometry` into shadow and G-buffer is optional. If you skip it, say so in the table.

## Done when

- [ ] `tasks/perf-todo.md` has ms per pass at rain 0 and rain 1.0 for both machines, with the protocol written above it
- [ ] The rows are the pass names from `PassList.def`, and the per-pass medians add up to roughly the total
- [ ] Two runs of the same protocol agree within about 5 percent on the big passes
- [ ] `make test-debug` passes, including a new `[gpuprof]` case for out-of-order timestamps
- [ ] Rain 0 looks the same as before (you changed no shader and no pass)
- [ ] `make build` (release) still compiles: all new code is behind `SWISH_DEBUG_UI`

## Think about it first

1. The CPU records a frame, then the GPU runs it later. If you read the query right after recording, what do
   you get, and what are your two choices?
2. Why is reading "the frame that last used this slot" safe exactly after the fence wait, and why is that
   frame N-2 with two frames in flight?
3. The app is capped at 60 fps. Does that change GPU milliseconds per pass? Does it change what the GPU does
   between frames (clock speed, power state)?
4. Why is a median better than a mean here? What kind of sample ruins a mean?
5. A tile-based GPU (Apple Silicon) may run fragment work for a pass later than its commands appear in the
   command buffer. What does "pass i costs ts[i+1] - ts[i]" mean then?

> [!question] Interview nugget: NVIDIA, AMD
> "You write a timestamp after each pass. On a tile-based GPU, what work does `ts[i+1] - ts[i]` really bracket, and what does `timestampPeriod` convert?" You can answer only if you saw your own per-pass numbers disagree with what you expected.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - Arithmetic and its tests: `TimestampMath.h:40-43` and `tests/utils/test_renderer_TimestampMath.cpp`.
> - The not-ready path: `GpuProfiler.cpp:89-101` against `GpuProfiler.cpp:76-82`.
> - Where samples arrive once per frame: `GpuProfiler::collect`, the loop at `GpuProfiler.cpp:106-109`.
> - Where a button could go: `draw_render_tools` in `DebugUI.cpp:479`, and `RenderToolsView` in `DebugUI.h:56`.
> - The audit text: VK-30 in [docs/audit/vulkan-and-gpu/README.md](../../docs/audit/vulkan-and-gpu/README.md).
> - Fixed conditions: the env vars listed at the top of `scripts/arch/snap.sh` (`SWISH_SPAWN`, `SWISH_CAMERA`,
>   `SWISH_TOD`). `R` cycles rain 0 / 0.35 / 1.0.

> [!hint]- Hint 2: the approach
>
> Work in this order.
>
> 1. **Arithmetic bug.** A span that is "negative by one tick" wraps to a huge number. Treat any span above half
>    the counter range as zero. Write the failing test first.
> 2. **Not-ready bug.** When `collect` returns early on `VK_NOT_READY`, the same slot is reset a moment later by
>    `on_record_begin`. Either wait for the result (the fence is already signalled, so the wait is short) or do
>    not record into a slot that is still pending. Pick one.
> 3. **Capture.** Keep the smoothed display as it is. Add a second path: when a capture is armed, push each
>    frame's `ms` vector into a buffer. After N frames, sort each pass's column, take the middle value and the
>    95th percentile, and print rows. Put the pure part (median of a vector) in `TimestampMath.h` so it has a test.
> 4. **Trigger.** One more action callback in `RenderToolsView` and a button, following the two that exist.
> 5. **Protocol.** Park the car (do not drive: the scene changes), fix camera and time of day with the env vars,
>    wait until the image is steady (TAA history, auto-exposure, rain wetness ramp), then capture. Repeat once.

> [!hint]- Hint 3: a snippet for the hard part
>
> The half-range clamp, in `TimestampMath.h`. This is the audit's suggested fix; check it against the existing
> wraparound tests, which must still pass.
>
> ```cpp
> // A span above half the counter range is a small negative difference (end written just before begin), not a real
> // wrap: report 0 instead of ~2^validBits ticks.
> constexpr u64 elapsed_ticks(u64 begin, u64 end, u32 validBits) {
>     const u64 m = valid_mask(validBits);
>     if (m == 0) return 0;
>     const u64 d    = ((end & m) - (begin & m)) & m;
>     const u64 half = validBits >= 64 ? (u64{1} << 63) : (u64{1} << (validBits - 1));
>     return d >= half ? 0 : d;
> }
> ```
>
> And the new test:
>
> ```cpp
> TEST_CASE("elapsed_ticks clamps a one-tick negative span to zero", "[gpuprof]") {
>     REQUIRE(gp::elapsed_ticks(1000, 999, 64) == 0);
>     REQUIRE(gp::elapsed_ticks(1000, 999, 36) == 0);
>     REQUIRE(gp::elapsed_ticks((u64{1} << 36) - 10, 20, 36) == 30);  // a real wrap still works
> }
> ```

> [!question] Interview nugget: Hudson River Trading, Jump
> "You have 300 frame times and one is a 1e9 spike. What are the mean and the median, and how do you get the median in O(n) without a full sort?" Paste the solution and you skip learning why `nth_element` reorders its input.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> Written from reading the code, not compiled and never run. Names of new members are mine; nothing here exists yet.
>
> **1. Pure helper** in `src/renderer/GpuProfiler/TimestampMath.h` (plus the `elapsed_ticks` fix from Hint 3):
>
> ```cpp
> #include <algorithm>
>
> // q in [0,1]: 0.5 = median, 0.95 = p95. Takes a copy because nth_element reorders. Empty input gives 0.
> inline float quantile_ms(std::vector<float> samples, float q) {
>     if (samples.empty()) return 0.0f;
>     const usize k = std::min(samples.size() - 1, static_cast<usize>(q * static_cast<float>(samples.size())));
>     std::nth_element(samples.begin(), samples.begin() + static_cast<std::ptrdiff_t>(k), samples.end());
>     return samples[k];
> }
> ```
>
> Reason: `nth_element` is O(n) and already in the standard library. No histogram class is needed for 300 samples.
>
> **2. Capture state** in `GpuProfiler.h`, inside the class (the file is already inside `#ifdef SWISH_DEBUG_UI`):
>
> ```cpp
> public:
>     // Arm a capture of `frames` read-backs. When it completes, one Markdown row per pass goes to stdout.
>     void start_capture(u32 frames) {
>         m_capLeft = frames;
>         m_cap.assign(m_passCount + 1, {});  // last column is the frame total
>     }
>     bool capturing() const { return m_capLeft > 0; }
>
> private:
>     void finish_capture() const;
>     std::vector<std::vector<float>> m_cap;  // [pass][sample]
>     u32                             m_capLeft = 0;
> ```
>
> **3. In `GpuProfiler::collect`**, after `m_snap.totalMs` is set (`GpuProfiler.cpp:110`):
>
> ```cpp
>     if (m_capLeft > 0) {
>         for (u32 i = 0; i < m_passCount; ++i) m_cap[i].push_back(ms[i]);
>         m_cap[m_passCount].push_back(m_snap.totalMs);
>         if (--m_capLeft == 0) finish_capture();
>     }
> ```
>
> and the not-ready fix on the `vkGetQueryPoolResults` call (`GpuProfiler.cpp:97-98`):
>
> ```cpp
>                                              VK_QUERY_RESULT_64_BIT | VK_QUERY_RESULT_WAIT_BIT);
> ```
>
> Reason: the slot's fence has been waited, so every query in the slice has been written or is about to be. The
> wait is bounded and removes the "read later, but the slot is reset first" hole. The `VK_NOT_READY` branch can
> then go. The other option (skip recording while `m_pending[slot]`) keeps the no-stall promise but drops frames
> from the capture, which biases a median. Check on MoltenVK that the wait never hangs when a frame was recorded
> but not submitted (an early-out between record and submit); if it can, use the skip option instead.
>
> **4. `finish_capture`** in `GpuProfiler.cpp`:
>
> ```cpp
> void GpuProfiler::finish_capture() const {
>     std::printf("| Pass | median ms | p95 ms |\n|---|---|---|\n");
>     for (u32 i = 0; i <= m_passCount; ++i) {
>         const char* name = i < m_passCount ? m_snap.names[i].c_str() : "Total";
>         std::printf("| %s | %.3f | %.3f |\n", name, gpuprof::quantile_ms(m_cap[i], 0.5f),
>                     gpuprof::quantile_ms(m_cap[i], 0.95f));
>     }
>     std::fflush(stdout);
> }
> ```
>
> Reason: stdout as Markdown means paste, not retype. `dump` functions in `DebugUI.cpp` already print to stdout
> the same way (see the `std::printf` block ending at `DebugUI.cpp:475`).
>
> **5. The button.** Add `std::function<void()> startGpuCapture;` to `RenderToolsView` (`DebugUI.h:56-64`), set it
> next to the other two where the view is filled (`Renderer.cpp:111-116` block), and in `draw_render_tools` after
> the table:
>
> ```cpp
>             if (t.startGpuCapture && ImGui::Button("Capture 300 frames to stdout")) t.startGpuCapture();
> ```
>
> The Renderer side is `rt.startGpuCapture = [this] { m_gpuProfiler.start_capture(300); };`.
>
> **6. Test** in `tests/utils/test_renderer_TimestampMath.cpp`:
>
> ```cpp
> TEST_CASE("quantile_ms: median and p95 ignore one huge spike", "[gpuprof]") {
>     std::vector<float> s(99, 1.0f);
>     s.push_back(1.0e9f);
>     REQUIRE(gp::quantile_ms(s, 0.5f) == 1.0f);
>     REQUIRE(gp::quantile_ms(s, 0.95f) == 1.0f);
>     REQUIRE(gp::quantile_ms({}, 0.5f) == 0.0f);
> }
> ```
>
> **7. Protocol** (write this above the table in `tasks/perf-todo.md`):
>
> - Build: `make debug`. Record swapchain extent and SSAA scale.
> - Same start every run: `SWISH_SPAWN`, `SWISH_CAMERA=chase`, `SWISH_TOD=2` (noon) and once more at `5` (midnight).
> - Do not touch the controls. Wait 20 s so TAA, auto-exposure and wetness settle. Then capture 300 frames.
> - Press `R` to reach rain 1.0, wait 20 s again, capture again.
> - Run the whole thing twice. If the two medians differ by more than 5 percent, find out why before recording.

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| Read the "smoothed ms" column by eye | Zero code | Not repeatable; one spike drags it; you copy 21 numbers by hand | A quick look, not a baseline |
| Median of N frames inside `GpuProfiler`, printed as Markdown (the Solution) | Small, testable, same numbers on both machines | Debug build only; boundaries, not isolated costs | The baseline for this workbook |
| Dump raw per-frame CSV, analyse in a script | Full distribution, plots, history | More code, a file format to keep | When you start chasing frame-time spikes |
| External tools: Xcode Metal GPU capture on the Mac, RenderDoc or Nsight on Arch | Per-draw detail, no code | Different units and scopes per tool; cannot paste into one table | To explain one surprising row |
| Split `Geometry` with nested timestamps first | Fills "Shadow" and "G-buffer" separately | Needs queries inside the producer; more boundaries | When `Geometry` turns out to dominate |

The Solution uses the second row. It costs about 40 lines, blocks nothing, and gives every later task a
repeatable number. It does not unblock per-draw analysis; use an external tool for that.

## Pattern in play

**Measure, then change.** It is step 1 of the engineering loop in the [index](../README.md). The code pattern
is **observer**: `PassRegistry::record_all` knows nothing about timing and calls an `IPassObserver` at each
boundary. The pure-core split (`TimestampMath.h` has no Vulkan, so it is unit-tested without a GPU) is the same
idea as `Barrier.h`'s `barrier_masks()` and `Descriptors.h`'s `pool_size_list()`. See
[docs/DESIGN_PATTERNS.md](../../docs/DESIGN_PATTERNS.md).

## Pitfalls

- Comparing MoltenVK numbers with RTX 3060 numbers. Different GPU, different driver, different window size, and
  on Apple Silicon a tile-based renderer that may defer fragment work. Compare each machine only with itself.
- Timing while driving. The scene in view changes every second. Park.
- Capturing right after pressing `R`. Wetness and the windshield ramp up over time.
- Changing window size or SSAA between runs. Pixel count dominates most rows (see the pixel budget at
  `tasks/perf-todo.md:35-47`).
- Reading "Velocity 0.000" or "Taa 0.000" as a bug. Those passes record nothing when TAA is off
  (`PassList.def:17,26`).
- Trusting a time as an isolated cost. `TimestampMath.h:13-14` says it is "attributed to the pass whose
  boundaries bracket it".
- Laptop on battery or hot. The GPU clock changes. Plug in and let the fan settle.

> [!question] Interview nugget: Tower Research, Optiver
> "Two runs of the same benchmark differ by 8 percent. Name four things you pin down before you trust either number." Your own protocol from step 4 is the answer; a generated one gives you the list without the reasons.

## Resources

- **Fundamentals (read before any summary):** [Vulkan spec: queries](https://docs.vulkan.org/spec/latest/chapters/queries.html), [vkCmdWriteTimestamp2](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdWriteTimestamp2.html), [vkGetQueryPoolResults](https://docs.vulkan.org/refpages/latest/refpages/source/vkGetQueryPoolResults.html), [std::nth_element](https://en.cppreference.com/w/cpp/algorithm/nth_element)
- Vulkan specification, chapter "Queries", section "Timestamp Queries": <https://docs.vulkan.org/spec/latest/chapters/queries.html>
- `VkPhysicalDeviceLimits::timestampPeriod` and `VkQueueFamilyProperties::timestampValidBits` in the registry: <https://registry.khronos.org/vulkan/>
- Audit VK-30: [docs/audit/vulkan-and-gpu/README.md](../../docs/audit/vulkan-and-gpu/README.md) (section 30)
- [docs/render-pipeline.md](../../docs/render-pipeline.md), section "Debug render tools (stubs, 2026-10-10)"
- [tasks/perf-todo.md](../../tasks/perf-todo.md), Step 0
- [src/renderer/GpuProfiler/TimestampMath.h](../../src/renderer/GpuProfiler/TimestampMath.h) header comment (layout, ring, precision)
- Secondary: the MoltenVK runtime user guide, for how Metal reports GPU time (name only; check the MoltenVK repository)

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)

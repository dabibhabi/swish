# 15. The spray buffer race

> **Kind:** 🧱 frame correctness · **Effort:** 1 day (estimate) · **Needs:** 02 (validation build) ·
> **Audit ids:** VK-22, SH-07
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `SpraySystem.cpp` at line 143 (`record_compute`) and find the one barrier it records
> - [ ] **Measure:** rain 1.0 validation log for 30 seconds; count `SYNC-HAZARD` lines naming the particle buffer
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** order this frame's spray simulation after every earlier use of the particle buffer
> - [ ] **Done-check:** the rain 1.0 log has no `SYNC-HAZARD` line naming the particle buffer
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

Road spray is 4096 droplets. Their positions live in one list on the graphics card. Each frame a small program
(a *compute shader*) moves every droplet a step, and then the drawing step reads the list to paint them.

Swish prepares two frames at once, and both use the same list. It is like one whiteboard and two people: one is
copying the numbers down while the other is already rubbing them out to write the next set. Nothing tells the
second person to wait.

This task adds that "wait" in the right place. It also asks you to work out why a second whiteboard, the usual
answer, does not remove the need to wait here.

## Why it matters

Checked against the code on 2026-11-26: **still open**. `record_compute` has a barrier *after* the dispatch
(this frame's write before this frame's draw). It has none *before* it. So frame N+1's simulation can:

- overwrite droplets that frame N's draw is still reading (write after read), and
- read droplets that frame N's simulation has not finished writing (read after write, write after write).

On most desktop drivers the queue runs in order and you see nothing. Where it does go wrong you get droplets
that jump for one frame, or lifetimes that differ from run to run. Sync validation reports it every frame at
rain 1.0. Task 17 (lit spray) adds more readers of this buffer, so it must be right first.

SH-07 lists two more spray problems (spray vanishing the moment the car stops, and spray left behind at an
origin rebase). They are **not** part of this task. They are noted under "Your task" as stretch items.

## What exists today

| File | What is there now |
|---|---|
| [`SpraySystem.h:116-117`](../../src/renderer/SpraySystem/SpraySystem.h) | `GpuBuffer m_particleBuffer;` with the comment "single, shared, continuously simulated in place". |
| [`SpraySystem.h:120, 125, 134`](../../src/renderer/SpraySystem/SpraySystem.h) | Per-frame sim UBOs and compute sets (two each), but one draw set, "single (SSBO is shared)". |
| [`SpraySystem.cpp:143-165`](../../src/renderer/SpraySystem/SpraySystem.cpp) | `record_compute`: bind, `vkCmdDispatch` at 149, then one buffer barrier (154-164) from compute write to vertex read. |
| [`SpraySystem.cpp:167-197`](../../src/renderer/SpraySystem/SpraySystem.cpp) | `record_draws`: opens the forward render pass and draws 6 vertices times 4096 instances. |
| [`SpraySystem.cpp:255-288`](../../src/renderer/SpraySystem/SpraySystem.cpp) | `createParticleBuffer`: one device-local storage buffer, zero-filled once. |
| [`SpraySystem.cpp:295-345`](../../src/renderer/SpraySystem/SpraySystem.cpp) | Compute descriptors: both per-frame sets point at the same buffer (line 327). |
| [`SpraySystem.cpp:69, 127`](../../src/renderer/SpraySystem/SpraySystem.cpp) | `m_active`: when false, both compute and draw are skipped. |
| [`shaders/spray_sim.comp:17, 37`](../../shaders/spray_sim.comp) | The buffer is read (`Particle pt = particles[i]`) and written back in place (lines 82, 96, 168). |
| [`shaders/spray.vert:17, 29`](../../shaders/spray.vert) | The draw reads the buffer in the **vertex** shader, `readonly`. |
| [`PassList.def`](../../src/renderer/Passes/PassList.def) | Frame order: `SpraySim`, `Rain`, `SprayDraw`. The sim is recorded outside any render pass. |
| [`RendererConfig.h:13`](../../src/renderer/RendererConfig.h) | `MAX_FRAMES_IN_FLIGHT = 2`. |

## Measure first

1. Validation build (task 02) with synchronisation validation. Drive at speed at rain 1.0 for 30 seconds. Save
   the log. Count `SYNC-HAZARD` lines that name a buffer and a compute or vertex stage.
2. Do the same at rain 0. Spray is inactive on a dry road, so the count should be zero. If it is not, write
   down why before you change anything.
3. Screenshots at rain 1.0 from the chase camera, day and night, with `scripts/arch/snap.sh`. Spray is random,
   so you are judging the look, not comparing pixels.
4. From task 01: the `SpraySim` and `SprayDraw` GPU times.

Prediction to write down: which hazard type the log will name (write-after-read, read-after-write, or both),
and which two commands it will pair.

## Your task

1. Draw a timeline on paper: two frames, each with "sim" and "draw", and mark every pair that touches the
   buffer without an ordering between them.
2. Add the missing ordering so that this frame's simulation waits for every earlier read and write of the
   particle buffer.
3. Keep the existing compute-to-vertex barrier. Check that it is correct and say why in a comment.
4. Put the stage and access masks in one small pure function, and unit test it.
5. Write two sentences on why you did, or did not, switch to two buffers.
6. Stretch (SH-07 parts 2 and 3, optional): let live droplets finish their flight when emission stops, and
   shift droplets on an origin rebase.

## Done when

- [ ] the rain 1.0 validation log has no `SYNC-HAZARD` line naming the particle buffer
- [ ] a new test, for example `"spray barriers order sim after earlier sim and draw"`, passes in `make test`
      and `make test-debug`
- [ ] spray at rain 1.0 looks as before by eye, day and night
- [ ] rain 0 looks the same as before (no spray, no new cost)
- [ ] `SpraySim` GPU time is within noise of the baseline
- [ ] no shader changed, so `tests/golden/release_spv.sha256` still matches (`spray_sim.comp.spv`,
      `spray.vert.spv` and `spray.frag.spv` are all in it). If you take the two-buffer route the hashes **will**
      change: say so in the changelog and do not regenerate goldens just to pass
      (see [`tests/golden/README.md`](../../tests/golden/README.md))

## Think about it first

1. The existing barrier names `COMPUTE_SHADER` as source and `VERTEX_SHADER` as destination. Which later
   command is therefore *not* covered by it?
2. A barrier recorded in frame N+1's command buffer: can it wait for work in frame N's command buffer?
3. The simulation is "new state = f(old state)". Can frame N+1's simulation ever run before frame N's has
   finished, however many buffers you have?
4. With two buffers P and Q, frame N reads P and writes Q. Frame N+1 reads Q and writes P. Which read of P
   might still be running when frame N+1 writes it?
5. For a write that must wait for an earlier *read*, what belongs in the source access mask?

> [!question] Interview nugget: NVIDIA
> "Write-after-read on a storage buffer: why does the source access mask stay empty, and what does the stage mask still buy you?" You only stop guessing at this once you have read the hazard line in your own validation log.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - `SpraySystem::record_compute`, [`SpraySystem.cpp:143-165`](../../src/renderer/SpraySystem/SpraySystem.cpp).
>   The new code goes above line 149.
> - The reader: [`shaders/spray.vert:29`](../../shaders/spray.vert). Note the stage.
> - The writer and reader: [`shaders/spray_sim.comp:37, 168`](../../shaders/spray_sim.comp).
> - A test file that checks masks without a GPU:
>   [`tests/utils/test_vulkan_Barrier.cpp`](../../tests/utils/test_vulkan_Barrier.cpp). Spray already has a test
>   file: [`tests/test_wheel_spray.cpp`](../../tests/test_wheel_spray.cpp).
> - There is no buffer-barrier helper in `src/utils/vulkan/` today (`Barrier.h` is images only). The existing code
>   fills `VkBufferMemoryBarrier` by hand.

> [!hint]- Hint 2: the approach
>
> A barrier orders everything earlier in submission order on the queue, including last frame's command buffer.
> So one barrier *before* the dispatch can make this frame's simulation wait for both things that touched the
> buffer earlier: last frame's simulation (compute stage, a write) and last frame's draw (vertex stage, a read).
>
> 1. Source stages: compute and vertex. Destination stage: compute.
> 2. Source access: the earlier *write*. The earlier read needs no access bit; it only has to be finished, and
>    naming its stage does that.
> 3. Destination access: read and write, because the simulation does both.
> 4. Leave the barrier after the dispatch alone. It orders this frame's write before this frame's vertex read,
>    which is a different pair.
> 5. Move the masks into a tiny function that returns a plain struct, so a test can check them.
>
> Then think about two buffers. The simulation is a chain: each step needs the one before. That ordering cannot
> be removed, only the draw's part of it.

> [!hint]- Hint 3: a snippet for the hard part
>
> The masks for the barrier that goes before `vkCmdDispatch`:
>
> ```cpp
> VkBufferMemoryBarrier pre{};
> pre.sType               = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
> pre.srcAccessMask       = VK_ACCESS_SHADER_WRITE_BIT;                             // last sim's writes
> pre.dstAccessMask       = VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT;  // this sim reads and writes
> pre.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
> pre.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
> pre.buffer              = m_particleBuffer.handle();
> pre.offset              = 0;
> pre.size                = VK_WHOLE_SIZE;
> // Source stages: COMPUTE (last frame's sim) and VERTEX (last frame's spray draw, a read: stage only).
> vkCmdPipelineBarrier(cmd, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_VERTEX_SHADER_BIT,
>                      VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, 0, 0, nullptr, 1, &pre, 0, nullptr);
> ```

> [!question] Interview nugget: AMD
> "You ping-pong the buffer. Name the barrier that is still required between two consecutive sims, and why." If an AI drew your timeline, you will not see the chain that two buffers cannot break.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> Not compiled, not run. `SprayBarrier`, `spray_pre_sim_barrier`, `spray_sim_to_draw_barrier` and
> `record_buffer_barrier` are new names. Put the pure part in `SpraySystem.h` (or a small header next to it) so
> the test can include it without a device.
>
> ```cpp
> namespace swish {
>
> // Stage + access masks for one buffer barrier on the spray particle SSBO. Plain data, testable without a GPU.
> struct SprayBarrier {
>     VkPipelineStageFlags srcStage  = 0;
>     VkPipelineStageFlags dstStage  = 0;
>     VkAccessFlags        srcAccess = 0;
>     VkAccessFlags        dstAccess = 0;
> };
>
> // Before the sim: wait for the previous frame's sim (compute write) and spray draw (vertex read).
> constexpr SprayBarrier spray_pre_sim_barrier() {
>     return {VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT | VK_PIPELINE_STAGE_VERTEX_SHADER_BIT,
>             VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_ACCESS_SHADER_WRITE_BIT,
>             VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT};
> }
>
> // After the sim: this frame's compute write must be visible to this frame's vertex-shader read.
> constexpr SprayBarrier spray_sim_to_draw_barrier() {
>     return {VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_VERTEX_SHADER_BIT, VK_ACCESS_SHADER_WRITE_BIT,
>             VK_ACCESS_SHADER_READ_BIT};
> }
>
> }  // namespace swish
> ```
>
> ```cpp
> // SpraySystem.cpp
> namespace {
> void record_buffer_barrier(VkCommandBuffer cmd, VkBuffer buffer, const swish::SprayBarrier& m) {
>     VkBufferMemoryBarrier b{};
>     b.sType               = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER;
>     b.srcAccessMask       = m.srcAccess;
>     b.dstAccessMask       = m.dstAccess;
>     b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
>     b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
>     b.buffer              = buffer;
>     b.offset              = 0;
>     b.size                = VK_WHOLE_SIZE;
>     vkCmdPipelineBarrier(cmd, m.srcStage, m.dstStage, 0, 0, nullptr, 1, &b, 0, nullptr);
> }
> }  // namespace
>
> void SpraySystem::record_compute(VkCommandBuffer cmd, uint32_t frameIndex) const {
>     if (!m_active) return;
>
>     // The SSBO is ONE buffer shared by both frames in flight and simulated in place. Without this, the
>     // dispatch below could overlap the previous frame's sim (RAW/WAW) or its spray draw (WAR).
>     record_buffer_barrier(cmd, m_particleBuffer.handle(), spray_pre_sim_barrier());
>
>     vkCmdBindPipeline(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_computePipeline);
>     vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_COMPUTE, m_computePipeLayout, 0, 1, &m_computeSets[frameIndex],
>                             0, nullptr);
>     vkCmdDispatch(cmd, kSprayMaxParticles / 64, 1, 1);
>
>     // Compute wrote the SSBO; the billboard VERTEX shader reads it. Outside any render pass, before the draw.
>     record_buffer_barrier(cmd, m_particleBuffer.handle(), spray_sim_to_draw_barrier());
> }
> ```
>
> Reasons:
>
> - **Source stage names the reader, source access names only the writer.** A write-after-read needs an execution
>   dependency. There is nothing to flush after a read.
> - **The second barrier is unchanged in meaning.** It was already correct: vertex stage, because `spray.vert`
>   reads the buffer, not the fragment shader.
> - **Classic `VkBufferMemoryBarrier`, not sync2.** The file already uses the classic call, and `image_barrier`
>   in `vkx` is for images only. If a third buffer barrier appears, that is the time to add a `vkx` helper.
> - **`m_active == false` is safe.** No dispatch and no draw are recorded, so nothing needs ordering.
>
> Test (`tests/test_wheel_spray.cpp`, or a new file beside it; include the header that holds the functions):
>
> ```cpp
> TEST_CASE("spray barriers order sim after earlier sim and draw", "[rain][spray]") {
>     constexpr auto pre = swish::spray_pre_sim_barrier();
>     STATIC_REQUIRE((pre.srcStage & VK_PIPELINE_STAGE_VERTEX_SHADER_BIT) != 0);   // waits for the last draw
>     STATIC_REQUIRE((pre.srcStage & VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT) != 0);  // and the last sim
>     STATIC_REQUIRE(pre.dstStage == VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT);
>     STATIC_REQUIRE(pre.dstAccess == (VK_ACCESS_SHADER_READ_BIT | VK_ACCESS_SHADER_WRITE_BIT));
>     constexpr auto post = swish::spray_sim_to_draw_barrier();
>     STATIC_REQUIRE(post.dstStage == VK_PIPELINE_STAGE_VERTEX_SHADER_BIT);  // spray.vert reads, not the frag
> }
> ```
>
> Not done here: the SH-07 stretch items. For the drain, keep dispatching while droplets may still be alive
> (a timer of one lifetime after emission stops) and send emit probability 0. For the rebase, pass the shift in
> the sim UBO for one frame and subtract it from every position; check how `CorridorDriver` reports a rebase
> before you design that.

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| A. One buffer, one barrier before the dispatch | About ten lines. No memory, no shader change, goldens untouched | Frame N+1's sim waits for frame N's spray *draw* as well as its sim | Now. This is what the Solution uses |
| B. Ping-pong two buffers (read P, write Q, swap) | The draw reads a buffer the next sim does not write, so that wait goes away. Enables effects that need the previous state | Still needs a barrier: the next sim must wait for this sim's write of Q, and its write of P must wait for this sim's read of P. Twice the memory, a `readonly` input binding (new `.spv` hashes), and the swap must follow *simulation steps*, not the frame index, because inactive frames skip the sim | When a later task needs old and new state together, for example interpolation or sorting |
| C. Per-frame buffers with a copy | Each frame owns what it draws | A 131 kB copy per frame (4096 times 32 bytes), and the copy itself needs barriers. The sim chain still orders the frames | Rarely. Only if readers multiply and must never wait |
| D. One frame in flight for this resource | No overlap by construction | There is no per-resource frame count; it means `MAX_FRAMES_IN_FLIGHT = 1` for everything | To confirm a diagnosis only |

A is chosen because the simulation is a chain: step N+1 needs step N whatever you do. The barrier states that
dependency directly. B removes only the draw from the chain, and the baseline says whether that is worth the
extra moving parts.

## Pattern in play

**Make the dependency explicit, then test the statement.** The data flow (sim, then draw, then next sim) was
always there; the code only wrote down one of its two arrows. Pulling the masks into a `constexpr` function
turns "what waits for what" into data a unit test can read, the same move `Barrier.h` makes for image layouts
with `barrier_masks()` and `tests/utils/test_vulkan_Barrier.cpp`. It is also **measure, then change**: the
validation log is the before and after. See [`docs/DESIGN_PATTERNS.md`](../../docs/DESIGN_PATTERNS.md).

## Pitfalls

- Using `FRAGMENT_SHADER` as the reader stage. The buffer is read in `spray.vert`.
- Recording a barrier inside the render pass. `record_compute` runs outside one; keep both barriers there.
- Replacing the barrier after the dispatch with the new one. They order different pairs. You need both.
- Believing two buffers make the barrier unnecessary. Work through "Think about it first", question 4.
- Swapping ping-pong buffers by `frameIndex`. A skipped sim (`m_active` false) leaves the newest state in the
  wrong buffer.
- Testing only at rain 0. Spray is off there, so validation is silent whatever you wrote.

## Resources

- **Fundamentals (read before any summary):** [Vulkan guide: synchronization](https://docs.vulkan.org/guide/latest/synchronization.html), [Synchronization Examples](https://github.com/KhronosGroup/Vulkan-Docs/wiki/Synchronization-Examples), [vkCmdPipelineBarrier](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdPipelineBarrier.html), [VkBufferMemoryBarrier](https://docs.vulkan.org/refpages/latest/refpages/source/VkBufferMemoryBarrier.html)
- Audit: [VK-22](../../docs/audit/vulkan-and-gpu/README.md#22-cross-frame-compute-and-vertex-data-race-on-single-buffered-spraysystem-ssbo)
  in [`docs/audit/vulkan-and-gpu/README.md`](../../docs/audit/vulkan-and-gpu/README.md), and
  [SH-07](../../docs/audit/shaders-lighting-and-weather/README.md#7-tire-spray-ssbo-races-across-frames-and-vanishes-on-braking-or-origin-rebase)
  in [`docs/audit/shaders-lighting-and-weather/README.md`](../../docs/audit/shaders-lighting-and-weather/README.md).
  Search for the id if an anchor does not jump.
- Khronos synchronisation examples, the compute section ("compute write to a storage buffer, then a draw reads
  it"): <https://github.com/KhronosGroup/Vulkan-Docs/wiki/Synchronization-Examples>
- Vulkan specification, "Synchronization and Cache Control", pipeline barriers and buffer memory barriers:
  <https://docs.vulkan.org/spec/latest/index.html>
- Rain guide, chapter 8 (spray): [`docs/rain/guide/swish-rain-guide.pdf`](../../docs/rain/guide/swish-rain-guide.pdf),
  and the plain-words version [`docs/rain/guide/README.md`](../../docs/rain/guide/README.md).
- In the repo: [`docs/rain/README.md`](../../docs/rain/README.md),
  [`docs/render-pipeline.md`](../../docs/render-pipeline.md).

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)

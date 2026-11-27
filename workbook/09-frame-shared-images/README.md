# 09. Images shared across frames

> **Kind:** 🧱 frame correctness · **Effort:** 1-2 days (estimate) · **Needs:** 08 (frame loop) ·
> **Audit ids:** VK-01, VK-03, VK-04
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `PostProcessManager_Passes.cpp` at line 19 and compare `makePass`'s dependency with the shadow pass at 140-156
> - [ ] **Measure:** a 30-second sync-validation log at rain 0 and at rain 1.0, `SYNC-HAZARD` lines counted per image
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** every pass that redraws a shared image waits for the previous frame's reads of it
> - [ ] **Done-check:** no `SYNC-HAZARD` line names one of the seven shared images, at rain 0 and 1.0
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

Swish prepares two frames at once. Most pictures it draws into exist twice, one per frame. Seven small helper
pictures (bloom, ambient occlusion, reflections, god-rays) exist only **once**, and both frames use them.

Picture two cooks sharing one chopping board. Cook A is still slicing from it when cook B wipes it clean for the
next dish. Nothing in the kitchen rules says B must wait. Usually B is slow enough that it works out. This task
writes the rule down: "wait until the other cook has finished reading the board".

In Vulkan the rule is called a **dependency** or a **barrier**: a note that says which earlier work must finish
before which later work may start.

## Why it matters

All three findings were checked against the code on 2026-11-26 and are **still open**.

- **VK-01.** Frame N+1 clears and redraws a shared image while frame N's composite may still be sampling it.
  This is a write-after-read hazard. The render passes only wait for earlier *colour writes*, not for earlier
  *shader reads*.
- **VK-03.** The wide-bloom pass (`BloomPyramid`) declares no dependencies at all. It samples the bloom image and
  then draws over that same image a few commands later, and its level images are also shared across frames.
- **VK-04.** Three rows of the barrier table hand an image back to "colour attachment" and announce only a
  *write*. The passes that follow load the old pixels and blend over them, which is also a *read*.

Why you rarely see it: on one queue, most desktop drivers run submitted work strictly in order, so frame N has
finished its composite before frame N+1 reaches bloom. The Vulkan specification does not promise that order.
A driver that overlaps work, or a tile-based GPU that defers a pass, may do it the other way round, and the
result is one-frame flicker in bloom, AO or reflections that nobody can reproduce. Sync validation reports it
every frame, which buries the messages you actually need for the rain tasks.

## What exists today

| File | What is there now |
|---|---|
| [`ImageRegistry.h:43-45`](../../src/renderer/Passes/ImageRegistry.h) | `set_shared`: "bloom/AO/SSR/god-rays are single images shared by the frames in flight". |
| [`PostProcessManager.cpp:164-172`](../../src/renderer/PostProcessManager/PostProcessManager.cpp) | `register_images`. Per-frame: Hdr, HdrDepth, four G-buffer images. Shared: Ao, AoBlur, BloomExtract, BloomBlurH, BloomBlurV, Ssr, Godrays (the seven) and Lum. |
| [`PostProcessManager_Passes.cpp:19-36`](../../src/renderer/PostProcessManager/PostProcessManager_Passes.cpp) | `makePass`. One external dependency: source and destination stage are both `COLOR_ATTACHMENT_OUTPUT` (plus early depth tests when there is depth), source access 0. No `FRAGMENT_SHADER` in the source. |
| [`PostProcessManager_Passes.cpp:38-42`](../../src/renderer/PostProcessManager/PostProcessManager_Passes.cpp) | The five passes built by `makePass`: hdr, bloom, ao, composite, lighting. |
| [`PostProcessManager_Passes.cpp:140-156`](../../src/renderer/PostProcessManager/PostProcessManager_Passes.cpp) | The shadow pass. It **does** wait on `FRAGMENT_SHADER` reads from the previous frame. This is the pattern to copy. |
| [`PostProcessManager_Images.cpp:178-190`](../../src/renderer/PostProcessManager/PostProcessManager_Images.cpp) | Which pass each shared image uses: bloom images and god-rays use the bloom pass, AO images the ao pass, SSR the lighting pass. |
| [`BloomPyramidPass.cpp:48-57`](../../src/renderer/Passes/BloomPyramidPass.cpp) | `m_levelPass` and `m_overPass` built with no `dependencies`. |
| [`BloomPyramidPass.cpp:109-135`](../../src/renderer/Passes/BloomPyramidPass.cpp) | Record: level 0 samples `Img::BloomBlurV` (set written at 194), then `m_overPass` draws over it at 128. |
| [`BloomPyramidPass.cpp:179-182`](../../src/renderer/Passes/BloomPyramidPass.cpp) | Level images `m_a[k]`, `m_b[k]`: one copy each, shared by both frames. |
| [`Barrier.h:127, 151, 153`](../../src/utils/vulkan/Barrier.h) | The three rows into `COLOR_ATTACHMENT_OPTIMAL` with destination access `COLOR_ATTACHMENT_WRITE` only. |
| [`Barrier.h:161-166`](../../src/utils/vulkan/Barrier.h) | `kAfterTransferUndefToXferDst`: the luminance image is shared too, and **already** waits for the previous frame's transfer read. A worked example in the codebase. |
| [`ForwardPass.h:16-21`](../../src/renderer/Passes/ForwardPass.h) | The forward passes' dependency. It asks for colour read and write, but its source stages do not include `TRANSFER`. |
| [`tests/utils/test_vulkan_Barrier.cpp:63-77`](../../tests/utils/test_vulkan_Barrier.cpp) | Tests that pin the exact masks of two of the three rows. They will fail when you fix the rows. That is intended. |

## Measure first

1. Validation build (task 02) with synchronisation validation on. Drive for 30 seconds at rain 0, then at rain
   1.0. Save both logs.
2. Count `SYNC-HAZARD` lines per image. Group them: which mention a bloom, AO, SSR or god-ray image? Which
   mention `WRITE_AFTER_READ`, which `READ_AFTER_WRITE`?
3. Turn the wide bloom on (`bloomPyramid` in the tuning UI) and repeat. New messages?
4. Screenshots at rain 0 and rain 1.0, day and night, with `scripts/arch/snap.sh`. These are your "must not
   change" pictures.
5. From task 01, the GPU milliseconds per frame. The fix adds waiting; you want to know how much.

Prediction to write down: which of the seven images produces the most messages, and why that one.

## Your task

1. Make every pass that redraws a shared image wait for the previous frame's shader reads of it.
2. Give both `BloomPyramid` render passes explicit dependencies that cover reads and writes.
3. Make the three barrier rows announce the read as well as the write. Update the tests that pin them.
4. Decide, and write down, why you chose waiting over giving each frame its own copy.
5. Re-measure the frame time.

## Done when

- [ ] the sync-validation log has no `SYNC-HAZARD` line naming one of the seven shared images, at rain 0 and 1.0
- [ ] the same with `bloomPyramid` on
- [ ] `make test` and `make test-debug` pass, with the barrier tests changed on purpose and named in the
      changelog entry
- [ ] rain 0 looks the same as before (compare with the step 4 screenshots); rain 1.0 too
- [ ] GPU frame time is within noise of the baseline, or you have written down the cost
- [ ] no shader changed, so `tests/golden/release_spv.sha256` still matches. Do not regenerate goldens to get
      there (see [`tests/golden/README.md`](../../tests/golden/README.md))

## Think about it first

1. A subpass dependency from `VK_SUBPASS_EXTERNAL` sits in frame N+1's command buffer. Can it make frame N+1
   wait for something in frame N's command buffer? What does "earlier in submission order" cover?
2. For a write-after-read hazard, do you need a source *access* mask, or is the source *stage* enough? Why?
3. The level images in `BloomPyramid` start each pass in `UNDEFINED`. Who read them last, and in which stage?
4. `LOAD_OP_LOAD` plus blending: at which pipeline stage is the old pixel read, and under which access flag?
5. If you gave every frame its own copy, which other tables in the code would have to grow?

> [!question] Interview nugget: NVIDIA
> "For a write-after-read hazard, why is a source access mask of 0 enough?" If you typed the mask yourself and watched the hazard vanish, you can say why; if it was pasted, you cannot.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - VK-01: the `makePass` lambda, [`PostProcessManager_Passes.cpp:19-27`](../../src/renderer/PostProcessManager/PostProcessManager_Passes.cpp).
>   Compare with the shadow pass dependency at 140-148 in the same file.
> - VK-03: [`BloomPyramidPass.cpp:48-57`](../../src/renderer/Passes/BloomPyramidPass.cpp). `ColorPassDesc` has a
>   `dependencies` field: [`RenderPass.h:51-58`](../../src/utils/vulkan/RenderPass.h). `subpass_dependency` is at
>   line 61.
> - VK-04: [`Barrier.h:127, 151, 153`](../../src/utils/vulkan/Barrier.h), the `VKX_SAME_BIT` list at 64-74, the
>   tests at [`test_vulkan_Barrier.cpp:63-77`](../../tests/utils/test_vulkan_Barrier.cpp), and the equivalence
>   table in [`src/utils/vulkan/README.md`](../../src/utils/vulkan/README.md) (line 44 on).

> [!hint]- Hint 2: the approach
>
> A dependency or barrier orders *everything earlier in submission order on the queue* before what follows. That
> includes the previous frame's command buffer. So you do not need a second copy of the image; you need the
> existing dependency to name the stage the previous frame read in.
>
> 1. **VK-01.** The previous frame read the shared images in the fragment shader. Add that stage to the *source*
>    side of `makePass`'s dependency. The source access can stay 0: nothing has to be flushed after a read, the
>    read only has to be over.
> 2. **VK-03.** Same idea, twice. The level pass needs "earlier fragment reads and colour writes finish first".
>    The over pass loads and blends, so its destination access needs read and write.
> 3. **VK-04.** Add the read bit to the destination access of the three rows. Add the matching "same bit"
>    assertion. Then run the tests, watch two fail, and change them to the new masks.
> 4. Run validation after each of the three steps, not once at the end. You want to see which change removes
>    which message.

> [!hint]- Hint 3: a snippet for the hard part
>
> The hard part is seeing that source and destination stages must differ in `makePass`:
>
> ```cpp
> // What this pass does first: colour output (and early depth tests if it has depth).
> const VkPipelineStageFlags dstStages =
>     VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
>     (hasDepth ? static_cast<VkPipelineStageFlags>(VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT) : 0u);
> // What must be finished before that: earlier writes at the same stages, AND earlier fragment-shader reads.
> // The reads are the previous frame sampling this (shared) image. srcAccess stays 0: an execution
> // dependency is all a write-after-read needs.
> const VkPipelineStageFlags srcStages = dstStages | VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT;
> ```

> [!question] Interview nugget: AMD
> "Your frames work on a desktop GPU. Why might the same code flicker on a tile-based GPU that defers a pass?" Only reading the hazard messages yourself teaches what submission order does and does not promise.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> Not compiled, not run. It uses only names that exist today (`vkx::subpass_dependency`, `ColorPassDesc`,
> `detail::masks`).
>
> **VK-01** (`PostProcessManager_Passes.cpp`, inside `makePass`). Hint 3 gives the two stage masks; the rest is:
>
> ```cpp
> const std::array<VkSubpassDependency, 1> deps = {vkx::subpass_dependency(
>     VK_SUBPASS_EXTERNAL, 0, srcStages, dstStages, 0,
>     VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT |
>         (hasDepth ? static_cast<VkAccessFlags>(VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT) : 0u))};
> ```
>
> Reason: `makePass` also builds the composite pass. Its source still contains `COLOR_ATTACHMENT_OUTPUT`, so the
> swapchain image's layout change still waits for the acquire semaphore (task 08 relies on that).
>
> **VK-03** (`BloomPyramidPass.cpp`, in `init`, add `#include <array>` if missing):
>
> ```cpp
> // Both passes: earlier fragment reads (this frame's blur taps, last frame's combine) and earlier colour
> // writes must finish before this pass writes. The over pass also READS the target (LOAD + blend).
> const std::array<VkSubpassDependency, 1> dep = {vkx::subpass_dependency(
>     VK_SUBPASS_EXTERNAL, 0,
>     VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
>     VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
>     VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
>     VK_ACCESS_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT)};
>
> vkx::ColorPassDesc level;
> level.color        = {.format = kFormat};
> level.dependencies = dep;  // copied by the builder, so a local array is fine
> m_levelPass        = vkx::make_color_pass(device, level);
>
> vkx::ColorPassDesc over;
> over.color        = {.format  = kFormat,
>                      .load    = VK_ATTACHMENT_LOAD_OP_LOAD,
>                      .initial = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
>                      .final   = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
> over.dependencies = dep;
> m_overPass        = vkx::make_color_pass(device, over);
> ```
>
> Reason for one shared `dep`: the level pass does not read its target, but asking for the read bit as well costs
> nothing and keeps one definition.
>
> **VK-04** (`Barrier.h`):
>
> ```cpp
> VKX_SAME_BIT(VK_ACCESS_COLOR_ATTACHMENT_READ_BIT, VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT);  // with the others
>
> // in namespace detail, above kTable:
> constexpr VkAccessFlags2 COLOR_RW =
>     VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
>
> // the three rows (comments above each row stay as they are):
> {READ_L, COLOR_L, masks(FRAG, VK_ACCESS_2_SHADER_READ_BIT, COLOR, COLOR_RW)},
> {XDST_L, COLOR_L, masks(XFER, VK_ACCESS_2_TRANSFER_WRITE_BIT, COLOR, COLOR_RW)},
> {XSRC_L, COLOR_L, masks(XFER, VK_ACCESS_2_TRANSFER_READ_BIT, COLOR, COLOR_RW)},
> ```
>
> Reason: the forward passes that follow (`Rain`, `SprayDraw`, `Glass`, `WindshieldRain`) use `LOAD_OP_LOAD` and
> blend. The copy that came before wrote the image in the transfer stage. The barrier is the only thing that
> links the two, because the forward dependency's source stages do not name `TRANSFER`.
>
> **Tests** (`tests/utils/test_vulkan_Barrier.cpp`, the two `dstAccess` checks near lines 69 and 77):
>
> ```cpp
> STATIC_REQUIRE(c.dstAccess ==
>                (VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT));
> ```
>
> Change the test title too: it says the rows "keep their exact masks", which is no longer true. Update the
> equivalence table in `src/utils/vulkan/README.md` in the same commit.

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| A. Wait: add the previous frame's read stage to the dependency or barrier | A few lines. No new memory. Matches what the shadow pass and the luminance image already do | The wait is coarse: frame N+1's first post pass waits for *all* earlier fragment work, so the two frames overlap less on the GPU | Now. This is what the Solution uses |
| B. Per-frame copies of the seven images | No waiting; frames stay independent. Removes the hazard instead of ordering it | Twice the memory for seven targets, twice the framebuffers and descriptor sets, `set_shared` becomes `set`, and `BloomPyramid`'s level images need the same treatment | If the baseline shows the wait costs real milliseconds, or as part of task 25 (render-target ownership) |
| C. One frame in flight | Hazard cannot happen | CPU waits for the GPU every frame. `prev_frame` static-asserts at least two slots and TAA history uses the ring | To confirm a diagnosis, not to ship |
| D. Leave it | No work | Validation stays noisy; a driver update can turn it into flicker | Not acceptable once you depend on validation for rain work |

A is chosen because it is the smallest change that is correct, and because measuring first (step 5) tells you
whether B is ever needed. B is the better end state and is easier after task 25.

## Pattern in play

**Single source of truth.** The stage and access masks for a layout change live in one table (`Barrier.h`
`kTable`), and the post passes share one `makePass`. Fixing a row fixes every call site, and a unit test pins
the row. The same idea drives `Tunables.def` and `PassList.def`. The task also practises **measure, then
change**: the validation log is the test, read before and after each step. See
[`docs/DESIGN_PATTERNS.md`](../../docs/DESIGN_PATTERNS.md), section 5 (DRY hotspots).

## Pitfalls

- Putting `FRAGMENT_SHADER` in the *destination* stages as well. The pass's first use of the attachment is
  colour output; widening the destination only makes the wait longer.
- Adding a source access mask "to be safe". For a read there is nothing to make visible. Validation may also
  reject an access flag that the named stages do not support.
- "Fixing" the failing barrier tests by reverting the table. The tests pinned the old, incomplete masks.
- Forgetting the `VKX_SAME_BIT` line. The classic and sync2 recorders share the table and rely on it.
- Reading validation output without the frame loop fixed first (task 08). You will chase semaphore messages
  that are not about images.
- `Img::Ao` is only written in debug builds (release keeps it primed white). Test both builds.

> [!question] Interview nugget: Google, Datadog
> "Waiting costs overlap; per-frame copies cost memory. How would you decide with numbers?" Your own task 01 timings answer this; a generated fix comes with no numbers.

## Resources

- **Fundamentals (read before any summary):** [Vulkan guide: synchronization](https://docs.vulkan.org/guide/latest/synchronization.html), [Synchronization Examples](https://github.com/KhronosGroup/Vulkan-Docs/wiki/Synchronization-Examples), [vkCmdPipelineBarrier2](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdPipelineBarrier2.html), [VkImageLayout](https://docs.vulkan.org/refpages/latest/refpages/source/VkImageLayout.html)
- Audit: [VK-01](../../docs/audit/vulkan-and-gpu/README.md#1-cross-frame-write-after-read-race-on-single-buffered-post-process-images),
  [VK-03](../../docs/audit/vulkan-and-gpu/README.md#3-bloom-pyramid-pass-omits-subpass-dependencies-and-races-itself),
  [VK-04](../../docs/audit/vulkan-and-gpu/README.md#4-barriers-into-color-attachment-omit-read-access-before-blended-passes)
  in [`docs/audit/vulkan-and-gpu/README.md`](../../docs/audit/vulkan-and-gpu/README.md). Search for the id if an
  anchor does not jump.
- Vulkan specification, "Synchronization and Cache Control": execution and memory dependencies, synchronisation
  scopes, subpass dependencies. <https://docs.vulkan.org/spec/latest/index.html>
- Khronos synchronisation examples (render pass to render pass, with and without layout changes):
  <https://github.com/KhronosGroup/Vulkan-Docs/wiki/Synchronization-Examples>
- Vulkan Guide, synchronisation chapter: <https://docs.vulkan.org/guide/latest/synchronization.html>
- In the repo: [`src/utils/vulkan/README.md`](../../src/utils/vulkan/README.md) (barrier table notes),
  [`docs/render-pipeline.md`](../../docs/render-pipeline.md),
  [`src/renderer/Passes/PassList.def`](../../src/renderer/Passes/PassList.def) (the frame order).

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)

# 26. Automatic barriers

> **Kind:** 🏗 deep redo · **Effort:** 3-5 days (estimate) · **Needs:** 25 (render-target ownership); 09 and 18
> make it easier · **Audit ids:** VK-01, VK-04, VK-26, VK-28
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `src/utils/vulkan/Barrier.h` at lines 123-157 and read the comment on each row of `kTable`
> - [ ] **Measure:** the `image_barrier` grep list, a sync-validation log on both paths, four screenshots and GPU times
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** each image carries its own state, and the pass list places the barriers; stage by stage, bloom first
> - [ ] **Done-check:** only allowlisted files still call `image_barrier`, and the validation log has no new lines
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

Before the GPU may use a picture in a new way, the program must say so with a note called a **barrier**. Today
each pass writes these notes by hand and must know what the pass before it left behind. It is like a library
book with no card inside: every borrower has to remember who had it last and in what condition. This task puts
a card in each book. The list of passes then writes the notes itself.

Three words. **Layout** is the form the picture's memory is in: ready to be drawn into, sampled or copied.
**Stage** is which part of the GPU's work touches it: the fragment shader, the colour output, a copy. **Access**
is what that stage does: read or write. A barrier says: "wait until *that stage* has finished *that access*,
change the layout, then let *this stage* start *this access*".

## Why it matters

There are 46 hand-placed barrier lines outside `src/utils/vulkan/` (the index says about 44). Each one encodes a
guess about the previous pass. Reorder two lines in `PassList.def` and the guesses are wrong: `vkx::image_barrier`
throws at run time, or validation complains while the picture still looks right on your machine. VK-04 and VK-28
are wrong masks in the hand table, VK-01 is a missing wait across frames, VK-26 is a layout nobody set. All four
are state kept in a programmer's head. Task 27 needs this first, because dynamic rendering removes the render
pass that hides some transitions today.

## What exists today

| File | What is there now |
|---|---|
| [Barrier.h:123-157](../../src/utils/vulkan/Barrier.h) | `kTable`: 14 rows, (old layout, new layout) to stages and access |
| [Barrier.h:169-173, 203-210](../../src/utils/vulkan/Barrier.h) | `barrier_masks()` lookup; `require_masks()` throws on an unknown pair |
| [Barrier.h:221-235, 255-263, 278-284](../../src/utils/vulkan/Barrier.h) | Recorders that take masks you supply (classic, sync2); `image_barrier_auto` picks one from a `bool` |
| [PassDeclaration.h:4-12, 21-34](../../src/renderer/Passes/PassDeclaration.h) | `reads` and `writes` per pass. Line 4: "DOCUMENTATION THAT IS CHECKED, not a render graph". Line 10: the TODO this task does |
| [PassDeclarationValidator.cpp:46-71](../../src/renderer/Passes/PassDeclarationValidator.cpp) | The read-before-write check and its allowlist (`Ao`, `AoBlur`, `Lum`) |
| [PassList.cpp:42-65](../../src/renderer/Passes/PassList.cpp), [Renderer.cpp:101-102](../../src/renderer/Renderer/Renderer.cpp) | Declarations collected from throwaway passes, validated once at start-up |
| [PassRegistry.cpp:42-55](../../src/renderer/Passes/PassRegistry.cpp) | `record_all`: two loops (with and without the debug observer) that call `record` |
| [IRenderPass.h:15-16, 104-116, 144](../../src/renderer/Passes/IRenderPass.h) | The rule "Barriers are EAGER ... There is no tracker"; `FrameCtx`; `declare` |
| [BloomPasses.cpp:15-18, 49, 78-80](../../src/renderer/Passes/BloomPasses.cpp) | The simplest hand barrier: after writing, flip the target to "sampled" |
| [SsrPass.cpp:69-80](../../src/renderer/Passes/SsrPass.cpp) | HDR flipped to "sampled", then straight back to "attachment" for the next pass |
| [TaaPass.cpp:93-95, 102-165](../../src/renderer/TaaPass/TaaPass.cpp) | Seven transitions inside one pass, on HDR and on a private history image |
| [HdrFinalizePass.cpp:98-125](../../src/renderer/Passes/HdrFinalizePass.cpp) | Per-mip barriers on the luminance pyramid (one image, each mip in its own layout) |
| [ImageRegistry.h:6-7, 43-45](../../src/renderer/Passes/ImageRegistry.h), [RendererConfig.h:16](../../src/renderer/RendererConfig.h) | "no automatic barriers"; shared versus per-frame slots; `prev_frame(frame)` |
| [check_repo.sh:37, 80-83](../../scripts/check_repo.sh) | `run_step <label> hard <command>`: where a new source check goes |

## Measure first

1. Count and keep the list:
   `grep -rnE "image_barrier" src --include='*.cpp' --include='*.h' | grep -v "^src/utils/vulkan/"`.
   On 2026-11-26 this prints 47 lines: 46 calls and one comment. By my reading about 32 run every frame; the
   rest are start-up (IBL bake, AO and TAA priming, wet-map init) or the debug frame capture.
2. A validation log (task 02 build, sync validation on): start, drive, resize twice, quit. Repeat with `SWISH_CLASSIC_VULKAN=1`.
3. Screenshots with `scripts/arch/snap.sh` at rain 0 and rain 1.0, day and night. GPU times from task 01.
4. Prediction to write: "After the bloom stage the grep count drops by 1 and the frame records the same number
   of barriers, each one pass later in the stream. No screenshot changes."

## Your task

One commit per stage. The game runs and looks the same after each.

1. **Stage 0, the pure part.** A Vulkan-header-only file: a `Usage` enum (sampled, colour write, colour blend,
   depth write, depth read, copy source, copy destination), the state each usage needs, and a pure function that
   plans the barrier between two states. Unit-test it. Nothing calls it yet.
2. **Stage 1, the card in every book.** Each image in task 25's `RenderTargets` gets a `TrackedImage` (image,
   aspect, current state). Every pass declares the state it *leaves* each image in. The registry updates the
   cards after each pass and emits nothing.
3. **Stage 2, one pass, zero barriers.** Mark `Composite` automatic: it declares the state it needs and the
   registry transitions before `record`. Composite has no hand barrier today, so the registry must emit none.
   If it emits one, a "leaves" declaration from stage 1 is wrong.
4. **Stage 3, bloom, backwards.** `BloomPyramid` (its named image only), `BloomBlurV`, `BloomBlurH`,
   `BloomExtract`. Delete `to_shader_read` and the `after()` overrides.
5. **Stage 4, the rest, still backwards** through `PassList.def`. Passes that change an image twice inside
   `record` (TAA, DoF, windshield, SSR) call the same tracker function mid-pass instead of `image_barrier`.
6. **Stage 5, private and history images.** TAA history, windshield images and pyramid levels become
   `TrackedImage` members of their pass. Decide how a pass declares "I read last frame's contents".
7. **Stage 6, lock it.** A test walks two frames of declarations; a hard step in `make check` fails when a pass
   calls `image_barrier` directly. Update the places that say "eager".

**Rollback plan.** Automatic is a per-pass flag. If a stage fails its done-check, `git revert` that one commit:
the pass is manual again with its hand barriers. Stages 0 and 1 emit nothing, so they cannot break the picture.
Never migrate a writer before all its readers.

## Done when

- [ ] `grep -rn "image_barrier" src/renderer src/debug` finds only files on a written allowlist (start-up
      bakes, `FrameCapture`, the luminance mip loop if you kept it), and `make check` enforces that list
- [ ] A unit test proves: read after read plans no barrier; write after a sampled read waits on the fragment stage
- [ ] A unit test walks the real declarations for two frames and finds no sampled read of an undefined image;
      `default_primed_images()` is gone, because primed images get their state where they are primed
- [ ] The validation log has no new lines on either path, including after two resizes
- [ ] Rain 0 and rain 1.0 screenshots, day and night, look the same as before
- [ ] `IRenderPass.h`, `ImageRegistry.h`, `src/renderer/README.md` and `docs/RECIPES.md` step 5 no longer say "eager"
- [ ] `tests/golden/release_spv.sha256` still matches. No shader changes here. If it does not match, find out
      why; do not regenerate it (see [tests/golden/README.md](../../tests/golden/README.md))

## Think about it first

1. A barrier needs the *old* layout. Who knows it today? Who should know it?
2. Two passes in a row sample the same image. Is a barrier needed between them? What about sample, then write?
3. Bloom images exist once and both frames in flight use them. At the first bloom write of frame N+1, what was
   the last access, and in which frame? What does a tracker that never resets between frames give you for free?
4. Today the writer flips its image to "sampled" when it finishes. A tracker flips it when the next user asks.
   Migrate a writer while its reader still expects the old way: what breaks? What order avoids it?
5. A render graph sorts passes, allocates images and places barriers. Which of the three do you need?

> [!question] Interview nugget: NVIDIA
> "Frame N+1 writes a shared image that frame N's last pass sampled, in a separate submit on the same queue. What makes the barrier cover the old frame?" Trace the frames yourself once and submission order stops being a mystery.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - The masks you will derive instead of look up: `Barrier.h:123-157`. Read the comment on each row.
> - The two recorders that take explicit masks: `Barrier.h:221-235` (classic), `:255-263` (sync2).
> - Where a pre-pass hook goes: `PassRegistry.cpp:42-55`. Where declarations could be cached: `PassRegistry.h:61-64`.
> - Simplest migration: `BloomPasses.cpp:15-18, 24, 49`. Hardest: `TaaPass.cpp:102-165`.

> [!hint]- Hint 2: the approach
>
> Stop storing transitions (pairs of layouts). Store **states**. A usage maps to one state: layout, stage, access,
> and whether it writes. The barrier between two states is arithmetic: source masks from the old state,
> destination masks from the new one. No table, so no missing row. A barrier is needed when the layout changes or
> when either side writes. Read after read in the same layout needs nothing.
>
> The state lives next to the image and is never reset at the end of a frame. Command buffers are submitted in
> the order they are recorded, on one queue, so the last recorded use is the last use the GPU runs. For a shared
> image that use may belong to the previous frame, and the wait comes out right.
>
> Migration needs a seam. A manual pass only reports what it leaves behind. An automatic pass states what it needs.
> Old code is eager (the writer flips to sampled), new code is lazy (the reader asks), so a writer can go automatic
> only after every reader has. The registry's pre-pass loop and a pass's mid-record call are the same function.

> [!hint]- Hint 3: a snippet for the hard part
>
> The planner. Pure and `constexpr`, so it is testable with `static_assert`.
>
> ```cpp
> struct ImageState {
>     VkImageLayout         layout = VK_IMAGE_LAYOUT_UNDEFINED;
>     VkPipelineStageFlags2 stage  = 0;      // 0: nothing has touched the image yet
>     VkAccessFlags2        access = 0;
>     bool                  writes = false;
> };
>
> struct Transition { bool needed = false; VkImageLayout oldLayout{}, newLayout{}; BarrierMasks masks{}; };
>
> constexpr Transition plan_transition(const ImageState& from, const ImageState& to) {
>     if (from.layout == to.layout && !from.writes && !to.writes) return {};  // read after read
>     // Classic barriers reject a zero stage mask; TOP_OF_PIPE means "wait for nothing".
>     const VkPipelineStageFlags2 src = from.stage != 0 ? from.stage : VK_PIPELINE_STAGE_2_TOP_OF_PIPE_BIT;
>     return {true, from.layout, to.layout, BarrierMasks{true, src, to.stage, from.access, to.access}};
> }
> ```
>
> `BarrierMasks` field order is `valid, srcStage, dstStage, srcAccess, dstAccess` (`Barrier.h:77-83`). Check it.

> [!question] Interview nugget: AMD
> "Your planner puts the reader's access in `srcAccessMask` for a write after a read. Is that needed? What does a write-after-read hazard actually require?" If the planner is yours, you can say which bits are load-bearing and which are noise.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> Written from reading the code, never built or run. It may contain mistakes. It covers stages 0 to 3.
>
> ```cpp
> // src/utils/vulkan/ImageState.h   (ImageState, Transition and plan_transition from Hint 3 go here too)
> #pragma once
> #include "Barrier.h"
>
> namespace swish::vkx {
>
> enum class Usage : uint8_t { Undefined, Sampled, ColorWrite, ColorBlend, DepthWrite, DepthRead, TransferSrc, TransferDst };
>
> constexpr ImageState state_for(Usage u) {
>     using namespace detail;  // FRAG, COLOR, EARLY, LATE, XFER and the layout names from Barrier.h
>     constexpr VkAccessFlags2 kColorRW = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT;
>     constexpr VkAccessFlags2 kDepthR  = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT;
>     switch (u) {
>         case Usage::Sampled:     return {READ_L, FRAG, VK_ACCESS_2_SHADER_READ_BIT, false};
>         case Usage::ColorWrite:  return {COLOR_L, COLOR, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, true};
>         case Usage::ColorBlend:  return {COLOR_L, COLOR, kColorRW, true};  // LOAD + blend also reads (VK-04)
>         case Usage::DepthWrite:  return {DEPTH_L, EARLY | LATE, kDepthR | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, true};
>         case Usage::DepthRead:   return {DEPTHRO, EARLY | LATE | FRAG, kDepthR | VK_ACCESS_2_SHADER_READ_BIT, false};  // VK-28
>         case Usage::TransferSrc: return {XSRC_L, XFER, VK_ACCESS_2_TRANSFER_READ_BIT, false};
>         case Usage::TransferDst: return {XDST_L, XFER, VK_ACCESS_2_TRANSFER_WRITE_BIT, true};
>         case Usage::Undefined:   break;
>     }
>     return {};
> }
>
> struct TrackedImage {
>     VkImage            image  = VK_NULL_HANDLE;
>     VkImageAspectFlags aspect = VK_IMAGE_ASPECT_COLOR_BIT;  // derive from the format; do not hard-code depth
>     ImageState         state{};
> };
>
> // The one function. The registry calls it before a pass; a pass calls it mid-record.
> inline void use(VkCommandBuffer cmd, bool sync2, TrackedImage& t, Usage u) {
>     const ImageState next = state_for(u);
>     const Transition tr   = plan_transition(t.state, next);
>     if (tr.needed) {
>         if (sync2) image_barrier2_with(cmd, t.image, t.aspect, tr.oldLayout, tr.newLayout, tr.masks);
>         else       image_barrier_with(cmd, t.image, t.aspect, tr.oldLayout, tr.newLayout, tr.masks);
>     }
>     t.state = next;
> }
>
> }  // namespace swish::vkx
> ```
>
> ```cpp
> // PassDeclaration.h, added members (reads / writes stay, so the old tests keep passing)
> struct ImageUse { Img img; vkx::Usage usage; bool prev = false; };  // prev: the other frame slot (history)
> std::vector<ImageUse> uses;    // state each image must be in when record() starts
> std::vector<ImageUse> leaves;  // state record() itself left it in (hand barrier or render pass finalLayout)
> bool                  automatic = false;
>
> PassDeclaration& use(Img i, vkx::Usage u) {
>     uses.push_back({i, u});
>     if (vkx::state_for(u).writes) writes.push_back(i);
>     if (!vkx::state_for(u).writes || u == vkx::Usage::ColorBlend) reads.push_back(i);
>     return *this;
> }
> PassDeclaration& use_prev(Img i, vkx::Usage u) { uses.push_back({i, u, true}); return *this; }  // exempt from read-before-write
> PassDeclaration& leave(Img i, vkx::Usage u) { leaves.push_back({i, u}); return *this; }
> PassDeclaration& auto_barriers() { automatic = true; return *this; }
> ```
>
> ```cpp
> // PassRegistry.cpp. Entry gains `PassDeclaration decl`, filled once in add() / add_borrowed() by pass->declare(decl).
> void PassRegistry::record_one(const Entry& e, const FrameCtx& c) const {
>     RenderTargets& rt = *c.res.targets;  // new PassResources member (task 25's owner), non-const like `materials`
>     if (e.decl.automatic)
>         for (const ImageUse& u : e.decl.uses)
>             vkx::use(c.cmd, c.sync2, rt.tracked(u.img, u.prev ? prev_frame(c.frameIndex) : c.frameIndex), u.usage);
>     e.pass->record(c);
>     for (const ImageUse& u : e.decl.leaves) rt.tracked(u.img, c.frameIndex).state = vkx::state_for(u.usage);
> }
> // record_all: both loops call record_one(e, ctx) instead of e.pass->record(ctx).
>
> // BloomPasses.cpp after stage 3. to_shader_read() and both after() overrides are deleted.
> void declare(PassDeclaration& d) const override {  // BloomExtractPass
>     d.use(Img::Hdr, vkx::Usage::Sampled).use(Img::BloomExtract, vkx::Usage::ColorWrite).auto_barriers();
> }
> // A still-manual pass in stage 1, e.g. SsrPass: keep read()/write(), add what its hand barriers leave behind:
> //   d.leave(Img::Hdr, vkx::Usage::ColorWrite).leave(Img::Ssr, vkx::Usage::Sampled);
> ```
>
> Reasons for each choice:
>
> - **States, not pairs.** Seven usages give 49 possible transitions; deriving masks from two states needs no row
>   for any of them, and the read-access fixes (VK-04, VK-28) are written once. One usage per read layout means
>   two reads in one layout have the same state, so skipping the barrier cannot lose a reader's stage.
> - **State is never reset per frame.** That makes the cross-frame wait of task 09 fall out: the first bloom write
>   of frame N+1 sees "sampled by the fragment stage" from frame N's composite. Reset only when the image is
>   rebuilt (`RenderTargets::build`), and set it again where the image is primed.
> - **`leaves` for both kinds of pass.** A manual pass needs it for its hand barriers; an automatic pass when its
>   render pass `finalLayout` differs from the usage (the velocity pass ends in "sampled").
> - **`use_prev` names the other slot.** For a per-frame image, last frame's pixels are in `prev_frame(f)`; for a
>   shared image both slots are one card. The lifetime column in task 25's table decides which.
> - **A script step for "no direct call".** It is a property of source text: a grep with an allowlist, added to
>   `check_repo.sh` with `run_step ... hard`. The test over two frames of declarations stays in Catch2.
>
> Unsure points: `rt.tracked(Img, frame)` assumes task 25's `RenderTargets` has a slot per image; put the
> `TrackedImage` in its `Slot`. `c.sync2` is a new `FrameCtx` field, filled from `RendererServices::synchronization2`
> in `Renderer_Record.cpp`. `Barrier.h:62-75` asserts classic and sync2 bit values match only for today's flags; add
> the two `..._ATTACHMENT_READ_BIT` flags. If AppleClang rejects `using namespace` in the `constexpr` function, qualify.

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| A. Tracked state per image; registry emits from declared usage; passes may call the tracker mid-record | Small (about 150 lines); mask bugs fixed by construction; order stays `PassList.def` | Lazy instead of eager, so the command stream changes; migration order matters | The pass order is fixed and hand-written, as here |
| B. Keep the pair table, fix its rows, add a debug-only layout tracker that asserts | Smallest change; command stream identical | Still 46 hand calls; it finds mistakes, it does not prevent them | You only want the VK-04 and VK-28 fixes this month |
| C. Typestate: the layout is part of the C++ type, wrong transitions do not compile | Compile-time proof | A shared image's layout depends on run-time flags (TAA on or off); heavy templates | Private images with a fixed life cycle |
| D. A full render graph: declarations also order passes and allocate images | Dead passes culled, memory reused | Weeks of work; `PassList.def` and its test stop being the truth | Many optional passes; not at 21 |

The Solution uses A. It is a small render graph without the scheduling part: a graph orders the passes, gives
images a lifetime and places the barriers, and this does only the third. Order stays the text file; lifetime
stays task 25's table. B is the fallback: stage 0's planner can serve as a checker only.

## Pattern in play

**State lives with the resource, and declarative data drives behaviour.** The card belongs to the image, not to
whoever touched it last. Passes say *what* they need; one function works out *how*. Swish already does this for
tunables (`src/debug/Tunables.def`) and pass order (`PassList.def`). The per-pass flag is the same migration
seam `RendererServices::dynamicRendering` gives TAA. See [docs/DESIGN_PATTERNS.md](../../docs/DESIGN_PATTERNS.md).

**How this meets the typed C++ plan.** Chapter 21 in
[the tutorial index](../../docs/tutorials/typed-cpp/00-index.md) is "`TrackedImage`, declarative pass
reads/writes", not written yet (M3 in [tasks/todo.md](../../tasks/todo.md)). This page is its hand-built
version; keep the names `TrackedImage`, `Usage` and `use`. Phase B4, "drop the redundant SSR/GodRays HDR round
trip", happens here as a side effect: HDR stays "sampled" between SSR and god-rays. That is an intended change
to the command stream; say so in the changelog. Chapter 22 (TAA history FSM) sits on stage 5.

## Pitfalls

- Migrating a writer before its readers. The manual reader still expects "sampled" and gets "attachment".
- A render pass whose `finalLayout` differs from the declared usage: the card is wrong afterwards. Declare a `leave`.
- Calling the tracker inside a `vkx::RenderScope`, or forgetting to reset cards when images are rebuilt.
- A pass that returns early (`Velocity`, `Taa` when off) still gets its pre-pass barriers. Harmless, and it
  fixes the layout half of VK-26 (not the garbage pixels). Or add an "active this frame" hook. Decide and write it down.
- The luminance pyramid has one layout per mip; a whole-image card cannot describe it. Allowlist that loop or track per mip.

## Resources

- **Fundamentals (read before any summary):** [Vulkan guide: synchronization](https://docs.vulkan.org/guide/latest/synchronization.html), [Synchronization Examples](https://github.com/KhronosGroup/Vulkan-Docs/wiki/Synchronization-Examples), [vkCmdPipelineBarrier2](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdPipelineBarrier2.html), [VkImageLayout](https://docs.vulkan.org/refpages/latest/refpages/source/VkImageLayout.html)
- Vulkan specification, "Synchronization and Cache Control" (pipeline barriers) and "Image Layouts": <https://docs.vulkan.org/spec/latest/index.html>
- Khronos Synchronization Examples: <https://github.com/KhronosGroup/Vulkan-Docs/wiki/Synchronization-Examples>
- Audit entries VK-01, VK-04, VK-26, VK-28: [docs/audit/vulkan-and-gpu/README.md](../../docs/audit/vulkan-and-gpu/README.md); the header of [Barrier.h](../../src/utils/vulkan/Barrier.h)
- [src/renderer/README.md](../../src/renderer/README.md) "Pass registry" rules; [docs/RECIPES.md](../../docs/RECIPES.md) add-a-render-pass step 5; [docs/render-pipeline.md](../../docs/render-pipeline.md)
- Before: [09 images shared across frames](../09-frame-shared-images/README.md), [25 render-target ownership](../25-deep-render-target-ownership/README.md). Next: [27 dynamic rendering](../27-deep-dynamic-rendering/README.md)

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)

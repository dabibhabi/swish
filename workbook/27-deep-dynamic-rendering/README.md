# 27. Dynamic rendering

> **Kind:** 🏗 deep redo · **Effort:** 3-5 days (estimate) · **Needs:** 26 (automatic barriers); 18 before the
> depth passes · **Audit ids:** VK-08, VK-23, VK-27
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `src/renderer/TaaPass/TaaPass.cpp` at lines 106-125 and find where it begins rendering without a render pass
> - [ ] **Measure:** the `[Device]` log line on Mac and Arch, the render-pass and framebuffer counts, and eight screenshots (both paths)
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** `BloomBlurH` draws with dynamic rendering on the default path, the classic branch kept; then the rest, one pass per commit
> - [ ] **Done-check:** `BloomBlurH` creates no `VkRenderPass` and no `VkFramebuffer`, and both paths' screenshots match
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

To draw into a picture, classic Vulkan makes you fill in two forms first. A **render pass** object says what
kinds of pictures will be drawn into and what happens to them before and after. A **framebuffer** object names
the actual pictures. It is like a standing room reservation: one form for the kind of meeting, another for the
room, both redone when the building changes. **Dynamic rendering** (Vulkan 1.3) lets you walk in and say "this
room, now, wipe the board first, keep what we write". Swish does this in one pass today, TAA. This task moves a
second pass, then the rest, then decides when the old forms can be thrown away.

## Why it matters

Sixteen places create a render pass and twelve lines create framebuffers. Every framebuffer is rebuilt on every
resize. A pipeline only works inside a render pass *compatible* with the one it was built for, which is why
god-rays borrows the bloom render pass and SSR borrows the lighting one. And the render pass hides layout
changes in `initialLayout` and `finalLayout`, where no tracker sees them. After task 26 the tracker knows every
layout, so the hidden copy is only a second place to be wrong. Nothing changes on screen. You get less code on
the resize path and one source of truth for layouts.

## What exists today

| File | What is there now |
|---|---|
| [TaaPass.cpp:70-76, 106-125, 144-147](../../src/renderer/TaaPass/TaaPass.cpp) | The only dynamic pass: captures the flags, skips render pass and framebuffers, begins either way |
| [TaaPass.cpp:291-303](../../src/renderer/TaaPass/TaaPass.cpp) | Pipeline built from formats instead of a render pass |
| [Rendering.h:53-92](../../src/utils/vulkan/Rendering.h) | `color_attachment`, `depth_attachment`, `make_pipeline_rendering_info` (pure) |
| [Rendering.h:95-148](../../src/utils/vulkan/Rendering.h) | The `RenderingInfo` builder, `begin_rendering`, `end_rendering` |
| [RenderScope.h:42-67](../../src/utils/vulkan/RenderScope.h) | RAII begin and end of a classic render pass. No dynamic twin exists |
| [Pipeline.h:34-39](../../src/renderer/Pipeline/Pipeline.h), [Pipeline.cpp:146-155](../../src/renderer/Pipeline/Pipeline.cpp) | `PipelineConfig::dynamicRendering`, `dynamicColorFormats`, `dynamicDepthFormat` |
| [RendererServices.h:16-19](../../src/renderer/Renderer/RendererServices.h) | `dynamicRendering` and `synchronization2` |
| [Device.cpp:78-101, 137-140](../../src/renderer/Pipeline/Device/Device.cpp), [Device.h:53-56](../../src/renderer/Pipeline/Device/Device.h) | Feature query, the `SWISH_CLASSIC_VULKAN` switch, the start-up log line; "Never a hard failure" |
| [FullscreenPass.h:31-40, 54-70](../../src/renderer/Passes/FullscreenPass.h) | `FullscreenDraw` and the one `record` the fullscreen post passes share |
| [PostProcessManager_Passes.cpp:19-42, 111, 167](../../src/renderer/PostProcessManager/PostProcessManager_Passes.cpp) | `makePass` and its five render passes; G-buffer and shadow built by hand |
| [PostProcessManager_Pipelines.cpp:13-24, 39-42](../../src/renderer/PostProcessManager/PostProcessManager_Pipelines.cpp) | `makeFullscreenPipeline` and the two bloom pipelines |
| [ForwardPass.h:13-36](../../src/renderer/Passes/ForwardPass.h) | `make_forward_hdr_pass`: colour LOAD plus read-only depth (rain, spray, glass) |
| [src/renderer/README.md:44-59](../../src/renderer/README.md) | "Vulkan 1.3 path": the per-pass table you will extend, and "NVIDIA ... not verified" |

Counts checked on 2026-11-26: 3 callers of `make_forward_hdr_pass`, 10 direct `vkx::make_color_pass` calls and
3 raw `vkCreateRenderPass` (G-buffer, shadow, `DebugUI.cpp:261`). That is 16 call sites, 17 with the helper
itself, making 21 render pass objects by my count. After task 25 the `PostProcessManager` rows will have moved
into the passes; the content is the same.

## Measure first

1. Copy the `[Device]` line from the start-up log on **both** machines (Mac and Arch). It says whether
   `dynamicRendering` and `synchronization2` are on. The README says NVIDIA was never verified. Verify it.
2. Count: `grep -rnE "vkCreateRenderPass|make_color_pass|make_forward_hdr_pass" src --include='*.cpp' --include='*.h'`
   and `grep -rn "vkCreateFramebuffer" src`. Write both numbers down.
3. Validation log from the task 02 build, twice: default, and with `SWISH_CLASSIC_VULKAN=1`.
4. Screenshots with `scripts/arch/snap.sh` at rain 0 and rain 1.0, day and night, on both paths (eight shots).
5. From your task 01 table: milliseconds for the two bloom blurs, and how long a resize takes.
6. Prediction to write: "After stage 2, BloomBlurH creates no render pass and no framebuffer on the default
   path, the eight screenshots do not change, and its GPU time moves by less than the noise."

## Your task

One commit per stage. Both paths must build and run after each stage.

1. **Stage 0, prove the ground.** Do "Measure first" on both machines. If the Arch log does not show both
   features on, stop and find out why before writing code.
2. **Stage 1, the tool.** Give `FullscreenPass` a second way to begin: an image view, a load op and a store op
   instead of a render pass and framebuffer. Add the RAII twin of `RenderScope`. No pass uses it yet.
3. **Stage 2, one pass.** Move `BloomBlurH` to `vkCmdBeginRendering` when `RendererServices::dynamicRendering`
   is true: pipeline built from formats, no render pass, no framebuffer. Keep the classic branch. If H and V
   still share one pipeline after task 25, move both together.
4. **Stage 3, the fullscreen family.** Bloom extract, god-rays, AO and AO blur, SSR, lighting, then the bloom
   pyramid and DoF. One commit each. Update the table in `src/renderer/README.md` as you go.
5. **Stage 4, depth.** After task 18: the forward passes (read-only depth), velocity, then the G-buffer (four
   colour targets plus depth) and the shadow atlas (depth only).
6. **Stage 5, the edges.** Composite must hand the swapchain image to "present" itself. The IBL bake runs once
   at start-up. ImGui and the HUD have their own render passes. Decide which are worth moving.
7. **Stage 6, the decision.** Write down the conditions under which the classic path is deleted, then either
   delete it or record why it stays.

**Rollback plan.** `SWISH_CLASSIC_VULKAN=1` is a rollback that needs no rebuild: if the default path shows a
bug and the classic path does not, the bug is in what you just moved. Each pass is one commit; revert only that
commit. Do not delete any classic branch before stage 6.

## Done when

- [ ] `BloomBlurH` creates no `VkRenderPass` and no `VkFramebuffer` on the default path (a breakpoint or a log line)
- [ ] `SWISH_CLASSIC_VULKAN=1` still runs every pass, and its four screenshots match the default path's four
- [ ] Rain 0 and rain 1.0 screenshots, day and night, look the same as before on both paths
- [ ] Validation logs on both paths have no new lines, including after two resizes
- [ ] `src/renderer/README.md` "Vulkan 1.3 path" has one row per moved pass; both `[Device]` lines are in "My notes"
- [ ] A written decision on the classic path: deleted (with the commit), or kept (with the reason and a review date)
- [ ] `tests/golden/release_spv.sha256` still matches. No shader changes here. If it does not match, find out
      why; do not regenerate it (see [tests/golden/README.md](../../tests/golden/README.md))

## Think about it first

1. A classic render pass has `initialLayout` and `finalLayout`. Dynamic rendering has neither. Who moves the
   image into "colour attachment" now, and how do they know it is needed?
2. A pipeline is built for a render pass. With no render pass, what does the pipeline still need to know about
   its targets?
3. The blur draws one triangle that covers every pixel. Which load op is honest: load, clear or "don't care"?
   What does each cost on a GPU that renders in tiles?
4. A depth buffer is tested against but never written, and later passes still read it. Which store op keeps it valid?
5. Vulkan 1.3 is the project's minimum. Which devices could ever need the classic path?

> [!question] Interview nugget: AMD
> "On a tile-based GPU, what do load op LOAD, CLEAR and DONT_CARE each cost? When is DONT_CARE a correctness bug?" Timing the change on your own Mac is what turns this from trivia into an answer.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - The worked example: `TaaPass.cpp:106-125` (begin), `:144-147` (end), `:291-303` (pipeline), `:74-76` (what is skipped).
> - The builders: `Rendering.h:53-64` (`color_attachment`), `:95-140` (`RenderingInfo`), `:143-148`.
> - The shared record path to extend: `FullscreenPass.h:54-70`, and `FullscreenDraw` at `:31-40`.
> - What the classic bloom pass asks for: `PostProcessManager_Passes.cpp:28-35, 39` (CLEAR, final layout).
> - The bloom blur pipeline: `PostProcessManager_Pipelines.cpp:13-24, 41-42`. The switch: `Pipeline.h:34-39`.
> - Depth: the default that is wrong, `Rendering.h:67-69` (VK-08); store ops in `ForwardPass.h:30-34` (VK-23).
> - Tests for the pure builders: `tests/utils/test_vulkan_Rendering.cpp`.

> [!hint]- Hint 2: the approach
>
> What dynamic rendering removes: the render pass object, the framebuffer object, the compatibility rule that
> ties them to the pipeline, subpass dependencies, and the framebuffer rebuild on resize.
>
> What it does not remove: layout transitions and waiting. Both were partly hidden in the render pass. With task
> 26 done, the pass declares "colour write" on its target and the registry puts the image in the right layout
> before `record`, on both paths. So the dynamic branch needs no barrier code.
>
> Three facts move. The **formats** go into the pipeline (`PipelineConfig::dynamicColorFormats`). The **image
> view** and the **load and store ops** go into the begin call. The **layouts** go to the tracker.
>
> Load and store are real costs on a tile-based GPU (Apple silicon). Load copies the old picture into tile
> memory before drawing. Clear is nearly free. "Don't care" is free and only honest when every pixel is
> overwritten. Store "don't care" lets the driver throw the result away; on a buffer someone reads later that is
> a bug (VK-23, task 18). Keep the classic pass's ops first so the two paths match; change an op as its own step.
>
> Order for one pass: capture the flag in `init`; build the pipeline one of two ways; create the render pass and
> framebuffer only on the classic path; in `describe`, hand over both kinds of handle. A null render pass selects
> the dynamic branch.
>
> When to delete the classic path: when it has no user. Dynamic rendering is a required feature of a Vulkan 1.3
> implementation (check "Feature Requirements" in the specification) and Swish requires 1.3, so the switch is
> only a debugging aid. Weigh that aid against every pass carrying two branches.

> [!hint]- Hint 3: a snippet for the hard part
>
> The branch inside `FullscreenPass::record`. `FullscreenDraw` gains two fields: `VkImageView target` and
> `VkAttachmentLoadOp load` (default `VK_ATTACHMENT_LOAD_OP_CLEAR`, what `makePass` uses today).
>
> ```cpp
> const auto draw = [&] {
>     vkCmdBindPipeline(c.cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, d.pipeline);
>     vkx::set_viewport_scissor(c.cmd, d.extent);
>     vkCmdBindDescriptorSets(c.cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, d.layout, 0, d.setCount, d.sets.data(), 0, nullptr);
>     if constexpr (!std::is_empty_v<Push>)
>         vkCmdPushConstants(c.cmd, d.layout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(Push), &p);
>     vkCmdDraw(c.cmd, 3, 1, 0, 0);
> };
> if (d.renderPass != VK_NULL_HANDLE) {  // classic
>     vkx::RenderScope scope(c.cmd, d.renderPass, d.framebuffer, d.extent, d.clear);
>     draw();
> } else {  // dynamic: the target is already COLOR_ATTACHMENT_OPTIMAL (task 26 put it there)
>     vkx::RenderingInfo ri(d.extent);
>     ri.color(vkx::color_attachment(d.target, d.load, VK_ATTACHMENT_STORE_OP_STORE, d.clear.color));
>     vkx::RenderingScope scope(c.cmd, ri);  // the RAII twin you write in stage 1
>     draw();
> }
> ```

> [!question] Interview nugget: NVIDIA
> "With no render pass, how does the driver learn the attachment formats when it compiles the pipeline? What if they do not match at draw time?" Build the pipeline yourself and you will have read that validation error, not just heard of it.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> Written from reading the code, never built or run. It may contain mistakes. It covers stages 1 and 2 and
> assumes tasks 25 and 26 are done (the pass owns its objects; `declare` drives the barriers). Hint 3 is the
> `FullscreenPass` half.
>
> ```cpp
> // src/utils/vulkan/Rendering.h, added below end_rendering(). Mirrors RenderScope.h:42-67.
> class RenderingScope {
> public:
>     RenderingScope(VkCommandBuffer cmd, const RenderingInfo& info) : m_cmd(cmd) { begin_rendering(cmd, info); }
>     ~RenderingScope() { end_rendering(m_cmd); }
>     RenderingScope(const RenderingScope&)            = delete;
>     RenderingScope& operator=(const RenderingScope&) = delete;
>
> private:
>     VkCommandBuffer m_cmd;
> };
> ```
>
> ```cpp
> // src/renderer/Passes/BloomPasses.cpp, BloomBlurPass after tasks 25 and 26.
> // Members: m_dynamic, m_renderPass, m_framebuffer, m_target, m_pipeline, m_layout, m_setLayout, m_set, m_extent.
> void init(const PassInitCtx& c) override {
>     const RendererServices& s = c.services;
>     m_dynamic = s.dynamicRendering;  // false under SWISH_CLASSIC_VULKAN=1
>     m_extent  = resolve_extent(SizeRule::RenderQuarter, c.renderExtent);  // task 25
>     m_layout  = pipeline::create_layout(s.device, {m_setLayout},
>                                         {vkx::push_range<PostProcessParams>(VK_SHADER_STAGE_FRAGMENT_BIT)});
>     if (!m_dynamic) {  // classic only: same ops as makePass (colour CLEAR, STORE)
>         vkx::ColorPassDesc d;
>         d.color      = {.format = kHdrFormat, .load = VK_ATTACHMENT_LOAD_OP_CLEAR};
>         m_renderPass = vkx::make_color_pass(s.device, d);  // plus the dependency task 09 added
>     }
>     PipelineConfig cfg{};
>     cfg.vertShaderPath   = util::paths::shader_dir() + "/fullscreen.vert.spv";
>     cfg.fragShaderPath   = util::paths::shader_dir() + "/bloom_blur.frag.spv";
>     cfg.noVertexInput    = true;  // plus cull none and no depth test/write, as PostProcessManager_Pipelines.cpp:13-24
>     cfg.pipelineLayout   = m_layout;
>     cfg.dynamicRendering = m_dynamic;
>     if (m_dynamic) cfg.dynamicColorFormats = {kHdrFormat};  // formats replace the render pass
>     m_pipeline = pipeline::create_graphics(s.device, s.pipelineCache, cfg, m_renderPass, m_extent);  // null when dynamic
>     onResize(c);
> }
>
> void onResize(const PassInitCtx& c) override {
>     m_extent = resolve_extent(SizeRule::RenderQuarter, c.renderExtent);
>     m_target = c.images.view(m_horizontal ? Img::BloomBlurH : Img::BloomBlurV, 0);
>     if (!m_dynamic) { /* destroy the old framebuffer, create one on m_target: the only path-specific resize work */ }
>     /* rewrite m_set to sample the input view, as in task 25 */
> }
>
> void declare(PassDeclaration& d) const override {  // identical on both paths
>     d.use(m_horizontal ? Img::BloomExtract : Img::BloomBlurH, vkx::Usage::Sampled)
>         .use(m_horizontal ? Img::BloomBlurH : Img::BloomBlurV, vkx::Usage::ColorWrite)
>         .auto_barriers();
> }
>
> void describe(const FrameCtx&, FullscreenDraw& d, PostProcessParams& pp) const override {
>     d.renderPass  = m_renderPass;   // both null on the dynamic path
>     d.framebuffer = m_framebuffer;
>     d.target      = m_target;
>     d.extent      = m_extent;
>     d.clear       = clear_color(0.0f, 0.0f, 0.0f, 1.0f);
>     d.pipeline    = m_pipeline;
>     d.layout      = m_layout;
>     d.sets[0]     = m_set;
>     // pp.texel_x / pp.texel_y exactly as today (BloomPasses.cpp:75-76), from m_extent
> }
> // cleanup(): destroy m_framebuffer and m_renderPass only if not null, then pipeline and layouts as before.
> ```
>
> Reasons for each choice:
>
> - **The branch lives in `FullscreenPass`, once.** Every fullscreen post pass shares that `record`. Stage 3 is
>   then only `init` and `describe` edits per pass.
> - **A null render pass is the signal.** No new flag, and `FrameCtx` has no services to ask.
>   `pipeline::create_graphics` already ignores the render pass argument when `dynamicRendering` is set.
> - **CLEAR is kept in stage 2.** It is what the classic pass does, so the two paths compare pixel for pixel.
>   "Don't care" is cheaper for a full-screen overwrite; try it afterwards as one measured change.
> - **No barrier code in the pass.** Task 26's "colour write" usage has layout `COLOR_ATTACHMENT_OPTIMAL`, which
>   is the default of `color_attachment` and the classic pass's final layout. One declaration serves both paths.
> - **Depth waits for stage 4.** `vkx::depth_attachment` defaults to a layout the device does not enable (VK-08);
>   pass the `DEPTH_STENCIL_...` layout explicitly or fix the default. Read-only depth: LOAD with STORE (VK-23).
>
> Unsure points: whether `shader_dir()` ends in a slash (`PostProcessManager_Pipelines.cpp:16` adds one,
> `TaaPass.cpp:295` does not; copy the call site you replace). `kHdrFormat`, `resolve_extent` and `SizeRule` are
> task 25 names; `d.use(...)` and `vkx::Usage` are task 26 names. Whether `VK_ATTACHMENT_STORE_OP_NONE` behaves
> well on MoltenVK was not checked; STORE is the safe choice.

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| A. Two paths behind the existing flag, one pass at a time, delete classic at the end | Each step is small and comparable; a free A/B switch for bugs | Two branches per pass until stage 6 | You want to learn it and keep the game running. Here |
| B. Big bang: move every pass and delete the classic path in one change | Least total code written | No A/B switch; one bad pass blocks all; hard to bisect | A small renderer with good image tests |
| C. Stay on `VkRenderPass`; share and cache render passes instead | No risk; works on Vulkan 1.0 | Framebuffers, compatibility rules and hidden layouts all stay | You must support pre-1.3 devices |
| D. Dynamic for the fullscreen family only; G-buffer, shadow and ImGui stay classic for good | Most of the gain for a third of the work | Two styles forever; the classic helpers cannot be deleted | Stage 4 or 5 turns out costly |

The Solution uses A; D is the honest fallback, recorded in the README table. Deleting the classic path also
turns `Device.h:53-55` from "never a hard failure" into "refuse to start without the feature": a decision about
which machines Swish supports, not a tidy-up.

## Pattern in play

**Migration behind a capability flag, with RAII scopes.** The new path grows beside the old one, one pass at a
time, selected by `RendererServices::dynamicRendering`; the old path goes only when nothing uses it.
`RenderingScope` is the same RAII idea as `vkx::RenderScope` and `GpuImage`: begin in the constructor, end in
the destructor, so an early return cannot leave a pass open. `Rendering.h` already separates pure builders
(tested without a GPU) from the two calls that touch Vulkan; keep that split. See
[docs/DESIGN_PATTERNS.md](../../docs/DESIGN_PATTERNS.md).

**How this meets the typed C++ plan.** Chapter 17 in
[the tutorial index](../../docs/tutorials/typed-cpp/00-index.md) is the "`RenderScope` rollout"; write
`RenderingScope` so it can treat the two scopes alike. Chapter 16 (RAII handles) has fewer handles to wrap once
render passes and framebuffers are gone. Chapter 20 (swapchain FSM) gets a shorter recreate step. Chapter 23
edits the same `PipelineConfig`; keep its field names. None is written yet (M3 in [tasks/todo.md](../../tasks/todo.md)).

## Pitfalls

- Calling `vkCmdBeginRendering` when the feature is off. That is undefined behaviour, not a warning.
- Using a classic pipeline inside dynamic rendering, or the reverse. Shared pipelines move together. (VK-27: the classic TAA pass is not a model to copy.)
- Formats in `dynamicColorFormats` that do not match the views, or a count unlike `PipelineConfig::colorAttachmentCount`.
- Splitting one target's work over two scopes: a tile GPU must store and reload between them. Keep the bloom pyramid's three draws in one.
- Composite: the classic pass ends in `PRESENT_SRC_KHR`. Dynamic: you transition the swapchain image, which has no `Img` name yet.
- `RenderingInfo` points into itself (`Rendering.h:32-33`): it must outlive the scope. No barriers or copies inside a scope.
- ImGui has its own backend: check the vendored `imgui_impl_vulkan.h` before planning `DebugUI.cpp:261`; do not edit vendored headers.
- Judging by one machine. MoltenVK turns each scope into a Metal render pass; NVIDIA does not. Measure on both.

> [!question] Interview nugget: Anthropic
> "`RenderingInfo` holds a pointer into its own array. What happens when you copy or move it, and how do you stop that?" Self-pointers are a classic follow-up; you can answer it only if you read `Rendering.h` yourself.

## Resources

- **Fundamentals (read before any summary):** [dynamic rendering proposal](https://docs.vulkan.org/features/latest/features/proposals/VK_KHR_dynamic_rendering.html), [vkCmdBeginRendering](https://docs.vulkan.org/refpages/latest/refpages/source/vkCmdBeginRendering.html), [Vulkan spec: render pass](https://docs.vulkan.org/spec/latest/chapters/renderpass.html), [A trip through the graphics pipeline (Giesen)](https://fgiesen.wordpress.com/2011/07/09/a-trip-through-the-graphics-pipeline-2011-index/)

- Vulkan specification, "Render Pass" chapter (dynamic render pass instances) and "Feature Requirements": <https://docs.vulkan.org/spec/latest/index.html>
- Vulkan Guide, the `VK_KHR_dynamic_rendering` page (reach it from the index): <https://docs.vulkan.org/guide/latest/index.html>, source at <https://github.com/KhronosGroup/Vulkan-Guide>
- Khronos Synchronization Examples (what replaces subpass dependencies): <https://github.com/KhronosGroup/Vulkan-Docs/wiki/Synchronization-Examples>
- MoltenVK: the header of [Rendering.h](../../src/utils/vulkan/Rendering.h) records `dynamicRendering = true` on the local SDK (M3 Max, 2026-09-29), says each begin becomes a Metal render pass, and says to avoid local-read, suspend/resume and multiview. It names the MoltenVK Runtime User Guide (link marked "verify")
- Audit entries VK-08, VK-23, VK-27: [docs/audit/vulkan-and-gpu/README.md](../../docs/audit/vulkan-and-gpu/README.md)
- [src/renderer/README.md](../../src/renderer/README.md), "Vulkan 1.3 path"; [docs/RECIPES.md](../../docs/RECIPES.md), add-a-render-pass step 6
- Before: [26 automatic barriers](../26-deep-automatic-barriers/README.md), [18 depth and layout fixes](../18-frame-depth-and-layouts/README.md), [25 render-target ownership](../25-deep-render-target-ownership/README.md)

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)

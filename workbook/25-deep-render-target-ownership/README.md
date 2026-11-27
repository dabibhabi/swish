# 25. Render-target ownership

> **Kind:** 🏗 deep redo · **Effort:** 3-5 days (estimate) · **Needs:** 09 (images shared across frames),
> 12 (one descriptor allocator) · **Audit ids:** VK-01, VK-05, VK-10, VK-14
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `src/renderer/PostProcessManager/PostProcessManager.cpp` at lines 26-30 and 78-82 and find the size rules written twice
> - [ ] **Measure:** test counts, four screenshots (rain 0 and 1.0, day and night), a validation log with two resizes, and the getter count
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** stage 0 and stage 1 first: one table that owns the bloom images; then one family per commit
> - [ ] **Done-check:** every named image is created and destroyed in exactly one place, and the four screenshots match
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

A render target is a picture the GPU draws into before the final picture reaches the screen. Swish has about
thirty of them. Today one large class, `PostProcessManager`, creates almost all of them, and also keeps the tools
every other pass needs to draw into them. It is like a shared kitchen where one person owns every pot, pan and
knife, and each cook must ask that person for each item by name. This task gives each pot one clear owner and
writes the list of pots on one sheet of paper: name, size, material, how many copies.

## Why it matters

To add or resize one image today you edit four places in `PostProcessManager` (member, create, destroy, getter),
then the registry switch, then every pass that uses it. The size rules are scattered (`/ 4`, `/ 2` written three
times), which is how the zero-pixel resize crash (VK-05) got in. Images that never change size are rebuilt on
every resize (VK-10). Tasks 26 and 27 both need one place that knows every image, so this task comes first.

## What exists today

| File | What is there now |
|---|---|
| [PostProcessManager.h:119-209](../../src/renderer/PostProcessManager/PostProcessManager.h) | About 60 getters: render passes, framebuffers, pipelines, layouts, sets, images |
| [PostProcessManager.h:262-394](../../src/renderer/PostProcessManager/PostProcessManager.h) | The members: every `GpuImage`, view, framebuffer, render pass, pipeline and descriptor set |
| [PostProcessManager.cpp:26-30, 78-82](../../src/renderer/PostProcessManager/PostProcessManager.cpp) | The size rules, written twice (`init` and `recreate`) |
| [PostProcessManager.cpp:96-172](../../src/renderer/PostProcessManager/PostProcessManager.cpp) | `image()`, `view()` switches and `register_images()` |
| [PostProcessManager_Images.cpp:14-112](../../src/renderer/PostProcessManager/PostProcessManager_Images.cpp) | `createImages()`: every image, by hand, one call each |
| [PostProcessManager_Images.cpp:147-204](../../src/renderer/PostProcessManager/PostProcessManager_Images.cpp) | `createFramebuffers()` for every pass |
| [PostProcessManager_Images.cpp:235-292](../../src/renderer/PostProcessManager/PostProcessManager_Images.cpp) | `primeAOTexture()`: clears AO to white and SSR to black once |
| [PostProcessManager_Pipelines.cpp:38-58](../../src/renderer/PostProcessManager/PostProcessManager_Pipelines.cpp) | The seven fullscreen pipelines |
| [ImageRegistry.h:20-37](../../src/renderer/Passes/ImageRegistry.h) | `enum class Img`, 15 names. Line 6: "Not a render graph: no lifetimes, no automatic barriers" |
| [BloomPasses.cpp:27-35, 65-73](../../src/renderer/Passes/BloomPasses.cpp) | Bloom passes fetch everything from `PostProcessManager` getters |
| [FullscreenPass.h:10-12, 51-52](../../src/renderer/Passes/FullscreenPass.h) | `init` and `cleanup` are empty; the comment names this task as "the next step" |
| [BloomPyramidPass.cpp:221-235](../../src/renderer/Passes/BloomPyramidPass.cpp) | A pass that already owns its images, views, framebuffers and render passes |
| [TaaPass.h:108](../../src/renderer/TaaPass/TaaPass.h), [WindshieldRainPass.h:116-124](../../src/renderer/WindshieldRainPass/WindshieldRainPass.h) | Private images: TAA history, refraction snapshot, wet map |
| [GpuResource.h:67-109, 141-158](../../src/renderer/GpuResource/GpuResource.h) | `GpuImage` (RAII over VMA) and `gpu::deviceLocalImage` |
| [Renderer.cpp:74, 240-243](../../src/renderer/Renderer/Renderer.cpp) | Where images are registered at start-up and after a resize |
| [src/renderer/README.md "What is not migrated yet"](../../src/renderer/README.md) | The project's own statement of this debt |

## Measure first

1. `make test` and `make test-debug`. Write down the test counts.
2. Screenshots with `scripts/arch/snap.sh` at rain 0 and rain 1.0, day (`SWISH_TOD=2`) and night (`SWISH_TOD=5`).
   There is no rain environment variable in `src` today, so set rain the way your task 01 baseline did.
3. A validation log from the task 02 build: start, drive ten seconds, resize the window twice, quit. Count the lines.
4. Count getters: `grep -c "get_" src/renderer/PostProcessManager/PostProcessManager.h`. Write the number down.
5. Prediction to write: "After the bloom stage the header loses N getters and the four screenshots do not change."

## Your task

Do it in stages. The game must run and look the same after every stage. One commit per stage.

1. **Stage 0, clear the dead weight.** Delete what VK-14 lists as unused (`m_hdrRenderPass`, `m_hdrFramebuffers`,
   getters with no caller). Check each with grep before deleting. Rollback: revert the commit.
2. **Stage 1, the table.** Add a small `RenderTargets` owner (use `make new-class NAME=RenderTargets DIR=renderer`)
   driven by one declarative table: name, format, size rule, per-frame or shared, usage. Put only the three bloom
   images in it. `PostProcessManager` stops creating those three and reads their views from `RenderTargets`.
3. **Stage 2, the pass owns its tools.** Move the bloom framebuffers, descriptor sets and pipelines out of
   `PostProcessManager` into the bloom passes (`init`, `onResize`, `cleanup`). Delete the bloom getters.
4. **Stage 3, repeat per family.** AO, then SSR and god-rays, then the luminance pyramid, then G-buffer, HDR and
   depth, then the shadow atlas. One family per commit.
5. **Stage 4, private images.** Decide and write down the rule for TAA history, windshield images, the bloom
   pyramid, DoF and velocity: stay private to the pass, but created through the same description struct.
6. **Stage 5, shrink.** What is left in `PostProcessManager`? Rename it or delete it. Update
   `src/renderer/README.md` and `docs/render-pipeline.md`.

**Rollback plan.** Each stage is one commit that builds and passes its checks alone. If a stage fails its
done-check and you cannot explain why in thirty minutes, `git revert` that one commit and re-plan. Never start a
stage with the previous one unverified.

## Done when

- [ ] One table lists every image that has an `Img` name, and `grep -n "/ 4\|/ 2" src/renderer/PostProcessManager` finds no size rule
- [ ] Each image is created in exactly one place and destroyed in exactly one place
- [ ] `PostProcessManager.h` has no getter for a bloom, AO, SSR or god-rays object (or the class is gone)
- [ ] A unit test covers the size rule, including a 1x1 window (no zero extent, VK-05)
- [ ] The shadow atlas and luminance image are not recreated on resize (VK-10)
- [ ] Rain 0 and rain 1.0 screenshots, day and night, look the same as before
- [ ] Resize twice, quit: no new validation lines, no VMA leak report
- [ ] `tests/golden/release_spv.sha256` still matches. No shader changes here. If it does not match, find out why;
      do not regenerate it (see [tests/golden/README.md](../../tests/golden/README.md))

## Think about it first

1. An image has a creator, a writer and several readers. Which of those should be its owner, and why?
2. The bloom passes are three list entries but share one render pass and one blur pipeline. Who owns a shared tool?
3. On resize, images must be rebuilt before the framebuffers and descriptor sets that point at them. Where is that
   order written today? Where will it be written after your change?
4. Which images do not depend on the window size at all? What should happen to them on resize?
5. `GpuImage` frees itself. A `VkImageView` does not. What goes wrong if the image dies first?

> [!question] Interview nugget: MongoDB, Cockroach Labs
> "An image has one creator, one writer and five readers. Who owns it, and what guarantees the teardown order?" You can defend an ownership rule only if you chose it and lived with it.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - Size rules: `PostProcessManager.cpp:26-30` and `:78-82`.
> - Creation: `PostProcessManager_Images.cpp:19-24` (`makeColorImage`), `:56-58` (bloom), `:114-141` (destroy).
> - Framebuffers: `PostProcessManager_Images.cpp:178-180`. Sets: `PostProcessManager_Descriptors.cpp:88-90, 113-115`.
> - Pipelines: `PostProcessManager_Pipelines.cpp:39-42`.
> - Registration: `PostProcessManager.cpp:164-172`, called from `Renderer.cpp:74` and `:241`.
> - A pass that already owns everything: `BloomPyramidPass.cpp`, `init` and `onResize` near lines 40-60 and 155-215.
> - The lifecycle hooks a pass gets: `IRenderPass.h:126-130, 147`.

> [!hint]- Hint 2: the approach
>
> Split the work into two moves and never do both in one commit.
>
> Move A is about images only. A description struct holds what `makeColorImage` takes today, plus a size rule as an
> enum instead of arithmetic. A constant table of descriptions replaces the hand-written calls. One loop builds,
> one loop destroys, one loop publishes into the `ImageRegistry`. The Renderer owns this object and builds it
> before `PostProcessManager`, because the manager still makes framebuffers and sets from those views.
>
> Move B is about everything that points at an image: framebuffer, descriptor set, pipeline, render pass. Those
> belong to the pass that draws. `FullscreenPass` has empty `init` and `cleanup` today; the bloom passes override
> them and `onResize`, read views from `ctx.images`, and fill `FullscreenDraw` from their own members.
>
> Order inside a resize: wait idle, destroy pass objects, rebuild images, publish, then `resize_all`. That is the
> order `Renderer.cpp:240-243` already runs; you are only changing who does each step.
>
> Fixed-size images get their own rule so a resize skips them.

> [!hint]- Hint 3: a snippet for the hard part
>
> The size rule as a pure function. Pure means no Vulkan, so it is unit-testable and it is the one place the
> "never zero" clamp lives.
>
> ```cpp
> enum class SizeRule : uint8_t { Render, RenderHalf, RenderQuarter, Fixed };
>
> constexpr VkExtent2D resolve_extent(SizeRule rule, VkExtent2D render, VkExtent2D fixed = {}) {
>     const auto div = [](uint32_t v, uint32_t d) { return v / d > 0 ? v / d : 1u; };  // VK-05: never 0
>     switch (rule) {
>         case SizeRule::Render:        return render;
>         case SizeRule::RenderHalf:    return {div(render.width, 2), div(render.height, 2)};
>         case SizeRule::RenderQuarter: return {div(render.width, 4), div(render.height, 4)};
>         case SizeRule::Fixed:         return fixed;
>     }
>     return render;
> }
> static_assert(resolve_extent(SizeRule::RenderQuarter, {3, 3}).width == 1);
> ```

> [!question] Interview nugget: Bloomberg
> "Write the move constructor for a wrapper that owns a `VkImageView`. What happens on an accidental copy, and how do you forbid it at compile time?" Typing `= delete` yourself, after a double free, is what makes it automatic.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> Written from reading the code, never built or run. It may contain mistakes. It covers stage 1 in full and the
> shape of stage 2.
>
> ```cpp
> // src/renderer/RenderTargets/RenderTargets.h
> #pragma once
> #include "renderer/GpuResource/GpuResource.h"
> #include "renderer/Passes/ImageRegistry.h"
> #include "renderer/RendererConfig.h"
>
> #include <vulkan/vulkan.h>
>
> #include <array>
>
> namespace swish {
>
> enum class SizeRule : uint8_t { Render, RenderHalf, RenderQuarter, Fixed };
> enum class Lifetime : uint8_t { PerFrame, Shared };  // after task 09, check which names are still Shared
>
> // One row = one named image. Plain data: a struct, per the owner rule.
> struct TargetDesc {
>     Img               id;
>     VkFormat          format;
>     SizeRule          size;
>     Lifetime          life;
>     VkImageUsageFlags usage;
>     VkExtent2D        fixed{};  // only read for SizeRule::Fixed
> };
>
> inline constexpr VkImageUsageFlags kColorSampled = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
> inline constexpr VkFormat          kHdrFormat    = VK_FORMAT_R16G16B16A16_SFLOAT;
>
> // Stage 1: bloom only. Later stages add one row per image and delete the matching lines in createImages().
> inline constexpr std::array kTargets{
>     TargetDesc{Img::BloomExtract, kHdrFormat, SizeRule::RenderQuarter, Lifetime::Shared, kColorSampled},
>     TargetDesc{Img::BloomBlurH, kHdrFormat, SizeRule::RenderQuarter, Lifetime::Shared, kColorSampled},
>     TargetDesc{Img::BloomBlurV, kHdrFormat, SizeRule::RenderQuarter, Lifetime::Shared, kColorSampled},
> };
>
> constexpr VkExtent2D resolve_extent(SizeRule rule, VkExtent2D render, VkExtent2D fixed = {});  // Hint 3
>
> class RenderTargets {
> public:
>     // Create (or recreate) every table row. `resized` true skips Fixed rows that already exist (VK-10).
>     void build(VkDevice device, VmaAllocator allocator, VkExtent2D render, bool resized = false);
>     void publish(ImageRegistry& reg) const;  // call after every build
>     void destroy();                          // views first, then images
>     VkExtent2D extent(Img id) const { return m_extents[static_cast<std::size_t>(id)]; }
>
> private:
>     struct Slot {
>         GpuImage    image;
>         VkImageView view = VK_NULL_HANDLE;
>     };
>     VkDevice                                                      m_device = VK_NULL_HANDLE;
>     std::array<std::array<Slot, MAX_FRAMES_IN_FLIGHT>, kImgCount> m_slots{};
>     std::array<VkExtent2D, kImgCount>                             m_extents{};
> };
>
> }  // namespace swish
> ```
>
> ```cpp
> // src/renderer/RenderTargets/RenderTargets.cpp (core loops)
> #include "RenderTargets.h"
> #include "utils/vulkan/ImageView.h"
>
> namespace swish {
>
> void RenderTargets::build(VkDevice device, VmaAllocator allocator, VkExtent2D render, bool resized) {
>     m_device = device;
>     for (const TargetDesc& d : kTargets) {
>         const auto i = static_cast<std::size_t>(d.id);
>         if (resized && d.size == SizeRule::Fixed && m_slots[i][0].image) continue;  // size cannot have changed
>         const VkExtent2D e = resolve_extent(d.size, render, d.fixed);
>         const uint32_t   n = d.life == Lifetime::PerFrame ? MAX_FRAMES_IN_FLIGHT : 1u;
>         for (uint32_t f = 0; f < n; ++f) {
>             Slot& s = m_slots[i][f];
>             if (s.view != VK_NULL_HANDLE) vkDestroyImageView(m_device, s.view, nullptr);  // view before image
>             s.image = gpu::deviceLocalImage(allocator, e.width, e.height, d.format, VK_IMAGE_TILING_OPTIMAL, d.usage);
>             s.view  = vkx::make_image_view2d(device, s.image.handle(), d.format);
>         }
>         m_extents[i] = e;
>     }
> }
>
> void RenderTargets::publish(ImageRegistry& reg) const {
>     for (const TargetDesc& d : kTargets) {
>         const auto& row = m_slots[static_cast<std::size_t>(d.id)];
>         if (d.life == Lifetime::Shared) {
>             reg.set_shared(d.id, row[0].image.handle(), row[0].view);
>         } else {
>             for (uint32_t f = 0; f < MAX_FRAMES_IN_FLIGHT; ++f) reg.set(d.id, f, row[f].image.handle(), row[f].view);
>         }
>     }
> }
>
> }  // namespace swish
> ```
>
> Stage 2, the shape of a pass that owns its tools (the horizontal blur):
>
> ```cpp
> // in BloomPasses.cpp; members: m_renderPass, m_framebuffer, m_pipeline, m_layout, m_set, m_extent
> void init(const PassInitCtx& c) override {
>     // render pass via vkx::make_color_pass, layout via pipeline::create_layout + vkx::push_range<PostProcessParams>,
>     // pipeline as PostProcessManager_Pipelines.cpp:13-24 builds it, set from the task 12 allocator.
>     onResize(c);
> }
> void onResize(const PassInitCtx& c) override {
>     // destroy the old framebuffer, make a new one on c.images.view(Img::BloomBlurH, 0),
>     // rewrite m_set to sample c.images.view(Img::BloomExtract, 0).
> }
> ```
>
> Reasons for each choice:
>
> - **A table, not a class per image.** The fields are the same for every image. Data beats code when only the
>   values differ. It is also the list tasks 26 and 27 will read.
> - **`RenderTargets` owns named images; passes own framebuffers, sets and pipelines.** A named image has several
>   readers, so no single pass is its natural owner. A framebuffer has exactly one user.
> - **Size rule as an enum.** The clamp for tiny windows is written once and tested without a GPU.
> - **`publish` separate from `build`.** The registry stays a lookup table. Ownership and naming stay two ideas.
> - **The depth format is not in the table yet.** It is chosen at run time by `resource::findDepthFormat`
>   (`PostProcessManager_Images.cpp:16`). When you add `Img::HdrDepth`, use `VK_FORMAT_UNDEFINED` in the row to
>   mean "ask the device" and pass the depth aspect to `make_image_view2d`. Check that helper's signature in
>   `utils/vulkan/ImageView.h`.
> - **Two blur passes each build the same pipeline.** The pipeline cache makes the second one cheap. It costs a few
>   lines and keeps each pass self-contained. Merging them into one pass would change `PassList.def` and its test.
>
> Unsure points: whether `std::array` deduces cleanly from the brace list of `TargetDesc` on AppleClang (give the
> size explicitly if not), and where `PostProcessManager` should get the bloom views during stage 1 (a
> `const RenderTargets&` argument to `init` and `recreate` is the smallest change).

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| A. Central `RenderTargets` table for named images; passes own framebuffers, sets, pipelines | One list of images; clear split; feeds tasks 26 and 27 | One more class; two owners to explain | Images are read by several passes, as here |
| B. Every image owned by the pass that writes it, registered by the pass (as `VelocityPass` does) | No central class; most local | G-buffer and HDR have many writers; init order between passes starts to matter | Small renderers where each image has one writer |
| C. Keep `PostProcessManager`, only replace `createImages` with a table | Smallest diff, one day | The getters and the pass coupling stay | You are short of time and only need the table for task 26 |
| D. A full frame graph that allocates and frees images per frame | Memory reuse between passes | Large; hides lifetimes; not needed at this size | Many optional passes fighting for memory |

The Solution uses A. Named images go to the table because they are shared. Private images (TAA history, wet
map) stay in their pass as in B, built from the same `TargetDesc`. C is the fallback if stage 2 goes badly: you
still keep stage 1.

## Pattern in play

**Single owner, with RAII and a registry.** Every resource has exactly one place that creates and destroys it;
`GpuImage` makes the destroy automatic; the `ImageRegistry` hands out names without owning anything. Swish already
does this for the pipeline cache (owned by `Device`, published through `RendererServices`) and for passes
(`PassRegistry` built from `PassList.def`). The table is the same "one source of truth" idea as
`src/debug/Tunables.def`. See [docs/DESIGN_PATTERNS.md](../../docs/DESIGN_PATTERNS.md) sections 3.4 and 4.

**How this meets the typed C++ plan.** Chapter 24 (PostProcessManager breakup) and chapter 16 (RAII handles) in
[the tutorial index](../../docs/tutorials/typed-cpp/00-index.md) target the same code and are not written yet
(see M3 in [tasks/todo.md](../../tasks/todo.md)). This page is the hand-built version of chapter 24. If you do
this first, chapter 16 then wraps the views and framebuffers you moved; keep the names `RenderTargets` and
`TargetDesc` so the chapter can refer to them. Chapter 20 (swapchain FSM) will later decide *when* `build` runs.

## Pitfalls

- Destroying a `GpuImage` while a view or framebuffer still points at it. Views first, always.
- Doing move A and move B in one commit. When the picture breaks you will not know which move did it.
- Forgetting `primeAOTexture` (`PostProcessManager_Images.cpp:235`). AO and SSR are read by the composite even
  when their passes do not run. Whoever owns those images must still prime them after every rebuild.
- God-rays reuses the bloom render pass and SSR reuses the lighting render pass (`PostProcessManager.h:171, 180`).
  Do not delete a render pass until its last borrower has its own.
- Per-frame versus shared is a correctness property, not a style choice (VK-01). Copy what task 09 decided.
- Usage flags are easy to lose. HDR needs transfer source and destination (`PostProcessManager_Images.cpp:38-39`).
- `make_image_view2d` for depth needs the depth aspect (`PostProcessManager_Images.cpp:29`).

> [!question] Interview nugget: NVIDIA
> "You free an image on resize while a frame in flight still samples it. What happens, and how do you delay the free safely?" The validation message you read yourself teaches this better than any summary.

## Resources

- **Fundamentals (read before any summary):** [RAII](https://en.cppreference.com/w/cpp/language/raii), [the rule of three/five/zero](https://en.cppreference.com/w/cpp/language/rule_of_three), [Vulkan spec: resources](https://docs.vulkan.org/spec/latest/chapters/resources.html), [VMA docs](https://gpuopen-librariesandsdks.github.io/VulkanMemoryAllocator/html/)

- Vulkan specification, chapters "Resource Creation" and "Framebuffers": <https://docs.vulkan.org/spec/latest/index.html>
- Vulkan Memory Allocator documentation: <https://gpuopen-librariesandsdks.github.io/VulkanMemoryAllocator/html/>
- Audit entries VK-01, VK-05, VK-10, VK-14: [docs/audit/vulkan-and-gpu/README.md](../../docs/audit/vulkan-and-gpu/README.md)
- [src/renderer/README.md](../../src/renderer/README.md), "Pass registry" and "What is not migrated yet"
- [docs/RECIPES.md](../../docs/RECIPES.md), add-a-render-pass (steps 3 and 4)
- [docs/render-pipeline.md](../../docs/render-pipeline.md) for what each image holds
- [docs/vma-memory.md](../../docs/vma-memory.md) for `GpuImage` and the allocator lifetime
- Next: [26 automatic barriers](../26-deep-automatic-barriers/README.md)

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)

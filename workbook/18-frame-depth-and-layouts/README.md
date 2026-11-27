# 18. Depth and layout fixes

> **Kind:** 🧱 frame correctness · **Effort:** 1-2 days (estimate) · **Needs:** 02 (validation build) ·
> **Audit ids:** VK-23, VK-24, VK-25, VK-26, VK-27, VK-28
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `ForwardPass.h` at line 32 and read the depth attachment's `.store` value
> - [ ] **Measure:** sync-validation logs at rain 0, rain 1.0, classic path, no dynamic geometry, three resizes
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** fix VK-23 to VK-28 one at a time, with a validation run after each
> - [ ] **Done-check:** none of the predicted VUIDs or depth/TAA `SYNC-HAZARD` lines remain in any log
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

Six small mistakes, all of the kind "it works on my GPU". Most are about the **depth image**: a hidden picture
that stores, for every pixel, how far away the nearest surface is. Many passes read it after the scene is drawn.

When a pass uses an image it must fill in two switches. The **load op** answers "do I start from what is
already there?" (load it, clear it, or do not care). The **store op** answers "do I keep what is there when I
finish?" (store it, or do not care). Think of a shared whiteboard in a meeting room. "Do not care" on the way
out means "the cleaner may wipe it". If the next meeting needs your notes, that is a bug, even on days when the
cleaner happens not to come.

The rest: an image read before anyone wrote it, a number that becomes "not a number" for good, two vague notes.

## Why it matters

All six findings were checked against the code on 2026-11-26. **All six are still open.**

- **VK-23.** Three passes read the scene depth and say "do not care" on the way out. Desktop GPUs keep it.
  Tile-based GPUs (Apple silicon, through MoltenVK) may discard it, and every later depth reader gets garbage.
- **VK-24.** One infinite or NaN pixel in the brightness meter makes auto-exposure NaN for ever: a black screen.
- **VK-25.** Depth is sampled with a blending (linear) sampler. The format need not support that, and blending
  two depths across an edge invents a surface that is not there.
- **VK-26.** With no car geometry the velocity pass is skipped, its image is never written, and TAA samples it.
- **VK-27.** The TAA history starts as uninitialised memory, and the classic path does not wait for the previous
  frame's read.
- **VK-28.** One barrier omits "this will be depth-tested", and a depth barrier ignores the stencil aspect.

## What exists today

| Id | File | What is there now |
|---|---|---|
| VK-23 | [`ForwardPass.h:30-34`](../../src/renderer/Passes/ForwardPass.h) | Depth: `LOAD`, `.store = DONT_CARE` (line 32), read-only layout. Shared by rain, spray and glass |
| VK-23 | [`VelocityPass.cpp:176-180`](../../src/renderer/VelocityPass/VelocityPass.cpp) | The same, line 178 |
| VK-23 | [`WindshieldRainPass.cpp:415-419`](../../src/renderer/WindshieldRainPass/WindshieldRainPass.cpp) | The same, line 417 |
| VK-23 | [`test_vulkan_RenderPass.cpp:65-76`](../../tests/utils/test_vulkan_RenderPass.cpp) | A builder test that copies this depth description, `DONT_CARE` included (line 76 checks it) |
| VK-24 | [`HdrFinalizePass.cpp:48-51`](../../src/renderer/Passes/HdrFinalizePass.cpp) | `nits = max(x / preExposure, 1e-3)`, then `m_adaptedNits = max(m + (nits - m) * rate, 1e-3)`. No finite check. Start value 19000 at line 141 |
| VK-25 | [`PostProcessManager.cpp:179`](../../src/renderer/PostProcessManager/PostProcessManager.cpp) | `m_sampler`: linear. Lines 181-190: the shadow sampler is `NEAREST`, with a comment saying linear is "often unsupported on depth formats" |
| VK-25 | [`PostProcessManager_Descriptors.cpp:118-119, 133`](../../src/renderer/PostProcessManager/PostProcessManager_Descriptors.cpp) | The AO sets and every declared input, depth included, are written with `m_sampler` |
| VK-25 | [`TaaPass.cpp:78, 269`](../../src/renderer/TaaPass/TaaPass.cpp), [`DofPass.cpp:58, 223`](../../src/renderer/DofPass/DofPass.cpp) | One linear sampler each, used for colour and for depth |
| VK-25 | [`ResourceManager.cpp:137-141`](../../src/renderer/ResourceManager/ResourceManager.cpp) | `findDepthFormat` asks only for the depth-attachment feature. Fallbacks include two depth+stencil formats |
| VK-26 | [`VelocityPass.cpp:43-51`](../../src/renderer/VelocityPass/VelocityPass.cpp) | `record` returns at line 46 when there is no dynamic geometry |
| VK-26 | [`VelocityPass.cpp:69`](../../src/renderer/VelocityPass/VelocityPass.cpp) | `draw` returns before `vkCmdBeginRenderPass` (line 84) when there are no draws |
| VK-26 | [`TaaPass.cpp:48-49, 271`](../../src/renderer/TaaPass/TaaPass.cpp) | TAA runs whenever it is enabled and binds the velocity view as `SHADER_READ_ONLY` |
| VK-27 | [`TaaPass.cpp:212-216`](../../src/renderer/TaaPass/TaaPass.cpp) | Classic render pass: no `dependencies` |
| VK-27 | [`TaaPass.cpp:306-333`](../../src/renderer/TaaPass/TaaPass.cpp) | `primeHistory`: `UNDEFINED` to `SHADER_READ`, no clear. Comment: "content is garbage, but the neighborhood clamp bounds it" |
| VK-27 | [`TaaPass.cpp:205-207`](../../src/renderer/TaaPass/TaaPass.cpp) | History image usage: colour attachment, sampled, transfer **source**. Not transfer destination |
| VK-27 | [`taa.frag:83-96`](../../shaders/taa.frag) | `clamp(rgb2ycocg(texture(history, ...)), nmin, nmax)`, then the luma-weighted blend. No NaN test |
| VK-28 | [`Barrier.h:129`](../../src/utils/vulkan/Barrier.h) | `DEPTH_L -> DEPTHRO`: destination is fragment shader, shader read only |
| VK-28 | [`Barrier.h:64-74`](../../src/utils/vulkan/Barrier.h) | The `VKX_SAME_BIT` list. No depth-attachment **read** bit yet |
| VK-28 | [`GeometryProducer.cpp:272-274`](../../src/renderer/GeometryProducer/GeometryProducer.cpp) | The depth barrier with `VK_IMAGE_ASPECT_DEPTH_BIT` hard-coded. (The audit gives lines 287-295; the code has moved) |

## Measure first

1. Validation build (task 02), sync validation on. One log per run: a drive at rain 0 and at rain 1.0;
   `SWISH_CLASSIC_VULKAN=1`; a scene with no dynamic geometry (for example the lab world); three resizes.
2. In each log, find the ids the audit predicts: a VUID ending `04553` (VK-25), `09600` (VK-26), `03320`
   (VK-28), and `SYNC-HAZARD` lines that name the depth image (VK-23, VK-28) or a TAA image (VK-27).
3. Screenshots with `scripts/arch/snap.sh` at rain 0 and 1.0, day and midnight (`SWISH_TOD=2` and `5`), and the
   GPU frame time from task 01.
4. VK-24 has no log. Write the failing unit test first and watch it fail.
5. Prediction to write down: which of the six will show **nothing** on the RTX 3060, and why.

## Your task

1. VK-23: keep the scene depth when a read-only pass ends.
2. VK-24: make the exposure meter survive infinite and NaN input, and recover if it is already broken.
3. VK-25: sample scene depth without blending.
4. VK-26: make sure the velocity image is always written and in the right layout when TAA is on.
5. VK-27: initialise the TAA history, add the missing dependency on the classic path, and guard the shader.
6. VK-28: complete the depth barrier's masks and choose the aspect from the format.

## Done when

- [ ] **VK-23:** `grep -rn "STORE_OP_DONT_CARE" src/renderer` shows no line with `.store =` on a depth
      attachment; no `SYNC-HAZARD` names the scene depth after a forward pass. (If you can, one run on the Mac.)
- [ ] **VK-24:** a new test in `test_light_Photometry.cpp` feeds `+inf`, a finite value, then `NaN`; all finite
- [ ] **VK-25:** no VUID ending `04553` in any log; no linear sampler is bound to a depth view
- [ ] **VK-26:** no VUID ending `09600` in the "no dynamic geometry" run
- [ ] **VK-27:** the classic-path log has no hazard on a TAA image; ten resizes show no black or coloured blocks
- [ ] **VK-28:** tests pin the new `DEPTH_L -> DEPTHRO` masks and the aspect helper for all three formats
- [ ] `make test` and `make test-debug` pass; one changelog entry lists all six with the file table
- [ ] rain 0 looks the same as before, day and night; rain 1.0 too. Expect tiny differences on silhouettes in
      SSR, god-rays and AO from VK-25; write down what you see
- [ ] `tests/golden/release_spv.sha256` changes for `taa.frag` only, because of the VK-27 guard. That is an
      intended change: update with `SWISH_UPDATE_GOLDENS=1` and say so in the changelog. Do not regenerate for
      any other reason (see [`tests/golden/README.md`](../../tests/golden/README.md))

## Think about it first

1. A pass only reads depth. Why is "store: do not care" still a kind of write? What may a tile-based GPU skip?
2. `std::max(a, b)` is `(a < b) ? b : a`. What does it return when `a` is NaN? What is `inf + (-inf)`?
3. Two depth texels side by side are 0.02 (car) and 0.0 (sky). What does a linear sampler return half way?
4. An image is created `UNDEFINED`. A render pass with a `finalLayout` moves it. What if the pass is skipped?
5. `clamp(NaN, lo, hi)`: is the result defined? Why does "the clamp bounds it" not hold for garbage memory?

> [!question] Interview nugget: AMD
> "Your pass only reads depth and stores DONT_CARE. What may a tile-based GPU skip, and why does your desktop never show it?" You cannot argue a bug your hardware hides unless you traced the load and store ops yourself.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> #### VK-23
>
> The three `.store` lines in the table. `AttachmentDesc` defaults: [`RenderPass.h:43-49`](../../src/utils/vulkan/RenderPass.h).
>
> #### VK-24
>
> `HdrFinalizePass.cpp:36-64`; a home for a pure function: [`Photometry.h`](../../src/utils/light/Photometry.h).
>
> #### VK-25
>
> The shadow sampler at `PostProcessManager.cpp:188` is the model. `SamplerDesc`: [`Samplers.h:33-40`](../../src/utils/vulkan/Samplers.h).
> Binding sites: `PostProcessManager_Descriptors.cpp:119, 133`, `TaaPass.cpp:269`, `DofPass.cpp:223`.
>
> #### VK-26
>
> `VelocityPass.cpp:43-51` and `66-84`.
>
> #### VK-27
>
> `TaaPass.cpp:205-216` and `306-333`. A clear done right: [`WindshieldRainPass.cpp:557-565`](../../src/renderer/WindshieldRainPass/WindshieldRainPass.cpp).
> Barrier rows for it: `Barrier.h:139-140`. Shader: `taa.frag:68` (`cur`) and `83`.
>
> #### VK-28
>
> `Barrier.h:64-74` and `129`; `GeometryProducer.cpp:267-275`; tests in
> [`test_vulkan_Barrier.cpp`](../../tests/utils/test_vulkan_Barrier.cpp).

> [!hint]- Hint 2: the approach
>
> Do them in this order, one commit-sized step each, validation run after each.
>
> #### VK-23
>
> Change the three store ops to "store". Nothing else. Update the builder test so it mirrors the real passes.
>
> #### VK-24
>
> Move the adaptation step into a pure function (previous value, raw sample, rate). A non-finite sample is
> skipped; a non-finite previous value is replaced by the start value; the result is clamped. Test, then call it.
>
> #### VK-25
>
> One nearest, clamp-to-edge sampler per owner (post-process manager, TAA, DoF). Bind it wherever the view is the
> scene depth. Full-resolution passes sample at pixel centres, so they see the same value as before.
>
> #### VK-26
>
> Always begin and end the velocity render pass when TAA is on; only the draws are conditional. The clear then
> writes zeros ("no motion") and the final layout is right.
>
> #### VK-27
>
> Give the history images transfer-destination usage and clear them in `primeHistory`. Add an external dependency
> to the classic render pass that waits for earlier fragment reads. In the shader, swap a non-finite history
> sample for the current colour before the clamp.
>
> #### VK-28
>
> Widen the row's destination: early fragment tests plus fragment shader, depth-attachment read plus shader read.
> Add the same-bit assertion. Write a pure "aspect for this depth format" helper. Keep task 09's VK-04 rows.

> [!hint]- Hint 3: a snippet for the hard part
>
> #### VK-24
>
> The hardest piece, because the order of the checks matters. The other five need no snippet beyond Hint 2.
>
> ```cpp
> // util::light (Photometry.h). Pure. Needs <algorithm> and <cmath>. isfinite dies under -ffast-math (not set today?).
> inline constexpr float kAdaptStartNits = 19000.0f;  // the value HdrFinalizePass starts from today
> inline constexpr float kAdaptMinNits   = 1.0e-3f;
> inline constexpr float kAdaptMaxNits   = 1.0e6f;
>
> [[nodiscard]] inline float adapt_luminance(float adapted, float rawNits, float rate) {
>     if (!std::isfinite(adapted)) adapted = kAdaptStartNits;  // already latched: recover
>     if (!std::isfinite(rawNits)) return adapted;             // bad sample: skip this frame
>     const float target = std::clamp(rawNits, kAdaptMinNits, kAdaptMaxNits);
>     return std::clamp(adapted + (target - adapted) * rate, kAdaptMinNits, kAdaptMaxNits);
> }
> ```

> [!question] Interview nugget: IMC, D. E. Shaw
> "Your exponential smoother latched on NaN. What do `std::max(NaN, x)` and `std::max(x, NaN)` return, and where must the finite check go?" The order of those checks is easy to read and hard to rebuild unless your own failing test showed it.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> Not compiled, not run. Line numbers are from 2026-11-26.
>
> #### VK-23
>
> At `ForwardPass.h:32`, `VelocityPass.cpp:178`, `WindshieldRainPass.cpp:417`:
>
> ```cpp
> .store   = VK_ATTACHMENT_STORE_OP_STORE,  // read-only pass, but later passes still read this depth
> ```
>
> `STORE` is valid everywhere. `STORE_OP_NONE` is more exact but needs a version or extension check (see the
> audit). Change lines 67 and 76 of `test_vulkan_RenderPass.cpp` to match.
>
> #### VK-24
>
> Hint 3 is the function. In `HdrFinalizePass.cpp`, lines 48-51 become:
>
> ```cpp
> const float pre  = std::max(m_slotPreExposure[u.frameIndex], 1.0e-6f);
> const float raw  = glm::dot(avg, Vec3(0.2126f, 0.7152f, 0.0722f)) / pre;
> const float rate = glm::clamp(1.0f - std::exp(-u.dt * std::max(u.tune.aeSpeed, 0.0f)), 0.0f, 1.0f);
> m_adaptedNits    = ul::adapt_luminance(m_adaptedNits, raw, rate);
> ```
>
> and line 141 becomes `float m_adaptedNits = ul::kAdaptStartNits;` (one source for the number). Test:
>
> ```cpp
> TEST_CASE("adapt_luminance never latches on inf or NaN", "[light]") {
>     float a = ul::adapt_luminance(200.0f, std::numeric_limits<float>::infinity(), 0.1f);
>     CHECK(std::isfinite(a));
>     CHECK(std::isfinite(a = ul::adapt_luminance(a, 200.0f, 0.1f)));  // the frame that used to give NaN
>     CHECK(std::isfinite(ul::adapt_luminance(a, std::nanf(""), 0.1f)));
>     CHECK(std::isfinite(ul::adapt_luminance(std::nanf(""), 200.0f, 0.1f)));
> }
> ```
>
> #### VK-25
>
> ```cpp
> // PostProcessManager::createSampler (add the member; destroy it where m_sampler is destroyed)
> m_depthSampler = vkx::make_sampler(m_device, {.filter = VK_FILTER_NEAREST});  // depth must not be blended
> // PostProcessManager_Descriptors.cpp:133, inside writeDeclared
> const VkSampler samp = (in.img == Img::HdrDepth) ? m_depthSampler : m_sampler;
> infos[n]             = {samp, view(in.img, frame), in.layout};
> ```
>
> `writeSingleLayout` (line 119, the AO depth sets) needs the same sampler; I did not read its body. In
> `TaaPass.cpp:269` and `DofPass.cpp:223` use a second, nearest sampler created and destroyed next to `m_sampler`.
> AO is half resolution, so its centre tap was an average of four depth texels. It becomes one: correct, and a
> small visible change wherever AO runs.
>
> #### VK-26
>
> ```cpp
> void VelocityPass::record(const FrameCtx& c) {
>     if (!c.tune.taaEnabled || !c.camera) return;  // TaaPass::record returns on the same test
>     const SceneGeometry& car = c.res.geometry->dynamic();
>     // ... unchanged call to draw(...) ...
> }
> // in draw(): delete the early return at line 69, keep begin/end unconditional, and wrap only the
> // bind + draw loop:
> if (!draws.empty() && carVBO != VK_NULL_HANDLE) { /* bind pipeline, buffers, draw loop */ }
> vkCmdEndRenderPass(cmd);
> ```
>
> Check that `get_vertex_buffer()` returns `VK_NULL_HANDLE`, and does not assert, when there is no geometry.
>
> #### VK-27
>
> ```cpp
> // createImages, line 207: add VK_IMAGE_USAGE_TRANSFER_DST_BIT, or vkCmdClearColorImage is invalid.
> // createRenderPass (classic path): wait for earlier fragment reads and colour writes of this image
> const std::array<VkSubpassDependency, 1> deps = {vkx::subpass_dependency(
>     VK_SUBPASS_EXTERNAL, 0, VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT | VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
>     VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT, VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
>     VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT)};
> d.dependencies = deps;
> // primeHistory, per image (with task 11 this is one vkx::submit_immediate lambda)
> const VkClearColorValue       zero{};
> const VkImageSubresourceRange range{VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1};
> vkx::image_barrier_auto(cmd, m_sync2, img, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_UNDEFINED,
>                         VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL);
> vkCmdClearColorImage(cmd, img, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &zero, 1, &range);
> vkx::image_barrier_auto(cmd, m_sync2, img, VK_IMAGE_ASPECT_COLOR_BIT, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
>                         VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL);
> ```
>
> ```glsl
> // taa.frag, replacing line 83
> vec3 rawHist = texture(history, prevUV).rgb;
> if (any(isnan(rawHist)) || any(isinf(rawHist))) rawHist = cur;  // never feed a bad texel back into history
> vec3 histYC = clamp(rgb2ycocg(rawHist), nmin, nmax);
> ```
>
> The audit's fix omits the usage flag. The image is also a copy source later in its frame (`TaaPass.cpp:152-165`);
> if validation still reports a hazard, add `TRANSFER` to the source stages. Fix the comment at lines 307-308.
>
> #### VK-28
>
> ```cpp
> // Barrier.h, with the other VKX_SAME_BIT lines
> VKX_SAME_BIT(VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_READ_BIT, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT);
> // row at line 129: the next users depth-TEST it (early tests) as well as sample it
> {DEPTH_L, DEPTHRO,
>  masks(LATE, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, EARLY | FRAG,
>        VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT | VK_ACCESS_2_SHADER_READ_BIT)},
> // a pure helper (Barrier.h or ImageView.h), unit-tested for the three candidate formats
> constexpr VkImageAspectFlags depth_aspect(VkFormat f) {
>     const bool stencil = f == VK_FORMAT_D32_SFLOAT_S8_UINT || f == VK_FORMAT_D24_UNORM_S8_UINT;
>     return VK_IMAGE_ASPECT_DEPTH_BIT | (stencil ? VK_IMAGE_ASPECT_STENCIL_BIT : 0u);
> }
> ```
>
> `GeometryProducer.cpp:274` then passes `vkx::depth_aspect(format)`. I did not find where `GeometryProducer` can
> read the format; `VelocityPass.cpp:58` caches `resource::findDepthFormat(...)`. Sampling views stay depth-only.

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| A. The six smallest fixes, one at a time, validation after each (the Solution) | Each is a few lines; each has its own proof; low risk | Six separate edits to track; the `taa.frag` golden changes | Now |
| B. VK-23 with `STORE_OP_NONE` | States the truth ("not written"); may save a tile store on Apple GPUs | Needs a version or extension check and a fallback | After A, if the Mac frame time shows the store costs something |
| C. VK-25 by `texelFetch` in the shaders, no sampler change | Cannot be filtered by mistake again | Touches six shaders and all their goldens; UV maths becomes integer maths | If you are rewriting those shaders anyway |
| D. VK-28 by offering only `D32_SFLOAT` in `findDepthFormat` | One line; the aspect problem cannot occur | Start-up fails on a GPU without that format; the spec does not make it mandatory | A machine-specific build, not the repo |
| E. Wait for task 25 (render-target ownership) | Layouts and store ops would be declared once | Weeks away; the black-screen latch stays | Not for VK-24, which is independent of everything |

The Solution uses A. The fixes are independent, so a mistake in one cannot hide behind another, and VK-23 and
VK-24 are the two that a player can actually see. A unblocks task 19 (windshield), which reads the same depth.

## Pattern in play

**Make illegal states unrepresentable, or at least loud.** Each fix moves a rule out of "everyone remembers"
and into one place: the store op in the shared `make_forward_hdr_pass`, the masks in the `Barrier.h` table
(single source of truth, pinned by `test_vulkan_Barrier.cpp`), the exposure maths in a pure function with a
test. The method is **measure, then change**: one message, one fix, one re-run. Swish does the same with
`PassList.def`, `Tunables.def` and the push-constant size assertions ([`docs/DESIGN_PATTERNS.md`](../../docs/DESIGN_PATTERNS.md), section 5).

## Pitfalls

- Expecting to see VK-23 on the RTX 3060. You will not. The proof there is the validation log and the spec.
- Fixing VK-24 with `std::max(1e-3f, x)` argument order tricks. It hides one case and leaves `inf - inf`.
- Binding the nearest sampler to colour inputs as well. DoF and TAA need linear for colour.
- Clearing the TAA history without the transfer-destination usage flag. Validation rejects the clear.

> [!question] Interview nugget: NVIDIA
> "An image is created UNDEFINED and only a render pass moves it to a readable layout. What happens the frame that pass is skipped?" Answering means knowing your frame graph's skip paths, which you learn only by walking them.

## Resources

- **Fundamentals (read before any summary):** [Vulkan spec: render pass](https://docs.vulkan.org/spec/latest/chapters/renderpass.html), [VkAttachmentStoreOp](https://docs.vulkan.org/refpages/latest/refpages/source/VkAttachmentStoreOp.html), [std::isfinite](https://en.cppreference.com/w/cpp/numeric/math/isfinite), [std::max](https://en.cppreference.com/w/cpp/algorithm/max)

- Audit: [VK-23](../../docs/audit/vulkan-and-gpu/README.md#23-read-only-depth-passes-use-store_op_dont_care-on-shared-scene-depth),
  and VK-24 to VK-28 after it in [`docs/audit/vulkan-and-gpu/README.md`](../../docs/audit/vulkan-and-gpu/README.md).
  Search for the id if an anchor does not jump.
- Vulkan specification, "Render Pass" (load and store operations): <https://docs.vulkan.org/spec/latest/chapters/renderpass.html>
- Vulkan specification, "Synchronization and Cache Control": <https://docs.vulkan.org/spec/latest/chapters/synchronization.html>
- Khronos synchronisation examples: <https://github.com/KhronosGroup/Vulkan-Docs/wiki/Synchronization-Examples>
- In the repo: [`src/utils/vulkan/README.md`](../../src/utils/vulkan/README.md) (barrier table),
  [`src/renderer/Passes/PassList.def`](../../src/renderer/Passes/PassList.def), task [02](../02-validation-build/README.md).

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)

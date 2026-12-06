---
name: vulkan-gpu
description: Vulkan 1.3 / MoltenVK rendering work on macOS — adding or debugging render passes, pipelines, descriptor sets, GLSL shaders, image-layout barriers, VMA allocations, push constants, the G-buffer/deferred chain, CSM shadows, reverse-Z depth, SSAA extents, and swapchain recreation. Use whenever the task touches the renderer, a shader, a GPU pass, a pipeline or descriptor layout, a barrier/synchronization bug, black or corrupted output, validation-layer errors, or MoltenVK-specific behaviour.
---

# Vulkan / GPU work in Swish

Vulkan 1.3 through **MoltenVK on macOS**, VMA for allocation, classic `VkRenderPass` +
`VkFramebuffer` (not dynamic rendering), deferred pipeline.

## 1. Platform reality — read before planning anything

- **No ray tracing.** `VK_KHR_ray_tracing_pipeline` and `VK_KHR_acceleration_structure` do not exist
  on MoltenVK. RT reflections, RT AO, SVGF-style RT denoisers are off the table permanently.
  Reflections are **IBL + SSR only**. Don't plan work that depends on them.
- **No comparison samplers.** There is no `sampler2DShadow` / compare path. The CSM atlas is a plain
  depth texture sampled with `sampler2D` and **manual PCF**. Any new shadow/depth compare must be
  hand-written the same way.
- Instance is `VK_API_VERSION_1_3` with the portability-enumeration extension; the device opts into
  `VK_KHR_portability_subset` when present. Check the portability subset before assuming a feature.

## 2. Hard MoltenVK gotchas (each one has already cost a debugging session)

**Push-constant blocks must be a multiple of 16 bytes.** A non-multiple size silently mis-maps —
an 80→84 byte change rendered all geometry black. `PushConstantData` is padded to exactly 96 B
(`Mat4 model` 64 + `Vec4 color` 16 + `Vec4 material` 16) precisely for this; `material.x` is a full
`Vec4` rather than a bare float only to keep the total 16-aligned. Passes that don't need `material`
push the 80-byte model+color prefix via `kPushConstantModelColorSize` — also 16-aligned. **Both the
vertex and fragment stage must declare the same block size.**

**Match formats across blits.** The luminance/auto-exposure blit chain deliberately uses the HDR
format end to end so no conversion happens. Mismatched blit formats break on MoltenVK.

**Declare UBO tails compatibly.** `CameraUBO` appends everything past `sunColor` at the *end* so
vertex shaders that declare only the prefix (`basic.vert`, `rain.vert`, `glass.vert`,
`windshield_rain.vert`) stay layout-compatible; only `lighting.frag` declares and reads the CSM tail.
Insert new fields **at the end**, never in the middle, and keep std140 alignment (`Mat4`/`Vec4`).

## 3. Descriptor set indices — memorize these

`lighting.frag` (the deep one):

| Set | Contents |
|---|---|
| 0 | camera UBO + lights UBO |
| 1 | G-buffer (albedo / normal / material / depth) |
| 2 | shadow map (CSM atlas) |
| 3 | IBL (irradiance cube, prefiltered cube, BRDF LUT) |
| 4 | scene-params / debug live-tunables UBO |

IBL took set 3 when it landed (2026-07-03) and scene-params moved 3 → 4. Older docs may say
otherwise; the table above is current.

`ScenePipeline` (G-buffer) uses **set 0 = camera, set 1 = material**. `SceneGeometry::record_draws`
binds set 1 per draw call; set 0 is bound once by `ScenePipeline::bind`.

## 4. Frame graph — the order in `Renderer::recordCommandBuffer`

1. **Shadow** — one depth-only pass over the whole CSM atlas, `NUM_CASCADES` = 3 drawn into
   horizontal sub-rects, geometry submitted once per cascade.
2. **G-buffer** — 3 colour MRT + depth.
3. `transitionGBufferForLighting` — the three colour targets → `SHADER_READ_ONLY_OPTIMAL`, depth →
   `DEPTH_STENCIL_READ_ONLY_OPTIMAL`.
4. **Deferred lighting** → HDR.
5. **SSAO** *(debug-gated)*, then **SSR**, **god-rays**, **DoF** *(debug-gated)* — all of these run
   here **because the scene depth is still readable** and the forward passes haven't reclaimed it as
   a depth attachment. That is the whole reason for the ordering; moving a depth-reading pass later
   breaks it.
6. **Spray compute** — `record_compute` **must be outside any render pass**.
7. Forward passes on HDR: rain → spray billboards → glass (BLEND) → wetness update + scene snapshot →
   windshield rain.
8. **TAA** *(debug-gated)*, auto-exposure luminance pyramid *(debug-gated)* or a plain HDR barrier.
9. Bloom extract → blur H → blur V, each followed by a `COLOR_ATTACHMENT → SHADER_READ_ONLY` barrier.
10. **Composite** (AgX tonemap, SSAA downsample to swap extent) → swapchain.
11. Debug UI overlay *(debug-gated)*, its own LOAD pass over the swapchain image.

Use the `ScopedRenderPass` RAII helper for new passes; use
`ResourceManager::insertImageBarrier(cmd, image, oldLayout, newLayout, aspect)` for mid-frame
transitions. A new pass that reads an image someone else wrote needs its barrier **and** must leave
the image in the layout the next consumer expects — the chain is hand-maintained, not tracked.

## 5. Reverse-Z — and the one place it doesn't apply

The **scene** depth buffer is reverse-Z: clear `0.0` (far = sky), near = 1.0, `GREATER` compare.
The **shadow** atlas is *not*: clear `1.0`, `LESS` compare, standard [0,1] clip-Z. Mixing these up
produces either a fully-shadowed or fully-lit scene. When writing depth-comparison shader code,
check which buffer you're sampling.

Frustum planes are extracted Gribb–Hartmann from a column-major `view*proj`. Reverse-Z only swaps
which physical distance maps to 0 vs 1; the clip-space inequalities (−w ≤ x,y ≤ w, 0 ≤ z ≤ w) are
unchanged, so the standard extraction is correct as written. Planes are normalized so `w` is a
world-space distance and a bounding-sphere test compares directly against the radius.

## 6. Attachment formats

| Target | Format |
|---|---|
| G-buffer albedo | `R8G8B8A8_UNORM` |
| G-buffer normal | `R16G16B16A16_SFLOAT` |
| G-buffer material | `R8G8B8A8_UNORM` |
| Scene depth | `D32_SFLOAT` |
| HDR / lighting / bloom | `R16G16B16A16_SFLOAT` |
| AO | `R8_UNORM` |
| CSM atlas | `D32_SFLOAT` |

Material channel packing (written in `gbuffer.frag`, read in `lighting.frag`) — respect these when
adding a term: `.b` = wettable mask (1 = rain-exposed world, 0 = dry — the whole car),
`.a` = road tag (1 = asphalt, drives screen-space puddles in `lighting.frag`/`ssr.frag`).

## 7. SSAA: two extents, don't confuse them

The entire offscreen chain runs at `get_render_extent()` (swap × render scale); **only the composite
pass outputs at `get_swap_extent()`**, which is where the supersample resolve happens. Bloom has its
own `get_bloom_extent()`. A new pass must pick the right one — using the swap extent for an
offscreen pass silently under-samples, and the framebuffer/attachment sizes must agree exactly or
`vkCreateFramebuffer` fails validation.

TAA is currently **debug-gated**; SSAA is the release default.

## 8. Memory & resources: VMA + RAII only

Use the move-only wrappers in [`GpuResource.h`](src/renderer/GpuResource/GpuResource.h) —
`GpuBuffer`, `GpuImage`, and the factories `gpu::deviceLocalBuffer`, `gpu::hostVisibleBuffer`
(persistently mapped — read `.mapped()`), `gpu::deviceLocalImage`. Never pair a raw
`vkDestroyBuffer` with `vkFreeMemory`; the old raw path was removed deliberately.

A wrapper stores the allocator it came from, so **it must be destroyed or reset before `Device`
destroys the allocator**. Order your members accordingly. Wrap every fallible Vulkan call in
`VK_CHECK(...)` (throws with file:line and a decoded `VkResult`).

`RendererServices` (device, physicalDevice, commandPool, graphicsQueue, swapchainExtent, allocator)
is the standard ctor argument for anything that needs GPU access — pass it rather than reaching into
`Renderer`. See [`docs/vma-memory.md`](docs/vma-memory.md).

## 9. Draw submission

`SceneGeometry::record_draws` binds VBO/IBO once, then per draw: bind set 1 (material), push 96 B,
`vkCmdDrawIndexed(..., instanceCount = 1, ...)`. No material sorting, no instancing.

Two behaviours worth knowing before you optimize:

- **Camera-relative rebase in double.** Each draw's model translation gets `+ originOffset − cameraPos`
  computed in `dmat4`, then stored to float. This is why fine geometry doesn't swim at millions of
  WU, and it's how one canonical chunk mesh is instanced at many world offsets (the endless road).
  `basic.vert` therefore renders with the eye at the origin.
- **Culling.** `boundsRadius < 0` means "never cull" (dynamic/loaded models). Distance culling
  everywhere; frustum culling only in the G-buffer pass — the shadow pass deliberately skips it,
  because an off-screen caster can still cast into view.

## 10. Shaders

GLSL in [`shaders/`](shaders/), compiled to `.spv` by CMake via `glslc` (found through
`$VULKAN_SDK/bin`). **The app loads `.spv` at startup — kill the running app before rebuilding**, or
you'll be looking at the previous shader.

## 11. Debug-UI gating (a build-correctness rule, not a style rule)

All live-tuning/debug code is `#ifdef SWISH_DEBUG_UI`. The **release build (`SWISH_DEBUG_UI=OFF`)
output must stay byte-identical** unless the change is intentional and verified. The idiom for a
pass that reads tunables:

```cpp
#ifdef SWISH_DEBUG_UI
    const DebugParams& dcull = m_debugParams;   // live values
#else
    const DebugParams  dcull{};                 // defaults == the shipped look
#endif
```

Defaults in `DebugParams` are the single source of truth for shipped behaviour. Identity defaults
(identity correction, no override table, fixed exposure) must reproduce prior behaviour exactly.
Note some release-path shader terms are written but read with a zero coefficient (e.g. the road tag
with puddle coverage 0) — that is intentional and byte-identical; don't "clean it up".

## 12. Debugging workflow

1. **Validation layers first** — they run in the debug build. A layout/format/size mismatch usually
   names itself.
2. **Suspect structure before constants.** For a wrong-looking image, look for a term that is
   computed but never used, or a normal that's constant where it should vary, before retuning.
   This exact class of bug produced the rain "ring outlines" (see [`tasks/lessons.md`](tasks/lessons.md)).
3. **Look at the output.** Definition of done for anything visible = run it and view it. Temp-force
   a default to an extreme → build → **window-only** screenshot (`screencapture -R <window bounds>`,
   never the full display) → judge → **revert the temp force**. Test rain at both 0 and 1.0.
4. Metal-level capture notes are in [`metal_debugging.md`](metal_debugging.md).
5. `make test` (56/56) must stay green, and `make format` is **not** always safe — it can reorder
   includes and break the debug build; rebuild both configs after running it.

## 13. Docs map for renderer work

- [`docs/architecture.md`](docs/architecture.md) — 5-layer stack, startup, `RendererServices`, swapchain recreation
- [`docs/render-pipeline.md`](docs/render-pipeline.md) — base deferred passes, per-pass I/O, shader math
- [`docs/realism-features.md`](docs/realism-features.md) — SSAO, CSM, split-sum IBL, SSR, SSAA, auto-exposure, AgX, god-rays, puddles, GPU spray, DoF, TAA + motion blur (all **shipped**)
- [`docs/vma-memory.md`](docs/vma-memory.md) · [`docs/data-types.md`](docs/data-types.md) — allocation conventions, std140 layouts
- [`docs/debug-ui.md`](docs/debug-ui.md) · [`docs/diagrams/`](docs/diagrams/)

Append a dated `CHANGELOG.md` entry for every non-trivial renderer change: one-line summary,
collapsed technical details, file-change table, LaTeX for shader math, mermaid for pass ordering.

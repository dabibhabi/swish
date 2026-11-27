# 20. A pipeline builder

> **Kind:** 🧩 patterns · **Effort:** 1-2 days (estimate) · **Needs:** none (easier after 03 and 12) · **Audit ids:** none
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `RainSystem.cpp` at line 405 and count the lines that build the rain pipeline
> - [ ] **Measure:** the two `grep` counts, the shader hashes, and the rain 0 / rain 1.0 cockpit screenshots
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** the shape you chose in writing, so the rain pipeline reads in about ten lines
> - [ ] **Done-check:** a deliberately wrong pipeline fails at compile time or throws at init with a clear message
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

A Vulkan pipeline is a long order form: which shaders, how to blend, whether to test depth, which way triangles
face. Most forms in Swish are the same except for three or four boxes. A **builder** is a pre-filled form: you
only tick the boxes that differ. It is like ordering "the usual, but no onions" instead of reading the whole menu
to the waiter every time.

Swish already has a pre-filled form: the `PipelineConfig` struct. So this task is partly a judgement call. You
will decide whether a fluent builder is better than what exists, or whether a few named presets are enough.

## Why it matters

Rain, splashes, spray and (later) lit spray, glow cones and side-glass drops all need the same "additive forward"
pipeline: no culling, depth test on, depth write off, additive blend. Today each site retypes those four lines
with a comment. Two fields can also contradict each other silently (`additiveBlending` overrides
`enableBlending`; `noVertexInput` ignores the binding vectors). Tasks 21, 23 and 29 add more pipelines, so the
form should be hard to fill in wrongly before they start.

## What exists today

| File | What is there now |
|---|---|
| [src/renderer/Pipeline/Pipeline.h](../../src/renderer/Pipeline/Pipeline.h) lines 12-41 | `PipelineConfig`: an aggregate with defaults. Comment says "Most pipelines override only 2-3 fields" |
| [src/renderer/Pipeline/Pipeline.h](../../src/renderer/Pipeline/Pipeline.h) lines 48-62 | free functions `pipeline::create_graphics`, `create_layout`, `create_compute` |
| [src/renderer/Pipeline/Pipeline.cpp](../../src/renderer/Pipeline/Pipeline.cpp) lines 12-161 | `create_graphics`: loads SPIR-V, fills every create-info, picks a blend mode from two bools (lines 102-121) |
| [src/renderer/RainSystem/RainSystem.cpp](../../src/renderer/RainSystem/RainSystem.cpp) lines 405-447 | rain pipeline: 24 lines of hand-filled vertex bindings and attributes, then 9 config lines |
| [src/renderer/RainSystem/RainSystem.cpp](../../src/renderer/RainSystem/RainSystem.cpp) lines 450-466 | splash pipeline (debug only): the same four "additive forward" lines |
| [src/renderer/SpraySystem/SpraySystem.cpp](../../src/renderer/SpraySystem/SpraySystem.cpp) lines 347-351, 419-435 | compute pipeline (3 lines) and the spray draw pipeline: again the same four lines |
| [src/renderer/GlassPass/GlassPass.cpp](../../src/renderer/GlassPass/GlassPass.cpp) lines 144-168 | alpha-blended forward pipeline with the scene `Vertex` layout |
| [src/renderer/PostProcessManager/PostProcessManager_Pipelines.cpp](../../src/renderer/PostProcessManager/PostProcessManager_Pipelines.cpp) lines 13-24 | `makeFullscreenPipeline`: already a local preset for fullscreen passes |
| [src/utils/vulkan/PushConstants.h](../../src/utils/vulkan/PushConstants.h) lines 37-43 | `vkx::push_range<T>`: the model for a compile-time check (16-byte rule) |
| [src/utils/vulkan/README.md](../../src/utils/vulkan/README.md) "Follow-ups not created yet" | lists `Pipelines.h` as a planned header that does not exist |
| [docs/DESIGN_PATTERNS.md](../../docs/DESIGN_PATTERNS.md) section 3.1 | the project's verdict: config aggregate plus factory "is the right C++20 shape; keep it" |

## Measure first

1. Count: run `grep -rn "PipelineConfig cfg" src | wc -l` and `grep -rn "additiveBlending = true" src | wc -l`.
   Write both numbers down.
2. Record `sha256sum` of every file in `build/shaders/*.spv` (or run the golden test `make test` and note it is
   green). This task must not change one shader byte.
3. Take `scripts/arch/snap.sh before-r0.png` at rain 0 and `before-r1.png` at rain 1.0, cockpit camera.
4. Prediction to write down: "After the change, lines at the rain call site drop from N to about ten, and the
   screenshots are pixel-identical."

## Your task

1. Decide, in writing, between three shapes: a fluent `PipelineBuilder`, named presets that return a
   `PipelineConfig`, or leaving it alone. Fill in your own row in the trade-off table below before reading it.
2. Build the shape you chose so that the rain pipeline reads in about ten lines, including its vertex layout.
3. Make at least two mistakes impossible to compile or impossible to express: for example "additive and alpha
   blending at once", "vertex bindings given but `noVertexInput` set", "no layout", "depth write on in a
   read-only depth pass".
4. Convert rain, splash and spray draw. Leave every other call site as it is. Old and new styles must coexist.
5. Add a small unit test under `tests/utils/` for the pure part (the part that needs no `VkDevice`).

## Done when

- [ ] `RainSystem::createPipeline` is about ten lines and reads top to bottom without comments explaining the flags
- [ ] The three converted sites share one definition of "additive forward"
- [ ] A deliberately wrong pipeline (write one, then delete it) fails at compile time or throws at init with a clear message
- [ ] `make test` is green, including the new test; `tests/golden/release_spv.sha256` is unchanged (no shader edit)
- [ ] `make check` and `make format-check` pass; first-party warnings stay at 0
- [ ] Rain 0 and rain 1.0 screenshots match the "before" pair
- [ ] A validation build (task 02) prints nothing new at startup

## Think about it first

1. `PipelineConfig cfg{}; cfg.x = ...;` is already "defaults plus overrides". What exactly would a fluent chain
   add that designated initialisers do not?
2. Which wrong combinations can the type system catch, and which can only be caught at run time? Where does
   `push_range<T>` draw that line?
3. A builder method returns `*this`. What happens to compile-time checks when every step has the same type?
4. The vertex layout is 24 of rain's 33 lines. Is that a pipeline problem or a vertex-struct problem?
5. If dynamic rendering (task 27) removes `VkRenderPass`, which part of your design changes?

> [!question] Interview nugget: Anthropic
> "Designated initialisers already give defaults plus overrides. What would a fluent builder add, and what would it cost?" An AI will happily write the builder; only your own written trade-off lets you say why you did not.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - `PipelineConfig` in `src/renderer/Pipeline/Pipeline.h` lines 12-41 and how `create_graphics` reads it
>   (`Pipeline.cpp` lines 40-50 for vertex input, 102-121 for blending).
> - The three call sites to convert: `RainSystem.cpp` 405-447 and 450-466, `SpraySystem.cpp` 419-435.
> - A preset that already exists: `PostProcessManager::makeFullscreenPipeline`.
> - How the scene vertex describes itself: `Vertex::getBindingDescription()` used in `GlassPass.cpp` line 153.
> - The compile-time check to imitate: `vkx::push_range<T>` in `src/utils/vulkan/PushConstants.h`.
> - The "aggregate plus factory" style the project prefers: `vkx::ColorPassDesc` in `src/utils/vulkan/RenderPass.h`.

> [!hint]- Hint 2: the approach
>
> Separate the two problems. The blend, cull and depth flags are a **preset** problem: one function that returns a
> ready `PipelineConfig` for "additive forward". The vertex layout is a **description** problem: let each vertex
> struct say what it looks like once, next to the struct, the way `Vertex` already does.
>
> Then replace the two blend bools with one enum inside the config. That removes a contradictory state without any
> builder. Keep the two old bools working until every site is converted, or convert all sites in one commit.
>
> Only after that, ask whether a fluent wrapper still earns its place. If the call site is already ten lines, the
> honest answer is to stop. Order of work: enum, presets, vertex helpers, convert rain, look, convert splash and
> spray, test.

> [!hint]- Hint 3: a snippet for the hard part
>
> The hard part is describing a vertex layout without typing binding numbers, locations and offsets by hand. A
> small constexpr helper turns member pointers into attributes:
>
> ```cpp
> // One attribute from a member pointer. Format is passed in: C++ cannot map Vec2 -> VkFormat without a trait.
> template <class V, class M>
> VkVertexInputAttributeDescription attr(uint32_t binding, uint32_t location, VkFormat fmt, M V::* member) {
>     // offsetof on a member pointer: measure it on a null-free dummy (V must be standard-layout).
>     static_assert(std::is_standard_layout_v<V>, "vertex struct must be standard-layout");
>     alignas(V) static constexpr unsigned char storage[sizeof(V)]{};
>     const V*   v   = reinterpret_cast<const V*>(storage);
>     const auto off = static_cast<uint32_t>(reinterpret_cast<const unsigned char*>(&(v->*member)) - storage);
>     return {location, binding, fmt, off};
> }
>
> template <class V>
> VkVertexInputBindingDescription binding(uint32_t index, VkVertexInputRate rate) {
>     return {index, static_cast<uint32_t>(sizeof(V)), rate};
> }
> ```
>
> If the `reinterpret_cast` worries you (it should make you think), keep `offsetof(RainQuadVertex, localPos)` at
> the call site instead and pass the offset as a number. That is less clever and just as short.

> [!question] Interview nugget: Hudson River Trading
> "Your offset helper measures a member pointer on dummy storage. Is that defined behaviour, and what does `offsetof` guarantee instead?" This is the one-layer-down question; you answer it only if you read the rule, not a summary.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> This solution improves the existing config and adds presets. It does **not** add a fluent builder class. The
> reason is in the trade-off table. Not compiled; names of existing members were read from the files listed above.
>
> **1. One blend enum in `Pipeline.h`** (replaces two bools that could disagree):
>
> ```cpp
> namespace swish {
>
> enum class Blend : uint8_t { Opaque, Alpha, Additive };  // closed set: a contradictory pair cannot be written
>
> struct PipelineConfig {
>     // ... existing fields ...
>     Blend blend = Blend::Opaque;  // replaces enableBlending + additiveBlending
> };
>
> }  // namespace swish
> ```
>
> In `Pipeline.cpp` the `if (config.additiveBlending) ... else if (config.enableBlending)` ladder becomes a
> `switch (config.blend)` with no `default:`, so a fourth mode is a `-Wswitch` warning (an error under
> `SWISH_WERROR`). Convert every call site in the same commit: `additiveBlending = true` becomes
> `blend = Blend::Additive`, `enableBlending = true` becomes `blend = Blend::Alpha`. Reason: the bug class is
> removed by the type, with no new abstraction.
>
> **2. Presets in a new header `src/renderer/Pipeline/PipelinePresets.h`:**
>
> ```cpp
> #pragma once
> #include "renderer/Pipeline/Pipeline.h"
> #include "utils/io/AppPaths.h"
>
> #include <string_view>
>
> namespace swish::pipeline {
>
> // Shader pair by stem: "rain" -> rain.vert.spv + rain.frag.spv. One place that knows the naming rule.
> inline void set_shaders(PipelineConfig& c, std::string_view stem) {
>     c.vertShaderPath = util::paths::shader_dir() + std::string(stem) + ".vert.spv";
>     c.fragShaderPath = util::paths::shader_dir() + std::string(stem) + ".frag.spv";
> }
>
> // Forward pass over the lit HDR image with read-only scene depth (ForwardPass.h): rain, splashes, spray.
> // Depth test on so the car occludes particles; depth write off because the attachment is read-only.
> [[nodiscard]] inline PipelineConfig forward_additive(std::string_view stem, VkPipelineLayout layout) {
>     PipelineConfig c{};
>     set_shaders(c, stem);
>     c.cullMode         = VK_CULL_MODE_NONE;  // camera-facing quads have no back
>     c.enableDepthTest  = true;
>     c.enableDepthWrite = false;
>     c.blend            = Blend::Additive;
>     c.pipelineLayout   = layout;
>     return c;
> }
>
> // Same, alpha-blended (glass, windshield drops).
> [[nodiscard]] inline PipelineConfig forward_alpha(std::string_view stem, VkPipelineLayout layout) {
>     PipelineConfig c = forward_additive(stem, layout);
>     c.blend          = Blend::Alpha;
>     return c;
> }
>
> // Quad built from gl_VertexIndex: no vertex buffers at all.
> [[nodiscard]] inline PipelineConfig procedural_quad(PipelineConfig c) {
>     c.noVertexInput = true;
>     return c;
> }
>
> }  // namespace swish::pipeline
> ```
>
> **3. One run-time guard at the top of `create_graphics`** for what types cannot catch:
>
> ```cpp
> if (config.pipelineLayout == VK_NULL_HANDLE) throw std::runtime_error("pipeline: no layout (" + config.fragShaderPath + ")");
> if (config.noVertexInput && !config.vertexBindings.empty())
>     throw std::runtime_error("pipeline: noVertexInput set but bindings given (" + config.vertShaderPath + ")");
> ```
>
> Reason: a throw at init with the shader name beats a validation message nobody reads in `make run`.
>
> **4. The rain call site** (vertex layout via `offsetof`, kept explicit):
>
> ```cpp
> void RainSystem::createPipeline(VkDevice device, VkPipelineCache cache, VkDescriptorSetLayout cameraSetLayout) {
>     m_pipeLayout = pipeline::create_layout(device, {cameraSetLayout, m_rainLayout});  // set 0 camera, set 1 rain UBO
>
>     PipelineConfig cfg   = pipeline::forward_additive("rain", m_pipeLayout);
>     cfg.vertexBindings   = {{0, sizeof(RainQuadVertex), VK_VERTEX_INPUT_RATE_VERTEX},
>                             {1, sizeof(RainInstance), VK_VERTEX_INPUT_RATE_INSTANCE}};
>     cfg.vertexAttributes = {{0, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(RainQuadVertex, localPos)},
>                             {1, 0, VK_FORMAT_R32G32_SFLOAT, offsetof(RainQuadVertex, uv)},
>                             {2, 1, VK_FORMAT_R32G32B32A32_SFLOAT, offsetof(RainInstance, seed)}};
>     m_pipeline = pipeline::create_graphics(device, cache, cfg, m_renderPass, m_extent);
> }
> ```
>
> Aggregate order for `VkVertexInputAttributeDescription` is `{location, binding, format, offset}`. Check it in
> the Vulkan header before trusting this; getting it backwards compiles and draws garbage.
>
> Spray becomes `procedural_quad(forward_additive("spray", m_drawPipeLayout))` and one `create_graphics` line.
>
> **5. Test** `tests/utils/test_pipeline_presets.cpp`: `forward_additive("x", layout)` has `Blend::Additive`,
> depth write off, both shader paths ending in `x.vert.spv` / `x.frag.spv`. No device needed. Check how other
> tests under `tests/utils/` are registered in `tests/CMakeLists.txt`; `Pipeline.h` includes Vulkan headers only.

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| Leave `PipelineConfig` as is | zero risk, zero work | four repeated lines per additive site; two bools can contradict | if no new pipelines were coming (they are: tasks 23, 29) |
| Presets + a `Blend` enum (Solution) | smallest change; removes a real contradictory state; matches `ColorPassDesc` and DESIGN_PATTERNS 3.1; old sites keep working | does not stop "forgot the layout" at compile time | default choice in C++20 with designated initialisers |
| Fluent `PipelineBuilder().shaders("rain").additive().build(dev)` | reads like a sentence; can hide `create_layout` too | a second way to do the same thing; every method has the same return type, so no ordering checks; more code to keep in step with `PipelineConfig` | when construction needs several steps with state between them (it does not here) |
| Type-state builder (each step returns a new type) | "no layout" and "blend set twice" become compile errors | template noise, poor error messages, hard to store in a variable | a public library API; too much for 20 internal call sites |
| Free function per pipeline kind (`make_additive_forward_pipeline(...)`) | one line at the call site | hides the vertex layout or takes six arguments; a new variant means a new function | when exactly one variant exists, as with `makeFullscreenPipeline` |

The Solution uses presets plus the enum. The existing config approach is already good; the honest version of
this task is "remove the one contradictory state and add the missing presets". Build the fluent builder as an
exercise if you want to feel the difference, on a branch, and compare line counts before keeping it.

## Pattern in play

**Builder**, in its C++20 form: an aggregate with defaults, designated initialisers, and a factory function that
consumes it. Swish uses it for render passes (`vkx::ColorPassDesc` + `make_color_pass`), samplers
(`vkx::SamplerDesc` + `make_sampler`), descriptor pools (`vkx::PoolSizes`) and meshes (`MeshBuilder`, a real
stateful builder because emission has many steps). The second idea is **make illegal states unrepresentable**:
one enum instead of two bools, as `push_range<T>` does for the 16-byte rule.

## Pitfalls

- Changing a default in `PipelineConfig` changes every pipeline that relies on it. Add fields, do not flip defaults.
- `PostProcessManager_Pipelines.cpp` builds paths with an extra `"/"`. Do not "tidy" that in this task.
- `depthCompareOp` defaults to `GREATER` (reverse-Z). A preset that sets `LESS` out of habit hides everything.
- Converting all 20 sites in one go makes a failed screenshot impossible to bisect. Three sites, then look.
- A builder that owns a `std::vector` and returns pointers into it must not be moved before `build`. The
  aggregate avoids the problem; `create_graphics` reads the vectors while they are alive.

> [!question] Interview nugget: MongoDB
> "A builder owns a vector and hands out raw pointers into it, then the builder is moved. Which pointers survive, and which break on the next push_back?" Lifetime bugs like this are what you meet only when your own code crashes.

## Resources

- **Fundamentals (read before any summary):** [Refactoring Guru: Builder](https://refactoring.guru/design-patterns/builder), [aggregate initialization](https://en.cppreference.com/w/cpp/language/aggregate_initialization), [scoped enums](https://en.cppreference.com/w/cpp/language/enum), [offsetof](https://en.cppreference.com/w/cpp/types/offsetof)

- Vulkan specification, "Pipelines" chapter: <https://docs.vulkan.org/spec/latest/chapters/pipelines.html>
- Vulkan Guide: <https://docs.vulkan.org/guide/latest/index.html>
- [docs/DESIGN_PATTERNS.md](../../docs/DESIGN_PATTERNS.md) sections 3.1 (Builder) and 3.4 (Prototype: "copying an aggregate already gives clone and tweak")
- [src/utils/vulkan/README.md](../../src/utils/vulkan/README.md): the vkx builder rules and the planned `Pipelines.h`
- [docs/RECIPES.md](../../docs/RECIPES.md): add a render pass
- [docs/tutorials/typed-cpp/00-index.md](../../docs/tutorials/typed-cpp/00-index.md): chapters 01 (static_assert) and 03 (strong types)
- [tests/golden/README.md](../../tests/golden/README.md): why shader hashes must not move here
- Gamma, Helm, Johnson, Vlissides, *Design Patterns*, "Builder" (book; no link)

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)

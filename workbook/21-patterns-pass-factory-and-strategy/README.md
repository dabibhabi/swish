# 21. Pass factory and a strategy

> **Kind:** 🧩 patterns · **Effort:** 1-2 days (estimate) · **Needs:** 20 · **Audit ids:** none
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `PassList.cpp` and find the three places that include `PassList.def`
> - [ ] **Measure:** Rain pass GPU time at rain 0 and 1.0; far-rain screenshots at rain 1.0, day and night
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** a far-rain strategy with two techniques, picked by one tunable
> - [ ] **Done-check:** with the default value, rain 1.0 day and night match the "before" pair
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

Two ideas. A **factory** is a function whose only job is to make a thing, so the caller does not need to know
how. Swish makes every frame pass that way, from one ordered list. A **strategy** is a swappable way of doing
one job behind a fixed socket, like drill bits: the drill (the rain pass) stays the same, and you change the bit
(how distant rain is drawn) without opening the drill.

## Why it matters

The rain pass draws distant rain as a second batch of the same instanced quads. That costs overdraw at heavy
rain, and it is the obvious place to try a cheaper technique: a few large scrolling layers. Today, trying it
means editing `RainSystem::record` and keeping both versions alive with `if`s. A small strategy lets you A/B the
two techniques with a slider and measure them with the table from task 01. You will also learn to say when this
pattern is too much, which is most of the time.

## What exists today

| File | What is there now |
|---|---|
| [src/renderer/Passes/PassList.def](../../src/renderer/Passes/PassList.def) lines 13-34 | the ordered frame list: `PRODUCER(Geometry)`, `PASS(Name, make_name_pass)`, `PASS_DEBUG(...)`. Line 22 is `PASS(Rain, make_rain_pass)` |
| [src/renderer/Passes/PassList.cpp](../../src/renderer/Passes/PassList.cpp) lines 7-18 | first expansion of the list: declares each factory `std::unique_ptr<IRenderPass> Factory();` |
| [src/renderer/Passes/PassList.cpp](../../src/renderer/Passes/PassList.cpp) lines 21-37 | second expansion: `make_pass_registry` calls each factory in list order |
| [src/renderer/Passes/PassList.cpp](../../src/renderer/Passes/PassList.cpp) lines 42-63 | third expansion: `collect_pass_declarations` for the validator |
| [src/renderer/Passes/IRenderPass.h](../../src/renderer/Passes/IRenderPass.h) lines 118-151 | `class IRenderPass`: `name`, `init`, `onResize`, `beginFrame`, `update`, `record`, `declare`, `cleanup` |
| [src/renderer/Passes/PassRegistry.h](../../src/renderer/Passes/PassRegistry.h) line 32 | `add(std::unique_ptr<IRenderPass>)`; line 34 `add_borrowed` for the geometry producer |
| [src/renderer/RainSystem/RainSystem.cpp](../../src/renderer/RainSystem/RainSystem.cpp) line 469 | `make_rain_pass()`: one line, returns `std::make_unique<RainSystem>()` |
| [src/renderer/RainSystem/RainSystem.cpp](../../src/renderer/RainSystem/RainSystem.cpp) lines 37-41, 147-153 | far-layer constants and the far UBO (bigger box, dimmer, time phase) |
| [src/renderer/RainSystem/RainSystem.cpp](../../src/renderer/RainSystem/RainSystem.cpp) lines 186-200 | `record`: far layer drawn first, then near, same pipeline, two descriptor sets |
| [src/renderer/RainSystem/RainSystem.h](../../src/renderer/RainSystem/RainSystem.h) lines 114-125 | `m_rainUBOsFar`, `m_descSetsFar` |
| [src/utils/meta/Tags.h](../../src/utils/meta/Tags.h) | tag dispatch vocabulary (`flag_t`, `real_t`): the compile-time alternative for closed sets |
| [src/debug/Tunables.def](../../src/debug/Tunables.def) lines 1-30 | how to add a live tunable in one line |

## Measure first

1. From task 01's table, copy the Rain pass GPU time at rain 0 and rain 1.0. If task 01 is not done, do it now.
2. `scripts/arch/snap.sh far-before-r1-day.png` and `far-before-r1-night.png` at rain 1.0, plus one at rain 0.
3. Read `PassList.cpp` and write, from memory, what the preprocessor output of `make_pass_registry` looks like
   for the first three lines of the list. Check with `clang++ -E` on the file (include paths from
   `build/compile_commands.json`).
4. Prediction: "Scrolling layers will cost X ms less at rain 1.0 and look worse / the same in these ways: ...".

## Your task

1. Write half a page in "My notes": how does one line in `PassList.def` become an object in the frame? Name the
   three expansions and say why the list order matters.
2. Add a far-rain strategy with two implementations: the current instanced quads, and two or three large
   camera-facing layers with a scrolling streak pattern.
3. Select the implementation with a tunable in `Tunables.def`. Default must reproduce today's picture exactly.
4. `RainSystem::record` must not contain technique-specific draw code for the far layer after this.
5. Write down, with a reason, one place in the renderer where a strategy would be wrong and a plain `if` or a
   tag dispatch is right.

## Done when

- [ ] Your notes explain the X-macro registry without looking at the code
- [ ] A tunable switches far rain between the two techniques while the app runs (`make debug`)
- [ ] With the default value, rain 1.0 day and night screenshots match the "before" pair
- [ ] Rain 0 looks the same as before, and draws nothing extra (check the GPU time)
- [ ] Rain pass GPU time is recorded for both strategies at rain 1.0
- [ ] `make test` green. The pass-order test still passes (you added no pass)
- [ ] If you added a shader, `tests/golden/release_spv.sha256` gains or changes an entry on purpose, with a
      changelog line. Do not regenerate goldens just to get green; see [tests/golden/README.md](../../tests/golden/README.md)

## Think about it first

1. `PassList.def` has no include guard and is included three times. Why is that the point, not a mistake?
2. Why did the project reject self-registering passes (`REGISTER_PASS` static objects)? What does the list give
   that registration order cannot?
3. A strategy is called once per frame here. Would you still use a virtual call if it ran once per raindrop?
4. The two far-rain techniques need different GPU objects (one needs a second pipeline). Who creates and
   destroys them: the pass or the strategy?
5. The set of techniques is two, known at compile time, chosen at run time. Which of virtual interface,
   `std::variant`, enum plus `switch`, and tag dispatch fits those three facts?

> [!question] Interview nugget: Jump Trading, Tower Research
> "This virtual call now runs once per raindrop, not once per frame. What does it cost, when does the predictor hide it, and what stops inlining?" You can reason about dispatch cost only after you have looked at what the compiler emitted for your own interface.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - The factory side: `PassList.def`, the three `#include "renderer/Passes/PassList.def"` sites in `PassList.cpp`,
>   and `make_rain_pass` at `RainSystem.cpp` line 469.
> - The far layer today: `RainSystem.cpp` lines 37-41 (constants), 147-153 (UBO), 195-198 (draw).
> - What a pass may touch in `record`: `FrameCtx` in `IRenderPass.h` lines 104-116.
> - Tunable format: the header comment of `Tunables.def` and the `rain_splash` group at lines 62-77.
> - The project's own guidance on tags versus runtime flags: `docs/DESIGN_PATTERNS.md` section 2.
> - The pipeline preset from task 20 (`forward_additive`).

> [!hint]- Hint 2: the approach
>
> Draw the socket first: what does the pass need from "a far-rain technique"? Three moments: create GPU objects,
> record draws inside the already-open render pass, destroy. That is the whole interface. Keep it private to the
> rain system; nothing else should know it exists.
>
> Move the existing far draw behind that interface unchanged and confirm the picture is identical. Only then write
> the second technique. Hold both, built at init, and pick one per frame from the tunable. Building both avoids
> creating pipelines mid-frame.
>
> Order: interface, move existing code, screenshot (must match), tunable, second technique, measure, write the
> "when not to" note.

> [!hint]- Hint 3: a snippet for the hard part
>
> The hard part is the boundary: what the strategy receives, so that it can draw without reaching back into
> `RainSystem`'s private members.
>
> ```cpp
> // What a far-rain technique may see while recording. Plain data: no pointer back to RainSystem.
> struct FarRainDraw {
>     VkCommandBuffer  cmd;
>     uint32_t         frameIndex;
>     VkPipelineLayout quadLayout;     // the near-rain layout (set 0 camera, set 1 rain UBO)
>     VkDescriptorSet  farSet;         // rain UBO scaled for the far layer
>     uint32_t         instanceCount;  // already scaled by intensity
>     float            intensity;      // [0,1]
>     float            time;           // seconds
> };
>
> class IFarRain {
> public:
>     virtual ~IFarRain() = default;
>     virtual void init(const PassInitCtx& ctx, VkRenderPass forwardPass) = 0;
>     virtual void record(const FarRainDraw& d)                           = 0;  // render pass is already open
>     virtual void cleanup(VkDevice device)                               = 0;
> };
> ```
>
> Passing a struct of exactly what is needed is the test of the design. If the list grows past ten fields, the
> seam is in the wrong place.

> [!question] Interview nugget: Datadog
> "Why not let each pass register itself with a static object? Name the failure mode and how an explicit list avoids it." Static initialisation order is a classic follow-up, and expanding the X-macro by hand is what makes the list's value obvious.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> Not compiled. Member names of `RainSystem` are from the files above; the scrolling-layer shader is a sketch.
>
> **Part 1: the registry as a factory.** `PassList.def` is a table of `(Name, factory)` rows with no meaning of
> its own. Each includer defines `PASS` to mean something, includes the file, and undefines it. `PassList.cpp`
> does this three times: to *declare* every factory, to *call* every factory in order into a `PassRegistry`, and
> to *query* a throwaway instance for its image declarations. A new pass is one `.cpp` with a class and a
> `make_foo_pass()` plus one list line; nothing else is edited. The factory hides the concrete type: the registry
> only ever sees `IRenderPass`. The list hides nothing about order, on purpose, because order is the command
> buffer order.
>
> **Part 2: the strategy.** New private header `src/renderer/RainSystem/FarRain.h` with the interface from Hint 3,
> then two implementations in `FarRain.cpp`:
>
> ```cpp
> #include "FarRain.h"
>
> #include "renderer/Pipeline/PipelinePresets.h"  // task 20
> #include "utils/vulkan/PushConstants.h"
>
> namespace swish {
>
> // A: what RainSystem did before. Same pipeline as near rain, far UBO, same instance buffer (already bound).
> class FarRainQuads final : public IFarRain {
> public:
>     void init(const PassInitCtx&, VkRenderPass) override {}  // borrows the near-rain pipeline: nothing to build
>     void record(const FarRainDraw& d) override {
>         vkCmdBindDescriptorSets(d.cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, d.quadLayout, 1, 1, &d.farSet, 0, nullptr);
>         vkCmdDrawIndexed(d.cmd, 6, d.instanceCount, 0, 0, 0);
>     }
>     void cleanup(VkDevice) override {}
> };
>
> // B: three fullscreen-ish layers; rain_far_layers.frag scrolls a hashed streak pattern per layer.
> class FarRainLayers final : public IFarRain {
> public:
>     struct Push {  // 16 bytes: MoltenVK rule, checked by push_range<T>
>         float intensity, time, layer, pad;
>     };
>     void init(const PassInitCtx& ctx, VkRenderPass forwardPass) override {
>         const VkDevice dev = ctx.services.device;
>         m_layout = pipeline::create_layout(dev, {ctx.cameraSetLayout}, {vkx::push_range<Push>(VK_SHADER_STAGE_FRAGMENT_BIT)});
>         PipelineConfig cfg = pipeline::procedural_quad(pipeline::forward_additive("rain_far_layers", m_layout));
>         cfg.enableDepthTest = true;  // layers sit at fixed view depths; the car and bridges still occlude them
>         m_pipeline = pipeline::create_graphics(dev, ctx.services.pipelineCache, cfg, forwardPass, ctx.renderExtent);
>     }
>     void record(const FarRainDraw& d) override {
>         if (d.intensity <= 0.0f) return;  // rain 0 draws nothing
>         vkCmdBindPipeline(d.cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_pipeline);
>         for (int layer = 0; layer < 3; ++layer) {
>             const Push p{d.intensity, d.time, static_cast<float>(layer), 0.0f};
>             vkCmdPushConstants(d.cmd, m_layout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(p), &p);
>             vkCmdDraw(d.cmd, 3, 1, 0, 0);  // one big triangle; the vertex shader places it at the layer depth
>         }
>     }
>     void cleanup(VkDevice dev) override {
>         vkDestroyPipeline(dev, m_pipeline, nullptr);
>         vkDestroyPipelineLayout(dev, m_layout, nullptr);
>     }
>
> private:
>     VkPipelineLayout m_layout   = VK_NULL_HANDLE;
>     VkPipeline       m_pipeline = VK_NULL_HANDLE;
> };
>
> std::unique_ptr<IFarRain> make_far_rain_quads() { return std::make_unique<FarRainQuads>(); }
> std::unique_ptr<IFarRain> make_far_rain_layers() { return std::make_unique<FarRainLayers>(); }
>
> }  // namespace swish
> ```
>
> Caveat: strategy B binds its own pipeline, so `RainSystem::record` must draw far first (it does) and then bind
> the near pipeline, vertex and instance buffers again before the near draw. Check the bind order in
> `RainSystem.cpp` lines 178-204; today the buffers are bound once before both draws.
>
> **Selection.** One line in `Tunables.def`, next to the other rain rows. The file has only `TUNE_B` and `TUNE_F`
> (do not add a new arity; `SsrPass.cpp` re-includes the file), so with two choices use a bool:
>
> ```cpp
> TUNE_B(rainFarLayers, "rain", "far_layers", false, "Far rain: scrolling layers##rain", NOREL)
> ```
>
> Check the TOML group name the other rain keys use before choosing `"rain"`. In `RainSystem`:
>
> ```cpp
> std::array<std::unique_ptr<IFarRain>, 2> m_far;  // [0] quads (default), [1] layers; both built in init
> // record():
> IFarRain& far = *m_far[ctx.tune.rainFarLayers ? 1 : 0];
> far.record({cmd, frameIndex, m_pipeLayout, m_descSetsFar[frameIndex], drawCount, m_intensity, m_time});
> ```
>
> `FrameCtx::tune` is the default `DebugParams{}` in release, so release always takes index 0 and draws exactly
> what it drew before. Whether to also build strategy B in release is your call: building it costs one pipeline
> and changes nothing on screen; skipping it needs `#ifdef SWISH_DEBUG_UI` around slot 1.
>
> **When this is over-engineering.** Two variants, one call site, no separate GPU state: use `if`. Example: SSR on
> or off in `SsrPass`. Variant known at compile time and each needs different code in several files: tag dispatch
> (`utils/meta/Tags.h`), as the tunables do for bool versus float. A strategy earns its place only when each
> variant owns state (here, a pipeline) and the caller should not grow with each one.

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| Plain `if (tune.rainFarLayers)` in `record` | least code; obvious | `RainSystem` owns both techniques' pipelines and grows with each one | two variants that share all state |
| Enum + `switch` over free functions | no heap, no virtual; `-Wswitch` finds missing cases | per-variant state still lives in the pass | closed set, stateless variants |
| Virtual `IFarRain` (Solution) | each technique owns its GPU objects; pass does not change when a third arrives | an interface for two users; one more file | variants with their own resources, chosen at run time |
| `std::variant<Quads, Layers>` + `std::visit` | value semantics, closed set checked by the compiler | every variant's header visible to the pass; awkward with non-movable Vulkan handles | closed set of small value types (see typed-cpp chapter 10) |
| Tag dispatch (`Tags.h`) | zero run-time cost | choice must be known at compile time; no live A/B | build-time variants such as debug versus release |
| Two separate passes in `PassList.def` | uses the existing factory; visible in the frame list | both need the rain UBO and instance buffer; a pass may not reach into another | techniques that share nothing |

The Solution uses the virtual interface because the second technique brings its own pipeline and layout, and
because a third candidate (a far layer lit from the forward light list of task 06) is likely. If your second
technique turns out to need no state, delete the interface and write the `if`. That is a valid result.

## Pattern in play

**Factory function** and **strategy**. Factories in Swish are always functions, never classes:
`make_*_pass()`, `vkx::make_color_pass`, `gpu::hostVisibleBuffer`, `ModelManager::load_car`
([DESIGN_PATTERNS 3.2](../../docs/DESIGN_PATTERNS.md)). The X-macro list is **single source of truth**, the same
trick as `Tunables.def`. Strategy already appears, unnamed, as `IRenderPass` itself (the registry is the
context, each pass a strategy for "one step of the frame") and as `IPassObserver` in `PassRegistry.h`.

## Pitfalls

- Creating or destroying a pipeline when the slider moves. Build both at init; switching is then a pointer.
- Strategy B leaves a different pipeline bound. The near draw then uses the wrong one unless you rebind.
- Forgetting rain 0: the layered technique must early-out, or the dry look changes.
- A new shader file changes the release `.spv` set. Decide it on purpose and write the changelog entry.
- Passing `RainSystem&` into the strategy "to save typing". That is no longer a strategy; it is a friend.

## Resources

- **Fundamentals (read before any summary):** [Refactoring Guru: Strategy](https://refactoring.guru/design-patterns/strategy), [Refactoring Guru: Factory Method](https://refactoring.guru/design-patterns/factory-method), [virtual functions](https://en.cppreference.com/w/cpp/language/virtual), [std::variant](https://en.cppreference.com/w/cpp/utility/variant)
- [docs/DESIGN_PATTERNS.md](../../docs/DESIGN_PATTERNS.md) sections 2 (tag dispatch), 3.2 (factory), 7 (rules)
- [docs/RECIPES.md](../../docs/RECIPES.md): add a render pass, add a tunable
- [docs/render-pipeline.md](../../docs/render-pipeline.md): the frame, pass by pass
- Rain guide, chapter 3 (falling rain) in [swish-rain-guide.pdf](../../docs/rain/guide/swish-rain-guide.pdf), and [docs/rain/guide/README.md](../../docs/rain/guide/README.md) section 6
- Tatarchuk, [Artist-directable real-time rain rendering in city environments](https://advances.realtimerendering.com/s2006/Chapter3-Artist-Directable_Real-Time_Rain_Rendering_in_City_Environments.pdf): layered scrolling rain
- Lagarde, [Water drop 2a](https://seblagarde.wordpress.com/2012/12/27/water-drop-2a-dynamic-rain-and-its-effects/): rain as textured layers, with costs in 2b
- [docs/tutorials/typed-cpp/00-index.md](../../docs/tutorials/typed-cpp/00-index.md): chapters 07 (X-macro commands) and 10 (variant states)
- Gamma, Helm, Johnson, Vlissides, *Design Patterns*, "Strategy" and "Factory Method" (book; no link)

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)

# 06. A light list forward passes can read

> **Kind:** 🔌 plumbing · **Effort:** 1-2 days (estimate) · **Needs:** none (02 helps: the validation build) ·
> **Audit ids:** none directly; it unblocks the fix for
> [SH-10](../../docs/audit/shaders-lighting-and-weather/README.md)
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `src/renderer/CameraUniforms/CameraUniforms.cpp:129-146` and find which shader stages may read binding 1.
> - [ ] **Measure:** a 30-second validation log at rain 1.0 (task 02 build), snapshots at rain 0 and 1.0, and a passing `release_spv.sha256` check.
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** a short list of nearby lights plus an ambient colour that forward vertex shaders can read.
> - [ ] **Done-check:** a temporary tint shows lamp colours on nearby streaks; once it is reverted, the goldens pass and the validation log has no new messages.
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

Swish lights the solid world in one big step: every pixel on screen is lit once, from a list of lamps. Rain
streaks, tyre spray and splashes are drawn afterwards, on top, and they never see that list. So they cannot be
lit. It is like a stage where the actors are lit by the rig, and then confetti is thrown from a room with the
lights off.

This task runs a small cable to that room: a short list of the nearest few lights, plus one "how bright is the
air" colour, that the drawing code for rain and spray is allowed to read. Nothing looks different yet.

## Why it matters

Task 07 (lit streaks) and task 17 (lit spray) both need this. Without it, each would invent its own way to find
lights, and the two would drift apart. The task is also a clean exercise in descriptor plumbing: a layout, a
buffer per frame in flight, a write, and a shader block that must match the C++ struct byte for byte.

## What exists today

| File | What is there now |
|---|---|
| [RainSystem.cpp:405-407](../../src/renderer/RainSystem/RainSystem.cpp) | The rain pipeline layout is `{cameraSetLayout, m_rainLayout}`: set 0 = camera set, set 1 = the rain UBO. Set 3 (IBL) is not bound |
| [RainSystem.cpp:449-453](../../src/renderer/RainSystem/RainSystem.cpp) | The splash layout is `{cameraSetLayout}` plus a push block |
| [SpraySystem.cpp:422](../../src/renderer/SpraySystem/SpraySystem.cpp) | The spray draw layout is `{cameraSetLayout, m_drawSetLayout}` plus a push block |
| [camera.glsl:15-28](../../shaders/common/camera.glsl) | `CameraUBO` at set 0, binding 0. Passes read a prefix of it, chosen by a `#define` |
| [lights.glsl:27-36](../../shaders/common/lights.glsl) | `LightsUBO` at set 0, binding 1: 32 point lights, 40 spot lights, 16 rect lights |
| [bindings.glsl:8-11](../../shaders/common/bindings.glsl) | `SET_CAMERA 0`, `BIND_CAMERA 0`, `BIND_LIGHTS 1`. Mirrored to C++ in [Bindings.h:24](../../src/renderer/Bindings.h) |
| [CameraUniforms.cpp:129-146](../../src/renderer/CameraUniforms/CameraUniforms.cpp) | `createLayout`: binding 0 is `VERTEX \| FRAGMENT`; binding 1 is **`FRAGMENT` only** (line 139) |
| [CameraUniforms.cpp:55-125](../../src/renderer/CameraUniforms/CameraUniforms.cpp) | `update`: a CPU `partial_sort` picks the nearest point lights (70-71); car spots go first, then the nearest world spots (87-100) |
| [CameraUniforms.cpp:148-175](../../src/renderer/CameraUniforms/CameraUniforms.cpp) | One host-visible buffer per frame for each UBO; pool sized `uniformBuffers = m_frames * 2` |
| [SceneTypes.h:128-172](../../src/scene/SceneTypes.h) | `MAX_POINT_LIGHTS = 32`, `MAX_SPOT_LIGHTS = 40`, `SpotLightData`, `LightsUBO`, `LightDesc`, `SpotLightDesc` |
| [IBLManager.cpp:235](../../src/renderer/IBLManager/IBLManager.cpp) | The IBL set's bindings are `FRAGMENT` only too |
| [rain.vert:14-19](../../shaders/rain.vert), [rain.frag:66](../../shaders/rain.frag) | The vertex shader includes `camera.glsl` and its own UBO; the fragment shader uses one constant colour |

Three forward draws (rain, splash, spray) already bind the camera set as set 0. Whatever you add to that set,
they all get for free.

## Measure first

1. A validation log from the task 02 build, at rain 1.0, driving for 30 seconds. Save it. It is the baseline for
   "no new messages".
2. Screenshots at rain 0 and rain 1.0, noon and midnight, with `scripts/arch/snap.sh`. The task must not change them.
3. `(cd build/shaders && shasum -a 256 -c ../../tests/golden/release_spv.sha256)` passes now. It must pass
   after, too.
4. From task 01: the Rain pass time at rain 1.0.

Prediction to write down: "After this task the picture is identical, and a one-line temporary tint in
`rain.vert` can colour streaks by the nearest light."

## Your task

1. Decide how a forward **vertex** shader gets lights. Three routes exist: widen the stage flags of binding 1;
   add a separate compact block; or bind the IBL set and sample the irradiance cube for the ambient part.
   Write down your choice and why before you code.
2. Define the block: an ambient colour and up to N nearest lights (N = 8 is a good start), in a form that
   covers both point and spot lights.
3. Fill it once per frame where the lights are already sorted.
4. Declare it once in a shared GLSL header.
5. Prove a vertex shader can read it with a temporary debug tint. Screenshot it. Then **revert the tint**.

## Done when

- [ ] With the temporary tint: at midnight, streaks near a lamp take the lamp's colour, streaks in the headlight
      beams take the headlight colour, the rest are dark. Screenshot saved.
- [ ] Tint reverted. Rain 0 and rain 1.0 screenshots match the "before" set.
- [ ] `release_spv.sha256` still passes: no shipped shader changed. (If your route changes a shipped `.spv`,
      stop and re-read your choice; this task should not need it.)
- [ ] The validation build shows no new messages. In particular nothing about a descriptor set layout, a stage
      flag, or a buffer smaller than the shader's block.
- [ ] A `static_assert` pins the C++ struct size, and `make test` passes.
- [ ] Rain pass GPU time unchanged.

## Think about it first

1. A shader stage reads a binding whose layout does not list that stage. What happens? Who tells you: the
   compiler, pipeline creation, the validation layer, or nobody?
2. `LightsUBO` holds 72 lights of two kinds plus rect lights. The rain layers draw up to 8192 quads each. What
   is the cost of "loop over all of them per vertex", and how much of it would be wasted?
3. A point light and a spot light differ by a cone. Can one struct describe both? What cone makes a spot behave
   like a point light, and why must its two cone edges not be equal (audit SH-23)?
4. The camera set's layout is shared by every pipeline that uses set 0. If you add a binding to it, which
   pipelines need to change? Which shaders?
5. Where can an "ambient colour" come from with no new data at all?

> [!question] Interview nugget: NVIDIA, AMD
> "In a std140 block, what is the offset of a `float` that follows a `vec3`? What is the array stride of `float[4]`?" These rules stick from a validation message or a garbage picture you caused, not from a struct someone padded for you.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - `CameraUniforms::createLayout`, `createBuffers`, `createDescriptors`, `update` in
>   [CameraUniforms.cpp](../../src/renderer/CameraUniforms/CameraUniforms.cpp).
> - `LightsUBO` and friends in [SceneTypes.h](../../src/scene/SceneTypes.h).
> - [bindings.glsl](../../shaders/common/bindings.glsl) and [Bindings.h](../../src/renderer/Bindings.h); the test is
>   `tests/utils/test_renderer_Bindings.cpp`.
> - [lights.glsl](../../shaders/common/lights.glsl) as the model for a shared UBO header.
> - `vkx::make_pool` in [Descriptors.h:97](../../src/utils/vulkan/Descriptors.h).
> - `camera.weather` in [camera.glsl:22](../../shaders/common/camera.glsl), and line 332 of `lighting.frag`.

> [!hint]- Hint 2: the approach
>
> The one-line route is to add `VK_SHADER_STAGE_VERTEX_BIT` to binding 1. It works. But a vertex shader would
> then loop over up to 72 lights for every streak corner, and it would have to know about two light kinds.
>
> The compact route: a third binding on set 0, visible to vertex and fragment stages, holding 8 lights in one
> shape. Fill it at the end of `CameraUniforms::update`, from the arrays that function has just sorted: take the
> first few spots (the car's lights come first) and the first few points, order them by distance to the camera,
> keep 8. No second big sort.
>
> Ambient needs no new source. `skyNits * preExposure` is already known to `CameraUniforms`. Multiply by a tint
> equal to today's streak colour and daytime rain will look the same when task 07 switches over.
>
> Order of work: struct and `static_assert`; binding number in both headers; layout, buffer, pool size, write;
> fill; GLSL header; temporary tint; look; revert.

> [!hint]- Hint 3: a snippet for the hard part
>
> The struct, and how a point light fits a spot-shaped slot.
>
> ```cpp
> // src/scene/SceneTypes.h (not compiled)
> static constexpr uint32_t MAX_FORWARD_LIGHTS = 8;
>
> struct ForwardLight {            // same four rows as SpotLightData, so one GLSL loop handles both kinds
>     Vec4 positionRange;          // xyz = position (WU), w = range (WU)
>     Vec4 directionCosOuter;      // xyz = unit beam direction, w = cos(outer half-angle)
>     Vec4 colorIntensity;         // rgb = colour, a = intensity (candela)
>     Vec4 params;                 // x = cos(inner half-angle), y = low-beam cutoff flag
> };
> struct ForwardLightsUBO {
>     Vec4         ambient;        // rgb = pre-exposed ambient radiance, a = unused
>     glm::uvec4   count;          // x = lights in use
>     ForwardLight lights[MAX_FORWARD_LIGHTS];
> };
> static_assert(sizeof(ForwardLightsUBO) == 32 + 64 * MAX_FORWARD_LIGHTS, "std140: all rows are vec4");
>
> // A point light as a cone that contains every direction. dot() is never below -1, so with
> // cosOuter = -2 and cosInner = -1.5 the shader's smoothstep(cosOuter, cosInner, x) is always 1.
> // The two edges differ on purpose: smoothstep(a, a, x) is undefined (audit SH-23).
> ```

> [!question] Interview nugget: Hudson River Trading, Optiver
> "You need the 8 nearest of 72 lights every frame. Compare `sort`, `partial_sort`, `nth_element` and a fixed-size heap at this size. Which wins, and why?" At n = 72 constants beat big-O; only a number you measured yourself settles it.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> **Choice:** a compact block at set 0, binding 2. Reasons after the code.
>
> **1. Binding number.** `shaders/common/bindings.glsl`, under `BIND_LIGHTS`:
>
> ```glsl
> #define BIND_FORWARD_LIGHTS 2
> ```
>
> Mirror it in `src/renderer/Bindings.h` (`kBindForwardLights`, and the matching `#undef` near line 63), and add
> it to `tests/utils/test_renderer_Bindings.cpp` if that test lists the numbers. Check both files; I did not open
> the test.
>
> **2. Layout.** `CameraUniforms::createLayout`: three bindings instead of two.
>
> ```cpp
> std::array<VkDescriptorSetLayoutBinding, 3> bindings{};
> // ... bindings[0], bindings[1] unchanged ...
> bindings[2].binding         = bind::kBindForwardLights;
> bindings[2].descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
> bindings[2].descriptorCount = 1;
> bindings[2].stageFlags      = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;
> ```
>
> There is no `vkx` builder for a UBO layout in `Descriptors.h` today (only sampler layouts), so this follows the
> code around it. Task 12 is where that gets tidied.
>
> **3. Buffers and descriptors.** Add `std::vector<GpuBuffer> m_forwardBuffers;` to the header. In `createBuffers`
> make one `gpu::hostVisibleBuffer(allocator, sizeof(ForwardLightsUBO), VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT)` per
> frame. In `createDescriptors` change the pool to `.uniformBuffers = m_frames * 3` and add a third write, a copy
> of the lights write with `dstBinding = bind::kBindForwardLights` and its own `VkDescriptorBufferInfo`. Clear the
> vector in `cleanup` where the other two are cleared.
>
> **4. Fill.** At the end of `CameraUniforms::update`, before the final `m_lightsDirty = false`:
>
> ```cpp
> // Forward passes (rain, spray, splashes) light themselves per vertex from this short list.
> struct Cand { float d2; ForwardLight l; };
> std::array<Cand, 2 * MAX_FORWARD_LIGHTS> cand{};
> uint32_t n = 0;
> const auto d2To = [&](const Vec4& p) { const Vec3 d = Vec3(p) - camPos; return glm::dot(d, d); };
> // The first spots are the car's own lights, then the nearest lamps: already in the order we want.
> for (uint32_t i = 0; i < std::min(spotCount, MAX_FORWARD_LIGHTS); ++i) {
>     const SpotLightData& s = lightsUbo.spotLights[i];
>     cand[n++] = {d2To(s.positionRange), {s.positionRange, s.directionCosOuter, s.colorIntensity, s.params}};
> }
> // Point lights were partial_sorted nearest-first above.
> for (uint32_t i = 0; i < std::min(count, MAX_FORWARD_LIGHTS); ++i) {
>     const auto& p = lightsUbo.pointLights[i];
>     cand[n++] = {d2To(p.positionRadius),
>                  {p.positionRadius, Vec4(0.0f, -1.0f, 0.0f, -2.0f), p.colorIntensity, Vec4(-1.5f, 0.0f, 0.0f, 0.0f)}};
> }
> std::sort(cand.begin(), cand.begin() + n, [](const Cand& a, const Cand& b) { return a.d2 < b.d2; });
>
> ForwardLightsUBO fwd{};
> const uint32_t   take = std::min(n, MAX_FORWARD_LIGHTS);
> for (uint32_t i = 0; i < take; ++i) fwd.lights[i] = cand[i].l;
> fwd.count = glm::uvec4(take, 0, 0, 0);
> // Ambient: the sky level every lit surface uses (lighting.frag skyScale), tinted like today's streaks,
> // so daytime rain keeps its colour and night rain follows task 05's dark sky.
> // shortcut: a constant tint, not the irradiance cube; upgrade by sampling the cube if rain should pick up sky colour.
> static constexpr Vec3 kRainAmbientTint(0.72f, 0.82f, 0.97f);  // == rain.frag's constant today
> fwd.ambient = Vec4(kRainAmbientTint * (m_skyNits * m_preExposure), 0.0f);
> std::memcpy(m_forwardBuffers[frameIndex].mapped(), &fwd, sizeof(fwd));
> ```
>
> Check the member names of `lightsUbo.pointLights[i]` and `SpotLightData` in `SceneTypes.h`; I wrote them from
> the GLSL mirror. `std::sort` on at most 16 items is cheaper than a second `partial_sort` over every lamp. Sorting
> by distance to the *camera* is right for rain, because the rain box is centred on the camera.
>
> One doubt to resolve yourself: the car has 7 lights and they come first, so up to 7 of the 8 spot candidates are
> the car's. Tail and brake lights are close to a chase camera and will win slots. Decide whether to keep only
> headlights, or raise N.
>
> **5. GLSL.** New file `shaders/common/forward_lights.glsl`:
>
> ```glsl
> // forward_lights.glsl -- the short light list for forward passes (set 0, binding 2). Mirrors ForwardLightsUBO.
> #ifndef SWISH_FORWARD_LIGHTS_GLSL
> #define SWISH_FORWARD_LIGHTS_GLSL
> #include "bindings.glsl"
> struct ForwardLight {
>     vec4 positionRange;      // xyz = position (WU), w = range (WU)
>     vec4 directionCosOuter;  // xyz = unit beam direction, w = cos(outer half-angle); -2 = point light
>     vec4 colorIntensity;     // rgb = colour, a = candela
>     vec4 params;             // x = cos(inner half-angle), y = low-beam cutoff flag
> };
> layout(set = SET_CAMERA, binding = BIND_FORWARD_LIGHTS) uniform ForwardLightsUBO {
>     vec4         ambient;    // rgb = pre-exposed ambient radiance
>     uvec4        count;      // x = lights in use
>     ForwardLight lights[8];  // MAX_FORWARD_LIGHTS in SceneTypes.h
> } fwd;
> #endif
> ```
>
> A header nobody includes yet does not change any `.spv`, so the golden hashes hold.
>
> **6. The proof (temporary, revert after the screenshot).** In `rain.vert` add `#include "forward_lights.glsl"`,
> a new `layout(location = 3) out vec3 fragTint;`, and at the end of `main`:
>
> ```glsl
> fragTint = vec3(0.02);
> for (uint i = 0u; i < fwd.count.x; ++i) {
>     vec3  toL = fwd.lights[i].positionRange.xyz - worldPos;
>     float w   = clamp(1.0 - length(toL) / fwd.lights[i].positionRange.w, 0.0, 1.0);
>     fragTint += fwd.lights[i].colorIntensity.rgb * w;
> }
> ```
>
> and in `rain.frag` read it and replace the constant colour with `fragTint`. Screenshot at midnight. Revert both
> files with `git checkout shaders/rain.vert shaders/rain.frag`.
>
> **Why this choice.** Widening binding 1 is one line, but it makes every forward vertex pay for 72 lights of two
> kinds. Binding the IBL set gives a true ambient colour, but it needs the IBL layout's stage flags widened, a set
> index that fits the rain layout, and it still brings no lights. The compact block costs about 60 lines once and
> then rain, splash and spray all read the same 8 lights the same way.

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| Widen binding 1 to `VERTEX \| FRAGMENT` | One line. No new buffer. Lights can never disagree with the deferred pass | Up to 72 lights and two kinds per vertex; the vertex shader inherits `LightsUBO`'s whole layout | A quick experiment, or if only the first few array entries are ever read |
| Compact forward block, set 0 binding 2 (Solution) | Bounded cost; one light shape; every forward pass gets it; a place to grow (ambient, later roofs) | A second copy of light data to keep in step; one more buffer per frame | When more than one forward pass will light itself (07, 16, 17) |
| Bind the IBL set and sample the irradiance cube | Real ambient colour from the sky | IBL bindings are fragment-only; needs a free set index in each forward layout; no local lights | As an add-on for ambient, if tinted sky level looks flat |
| Light in the fragment shader with binding 1 as it is | No layout change at all | Per-pixel cost on additive overdraw; the guide advises per vertex | Small, dense effects where per-vertex is visibly wrong |
| Clustered or tiled light lists | Scales to hundreds of lights for everything | A large system; far beyond what rain needs | Only if the deferred pass itself outgrows 72 lights |

## Pattern in play

**Single source of truth across two languages**, held by a number header and a size assert. `bindings.glsl` is
plain `#define`s so C++ and GLSL share them; the `static_assert` on the struct size is the cheap guard for the
std140 layout. The same pairing appears in `PostProcessParams` and `composite.frag`
([PostProcessManager.h:55-60](../../src/renderer/PostProcessManager/PostProcessManager.h)) and in the declared
input lists of [PassInputs.h](../../src/renderer/Passes/PassInputs.h). See
[DESIGN_PATTERNS.md](../../docs/DESIGN_PATTERNS.md), section 5. The second idea is **adapter**: a point light is
presented in the shape of a spot light so one loop serves both.

## Pitfalls

- Forgetting the pool size. Three UBOs per frame now; the pool was sized for two.
- A `vec3` in a std140 block. Keep every row a `vec4` and the C++ struct needs no padding thought.
- Equal cone edges for the point-light stand-in. `smoothstep(a, a, x)` is undefined (SH-23).
- Leaving the tint in. The done-check is the reverted tree with passing goldens.
- Testing only by building. A stage-flag mistake compiles and runs; only the validation layer reports it, and
  `make run` and `make debug` have the layers off.
- The comment at `CameraUniforms.h:35` says spot lights upload in debug builds only. The code uploads them in
  both. Trust the code.

> [!question] Interview nugget: NVIDIA
> "Why one uniform buffer per frame in flight? Say exactly what goes wrong with one shared buffer and a CPU `memcpy` every frame." Wiring the per-frame buffers by hand is what makes that race concrete.

## Resources

- **Fundamentals (read before any summary):** [Vulkan spec: descriptor sets](https://docs.vulkan.org/spec/latest/chapters/descriptorsets.html), [Vulkan spec: shader interfaces](https://docs.vulkan.org/spec/latest/chapters/interfaces.html) (offset and stride rules), [Vulkan guide: mapping data to shaders](https://docs.vulkan.org/guide/latest/mapping_data_to_shaders.html), [VkDescriptorSetLayoutBinding](https://docs.vulkan.org/refpages/latest/refpages/source/VkDescriptorSetLayoutBinding.html)
- Vulkan specification, descriptor set layouts and `stageFlags`: <https://docs.vulkan.org/spec/latest/index.html>
  (chapter "Resource Descriptors").
- Vulkan Guide, mapping data to shaders: <https://docs.vulkan.org/guide/latest/index.html>, and
  <https://github.com/KhronosGroup/Vulkan-Guide>.
- Rain guide, chapter 3, the decision box "Per-vertex or per-pixel? Which lights?":
  [swish-rain-guide.pdf](../../docs/rain/guide/swish-rain-guide.pdf), [tex/s3.tex](../../docs/rain/guide/tex/s3.tex);
  the decision table in the [guide README](../../docs/rain/guide/README.md), section 6.
- Project: [src/renderer/README.md](../../src/renderer/README.md), [RECIPES.md](../../docs/RECIPES.md),
  [tests/golden/README.md](../../tests/golden/README.md).
- Audit: [SH-10 and SH-23](../../docs/audit/shaders-lighting-and-weather/README.md).

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)

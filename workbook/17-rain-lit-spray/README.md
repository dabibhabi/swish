# 17. Lit spray

> **Kind:** 🌧 rain (RN7) · **Effort:** 1-2 days (estimate) · **Needs:** 06 (forward light list), 15 (spray buffer race), 16 (splashes) ·
> **Audit ids:** SH-10 (SH-07 is task 15)
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `shaders/spray.frag` at lines 33-56 and find the three constant colours
> - [ ] **Measure:** chase-camera shots at rain 1.0, noon and midnight, debug and release; SprayDraw time from the bumper camera
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** lit, soft-faded spray from four wheels, with the amount set by the water each tyre meets
> - [ ] **Done-check:** at midnight the plume is lit by lamps and beams, not self-luminous
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

A tyre on a wet road works like a squeegee: the water in its path has to go somewhere, and part of it is thrown
up as a cloud behind the wheel. That cloud is the "swish". Swish already simulates it with 4096 small particles.
But the particles are painted one fixed pale colour, so the cloud is a grey smudge by day and a glowing ghost at
night. This task makes the cloud take its colour from the lights around it, fades it softly where it touches the
road, ties its amount to how much water the tyre really meets, and gives the release build a plume from each of
the four wheels.

## Why it matters

Unlit spray is the weakest part of the night look. Real spray is the picture in a rainy highway shot: a bright
cloud behind the car ahead when your headlights hit it, a red haze round tail lights. Today release also draws
the plume from one point behind the car, so it does not line up with the wheels, and the amount ignores puddles.

## What exists today

| File | What is there now |
|---|---|
| [src/renderer/SpraySystem/SpraySystem.h](../../src/renderer/SpraySystem/SpraySystem.h) lines 20, 29-39 | 4096 particles. `SpraySimUBO`: the `wheel[4]` and `wheelInfo` fields exist only under `SWISH_DEBUG_UI` |
| same file, lines 83-91 | Debug-only `set_emitters`. The comment says "round-robin, one emitter per frame" and has a `TODO(stub)` about an emitter array. **That comment is out of date**: the debug shader already reads the array (see next rows) |
| [src/renderer/SpraySystem/SpraySystem.cpp](../../src/renderer/SpraySystem/SpraySystem.cpp) lines 47-91 | `update`: in debug with emitters set, fills `wheel[k]` for all wheels every frame. Otherwise calls `step` with one spawn centre 1.5 m behind the car. The comment at line 49 says release "can't get wet"; it can (the `R` key) |
| same file, lines 117-131 | `step`: emit chance = `density * wetness * speedFactor`. No water depth |
| same file, lines 167-197 | `record_draws`: one push `Vec4` (opacity), 6 vertices times 4096 instances, own render pass |
| [shaders/spray_sim.comp](../../shaders/spray_sim.comp) lines 24-27, 47-99 | Debug only: particle `i` spawns from wheel `i % nWheels`; droplet or mist class in the sign of the size. Lines 100-166: the release path, one emitter faking two jets |
| [shaders/spray.vert](../../shaders/spray.vert) lines 11-17, 45-80 | Camera set 0, particle buffer set 1. Billboard stretched along screen velocity. No lighting |
| [shaders/spray.frag](../../shaders/spray.frag) lines 33-56 | Constant colours `vec3(0.80, 0.84, 0.90)`, `vec3(0.70, 0.74, 0.80)`, `vec3(0.72, 0.78, 0.88)`. No depth fade |
| [src/renderer/SpraySystem/WheelSpray.h](../../src/renderer/SpraySystem/WheelSpray.h) lines 16-24, 69-78 | The stub's TODO list, and `wheel_spray_rate`: `speedGate * wetness * (0.5 + 0.5 * standing) * slip`. The brief places this file in `src/scene/Entity/`; it is in `src/renderer/SpraySystem/` |
| [src/core/App/App.cpp](../../src/core/App/App.cpp) lines 388-411 | Debug only: builds four emitters from the wheel contacts and calls `set_spray_emitters` |
| [src/renderer/Passes/ForwardPass.h](../../src/renderer/Passes/ForwardPass.h) lines 28-34 | The forward render pass keeps scene depth in `DEPTH_STENCIL_READ_ONLY_OPTIMAL`. That matters for the soft fade |
| [shaders/common/lights.glsl](../../shaders/common/lights.glsl) lines 28-38 | `LightsUBO` at set 0, binding 1: 32 point lights, 40 spot lights |
| [tests/test_wheel_spray.cpp](../../tests/test_wheel_spray.cpp) lines 22-59 | Four tests: zero when dry, zero when stationary, monotonic, compacted |

## Measure first

1. Screenshots with `scripts/arch/snap.sh`, chase camera, 30 m/s, rain 1.0: noon and midnight, debug build and
   release build. Also rain 0 for both.
2. GPU time of SpraySim and SprayDraw from the task 01 table, at rain 1.0, chase camera and bumper camera (the
   bumper camera is the overdraw worst case).
3. `make test` and `make test-debug`: note the four `[rain][spray]` tests pass.
4. On paper: for a 0.30 m tyre at 30 m/s, how many kilograms of water per second does it meet on a 0.1 mm film
   and on a 2 mm pool?

Prediction: "At midnight the plume is dark except inside the headlight cone of a following light and near
lamps; by day it is no brighter than the overcast sky."

## Your task

1. Light each particle per vertex from the forward light list (task 06) with the phase function of task 07:

   $$L = L_\text{ambient}\,\kappa_a + \sum_{\text{lights } i} \frac{I_i}{r_i^2}\, p(\theta_i)\,\kappa_s,
   \qquad p(\theta) = \frac{1-g^2}{4\pi\,(1+g^2-2g\cos\theta)^{3/2}},\quad g \approx 0.8$$

2. Fade each particle where it meets the road or the car (a soft-particle depth fade).
3. Set the emission rate from the water the tyre meets, times an airborne share $\eta$:

   $$\dot m = \rho\, b\, h\, v$$

   with $h$ from the depth field of task 14. $\eta$ is a tuning number (no measured value was found); start at 0.1.
4. Give release the four wheel emitters that debug already has.
5. Measure overdraw, and write down the tier plan for traffic (you do not build it here).

## Done when

- [ ] Midnight screenshot: the plume is lit by lamps and beams, not self-luminous
- [ ] Noon screenshot: the plume is a soft grey-white, no brighter than before
- [ ] No hard line where a particle quad cuts the road (zoom in on the screenshot)
- [ ] Release shows a plume behind each wheel; the front and rear plumes are separate
- [ ] Driving through a pool thickens the plume from that wheel; a damp road gives a thin one
- [ ] The four existing `[rain][spray]` tests still pass, plus a new one for the mass-flow rate
- [ ] Rain 0 looks the same as before, in both builds
- [ ] SprayDraw GPU time at rain 1.0, bumper camera, is written in "My notes" and is within your budget
- [ ] `tests/golden/release_spv.sha256` changes for `spray_sim.comp.spv`, `spray.vert.spv` and `spray.frag.spv`.
      Intended: record it in the changelog. Do not regenerate goldens just to pass
- [ ] The stale comments at `SpraySystem.h` 84-89 and `SpraySystem.cpp` 49-50 are corrected

## Think about it first

1. With $g = 0.8$, how much brighter is a droplet lit from behind (you look toward the light) than one lit from
   your side? What does that say about your own headlights versus an oncoming car's?
2. Per vertex or per pixel? A spray quad is a soft blob with no surface detail. What would per-pixel lighting buy?
3. The spray pass tests against the scene depth and you want to **read** that same depth in the fragment shader.
   When is that legal in Vulkan? Look at the layout the forward pass uses.
4. `SpraySimUBO` has different sizes in debug and release. Which three shaders, one struct and one `App.cpp`
   block share that split, and what happens if you remove the guard from only some of them?
5. Additive blending needs no sorting. What is its cost when 4096 quads of half a metre stack up in front of a
   low camera?

> [!question] Interview nugget: Bloomberg
> "A struct has an extra field under a macro, and two translation units see different versions. Which rule did you break, and why does it link cleanly?" The `SpraySimUBO` split is the same bug across the C++/GLSL boundary; finding it yourself makes the rule stick.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - Constant colours: `shaders/spray.frag` lines 37, 44, 55.
> - Where a per-vertex colour would be computed: `shaders/spray.vert` after line 79.
> - The light list: `shaders/common/lights.glsl`, and whatever task 06 added for forward passes.
> - Scene depth for the fade: the forward pass description in `src/renderer/Passes/ForwardPass.h` 28-34, the spray
>   descriptor set in `SpraySystem::createDrawDescriptors`, the push in `record_draws` line 190.
> - The rate: `WheelSpray.h` line 69 and its tests.
> - The debug guards to remove: `SpraySystem.h` 34-38, 83-91, 146-150; `SpraySystem.cpp` 33-36, 62-89, 93-99;
>   `spray_sim.comp` 24-27, 47-99; `spray.vert` 22-24, 54-58, 74-76; `spray.frag` 11-13, 30-47; `App.cpp` 388-411.
> - The guide listing: chapter 8, "Lit soft spray particle".

> [!hint]- Hint 2: the approach
>
> Four independent changes. Do them in this order and look after each one.
>
> 1. **Four emitters in release.** This is deletion, not new code: the debug path already has simultaneous
>    emitters. Remove the guards consistently in the struct, the three shaders, `SpraySystem` and the `App.cpp`
>    block. The `App.cpp` block reads debug tunables (`dp.`); in release use the shipped defaults. Decide what
>    happens to the old single-emitter path: keep it as the fallback when no emitters are set.
> 2. **Rate from mass flow.** Change the body of `wheel_spray_rate`, not its callers. Keep it monotonic and zero
>    when dry or stationary so the existing tests still describe it.
> 3. **Light.** Compute a colour in the vertex shader at the particle centre: ambient plus a loop over the light
>    list with inverse-square falloff and the phase function. Pass it to the fragment shader and multiply.
> 4. **Soft fade.** Bind the scene depth as a sampled image in the spray draw set. In the fragment shader compare
>    the scene's view depth with the particle's and fade over a short range.
>
> Then measure. If SprayDraw is too slow from the bumper camera, shrink or cap the mist first; do not reduce the
> light count first.

> [!hint]- Hint 3: a snippet for the hard part
>
> The soft fade, written so it does not depend on the depth convention (normal or reversed):
>
> ```glsl
> // View-space distance from a depth-buffer value, straight from the projection matrix (GLSL is column-major).
> // clip.z = P[2][2] * z + P[3][2],  clip.w = P[2][3] * z   (P[2][3] is -1 for a standard perspective matrix)
> float viewDist(float depth) {
>     float z = camera.proj[3][2] / (depth * camera.proj[2][3] - camera.proj[2][2]);
>     return abs(z);
> }
>
> // spray.frag
> vec2  screenUV = gl_FragCoord.xy / pc.tune.zw;                 // zw = render extent, pushed from C++
> float sceneD   = viewDist(texture(sceneDepth, screenUV).r);
> float soft     = clamp((sceneD - vViewDist) / pc.tune.y, 0.0, 1.0);   // y = fade range in WU
> ```
>
> `camera.proj` is jittered when TAA is on; the error is far below the fade range. Check
> `shaders/common/camera.glsl` for the exact member names before you copy this.

> [!question] Interview nugget: NVIDIA
> "You sample the depth image that is also bound as the depth attachment. When is that legal, and what goes wrong if depth writes are on?" Only the validation output from your own build tells you which layout you were really in.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> Not compiled, not run. `forwardLightCount` / the light arrays stand for whatever task 06 exposed; `phaseHG` and
> the ambient lookup come from task 07. Use your names.
>
> **1. Emission from mass flow** (`src/renderer/SpraySystem/WheelSpray.h`):
>
> ```cpp
> struct WheelSprayParams {
>     // ... existing fields stay ...
>     float tyreWidthM  = 0.30f;   // b: 911 rear tyre contact width
>     float filmMm      = 0.10f;   // h on a merely wet road
>     float airborne    = 0.10f;   // eta: share of the water that becomes spray (tuning; no measured value found)
>     float refFlowKgS  = 1.0f;    // airborne kg/s at which the emit rate saturates
> };
>
> // Airborne water from one tyre, kg/s:  eta * rho * b * h * v.
> inline float wheel_spray_mass_flow(float speedWu, float depthMm, const WheelSprayParams& p = {}) {
>     constexpr float kRho = 1000.0f;                                 // kg/m^3
>     const float v = util::units::to_m(speedWu);                     // m/s
>     const float h = depthMm * 1.0e-3f;                              // m
>     return p.airborne * kRho * p.tyreWidthM * h * v;
> }
>
> inline float wheel_spray_rate(const WheelSprayInput& w, float wetness, float depthMm, const WheelSprayParams& p = {}) {
>     const float wet   = std::clamp(wetness, 0.0f, 1.0f);
>     const float speed = glm::length(w.vel);
>     if (wet <= 0.0f || speed <= p.minSpeed) return 0.0f;
>     const float h    = wet * p.filmMm + std::max(depthMm, 0.0f);    // film everywhere, plus the pool
>     const float slip = std::clamp(w.slipSprayMul, 0.0f, p.maxSlipMul);
>     return std::clamp(wheel_spray_mass_flow(speed, h, p) / p.refFlowKgS * slip, 0.0f, 1.0f);
> }
> ```
>
> Check: 30 m/s, 0.1 mm film: $0.1 \times 1000 \times 0.30 \times 0.0001 \times 30 = 0.09$ kg/s, a thin plume.
> A 2 mm pool: 1.8 kg/s, clamped to 1. The third argument changed meaning from a 0..1 mask to millimetres, so the
> tests' "standing water" values need new numbers; their four claims (zero dry, zero stationary, monotonic,
> compacted) still hold. Add: `wheel_spray_mass_flow(m(30), 1.0f)` is `Approx(0.9f)`. `refSpeed` and
> `standingBase` are now unused; delete them with the old body. `1.0e-3f` is millimetres to metres, not the WU
> factor.
>
> **2. Four emitters in release.** Remove `#ifdef SWISH_DEBUG_UI` at every place in Hint 1. Then:
>
> - `SpraySimUBO` is one size in both builds. Both the C++ struct and the GLSL block must lose the guard together.
> - In `App.cpp`, move the per-wheel block out of the debug section. Replace `dp.perWheelSpray` with a constant
>   `true` in release, and take the depth from task 14 (`water_depth_mm` at the contact) and the burst multiplier
>   from task 16.
> - Keep the single-emitter path (`spray_sim.comp` 100-166) as the fallback when the emitter count is 0, so a car
>   without wheel frames still sprays.
> - Fix the two stale comments.
>
> **3. Vertex shader** (`shaders/spray.vert`):
>
> ```glsl
> #include "lights.glsl"                       // set 0 binding 1 (task 06 makes it visible to this pipeline)
>
> layout(location = 4) out vec3  vLit;
> layout(location = 5) out float vViewDist;
>
> const float kG = 0.8;                        // forward scattering, same as the streaks
>
> vec3 litSpray(vec3 P, vec3 V) {              // V = unit vector from the particle to the eye
>     vec3 L = ambientCube(vec3(0.0, 1.0, 0.0)) * 0.6;          // task 07's ambient term (kappa_a)
>     uint n = min(lights.numSpotLights.x, 40u);
>     for (uint i = 0u; i < n; ++i) {
>         SpotLight s  = lights.spotLights[i];
>         vec3  d      = P - s.positionRange.xyz;               // light to particle
>         float r2     = max(dot(d, d), 1.0);
>         vec3  dn     = d * inversesqrt(r2);
>         float cone   = smoothstep(s.directionCosOuter.w, s.params.x, dot(dn, s.directionCosOuter.xyz));
>         float range  = clamp(1.0 - r2 / (s.positionRange.w * s.positionRange.w), 0.0, 1.0);
>         // Scattering angle is between the light's travel direction and the direction to the eye.
>         L += s.colorIntensity.rgb * s.colorIntensity.a * cone * range * phaseHG(dot(dn, V), kG) / r2;
>     }
>     // Point lights (street lamps): same loop without the cone, over lights.pointLights.
>     return L * camera.weather.z;             // pre-exposure, as lighting.frag applies it (audit SH-28)
> }
>
> // ... at the end of main():
> vec3 centre = pt.posLife.xyz;
> vLit        = litSpray(centre, normalize(camera.camPos.xyz - centre));
> vViewDist   = abs((camera.view * vec4(world, 1.0)).z);
> ```
>
> Why per vertex at the particle centre: a puff has no surface detail, so the six vertices get the same colour
> and the pixel shader stays a few instructions. Why the loop is over all lights: 4096 particles times 6 vertices
> times 72 lights is about 1.8 million cheap evaluations, small beside the pixel cost. If task 06 gives a short
> nearest-lights list, use that instead. Check the units of `colorIntensity.a` against how `lighting.frag` uses
> it; if it divides by a different falloff, copy that falloff so spray and road agree.
>
> **4. Fragment shader** (`shaders/spray.frag`):
>
> ```glsl
> layout(set = 1, binding = 1) uniform sampler2D sceneDepth;   // plain sampler2D: no comparison samplers on MoltenVK
> layout(push_constant) uniform Push { vec4 tune; } pc;         // x opacity, y fade range (WU), zw render extent
>
> // ... inside main(), after 'a' is computed for either class:
> float soft = clamp((viewDist(texture(sceneDepth, gl_FragCoord.xy / pc.tune.zw).r) - vViewDist) / pc.tune.y, 0.0, 1.0);
> a *= soft;
> outColor = vec4(vLit * a, a);                // additive: rgb is what gets added
> ```
>
> **5. C++ plumbing** (`SpraySystem.cpp`):
>
> - `createDrawDescriptors`: add binding 1, a combined image sampler, fragment stage. Write the `Img::HdrDepth`
>   view with layout `VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL`. The view changes on resize, so the set
>   must be rewritten in `recreate`, and it must be per frame in flight if the depth image is (the framebuffers
>   already take `depthViews[i]`). Use `vkx::make_pool`, `vkx::allocate_sets` and `vkx::make_sampler` (nearest
>   filter, clamp).
> - `record_draws`: `Vec4 tune(m_opacity, util::units::m(0.3f), float(m_extent.width), float(m_extent.height));`
>   The block is still one `Vec4`, 16 bytes.
> - The push range stage flags stay fragment-only.
>
> Reading the depth while it is bound as the pass's depth attachment is allowed here because the attachment is in
> a read-only layout and the pipeline has depth writes off. Run the validation build of task 02 to confirm.
>
> **6. Tunables.** Add `sprayAirborne` (0.1, range 0.02-0.3) and `spraySoftRange` (300 WU, range 50-1000) as
> lines in `src/debug/Tunables.def`, and append them to `docs/rain/tuning-notes.md`.

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| Unlit constant colour (today) | Cheapest | Wrong at night; cannot be backlit | Never for the night look |
| Per-vertex lighting, all lights (the Solution) | One colour per particle; follows lamps and beams; no new pass | Vertex cost grows with light count times particles; no shadowing, so spray glows behind walls | Now, with one car's 4096 particles |
| Per-vertex with a short nearest-lights list | Bounded cost for traffic | Needs the list from task 06; popping when the list changes | When several cars have plumes |
| Per-pixel lighting | Smooth gradient inside a large puff | Multiplies the overdraw cost by the light loop | Only for a few very large billboards |
| Soft particles (the Solution) | Removes hard cut lines; one texture read | One more binding; depth must be readable | Always for quads near the ground |
| Emitter array in the sim (the Solution) vs round-robin | All wheels emit every frame; already written for debug | Changes three release shader hashes | Now; the code exists |

**Overdraw.** Additive blending touches every covered pixel once per quad. Mist puffs are about 0.45 m and grow
by 2.2 times; from the bumper camera a few hundred can cover the screen. Measure before tuning. Levers, cheapest
first: smaller or fewer mist particles, a lower-resolution spray target, a cap on quad size in pixels.

**Tiers for traffic** (rain guide chapter 8, a plan, not built here): your car and the two or three nearest get
compute particles, lit and soft. Mid-distance cars get one stretched, animated billboard each, lit by the same
function. Far cars get nothing; rain fog covers it. When the camera is inside a plume, do not draw more
particles: shift the fog colour toward the spray colour and pull the fog in, as MotoGP did. This task unblocks
task 29.

## Pattern in play

**One lighting function, many callers.** Streaks, splashes and spray all scatter light the same way, so they
call one function (task 07) instead of three copies. That is the single-source-of-truth idea again, this time
for behaviour. The second idea is **promote by deleting guards**: the debug build was the proving ground, and
shipping means removing `#ifdef SWISH_DEBUG_UI` consistently across a struct and its shader mirrors, as batches
4A/4B did for the look (see the note in [CLAUDE.md](../../CLAUDE.md)). The third is **measure, then change** for
overdraw.

## Pitfalls

- Removing the guard from the C++ struct but not the GLSL block (or the reverse) shifts every field after it.
  The sim will still run and produce nonsense.
- `spray.vert` writes `vMist` only under the debug guard, and returns early for dead particles before writing
  it. Give every output a value on every path.
- The spray pass binds set 0 from the caller. If the light list lives in another set or binding, the spray
  pipeline layout must include it or validation will complain at draw time.
- The depth view is per frame in flight and is recreated on resize. A single descriptor set written once at
  init will sample a destroyed view after the first resize.
- A soft range that is too large erases droplets near the road. Start at 0.3 m.
- Forgetting pre-exposure makes spray thousands of times too bright or black. Compare with a lit wall next to it.
- Task 15 fixes a race on the particle buffer. Do this task after it, or you will chase flicker that is not yours.

> [!question] Interview nugget: Hudson River Trading
> "Vertex work is 4096 times 6 times 72 light evaluations, yet the pass is slow only from the bumper camera. Where does the time go?" Your own two GPU timings answer it; a guessed answer about vertex cost does not survive the follow-up.

## Resources

- **Fundamentals (read before any summary):** [Giesen, A trip through the graphics pipeline](https://fgiesen.wordpress.com/2011/07/09/a-trip-through-the-graphics-pipeline-2011-index/), [VkImageLayout](https://docs.vulkan.org/refpages/latest/refpages/source/VkImageLayout.html), [cppreference: definitions and the ODR](https://en.cppreference.com/w/cpp/language/definition)

- Rain guide, chapter 8 "Tyre spray": [swish-rain-guide.pdf](../../docs/rain/guide/swish-rain-guide.pdf); source
  [tex/s8.tex](../../docs/rain/guide/tex/s8.tex). Mass flow, the lit-particle listing, the tier decision.
- [docs/rain/guide/README.md](../../docs/rain/guide/README.md), sections 5 and 6.
- Shawn Hargreaves, [MotoGP: spray and wakes](https://www.shawnhargreaves.com/blog/motogp-spray-and-wakes.html)
  (fog instead of more particles inside a plume).
- Gaylard, Kirwan and Lockerby, [Surface contamination of cars: a review](https://wrap.warwick.ac.uk/86801/7/WRAP-surface-contamination-cars-Kirwan-2017.pdf)
  (droplets against mist; cited in the tuning notes).
- What was tried: [docs/rain/tuning-notes.md](../../docs/rain/tuning-notes.md), "Spray v2".
- Audit [SH-10 and SH-07](../../docs/audit/shaders-lighting-and-weather/README.md).
- Vulkan specification, image layouts (read-only depth as attachment and sampled image):
  <https://docs.vulkan.org/spec/latest/index.html>.
- Goldens: [tests/golden/README.md](../../tests/golden/README.md).

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)

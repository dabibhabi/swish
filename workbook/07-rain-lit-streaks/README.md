# 07. Lit rain streaks

> **Kind:** 🌧 rain (RN2) · **Effort:** 1-2 days (estimate) · **Needs:** 05 (night rain sky), 06 (forward light list) ·
> **Audit ids:** [SH-10](../../docs/audit/shaders-lighting-and-weather/README.md) (the rain part of it)
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `shaders/rain.frag:64-69` and `shaders/rain.vert:14-19` and find why a streak cannot follow the camera exposure.
> - [ ] **Measure:** the eight snapshots (rain 0 and 1.0, noon and midnight, chase and hood), the Rain pass time, and $p_{HG}$ at 0, 90 and 180 degrees by hand.
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** each streak takes its brightness from sky light and the nearest lights, depending on the viewing angle, pre-exposed.
> - [ ] **Done-check:** midnight at rain 1.0: streaks near invisible in the dark, visible in the headlights, brightest round lamps.
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

Every rain streak in Swish is painted with the same pale blue, at noon and at midnight, next to a lamp and in
the dark. Real drops have no colour of their own. A drop is a tiny glass marble: it shows the light around it.

Think of dust in a cinema. You only see it inside the projector beam, and it is far brighter when you look
*toward* the projector than when you look along the beam from behind it. Rain does the same. This task makes
each streak take its brightness from the sky level and from the few nearest lights, and makes that brightness
depend on the angle between the light and your eye.

## Why it matters

Today the streak colour is added straight into the HDR image with no link to the exposure. At night the camera
opens up by several stops and the streaks glow like neon (audit SH-10: "glow radioactively at night"). After
this task rain is nearly invisible in the dark between lamps, sparkles faintly in your own headlights, and
flares round street lamps and oncoming lights. This is gap 2 in the rain guide and the step that makes night
rain read as rain.

## What exists today

| File | What is there now |
|---|---|
| [rain.frag:64-69](../../shaders/rain.frag) | `vec3 color = vec3(0.72, 0.82, 0.97);` then `outColor = vec4(color * alpha * 1.15, alpha)`. No light, no exposure |
| [rain.vert:14-19](../../shaders/rain.vert) | Includes `camera.glsl` **without** `CAMERA_UBO_WEATHER`, so it cannot see `camera.weather`. `RainUBO` has two rows |
| [rain.vert:56-65](../../shaders/rain.vert) | `vel` and `worldPos`: the world position of the drop (the head of the streak) |
| [rain.vert:85-93, 107](../../shaders/rain.vert) | `len`: the streak trails behind the head by this much. `fragAlpha` is set on 107 |
| [RainSystem.h:21-24](../../src/renderer/RainSystem/RainSystem.h) | `struct RainUBO { Vec4 windAndTime; Vec4 params; }`. The comment says `params.z` is a drop speed; the shader reads it as the rain rate |
| [RainSystem.cpp:52-55, 142-153](../../src/renderer/RainSystem/RainSystem.cpp) | `beginFrame` reads `u.tune` under `SWISH_DEBUG_UI`. The UBO is filled twice, once per layer (near and far) |
| [RainSystem.cpp:405-407, 440-444](../../src/renderer/RainSystem/RainSystem.cpp) | Layout `{cameraSetLayout, m_rainLayout}`; depth test on, depth write off, `additiveBlending = true` |
| [RainSystem.cpp:156-157](../../src/renderer/RainSystem/RainSystem.cpp) | `record_draws` returns at once when intensity is under 0.001. Rain 0 draws nothing |
| [camera.glsl:21-23](../../shaders/common/camera.glsl) | `weather`: `.y` sky nits, `.z` pre-exposure, `.w` metres per world unit |
| [lighting.frag:797-822](../../shaders/lighting.frag) | The deferred spot loop: the cone `smoothstep(cosOut, cosIn, ...)`, the low-beam cutoff (813), distance in **metres** (814), the range window (816-817), lux (818) |
| [CarLights.h:50-56](../../src/scene/Entity/CarLights.h) | One headlight: 1200 lm, range 60 m, 12 and 28 degree half-angles. Candela is lumens / pi, about 382 cd |
| [RainPhysics.h:15-32](../../src/renderer/RainSystem/RainPhysics.h) | The CPU twins of the GLSL rain formulas, tested in `tests/test_rain.cpp` |
| `shaders/common/forward_lights.glsl` | Does not exist until you finish task 06. Its solution puts a block `fwd` at set 0, binding 2: `ambient` (already pre-exposed), `count`, eight `ForwardLight` rows in the spot-light shape |

## Measure first

Capture before any edit, with `scripts/arch/snap.sh` (`SWISH_TOD=2` noon, `5` midnight; `SWISH_CAMERA=chase` and `hood`):

1. Rain 1.0 at noon and at midnight, both cameras. Rain 0 at both times. Eight files.
2. From task 01: the Rain pass GPU time at rain 1.0.
3. By hand, on paper: $p_{HG}$ for $g = 0.8$ at 0, 90 and 180 degrees. You should get 3.58, 0.0136 and 0.0049.

Write the prediction: "At midnight the streaks between lamps will almost vanish. Streaks round a street lamp
will be the brightest, and brighter on the far side of the lamp than on my side. Streaks in my own headlights
will be faint. Noon will look the same as before."

## Your task

1. Add a phase function. Henyey-Greenstein:

   $$p_{HG}(\theta; g) = \frac{1}{4\pi}\,\frac{1-g^2}{\left(1+g^2-2g\cos\theta\right)^{3/2}}$$

   and the two-lobe mix from the guide, $p = 0.9\,p_{HG}(\theta;0.8) + 0.1\,p_{HG}(\theta;-0.3)$. $\theta$ is the
   angle between the direction the light travels and the ray from the drop to the eye. Write a CPU twin and
   test it.
2. In `rain.vert`, compute one light value per streak: the ambient term from task 06 plus the sum over the
   forward lights of illuminance times phase. Use the same cone, the same range window and the same metre
   units as the deferred spot loop.
3. Pass it to `rain.frag` and use it in place of the constant colour.
4. Make every term pre-exposed, so the streaks follow the camera exposure like everything else.
5. Add tunables: a gain for the lights, a gain for the ambient part, $g$, and the back-lobe weight.

## Done when

- [ ] Midnight, rain 1.0: streaks are near invisible in the dark, visible in the headlight beams, brightest
      round lamps. Screenshot saved next to the "before".
- [ ] Noon, rain 1.0: within tuning distance of the "before" screenshot.
- [ ] Rain 0 looks the same as before at both times (it must: nothing is drawn).
- [ ] Temporary check, then revert: force $g = 0$. The glow round a lamp becomes even on all sides. Force
      $g = 0.9$: it bunches up on the far side.
- [ ] `make test` passes with your new cases: 3.58, 0.0136, 0.0049, and the integral over the sphere equal to 1.
- [ ] Rain pass GPU time within noise of the baseline, and no new messages in the validation build (task 02).
- [ ] `release_spv.sha256` fails for `rain.vert.spv` and `rain.frag.spv` only. That is intended: say so in the
      changelog, then update those hashes. Do not regenerate goldens for any other reason
      ([tests/golden/README.md](../../tests/golden/README.md)).

## Think about it first

1. The streaks are drawn with `src = ONE, dst = ONE`. What does a streak with zero light look like? Can an
   additive streak ever make the picture darker?
2. `Img::Hdr` holds light times `camera.weather.z`. The composite multiplies by the exposure later. What
   happens at night to a colour that skipped the first multiply?
3. A light gives candela. What do you divide by to get lux at the drop, and in which unit must that distance
   be? What is the size of the mistake if you use world units?
4. You are in the chase camera behind the car. What is $\theta$ for rain in your own headlight beam, roughly?
   Which of your three numbers applies? Now do the same for a lamp ahead of you.

> [!question] Interview nugget: Two Sigma, IMC
> "Show that Henyey-Greenstein integrates to 1 over the sphere. What is the mean cosine of the scattering angle, and why is it g?" You can do the substitution at a whiteboard only if you once did it on paper yourself.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - `rain.vert` lines 14-19 (includes and UBO), 65 (`worldPos`), 86 (`len`); `rain.frag` lines 18-20 and 64-69.
> - `lighting.frag` lines 797-822: the cone, the cutoff, metres, the window.
> - `camera.glsl` line 21: the define that adds `weather` to the block.
> - `forward_lights.glsl` from task 06, and `fwd.ambient`.
> - `RainUBO` in `RainSystem.h`, and both fills in `RainSystem.cpp` near line 142.
> - `RainPhysics.h` and `tests/test_rain.cpp` for the CPU twin; `Tunables.def`, the `"wet"` group near line 56.
> - Rain guide chapter 3, equation for $p_{HG}$ and the listing "a lit streak".

> [!hint]- Hint 2: the approach
>
> Work in real units all the way. A light has an intensity $I$ in candela. At a drop $d$ metres away the
> illuminance is $E = I / d^2$ lux, times the spot cone, times the range window. The drop sends a fraction of
> that toward the eye: $L = E \cdot p(\theta)$, in cd/m². Multiply by the pre-exposure. One artistic gain
> stands for "how much water is in one streak".
>
> The ambient part needs no phase function. Light that arrives evenly from every direction is scattered evenly
> too, because the phase function integrates to 1. Task 06 already hands you that value pre-exposed and tinted
> with today's streak colour, so daytime rain keeps its look.
>
> Do it per vertex, at the middle of the streak. All four corners of one quad get the same value.
> Order of work: the CPU twin and its test; a shared GLSL header (tasks 16 and 17 will include it); the define
> and the new output in `rain.vert`; one line in `rain.frag`; the UBO row and tunables. Look after each step.

> [!hint]- Hint 3: a snippet for the hard part
>
> The sign of the cosine is the usual mistake. `l` points from the drop **to** the light, so the light travels
> along `-l`. `V` points from the drop to the camera.
>
> ```glsl
> // (not compiled) c = +1 when the light shines through the drop straight at the camera.
> const float kInv4Pi = 0.07957747;  // 1 / (4 pi)
> float phaseHG(float c, float g) {
>     float d = max(1.0 + g * g - 2.0 * g * c, 1.0e-4);
>     return kInv4Pi * (1.0 - g * g) / (d * sqrt(d));
> }
> float phaseRain(float c, float g, float back) { return mix(phaseHG(c, g), phaseHG(c, -0.3), back); }
>
> // inside the loop over fwd.lights:
> vec3  toL = s.positionRange.xyz - P;
> float dWu = length(toL);
> vec3  l   = toL / max(dWu, 0.001);
> float c   = dot(-l, V);                      // not dot(l, V)
> float dM  = dWu * camera.weather.w;          // metres. Dividing by WU squared is wrong by a factor of 10^6
> ```
>
> Check: `phaseRain(c, 0.8, 0.1)` is 3.23, 0.0186 and 0.0255 at `c` = 1, 0 and -1. The back lobe lifts the last
> one five-fold. That is the faint sparkle in your own beams.

> [!question] Interview nugget: D. E. Shaw, Jane Street
> "Your numerical check of that integral comes out 2 percent low at g = 0.8. Is it the step count, the endpoints or the sharp peak? How do you find out?" A test you wrote and watched fail teaches you where quadrature breaks; a pasted one just passes.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> **1. CPU twin** in `src/renderer/RainSystem/RainPhysics.h`, so a test can pin the numbers.
>
> ```cpp
> // Henyey-Greenstein, 1/sr. c = cos(light travel, ray to the eye). GLSL copy: shaders/common/scatter.glsl.
> inline float phase_hg(float c, float g) {
>     constexpr float kInv4Pi = 0.07957747f;  // this header is std-only (see the note in task 05)
>     const float     d       = std::max(1.0f + g * g - 2.0f * g * c, 1.0e-4f);
>     return kInv4Pi * (1.0f - g * g) / (d * std::sqrt(d));
> }
> ```
>
> Test in `tests/test_rain.cpp`: 3.58, 0.0136 and 0.0049 at `c` = 1, 0, -1 with `g` = 0.8 (`Approx`, 1 % margin),
> and a sum over 2000 steps of $2\pi\,p(\cos\theta)\sin\theta\,\Delta\theta$ equal to 1 within 1 %.
>
> **2. Shared GLSL**, new file `shaders/common/scatter.glsl`. Tasks 16 and 17 include it too.
>
> ```glsl
> // scatter.glsl -- light that water in the air sends to the eye (rain streaks; later splashes and spray).
> // The includer must #define CAMERA_UBO_WEATHER before its first #include of camera.glsl.
> #ifndef SWISH_SCATTER_GLSL
> #define SWISH_SCATTER_GLSL
> #include "camera.glsl"
> #include "forward_lights.glsl"
>
> const float kInv4Pi = 0.07957747;  // 1 / (4 pi)
> float phaseHG(float c, float g) {
>     float d = max(1.0 + g * g - 2.0 * g * c, 1.0e-4);
>     return kInv4Pi * (1.0 - g * g) / (d * sqrt(d));
> }
> float phaseRain(float c, float g, float back) { return mix(phaseHG(c, g), phaseHG(c, -0.3), back); }
>
> // Pre-exposed radiance scattered to the eye from the forward lights. V = unit vector from P to the camera.
> vec3 scatterLights(vec3 P, vec3 V, float g, float back) {
>     vec3 L = vec3(0.0);
>     for (uint i = 0u; i < fwd.count.x; ++i) {
>         vec3  toL  = fwd.lights[i].positionRange.xyz - P;
>         float dWu  = length(toL);
>         vec3  l    = toL / max(dWu, 0.001);
>         vec3  axis = fwd.lights[i].directionCosOuter.xyz;
>         // Same cone and low-beam cutoff as lighting.frag:812-813. A point light has cosOuter -2: cone = 1.
>         float cone = smoothstep(fwd.lights[i].directionCosOuter.w, fwd.lights[i].params.x, dot(-l, axis));
>         if (fwd.lights[i].params.y > 0.5) cone *= mix(1.0, 0.06, smoothstep(-0.01, 0.03, (-l).y - axis.y));
>         float win = clamp(1.0 - pow(dWu / fwd.lights[i].positionRange.w, 4.0), 0.0, 1.0);
>         float dM  = dWu * camera.weather.w;
>         // 0.5 m floor: one streak right at a lamp head must not become a white bar.
>         float lux = fwd.lights[i].colorIntensity.a * cone * win * win / max(dM * dM, 0.25);
>         L += fwd.lights[i].colorIntensity.rgb * (lux * camera.weather.z) * phaseRain(dot(-l, V), g, back);
>     }
>     return L;
> }
> #endif
> ```
>
> Why a shared header: the cone and window now exist twice (here and in `lighting.frag`); splash and spray
> copies would drift. Why 0.25: a surface cannot sit inside a lamp, a rain drop can.
>
> **3. `rain.vert`.** Replace the include on line 14 and widen the UBO:
>
> ```glsl
> #define CAMERA_UBO_WEATHER
> #include "camera.glsl"
> #include "scatter.glsl"
> layout(set = 1, binding = 0) uniform RainUBO {
>     vec4 windAndTime;
>     vec4 params;
>     vec4 light;        // x = light gain, y = HG g, z = back-lobe weight, w = ambient gain
> } rain;
> layout(location = 3) out vec3 fragLight;
> ```
>
> and at the end of `main`:
>
> ```glsl
>     // One value per streak, at its middle (the head is worldPos; the tail trails by len against vel).
>     vec3 mid  = worldPos - normalize(vel) * (0.5 * len);
>     vec3 V    = normalize(camera.camPos.xyz - mid);
>     fragLight = fwd.ambient.rgb * rain.light.w                                    // even light: no phase term
>               + scatterLights(mid, V, rain.light.y, rain.light.z) * rain.light.x;
> ```
>
> `fwd.ambient` is already pre-exposed (task 06). Do not multiply it by `camera.weather.z` again.
>
> **4. `rain.frag`.** Add `layout(location = 3) in vec3 fragLight;` and replace lines 64-69 with
> `outColor = vec4(fragLight * alpha * 1.15, alpha);`. The `1.15` stays so noon rain matches the "before" shot.
>
> **5. C++.** In `RainSystem.h` add `Vec4 light;` as the third row of `RainUBO`, fix the stale `params.z`
> comment, and add `static_assert(sizeof(RainUBO) == 48, "std140: three vec4 rows, mirrors rain.vert");`. Add a
> member `Vec4 m_light{1.0f, 0.8f, 0.1f, 1.0f};`. In `beginFrame`, outside the `#ifdef` (the renderer's `tune()`
> returns its `DebugParams` in both builds, so release gets the defaults):
>
> ```cpp
> m_light = Vec4(u.tune.rainLitGain, u.tune.rainPhaseG, u.tune.rainBackLobe, u.tune.rainAmbientGain);
> ```
>
> Where the two UBOs are filled (line 142 on): `ubo.light = m_light;` and `farUbo.light = m_light;`. The
> descriptor range already uses `sizeof(RainUBO)`, so nothing else changes.
>
> **6. Tunables**, `src/debug/Tunables.def`, in the `"wet"` group:
>
> ```cpp
> TUNE_F(rainLitGain, "wet", "rain_lit_gain", 1.0f, 0.0f, 20.0f, "Rain: gain on local lights", "%.2f", 2, NOPUSH, NOREL)
> TUNE_F(rainAmbientGain, "wet", "rain_ambient_gain", 1.0f, 0.0f, 4.0f, "Rain: gain on sky light", "%.2f", 2, NOPUSH, NOREL)
> TUNE_F(rainPhaseG, "wet", "rain_phase_g", 0.8f, 0.0f, 0.95f, "Rain: forward scatter g", "%.2f", 2, NOPUSH, NOREL)
> TUNE_F(rainBackLobe, "wet", "rain_back_lobe", 0.1f, 0.0f, 0.5f, "Rain: back lobe weight", "%.2f", 2, NOPUSH, NOREL)
> ```
>
> **A sanity number.** Headlight 382 cd, a drop 5 m ahead: $E = 382/25 = 15$ lux; seen from behind $p = 0.0255$,
> so $L = 0.39$ cd/m² before the alpha. A 1 300 cd street lamp 8 m beyond a drop, seen through it:
> $20 \times 3.2 = 65$ cd/m². That 170-fold gap between the two cases is the whole look.
>
> Unsure: whether 1.0 is the right light gain. Tune it at midnight; record it in the tuning notes.

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| Only multiply the constant by `camera.weather.y * camera.weather.z` (SH-10's "smallest fix") | Two lines. Kills the night glow today | Rain is then black at night, lamps or not | As a stop-gap if task 06 is not done |
| Per vertex, forward light list, phase function (Solution) | About 8192 x 2 streaks x 8 lights in the vertex stage: cheap. Shared with splashes and spray | One value per streak; a long streak crossing a beam edge is all-or-nothing | The default. The guide recommends it |
| Per pixel in `rain.frag` | Correct along the streak | Runs on every covered pixel of additive overdraw; needs the lights in the fragment stage | Close-up hero streaks only |
| Precomputed streak textures (Garg and Nayar's database) | The most real streak shapes under any light angle | A texture set to make and index; a new asset pipeline | A later polish pass, not now |

The Solution uses the second row. It costs one new header and one UBO row, fixes SH-10 for rain, and leaves a
function that tasks 16 and 17 call without change.

## Pattern in play

**A CPU twin with a test, for a formula that lives in a shader.** GLSL cannot be unit-tested here, so the same
function is written once in C++ (`phase_hg`), pinned by numbers, and the shader copy says "keep in step". Swish
already does this in [RainPhysics.h](../../src/renderer/RainSystem/RainPhysics.h) for the drop sizes in
`rain.vert`, and in [SkyVisibility.h](../../src/utils/light/SkyVisibility.h) for the roof loop in
`lighting.frag`. The second idea is **physical units end to end**: candela, metres, lux, cd/m², then one
pre-exposure. Every constant you avoid is a slider you do not have to retune at each time of day. See
[DESIGN_PATTERNS.md](../../docs/DESIGN_PATTERNS.md), section 5.

## Pitfalls

- `dot(l, V)` instead of `dot(-l, V)`. The picture still looks plausible, with the bright side of each lamp
  halo on the wrong side. Do the $g = 0.9$ check.
- Distance in world units. $1/d^2$ is then a million times too small and nothing lights up.
- Forgetting `#define CAMERA_UBO_WEATHER`. The shader does not compile (`weather` is not a member), which is
  the lucky case. The define must come before the first include of `camera.glsl`, even an indirect one.
- Turning the gain up until your own beams look dramatic. They should be faint. Check a lamp ahead first.

> [!question] Interview nugget: NVIDIA, AMD
> "Per vertex costs 8 lights times 4 corners times 16 384 quads. Per pixel costs 8 lights times covered pixels times overdraw. Estimate both at 1080p and pick one." Your own task 01 numbers, before and after, are the answer you can defend.

## Resources

- **Fundamentals (read before any summary):** [PBR Book: phase functions](https://pbr-book.org/4ed/Volume_Scattering/Phase_Functions), [PBR Book: transmittance](https://pbr-book.org/4ed/Volume_Scattering/Transmittance), [Real-Time Rendering resources](https://www.realtimerendering.com/), [Giesen: A trip through the graphics pipeline](https://fgiesen.wordpress.com/2011/07/09/a-trip-through-the-graphics-pipeline-2011-index/)
- Rain guide, chapter 3 "Falling rain" (why a drop is bright, the phase function, the lit-streak listing, the
  per-vertex decision): [swish-rain-guide.pdf](../../docs/rain/guide/swish-rain-guide.pdf), source
  [tex/s3.tex](../../docs/rain/guide/tex/s3.tex). Plain version and the maths table:
  [guide README](../../docs/rain/guide/README.md), sections 1, 5 and 6.
- Garg and Nayar, "Photorealistic rendering of rain streaks" (2006):
  <https://www.cs.columbia.edu/CAVE/publications/pdfs/Garg_TOG06.pdf>, and "Vision and rain" (2007):
  <https://www.cs.columbia.edu/CAVE/publications/pdfs/Garg_IJCV07.pdf>.
- Akenine-Moller et al., *Real-Time Rendering*, 4th edition (the guide's reference for Henyey-Greenstein).
- Sources and what was checked: [research-notes.md](../../docs/rain/research-notes.md).
- Audit: [SH-10](../../docs/audit/shaders-lighting-and-weather/README.md).
- Units: [Photometry.h](../../src/utils/light/Photometry.h). Adding a tunable: [RECIPES.md](../../docs/RECIPES.md).

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)

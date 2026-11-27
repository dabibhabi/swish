# 16. Splashes in release

> **Kind:** 🌧 rain (RN6) · **Effort:** 2-3 days (estimate) · **Needs:** 07 (lit streaks), 14 (height-field puddles) ·
> **Audit ids:** SH-10
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `RainSystem.cpp` at line 73 and find the line that sets the splash road height
> - [ ] **Measure:** `make debug` heavy-rain shots on flat road, a ramp and the tunnel, at noon and midnight
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** release splashes on the true road surface, lit, roofed, scaled by flux, plus a wheel burst
> - [ ] **Done-check:** on a ramp the rings lie on the asphalt, and the tunnel has none
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

When a raindrop hits the road it throws up a tiny crown of water and a few smaller drops, for a few hundredths
of a second. Think of flicking water onto a hot pan: you do not see each drop land, you see the surface dancing.
Swish can already draw these splashes, but only in the debug build, on an invisible flat sheet at the car's
height, and in one fixed colour. This task puts them on the real road surface, lights them with the street lamps
and headlights, stops them under bridges, and adds one big event: a burst of water when a wheel drives into a
puddle.

## Why it matters

Standing water with ripples looks wet. Standing water with splashes looks **rained on**. At night, lit from
behind, splashes are one of the strongest rain cues there is. Today the release build has none. The debug ones
float or sink on ramps and embankments (the code says so itself), appear inside the tunnel, and glow the same
blue-white at midnight as at noon (audit SH-10).

## What exists today

| File | What is there now |
|---|---|
| [src/renderer/RainSystem/RainSystem.cpp](../../src/renderer/RainSystem/RainSystem.cpp) lines 73-83 | Debug only. Fills `m_splashPush` from 13 tunables. Road height is `u.carPosition.y + splashRoadOffset`: a flat plane. The comment at line 75 names the shortcut |
| same file, lines 107-109, 205-216 | Debug only. Creates the splash pipeline; draws `kSplashCells * kSplashSubs` instances with no vertex buffers |
| same file, lines 449-467 | `createSplashPipeline`: camera set 0 only, push range from `vkx::push_range<SplashPush>`, additive, depth test on, depth write off |
| [src/renderer/RainSystem/RainSystem.h](../../src/renderer/RainSystem/RainSystem.h) lines 37-48, 130-136 | Debug only. `SplashPush` (four `Vec4`, 64 bytes), grid 64 by 64 cells, 5 instances per cell. `d.zw` are unused |
| [shaders/rain_splash.vert](../../shaders/rain_splash.vert) lines 47-60, 67-74, 79-90 | Stateless splashes: a world-snapped cell grid, one firing per period with a hashed chance. Ring radius `R (1 - exp(-t / tau))`. Droplets on ballistic arcs. Everything sits at `pc.a.y` |
| [shaders/rain_splash.frag](../../shaders/rain_splash.frag) lines 22-34 | Ring or dot from packed weights. Constant colour `vec3(0.72, 0.82, 0.97)` |
| [src/debug/Tunables.def](../../src/debug/Tunables.def) lines 65-77 | The 13 `rain_splash` tunables, all `NOPUSH, NOREL` |
| [src/renderer/RainSystem/RainPhysics.h](../../src/renderer/RainSystem/RainPhysics.h) lines 15-32 | `marshall_palmer_lambda(R)`, `gunn_kinzer_speed(D)`, `intensity_to_rain_rate` |
| [src/scene/Corridor/CorridorAlignment.h](../../src/scene/Corridor/CorridorAlignment.h) lines 142, 167-170 | `project(x, z, hint, s, lateral)` and `surface_y(s, lateral)`: the true carriageway height with bank and crossroad dip |
| [src/renderer/Passes/IRenderPass.h](../../src/renderer/Passes/IRenderPass.h) lines 91-102 | `FrameUpdate`: what a pass may read each frame. It has `carPosition` but nothing about the road surface. In release `tune` holds `DebugParams{}` defaults |
| [src/renderer/SpraySystem/WheelSpray.h](../../src/renderer/SpraySystem/WheelSpray.h) lines 69-94 | Per-wheel spray rate from wetness and standing water. No burst, no memory of the last frame |
| [src/core/App/App.cpp](../../src/core/App/App.cpp) lines 390-411 | Debug only. Samples the puddle under each wheel contact (`get_wheel_contact_world`) and feeds the spray emitters |
| [tasks/rain-splash-owner-todo.md](../../tasks/rain-splash-owner-todo.md) | Owner checks from the first splash round that are still open: ring size, ramps, night brightness |

`rain_splash.vert.spv` and `rain_splash.frag.spv` are not in `tests/golden/release_spv.sha256` today, because
release never loads them.

## Measure first

1. `make debug`, heavy rain, screenshots with `scripts/arch/snap.sh`: flat mainline, a ramp or viaduct, and inside
   the tunnel. Noon and midnight (`SWISH_TOD=2`, `SWISH_TOD=5`). Note where splashes float, sink or should not exist.
2. `make run` (release), same shots: confirm no splashes.
3. GPU time of the Rain pass from the task 01 table, rain 0 and rain 1.0.
4. Count: with the defaults (cell 600 WU, density 0.5, period 0.6 s, life 0.35 s), how many splashes per square
   metre are alive at once? Work it out on paper before you look.

Prediction to write down: "After this change, on the viaduct ramp the rings lie on the road; at midnight they
are visible only near lamps and in the headlight beams; the tunnel has none."

## Your task

1. Draw splashes in the release build. Keep the tunables debug-only; release uses their defaults.
2. Place each splash at the true road height from the corridor alignment, not at the car's height.
3. Light them with the function you wrote in task 07, so they follow lamps, headlights and time of day.
4. Do not spawn a splash where the roof test of task 13 says "covered".
5. Scale the number of splashes with the impact flux, so heavy rain looks busier than drizzle:

   $$\Phi(D_0) = N_0\left[\frac{9.65\,e^{-\Lambda D_0}}{\Lambda} - \frac{10.3\,e^{-(\Lambda + 0.6) D_0}}{\Lambda + 0.6}\right],
   \qquad N_0 = 8000,\quad \Lambda = 4.1\,R^{-0.21}$$

6. Make the ring spread at a believable speed. No ring on water travels slower than the capillary-wave minimum

   $$c(\lambda) = \sqrt{\frac{g\lambda}{2\pi} + \frac{2\pi\gamma}{\rho\lambda}}, \qquad
   c_\text{min} = \left(\frac{4 g \gamma}{\rho}\right)^{1/4} \approx 0.23\ \text{m/s}$$

7. Add a wheel-in-puddle burst: when the pool depth under a wheel contact (task 14) rises past a threshold,
   throw a short burst from that wheel.

## Done when

- [ ] `make run` shows splashes in heavy rain and none at rain 0
- [ ] On a ramp or banked curve the rings lie on the asphalt (screenshot from the side camera)
- [ ] At midnight splashes are bright near lamps and in the beams, dim between (two screenshots)
- [ ] No splashes inside the tunnel or under an overpass
- [ ] Rain 0.35 has visibly fewer splashes than rain 1.0, and the ratio is close to $\Phi(R{=}8.75)/\Phi(R{=}25)$
- [ ] Driving one wheel through a pool at 20 m/s throws a burst from that wheel only
- [ ] A new unit test for the flux function and one for the burst trigger pass in `make test`
- [ ] Rain 0 looks the same as before
- [ ] `tests/golden/release_spv.sha256` gains two entries (`rain_splash.vert.spv`, `rain_splash.frag.spv`).
      This is an intended change: record it in the changelog. Do not regenerate goldens just to pass
- [ ] Rain pass GPU time at rain 1.0 is within the budget you wrote down (Lagarde reports 0.33 ms on a PlayStation 3)

## Think about it first

1. The splash grid is 64 cells of 0.6 m, about 38 m across. Over that distance, how wrong is "one flat plane"
   on a 4 % grade? On a crest? Which is the cheapest description of the road that is good enough?
2. A renderer pass must not call scene code, and scene code must not call Vulkan. Who should compute the road
   height, and how does the number reach `RainSystem`?
3. At 25 mm/h about 2500 visible drops hit each square metre every second. Why must you **not** draw that many,
   and what should the count be proportional to instead?
4. The crown ring today grows as $R(1 - e^{-t/\tau})$ and stops. After what time is its speed below 0.23 m/s?
   Is the crown a wave at all, or thrown water? What should happen after the crown?
5. For the wheel burst, why trigger on the **rising edge** of pool depth and not on "depth is above the
   threshold"?

> [!question] Interview nugget: Two Sigma, D. E. Shaw
> "Each cell fires with probability p per period. What is the mean and variance of splashes alive per square metre, and which distribution is it?" Deriving `chance` yourself is the only way the variance question does not stall you.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - Every `#ifdef SWISH_DEBUG_UI` around the word "splash": `RainSystem.h` 37-48, 100-102, 130-136;
>   `RainSystem.cpp` 73-83, 107-109, 205-216, 230-239, 449-467.
> - The flat plane: `RainSystem.cpp` line 79, and `pc.a.y` in `rain_splash.vert` lines 60, 71, 85.
> - The road height: `CorridorAlignment::surface_y` (line 167) and `project` (line 142).
> - Where `FrameUpdate` is built: `src/renderer/Renderer/Renderer.cpp` line 269.
> - The spawn chance: `pc.a.w` in `rain_splash.vert` line 57.
> - The fixed colour: `rain_splash.frag` line 33.
> - The wheel contact and puddle sample: `App.cpp` 397-402, `WheelSpray.h` 69.
> - The existing spray tests: `tests/test_wheel_spray.cpp`.

> [!hint]- Hint 2: the approach
>
> Do it in five small steps and look after each.
>
> 1. **Promote.** Remove the debug guards around the splash pipeline, push block and draw. Leave the tunables
>    debug-only: in release `u.tune` already carries the defaults. Run release, see splashes on the flat plane.
> 2. **Height.** The splash field is small, so describe the road under it as a tilted plane: a height at the
>    camera and two slopes. Compute those three numbers on the CPU from `surface_y` and pass them through
>    `FrameUpdate` into the two unused floats of the push block. The shader evaluates the plane per splash.
> 3. **Light.** Compute the lit colour per vertex with the task 07 function, at the splash centre, and pass it to
>    the fragment shader in place of the constant.
> 4. **Roof and count.** In the vertex shader, cull a splash when the roof test says covered. On the CPU, turn
>    rain rate into a spawn chance through $\Phi$.
> 5. **Burst.** Keep last frame's pool depth per wheel. On a rising edge, add a short boost to that wheel's spray
>    emitter. No new particle system.
>
> For the ring: keep the fast crown, then let the ring keep moving at a small constant speed so it never stalls.

> [!hint]- Hint 3: a snippet for the hard part
>
> The tangent plane. Three samples of the surface give a height and two world-space slopes.
>
> ```cpp
> // Scene side (it may use the corridor). Result: xyz = (y at centre, dy/dx, dy/dz), w = 1 when valid.
> // 'at' maps a station and lateral offset to world XZ; check the corridor mesh helpers for the real name.
> Vec4 road_plane_at(const CorridorAlignment& al, double s, float lateral, Vec3 centre) {
>     const float d  = util::units::m(4.0f);                       // sample spacing
>     const float y0 = al.surface_y(s, lateral);
>     const float ys = al.surface_y(s + d, lateral);               // along the road
>     const float yl = al.surface_y(s, lateral + d);               // across the road
>     const Vec3  ps = at(al, s + d, lateral) - centre;            // world offsets of the two samples
>     const Vec3  pl = at(al, s, lateral + d) - centre;
>     // Solve [ps.x ps.z; pl.x pl.z] * (gx, gz) = (ys - y0, yl - y0).
>     const float det = ps.x * pl.z - ps.z * pl.x;
>     if (std::abs(det) < 1e-3f) return Vec4(y0, 0.0f, 0.0f, 1.0f);
>     const float gx = ((ys - y0) * pl.z - ps.z * (yl - y0)) / det;
>     const float gz = (ps.x * (yl - y0) - (ys - y0) * pl.x) / det;
>     return Vec4(y0, gx, gz, 1.0f);
> }
> ```
>
> In the shader the height of a splash at `centre.xz` is `y0 + dot(grad, centre.xz - planeOrigin.xz)`.

> [!question] Interview nugget: Citadel Securities
> "You approximate a curved surface by a tangent plane over 38 m. Bound the height error on a crest of radius r." A plane you derived on paper comes with its error bound; a pasted one does not.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> Not compiled, not run. `litStreak` and `skyOpen` stand for the functions of tasks 07 and 13; use your names.
>
> **1. Flux to spawn chance** (`src/renderer/RainSystem/RainPhysics.h`, pure, testable):
>
> ```cpp
> // Drops larger than d0 (mm) hitting one square metre per second at rain rate R (mm/h). Guide eq. (flux).
> inline float impact_flux(float R, float d0 = 1.0f) {
>     const float L = marshall_palmer_lambda(R);
>     return 8000.0f * (9.65f * std::exp(-L * d0) / L - 10.3f * std::exp(-(L + 0.6f) * d0) / (L + 0.6f));
> }
>
> // Representative count: 'perM2' splashes alive per square metre at the reference rate, scaled by flux.
> inline float splash_spawn_chance(float R, float cellM, float periodS, float lifeS, float perM2, float refRate = 25.0f) {
>     if (R <= 0.0f) return 0.0f;
>     const float alive = perM2 * impact_flux(R) / impact_flux(refRate);    // splashes per m^2 alive at once
>     return std::clamp(alive * cellM * cellM * periodS / std::max(lifeS, 1e-3f), 0.0f, 1.0f);
> }
> ```
>
> Reason: each cell fires at most once per period and a splash lives `life` seconds, so the number alive per
> square metre is `chance * (life / period) / cell^2`. Solve for `chance`. Check: $\Phi(1\text{ mm}) \approx 2500$
> at 25 mm/h, so a test can pin `impact_flux(25.0f) == Approx(2510).epsilon(0.02)` and
> `impact_flux(25.0f, 0.0f) == Approx(6340).epsilon(0.02)`.
>
> With the default cell of 0.6 m, 2 splashes per m² saturates the chance at 1. To show more, shrink the cell
> (`splashCellSize`) rather than raising the chance.
>
> **2. Road plane into the pass.** Add one field to `FrameUpdate` (`IRenderPass.h` line 91):
>
> ```cpp
> Vec4 roadPlane = Vec4(0.0f);  // x = road y under the camera (WU), y = dy/dx, z = dy/dz, w = 1 when valid
> ```
>
> Fill it where `FrameUpdate` is built (`Renderer.cpp` line 269) from a value the scene pushed in, the same way
> the car position arrives. The scene computes it with `road_plane_at` from Hint 3. On a world with no corridor
> (the lab, the intro straight) leave `w = 0` and the pass falls back to the car height.
>
> **3. Pass side** (`RainSystem::beginFrame`, no debug guard):
>
> ```cpp
> const DebugParams& t = u.tune;  // release: DebugParams{} defaults
> const float rate     = intensity_to_rain_rate(m_intensity, kMaxRainRate);
> const float chance   = splash_spawn_chance(rate, util::units::to_m(t.splashCellSize), t.splashPeriod,
>                                            std::min(t.splashLife, t.splashPeriod), 4.0f * t.splashDensity);
> const float planeY   = (u.roadPlane.w > 0.5f ? u.roadPlane.x : u.carPosition.y) + t.splashRoadOffset;
> m_splashOn     = t.splashEnabled && chance > 0.0f;
> m_splashPush.a = Vec4(m_time, planeY, t.splashCellSize, chance);
> m_splashPush.b = Vec4(t.splashPeriod, std::min(t.splashLife, t.splashPeriod), t.splashRingRadius, t.splashRingTau);
> m_splashPush.c = Vec4(t.splashRingWidth, t.splashDropCount, t.splashDropSpeed, t.splashDropSize);
> m_splashPush.d = Vec4(t.splashBrightness, static_cast<float>(kSplashGrid), u.roadPlane.y, u.roadPlane.z);
> ```
>
> The push block stays four `Vec4` (64 bytes, a 16-byte multiple). The slopes use the two spare floats, so no
> layout change. `4.0f * splashDensity` keeps the default density of 0.5 meaning "2 per m² in heavy rain".
>
> **4. Vertex shader** (`rain_splash.vert`, the changed lines):
>
> ```glsl
> layout(location = 2) out vec3 vLit;                 // new: lit colour at the splash centre
>
> const float kRingCMin = 0.23 * 1000.0;              // WU/s: slowest wave on water (capillary minimum)
>
> // ... after 'jitter' is known:
> vec2  xz     = (vec2(wc) + jitter) * cs;
> float roadY  = pc.a.y + dot(pc.d.zw, xz - camera.camPos.xz);     // tangent plane under the camera
> vec3  centre = vec3(xz.x, roadY, xz.y);
> if (skyOpen(centre) < 0.5) { cull(); return; }                   // task 13: nothing lands under a roof
> vLit = litStreak(centre, normalize(camera.camPos.xyz - centre)); // task 07: same light as the streaks
>
> // crown ring: fast crown, then a ring that never stalls below the capillary minimum
> float r = pc.b.z * (1.0 - exp(-tl / pc.b.w)) + kRingCMin * tl;
>
> // droplets land on the plane, not on a constant height
> if (pos.y < roadY && tl > 0.02) { cull(); return; }
> ```
>
> `0.23 * 1000.0` is metres to WU. GLSL cannot include `Units.h`; if task 04 gave you a shared `kWuPerMetre`, use
> it here and for `kGravityWU` on line 27.
>
> **5. Fragment shader:** replace the constant colour with `vLit` and keep the alpha logic:
> `outColor = vec4(vLit * a, a);`. Blending stays additive.
>
> **6. Pipeline.** `createSplashPipeline` already uses `vkx::push_range<SplashPush>` and `pipeline::create_layout`.
> If the task 07 function needs the light list or the roof map, add those set layouts to the `create_layout` call
> in the same order the streak pipeline uses, and bind them before the draw. Then delete the debug guards listed
> in Hint 1, including the `(void)camSet;` branch.
>
> **7. Wheel burst** (`src/renderer/SpraySystem/WheelSpray.h`, pure):
>
> ```cpp
> // One wheel's memory. On the rising edge of pool depth it returns a boost that decays over 'hold' seconds.
> struct PuddleBurst {
>     float prevDepthMm = 0.0f;
>     float boost       = 0.0f;  // multiplies the wheel's emit rate; 0 = no burst
> };
>
> inline float step_puddle_burst(PuddleBurst& b, float depthMm, float speed, float dt, float thresholdMm = 1.5f,
>                                float hold = 0.25f) {
>     const bool entered = b.prevDepthMm < thresholdMm && depthMm >= thresholdMm;
>     b.prevDepthMm      = depthMm;
>     // Water met per second is rho * b * h * v (task 17): the burst scales with depth times speed.
>     if (entered) b.boost = std::clamp(depthMm / thresholdMm * speed / util::units::m(20.0f), 0.0f, 4.0f);
>     b.boost = std::max(0.0f, b.boost - dt * 4.0f / hold);
>     return b.boost;
> }
> ```
>
> In the per-wheel loop (`App.cpp` 397-405) keep four `PuddleBurst` values, call this with the task 14 depth under
> each contact, and use `1 + boost` as an extra multiplier on that wheel's rate (the `slipSprayMul` input already
> exists and is clamped to 4). Test in `tests/test_wheel_spray.cpp`: no boost while depth stays above the
> threshold, one boost on entry, decays to zero, none when stationary.
>
> Why reuse the spray: the burst is the same water leaving the same tyre. A second particle system would double
> the overdraw and the bookkeeping. A dedicated sideways sheet can come later with task 17's cone work.

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| Flat plane at car height (today) | Nothing to do | Floats or sinks on any grade or bank; wrong for every car but yours | Never in release |
| Tangent plane from the corridor (the Solution) | Three CPU samples per frame, two spare push floats, no new GPU resource | Wrong beyond the plane on sharp crests; needs one new `FrameUpdate` field | Now: the field is 38 m across and roads are smooth at that scale |
| Rebuild the hit point from the depth buffer | Splashes on kerbs, car roofs, anything visible | Only where the camera can see; needs depth sampled in the vertex shader; splashes pop at screen edges | When you want splashes on the car body |
| A small height texture round the camera, baked from the corridor | Exact everywhere, shared with the roof map of task 13 | A new texture, updates as the treadmill moves | If task 13 already bakes a top-down map: add a channel |
| Sparkle points in the road shader instead of sprites | Free; reads at distance | No silhouette, no crown, cannot be backlit | As a far-field companion, beyond 15 m |

The Solution uses the tangent plane. It is the smallest change that removes the visible bug, and it does not
block the height-texture option: only the three numbers' source would change.

## Pattern in play

**Stateless procedural instancing.** Each splash is a pure function of a world cell, a hash and the time. There
is no buffer to update and nothing to synchronise, so promoting to release adds no state. The rain streaks use
the same idea (`pos = (seed * volume + camPos + vel * time) mod volume`, `RainSystem.h` line 55). The second idea
is **layering through a narrow interface**: the scene computes three numbers, the renderer consumes them through
`FrameUpdate`, and neither includes the other's headers. The wheel burst is a small **edge-triggered state
machine**, like the wiper park detection in `src/scene/Entity/WiperWipe.h`.

## Pitfalls

- A ring drawn exactly on the road z-fights. The shader lifts it by `kRingLift` (15 WU). Keep the lift along the
  plane normal if the road is steep.
- Additive sprites with a constant colour glow at night. If splashes still look the same at noon and midnight,
  the lit colour is computed but not used. Check the fragment shader.
- `uint(wc.x)` on a negative cell index wraps. It is only a hash key, so it is harmless, but do not reuse it as a
  coordinate.
- The spawn chance saturates at 1. If heavy and medium rain look the same, you are clamped: shrink the cell.
- Release has no panel. Test the release build with the `R` key, at both 0 and 1.0.
- The burst must not fire every frame the wheel is in the pool. Test the rising edge with a unit test, not by eye.
- Promoting two shaders changes what release loads. The golden list gains lines; existing hashes must not change.

> [!question] Interview nugget: Jane Street
> "Your trigger fires on 'depth above threshold'. Show the bug on a noisy signal, then fix it without a timer." Edge-triggered state is a whiteboard classic, and you only own it after your own test caught the repeat-fire.

## Resources

- **Fundamentals (read before any summary):** [Pishro-Nik, Probability, Statistics and Random Processes](https://www.probabilitycourse.com/), [3Blue1Brown: probability](https://www.3blue1brown.com/topics/probability), [Vulkan guide: push constants](https://docs.vulkan.org/guide/latest/push_constants.html)

- Rain guide, chapter 6 "Ripples and splashes": [swish-rain-guide.pdf](../../docs/rain/guide/swish-rain-guide.pdf);
  source [tex/s6.tex](../../docs/rain/guide/tex/s6.tex). Flux, capillary waves, the splash decision.
- [docs/rain/guide/README.md](../../docs/rain/guide/README.md), sections 5 and 6 (formulas, "splash count").
- Sébastien Lagarde, [Water drop 1: observe rainy world](https://seblagarde.wordpress.com/2012/12/10/observe-rainy-world/)
  and [Water drop 2b](https://seblagarde.wordpress.com/2013/01/03/water-drop-2b-dynamic-rain-and-its-effects/)
  (splashes, cost 0.33 ms).
- Natalya Tatarchuk, [Artist-directable real-time rain rendering in city environments](https://advances.realtimerendering.com/s2006/Chapter3-Artist-Directable_Real-Time_Rain_Rendering_in_City_Environments.pdf)
  (backlit splash sprites).
- [Wikipedia, Capillary wave](https://en.wikipedia.org/wiki/Capillary_wave) (the 0.23 m/s minimum).
- Audit [SH-10](../../docs/audit/shaders-lighting-and-weather/README.md): forward rain, splash and spray glow at night.
- What was tried: [docs/rain/tuning-notes.md](../../docs/rain/tuning-notes.md), "Phase 0", and
  [tasks/rain-splash-owner-todo.md](../../tasks/rain-splash-owner-todo.md).
- Push-constant rules: [src/utils/vulkan/PushConstants.h](../../src/utils/vulkan/PushConstants.h).
- Goldens: [tests/golden/README.md](../../tests/golden/README.md).

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)

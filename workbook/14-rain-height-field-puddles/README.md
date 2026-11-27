# 14. Height-field puddles

> **Kind:** 🌧 rain (RN5) · **Effort:** 2-3 days (estimate) · **Needs:** 04 (shared constants), 13 (roof map) ·
> **Audit ids:** none
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `shaders/common/puddle.glsl` at line 19, then list every caller of `puddleAmount` and `puddle_amount`
> - [ ] **Measure:** screenshots at rain 0, 0.35 and 1.0 after 60 s of rain (chase and hood, noon and midnight), plus one 60 s after rain stops
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** a road height and a water level, so the shared puddle mask comes from water depth
> - [ ] **Done-check:** at rain 0.35, water shows as thin strips in the wheel tracks before any wide patch
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

Today the puddles are blobs from a random pattern. They sit anywhere, like spilled paint. Real water behaves like
water in a baking tray that is not quite flat: it collects in the dents first and spreads out from there as you
pour more in. This task gives the road a shape (a gentle slope to the edges, two shallow grooves per lane, some
unevenness) and lets the water find the low places. More rain raises the water level. Drying lowers it, and the
puddles shrink back to the same spots.

## Why it matters

Puddles that ignore the road shape look pasted on. Worse, three systems must agree on where the water is: the
picture (shading and reflections), the ripples, and the tyres (grip and hydroplaning). Today they agree because
they share one mask. That shared mask is the valuable part. This task changes what the mask is **made from** and
keeps every user of it. Afterwards water sits in the wheel ruts, grows with rain, and the car loses grip exactly
where you can see a pool.

## What exists today

| File | What is there now |
|---|---|
| [shaders/common/puddle.glsl](../../shaders/common/puddle.glsl) lines 11-24 | `puddleHash`, `puddleNoise`, `puddleAmount(worldXZ, coverage, road)`. Two octaves of value noise at `0.00013` per WU (about 7.7 m cells), then `smoothstep(1 - coverage, 1 - coverage + 0.12, n)`. The brief calls it `puddleCoverage`; the function is `puddleAmount`, and `puddleCoverage` is the tunable |
| [shaders/common/ruts.glsl](../../shaders/common/ruts.glsl) lines 11-31 | Lane constants in WU and `rutAmount(lateralWU, arcWU)`: two Gaussian bands per lane (`kRutOffsetWU` 850, `kRutSigmaWU` 180) with patchy wear along the road |
| [shaders/gbuffer.frag](../../shaders/gbuffer.frag) line 165 | Packs the rut into the road tag: `0.55 + 0.45 * rutAmount(...)`. This is the only place that knows the lateral offset |
| [shaders/lighting.frag](../../shaders/lighting.frag) lines 407-419, 448-461 | `puddle = puddleAmount(...) * smoothstep(0.05, 0.5, wetness)`, then decodes the rut from the tag, `rutWater = rut * SP_RUT_WATER * ...`, `puddle = max(puddle, rutWater)`. Roughness, normal flattening and ripples all read `puddle` |
| [shaders/ssr.frag](../../shaders/ssr.frag) line 72 | The same `puddleAmount` call, through the same include |
| [src/scene/Entity/WetGrip.h](../../src/scene/Entity/WetGrip.h) lines 85-120, 140-144 | C++ copies: `puddle_hash`, `puddle_noise`, `puddle_amount`, and `film_over_tread = 1.4 * puddle_amount * wetness`. No ruts on the CPU side. The comment at lines 77-84 still says `ssr.frag` has its own copy; that is out of date |
| [src/scene/Entity/CarEntity.cpp](../../src/scene/Entity/CarEntity.cpp) lines 147, 449 | The two physics callers of `film_over_tread`, at the car's position |
| [src/core/App/App.cpp](../../src/core/App/App.cpp) line 402 | Debug per-wheel spray samples `puddle_amount` under each wheel |
| [src/scene/RoadScene/RoadParams.h](../../src/scene/RoadScene/RoadParams.h) lines 41-42 | `kPuddleCoverage = 0.501f`, the shipped coverage |
| [src/renderer/RainSystem/RainSystem.cpp](../../src/renderer/RainSystem/RainSystem.cpp) lines 34-35, 117-119 | The wetness integrator: 0.08 per second wetting, 0.012 per second drying. This is $w_\text{acc}$ |
| [tests/test_car_physics.cpp](../../tests/test_car_physics.cpp) lines 936-990 | Tests that pin `puddle_amount` and `film_over_tread` |
| [tests/test_road_params.cpp](../../tests/test_road_params.cpp) line 115 | A test that reads constants out of `ruts.glsl` and compares them with the corridor config. Copy its style |

`shaders/common/puddle.sha.json` exists but it is not a hash of anything (it is a small JSON stub). Do not rely on it.

## Measure first

1. Screenshots with `scripts/arch/snap.sh`, same spawn and camera each time: rain 0, rain 0.35 and rain 1.0 after
   60 seconds of rain, chase camera and hood camera, noon and midnight (`SWISH_TOD=2` and `SWISH_TOD=5`).
2. One screenshot 60 seconds **after** rain stops, to see how today's puddles dry.
3. `make test` result, and the wet rows of `tests/golden/car_trajectory.csv`.
4. Drive lane 2 at 30 m/s in heavy rain and note where the hydroplane telemetry fires.

Write the prediction: "After this change, water appears first as two thin strips per lane, joins into patches as
rain continues, and the hydroplane spots line up with visible pools."

## Your task

1. Write one function for the road micro-height $z$ in millimetres: crown cross-fall, ruts, low-frequency
   patches, grain.
2. Write the water level $\ell = \ell_0 + k_w\,w_\text{acc}$ and the depth

   $$d(\mathbf{x}) = \max\bigl(0,\ \ell(\mathbf{x}) - z(\mathbf{x})\bigr)$$

3. Derive two masks from depth: a thin **film** (gloss, darkening) and a **pool** (mirror roughness, flat normal,
   ripples, hydroplaning).
4. Feed the pool mask to every place that reads `puddleAmount` today, so shading, SSR, ripples and grip still
   share one answer.
5. Mirror the function in C++ in `WetGrip.h`. All numbers come from the shared constants header of task 04.
6. Add a test that samples the C++ function on a grid and compares it with a reference table, plus a test that
   the GLSL and C++ constants are the same numbers.
7. Under a roof (task 13) the level must not rise.

## Done when

- [ ] At rain 0.35, standing water shows as thin strips in the wheel tracks before any wide patch appears
- [ ] At rain 1.0 the pools are larger, and after rain stops they shrink back to the same places
- [ ] SSR mirrors exactly the pools the lit pass shows (no mirror without a pool, no pool without a mirror)
- [ ] Ripples appear only on pools
- [ ] The new grid test and the constant-parity test pass in `make test`
- [ ] The hydroplane telemetry fires where a pool is visible, and not on a merely glossy strip
- [ ] Rain 0 looks the same as before (compare with the first screenshots)
- [ ] `tests/golden/release_spv.sha256` changes for `lighting.frag`, `ssr.frag` (and `gbuffer.frag` if you touch
      it). This is intended: say so in the changelog. Do not regenerate goldens just to pass
- [ ] The wet rows of `car_trajectory.csv` change because grip changed on purpose. Review the diff, then update
      with a changelog entry (see [tests/golden/README.md](../../tests/golden/README.md))

## Think about it first

1. The crown slopes 20 mm per metre. If the water level is one flat number, where does all the water go? What
   happens to the rut puddles?
2. `lighting.frag` does not know how far a pixel is from the road centre. Only `gbuffer.frag` does. Which terms
   of $z$ actually need that distance once you subtract $z$ from $\ell$?
3. The G-buffer stores the rut in one channel of limited precision. The physics computes it in 32-bit floats.
   How close can the two answers be, and what tolerance should the test use?
4. Today `film_over_tread` is a made-up scale (1.4) times a mask. With a depth in millimetres, what real quantity
   could it become?
5. Should puddles "nest" (the wet area at a low water level is always inside the wet area at a higher level)?
   Why does the height-field model give that for free, and does the old noise threshold?

> [!question] Interview nugget: Two Sigma, D. E. Shaw
> "Wetness follows $\dot w = k\,(i - w)$ with $k = 0.08$ per second, stepped by explicit Euler. What is the time constant, and at what step size does it overshoot?" Read the three lines in `RainSystem::step` yourself and the answer is arithmetic.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - The mask: `shaders/common/puddle.glsl` line 19.
> - Its consumers: `shaders/lighting.frag` 407-419, `shaders/ssr.frag` 72, `src/scene/Entity/WetGrip.h` 111 and 142.
> - The rut and where it is packed: `shaders/common/ruts.glsl` 21, `shaders/gbuffer.frag` 165.
> - The wetness integrator: `src/renderer/RainSystem/RainSystem.cpp` 117.
> - How the car could know its lateral offset: `CorridorAlignment::project` in
>   `src/scene/Corridor/CorridorAlignment.h` line 142.
> - The test to imitate: `tests/test_road_params.cpp` line 115.
> - The listing to adapt: rain guide chapter 5, "A road height field and the water on it".

> [!hint]- Hint 2: the approach
>
> Write the height as a sum of four terms: crown, rut, patch, grain. Then write the level **relative to the
> crown**, so it follows the cross-fall. When you subtract, the crown term cancels. That is the trick: the depth no
> longer needs the lateral offset, only the rut value (already in the road tag), the world position and the
> accumulated wetness. It is an artistic cheat (real water would run to the kerb) and it is what keeps rut puddles.
>
> Order of work:
>
> 1. Put the constants in the task 04 header. Nothing else yet.
> 2. Write the GLSL depth function next to `puddleAmount`. Keep `puddleAmount`'s name and signature for now and
>    add the rut as a parameter, so call sites change by one argument.
> 3. Swap `lighting.frag` to it. Remove the separate `rutWater` branch, since the rut is now inside the height.
>    Look at the picture.
> 4. Swap `ssr.frag`. Check mirrors and pools coincide.
> 5. Port to C++. Write the grid test first, then the port.
> 6. Give the CPU a rut value. Start with 0 (pools only where patches are low) and confirm the test. Then wire the
>    real rut from the corridor projection.
> 7. Last: the roof gate from task 13 on the level.

> [!hint]- Hint 3: a snippet for the hard part
>
> The cancellation, written out. Heights in millimetres, $|y|$ the lateral offset in metres:
>
> $$z = -20\,|y| \;-\; 6\,r \;+\; 3\,(n_1 - \tfrac12) \;+\; 0.8\,(n_2 - \tfrac12), \qquad
> \ell = -20\,|y| \;-\; 7 \;+\; 9\,w_\text{acc}$$
>
> $$d = \max\bigl(0,\; 9\,w_\text{acc} - 7 + 6\,r - 3\,(n_1 - \tfrac12) - 0.8\,(n_2 - \tfrac12)\bigr)$$
>
> ```glsl
> // r = rut 0..1 (decoded road tag), wetAcc = integrated wetness 0..1. Returns millimetres.
> float waterDepthMm(vec2 worldXZ, float rut, float wetAcc) {
>     vec2  p     = worldXZ * kPatchFreq;                    // same 7.7 m cells as the old mask
>     float patch = puddleNoise(p) * 0.65 + puddleNoise(p * 2.7 + 11.0) * 0.35;
>     float grain = puddleNoise(worldXZ * kGrainFreq);
>     float level = kLevelDryMm + kFillMm * wetAcc;          // crown already cancelled
>     float z     = -kRutDepthMm * rut + kPatchMm * (patch - 0.5) + kGrainMm * (grain - 0.5);
>     return max(0.0, level - z);
> }
> ```
>
> Check by hand: dry ($w = 0$), deepest rut ($r = 1$), lowest patch: $-7 + 6 + 1.5 + 0.4 = 0.9$ mm. So with these
> numbers a dry road would still hold water in its deepest spot. Either lower $\ell_0$ or multiply the result by a
> wetness gate. Decide which and say why.

> [!question] Interview nugget: Citadel Securities, IMC
> "Your GPU and CPU copies of the same hash disagree in the last bit. Why does `fract(sin(x) * 43758.5453)` amplify that, and how do you test parity?" You only learn where float error enters if you write the parity test and watch it fail.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> Not compiled, not run. File and constant names for the task 04 header are placeholders: use the names you chose.
>
> **Shared constants** (in the task 04 header, readable by both languages):
>
> ```c
> // Road water model. Heights in millimetres, frequencies per WU.
> #define SWISH_WATER_PATCH_FREQ   0.00013   // ~7.7 m cells (unchanged from puddle.glsl)
> #define SWISH_WATER_GRAIN_FREQ   0.009     // ~0.11 m aggregate texture
> #define SWISH_WATER_RUT_MM       6.0
> #define SWISH_WATER_PATCH_MM     3.0
> #define SWISH_WATER_GRAIN_MM     0.8
> #define SWISH_WATER_LEVEL_DRY_MM (-9.0)    // below the deepest point (6 + 1.5 + 0.4 = 7.9): dry road holds nothing
> #define SWISH_WATER_FILL_MM      11.0      // rise at wetAcc = 1
> #define SWISH_WATER_COVER_MM     4.0       // puddleCoverage slider: +-2 mm around its 0.5 default
> #define SWISH_WATER_FILM_MM      0.5       // film mask saturates here
> #define SWISH_WATER_POOL_MM      3.0       // pool mask saturates here
> #define SWISH_WATER_TREAD_MM     3.0       // water depth a tread can clear
> ```
>
> Why `LEVEL_DRY` is -9 and not the guide's -7: the hand check in Hint 3. A level below the lowest point makes
> "dry means no water" a property of the model instead of an extra gate.
>
> **GLSL** (`shaders/common/puddle.glsl`, replacing the body of `puddleAmount`):
>
> ```glsl
> float waterDepthMm(vec2 worldXZ, float rut, float wetAcc, float coverage) {
>     vec2  p     = worldXZ * SWISH_WATER_PATCH_FREQ;
>     float patch = puddleNoise(p) * 0.65 + puddleNoise(p * 2.7 + 11.0) * 0.35;
>     float grain = puddleNoise(worldXZ * SWISH_WATER_GRAIN_FREQ);
>     float level = SWISH_WATER_LEVEL_DRY_MM + SWISH_WATER_FILL_MM * wetAcc
>                 + SWISH_WATER_COVER_MM * (coverage - 0.5);
>     float z     = -SWISH_WATER_RUT_MM * rut + SWISH_WATER_PATCH_MM * (patch - 0.5)
>                 + SWISH_WATER_GRAIN_MM * (grain - 0.5);
>     return max(0.0, level - z);
> }
> float waterFilm(float depthMm) { return smoothstep(0.0, SWISH_WATER_FILM_MM, depthMm); }
> float waterPool(float depthMm) { return smoothstep(SWISH_WATER_FILM_MM, SWISH_WATER_POOL_MM, depthMm); }
>
> // Kept so call sites change by two arguments. road = the G-buffer road tag (>= 0.5 means asphalt).
> float puddleAmount(vec2 worldXZ, float coverage, float road, float wetAcc) {
>     if (coverage <= 0.0 || road < 0.5 || wetAcc <= 0.0) return 0.0;
>     float rut = clamp((road - 0.55) / 0.45, 0.0, 1.0);     // same decode lighting.frag uses today
>     return waterPool(waterDepthMm(worldXZ, rut, wetAcc, coverage));
> }
> ```
>
> In `lighting.frag` (around 407-419): call `puddleAmount(fragWorldPos.xz, SP_PUDDLE_COVERAGE, road, wetness * skyOpen)`
> where `skyOpen` is the roof test from task 13 (use its real name). Delete the `* smoothstep(0.05, 0.5, wetness)`
> factor and the `max(puddle, rutWater)` line: both are now inside the depth. Keep `SP_RUT_ROUGHNESS` only if you
> still want ruts glossier than patches; otherwise retire `rutWater` and its two tunables in a later clean-up.
> `ssr.frag` line 72 gets the same call. Coverage 0 still means "puddles off", so the debug toggle keeps working.
>
> **C++** (`src/scene/Entity/WetGrip.h`, replacing `puddle_amount` and `film_over_tread`):
>
> ```cpp
> // Mirrors waterDepthMm() in shaders/common/puddle.glsl. rut in [0,1]; pass 0 when the lateral offset is unknown.
> inline float water_depth_mm(float worldX, float worldZ, float rut, float wetAcc, float coverage) {
>     const float px    = worldX * SWISH_WATER_PATCH_FREQ;
>     const float pz    = worldZ * SWISH_WATER_PATCH_FREQ;
>     const float patch = puddle_noise(px, pz) * 0.65f + puddle_noise(px * 2.7f + 11.0f, pz * 2.7f + 11.0f) * 0.35f;
>     const float grain = puddle_noise(worldX * SWISH_WATER_GRAIN_FREQ, worldZ * SWISH_WATER_GRAIN_FREQ);
>     const float level = SWISH_WATER_LEVEL_DRY_MM + SWISH_WATER_FILL_MM * wetAcc +
>                         SWISH_WATER_COVER_MM * (coverage - 0.5f);
>     const float z = -SWISH_WATER_RUT_MM * rut + SWISH_WATER_PATCH_MM * (patch - 0.5f) +
>                     SWISH_WATER_GRAIN_MM * (grain - 0.5f);
>     return std::max(0.0f, level - z);
> }
>
> inline float water_pool(float depthMm) {
>     const float t = std::clamp((depthMm - SWISH_WATER_FILM_MM) / (SWISH_WATER_POOL_MM - SWISH_WATER_FILM_MM), 0.0f, 1.0f);
>     return t * t * (3.0f - 2.0f * t);
> }
>
> // Now a real ratio: water depth over the depth a tread can clear. >= 1 opens the hydroplane gate.
> inline float film_over_tread(float worldX, float worldZ, float wetness, float rut = 0.0f) {
>     if (wetness <= 0.0f) return 0.0f;  // dry stays exactly inert (the HARD INVARIANT above)
>     return water_depth_mm(worldX, worldZ, rut, wetness, kPuddleCoveragePhysics) / SWISH_WATER_TREAD_MM;
> }
> ```
>
> `puddle_amount(x, z, coverage)` has one more caller, `App.cpp` line 402. Keep a thin wrapper
> `water_pool(water_depth_mm(...))` for it so the spray keeps compiling.
>
> **The rut on the CPU.** `rutAmount` needs the lateral offset and arc length. Port it to C++ beside
> `puddle_noise` (same constants, from the shared header), then get `(s, lateral)` for the car from
> `CorridorAlignment::project` (`CorridorAlignment.h` line 142). I did not open the code that owns the alignment
> at run time; find where the car's station is already tracked (`CorridorDriver` is named in `scripts/arch/snap.sh`)
> and pass the rut in from there. Do not make `CarEntity` search the corridor itself.
>
> **Tests** (`tests/test_car_physics.cpp`, tags `[car][wet][puddle]`):
>
> ```cpp
> TEST_CASE("water_depth_mm matches the reference table", "[car][wet][puddle]") {
>     // Table made once by an independent float32 port (a 20-line numpy script, pasted in a comment here).
>     static constexpr float kRef[4][4] = {/* 16 values: x = 0, 2500, 5000, 7500 WU; z likewise; rut 0.5, wet 0.7 */};
>     for (int i = 0; i < 4; ++i)
>         for (int j = 0; j < 4; ++j)
>             CHECK(water_depth_mm(2500.0f * i, 2500.0f * j, 0.5f, 0.7f, 0.501f) == Approx(kRef[i][j]).margin(1e-3));
> }
> TEST_CASE("pools nest as the level rises and vanish when dry", "[car][wet][puddle]") {
>     for (float x = 0; x < 40000; x += 937) for (float z = 0; z < 40000; z += 1013) {
>         CHECK(water_depth_mm(x, z, 1.0f, 0.0f, 0.501f) == 0.0f);
>         CHECK(water_depth_mm(x, z, 0.3f, 0.4f, 0.501f) <= water_depth_mm(x, z, 0.3f, 0.8f, 0.501f));
>         CHECK(water_depth_mm(x, z, 0.0f, 0.6f, 0.501f) <= water_depth_mm(x, z, 1.0f, 0.6f, 0.501f));
>     }
> }
> ```
>
> The margin is 1e-3 mm, not exact equality, because `fract(sin(x) * 43758.5453)` is sensitive to the last bit of
> `sin`. Keep sample coordinates small for the same reason. The existing tests at lines 936-990 assert things about
> the old mask (for example "a shoreline never planes"); rewrite them as statements about depth.


## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| Keep the noise mask, tune coverage | Zero work, zero risk | Water ignores the road; ruts stay a separate special case | You only need "some puddles" |
| Analytic height field, crown cancelled (the Solution) | Two noise lookups that already exist; ruts and patches become one model; pools nest; needs no new G-buffer data | Water never runs to the kerb; rut precision limited by the road tag | Now. It unblocks splashes (16) and spray (17), which need a depth |
| Analytic height field with a real flat level | Kerb ponds and drains appear by themselves | Needs the lateral offset in the lit pass (a new G-buffer channel or world-to-corridor maths per pixel); rut puddles vanish unless ruts are made deeper than the cross-fall | When you want gutter water and have a spare channel |
| Baked height or flow texture per corridor chunk | Any shape, true drainage, artist control | A bake step, memory, streaming with the treadmill, and the CPU needs the same data | When the road gets authored potholes |
| Shallow-water simulation | Water that moves | Far too heavy for a road tens of kilometres long | Not for this project |

The Solution uses the second option. It costs almost nothing, keeps the single shared mask, and its one cheat
(no kerb ponding) can be added later as one more term without changing any consumer.

## Pattern in play

**Single source of truth.** One function decides where water is, and five consumers read it. The task changes
the source, not the consumers. Swish uses the same idea for tunables (`src/debug/Tunables.def`), road dimensions
(`RoadParams.h`) and shared GLSL (`shaders/common/*.glsl`); see [docs/DESIGN_PATTERNS.md](../../docs/DESIGN_PATTERNS.md)
section 5 on DRY hotspots. The second idea is a **parity test across languages**: when a function must exist
twice (GLSL and C++), a test reads both and fails on drift, as `tests/test_road_params.cpp` does for `ruts.glsl`.

## Pitfalls

- A flat water level with a 2 % crown drains every puddle to the edge. If your ruts are dry and the shoulder is
  a lake, you forgot to make the level follow the cross-fall.
- `lighting.frag` multiplies the old mask by a wetness ramp and then takes `max` with rut water. Leave either in
  and you count wetness twice.
- The rut in the G-buffer is quantised. The CPU rut is not. Expect small differences at pool edges; test with a
  margin.
- `effective_mu` must return exactly `muDry` when wetness is 0. Keep the early return in `film_over_tread`.
- `kFilmDepthScale = 1.4` and the 0.12 shoreline are baked into existing tests and the car golden. They will
  fail. That is the intended change, not a regression: read each failure before touching the golden.
- The grain term has 11 cm cells. Far away it aliases into sparkle. If it does, fade grain with distance in the
  shader only; the CPU does not need it to match beyond a few metres.
- Suspect structure before constants: if the picture did not change, check that the new function is actually
  called by both `lighting.frag` and `ssr.frag`.

## Resources

- **Fundamentals (read before any summary):** [3Blue1Brown: differential equations](https://www.3blue1brown.com/topics/differential-equations), [Gaffer on Games: Integration basics](https://gafferongames.com/post/integration_basics/), [std::numeric_limits](https://en.cppreference.com/w/cpp/types/numeric_limits)
- Rain guide, chapter 5 "The wet road", section "Where the water sits":
  [swish-rain-guide.pdf](../../docs/rain/guide/swish-rain-guide.pdf); source
  [tex/s5.tex](../../docs/rain/guide/tex/s5.tex). The decision table is in
  [docs/rain/guide/README.md](../../docs/rain/guide/README.md), section 6.
- Sébastien Lagarde, [Water drop 2b: dynamic rain and its effects](https://seblagarde.wordpress.com/2013/01/03/water-drop-2b-dynamic-rain-and-its-effects/)
  (puddles from a height channel) and
  [Water drop 3b: physically based wet surfaces](https://seblagarde.wordpress.com/2013/04/14/water-drop-3b-physically-based-wet-surfaces/).
- What was tried before: [docs/rain/tuning-notes.md](../../docs/rain/tuning-notes.md), phases P3 (ruts) and P4
  (ripples).
- Hydroplaning model the physics uses: [docs/lessons-from-chrono/07-wet-roads-and-rain.md](../../docs/lessons-from-chrono/07-wet-roads-and-rain.md).
- All sources with what was checked: [docs/rain/research-notes.md](../../docs/rain/research-notes.md), section C.
- Goldens: [tests/golden/README.md](../../tests/golden/README.md).

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)

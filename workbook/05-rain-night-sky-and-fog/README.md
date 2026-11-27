# 05. Night rain sky, fog tied to rain rate

> **Kind:** 🌧 rain (RN1) · **Effort:** 1-2 days (estimate) · **Needs:** 01 (GPU baseline), 03 (shader hot reload) ·
> **Audit ids:** [SH-25](../../docs/audit/shaders-lighting-and-weather/README.md) (same lines, optional),
> [SH-10](../../docs/audit/shaders-lighting-and-weather/README.md) (related, fixed in task 07)
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `src/renderer/WeatherController/WeatherController.cpp:345-354` and find what sets the sky level while it rains.
> - [ ] **Measure:** snapshots at rain 0 and 1.0 for noon, golden hour and midnight, and a stopwatch time for the haze to clear after `R` to rain 0.
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** a rain sky that follows the time of day, and rain fog driven by rain rate instead of road wetness.
> - [ ] **Done-check:** midnight at rain 1.0 has a near-black sky with lamps dominant; after `R` to 0 the haze clears in seconds while the road stays wet.
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

Two things are wrong with rain today. First, when it rains at midnight the sky is still a bright daytime
overcast photo, so the whole scene is lit as if it were noon. Second, the grey haze in the distance is tied to
how wet the *road* is, not to how hard it is *raining*. A road stays wet for minutes after a shower, so the haze
hangs around long after the air should be clear.

Think of the haze as many thin sheets of slightly dirty glass between you and a far lamp. Each sheet takes away
the same *fraction* of the light that reaches it. Ten sheets do not remove ten times as much; they leave
$0.9^{10}$. That rule is called Beer-Lambert. The number of sheets per metre should depend on how many drops are
in the air right now.

## Why it matters

Night rain is the signature look of this project, and it cannot exist while the sky is a daytime photo: lamps
and headlights have nothing dark to stand out against. This is gap 3 in the rain guide. The fog fix makes a
passing shower feel real: the air clears in seconds, the road stays shiny for minutes. Tasks 07 and 10 build on
both parts (they need a dark sky and one extinction number).

## What exists today

| File | What is there now |
|---|---|
| [WeatherController.cpp:280-286](../../src/renderer/WeatherController/WeatherController.cpp) | `apply_debug`: the rain-sky latch. Any rain turns it on; it clears when wetness falls under `rainSkyClearWetness` |
| [WeatherController.cpp:296-309](../../src/renderer/WeatherController/WeatherController.cpp) | A `dt` is measured here and `rainSkyBlend` (a runtime field in `DebugParams`) is faded over `rainSkyFadeSeconds` |
| [WeatherController.cpp:310-327](../../src/renderer/WeatherController/WeatherController.cpp) | With the rain sky on, `apply_procedural_sky` is **skipped**. The legacy HDRI path takes over: `skyNits = kLegacyUnitLux`, EV clamps from the weather preset |
| [WeatherController.cpp:345-354](../../src/renderer/WeatherController/WeatherController.cpp) | The rain block: clarity 0, sun 0 lux, EV shifted by `rainEvShift`, then `set_weather(...)`. Nothing looks at the time of day |
| [WeatherController.cpp:356-365](../../src/renderer/WeatherController/WeatherController.cpp) | The rain HDRI pick (`rainEnvironmentHdri`, index 9) and `set_hdri` |
| [WeatherController.cpp:194-212](../../src/renderer/WeatherController/WeatherController.cpp) | `apply_procedural_sky`: the only place a time-of-day preset is copied into the params (`m_tod`, `m_appliedTod`) |
| [TimeOfDay.h:41-50](../../src/scene/TimeOfDay/TimeOfDay.h) | `TimeOfDayPreset`: sun elevation, EV clamps, `lampsOn`. Values in [config/time_of_day.toml](../../config/time_of_day.toml) (midnight: elevation -40, EV -2 to 4) |
| [AppInput.cpp:97](../../src/core/App/AppInput.cpp) | The `T` key only changes `dp.timeOfDay`. The copy into the params happens in the function that rain skips |
| [lighting.frag:332](../../shaders/lighting.frag) | `skyScale = camera.weather.y * camera.weather.z` (sky nits times pre-exposure). It multiplies the visible sky, the IBL and the fog colour |
| [lighting.frag:923-943](../../shaders/lighting.frag) | Haze, then rain fog: `fogT = (1 - exp(-fogDist * wetness / SP_FOG_DIST63)) * SP_FOG_MAX * fogClear` |
| [lighting.frag:65-87](../../shaders/lighting.frag) | `SceneParamsUBO` (set 4). `fogParams.x` is `fogDist63` |
| [SceneParamsUniform.cpp:36-42](../../src/debug/SceneParamsUniform.cpp) | Packs the UBO. Several `.w` lanes are written as `0.0f` (free), for example `skyHorizonClear.w` on line 37 |
| [DebugParams.h:90-101, 116-119](../../src/debug/DebugParams.h) | Rain sky fields, and `fogDist63 = 150000` WU, `fogMax = 0.9` |
| [RainPhysics.h:15, 32](../../src/renderer/RainSystem/RainPhysics.h) | `marshall_palmer_lambda(R)` and `intensity_to_rain_rate` (intensity 1 = 25 mm/h) |
| [RainSystem.cpp:34-35, 116-119](../../src/renderer/RainSystem/RainSystem.cpp) | Wetness rises at 0.08 per second and dries at 0.012 per second. That slow drain is why the fog lags |

## Measure first

Capture these before any edit, with `scripts/arch/snap.sh` (see its header for `SWISH_TOD` and `SWISH_CAMERA`):

1. Rain 1.0 at noon (`SWISH_TOD=2`), golden hour (`3`) and midnight (`5`), chase camera. Six files with rain 0 too.
2. From task 01: the Lighting pass time at rain 1.0. This task should not move it.
3. A stopwatch number: at rain 1.0, press `R` to rain 0 and time how long the distant haze takes to clear.

Write the prediction: "At midnight the sky will be near black and the lamps will be the brightest things. After
the shower stops the haze clears in about N seconds while the road is still wet."

## Your task

1. Make the rain sky follow the time of day. At noon it must look as it does now. At midnight the sky and the
   light it gives (IBL, fog colour) must be near black.
2. Make the exposure clamps follow too, so the camera opens up at night and lamps are visible.
3. Add a CPU function for the extinction of rain, $\sigma_e(R)$, next to the other rain physics. Unit-test it.
4. Drive the rain fog in `lighting.frag` from that number, times an artistic mist multiplier. Remove the
   dependence on road wetness.
5. Smooth the value over a few seconds so the `R` key does not make the fog pop.
6. Add the new numbers as tunables.

## Done when

- [ ] Midnight, rain 1.0: sky near black, lamps and car lights dominate. Screenshot saved next to the "before".
- [ ] Noon and golden hour, rain 1.0: within tuning distance of the "before" screenshots.
- [ ] Rain 0 at every time of day looks the same as before.
- [ ] After `R` to rain 0, the haze is gone in a few seconds; the road is still wet and reflective.
- [ ] `make test` passes, including your new cases for $\sigma_e$ (2.5, 25 and 100 mm/h) and the day factor.
- [ ] Lighting pass GPU time unchanged within noise.
- [ ] `tests/golden/release_spv.sha256` fails for `lighting.frag.spv` only. That is an intended change: say so in
      the changelog, then update the hash. Do not regenerate goldens for any other reason
      ([tests/golden/README.md](../../tests/golden/README.md)).

## Think about it first

1. One number already multiplies the visible sky, the diffuse IBL, the reflections and the fog colour. Which
   one, and where is it set?
2. Brightness at noon and at midnight differ by a factor of about 100 000. If you blend between them, should you
   blend the values or their logarithms? What does a 50 % blend give in each case?
3. During rain, who copies the time-of-day preset into the live params? What does `T` actually change?
4. $\sigma_e$ at 25 mm/h is 2.77 per km. Today's fog at full wetness is 1 / 150 m. What multiplier makes the two
   agree, and what does that multiplier stand for physically?
5. `marshall_palmer_lambda` clamps $R$ to at least 0.1. What does your $\sigma_e(0)$ return, and is that right?

> [!question] Interview nugget: Citadel Securities, IMC
> "Light crosses fog of density σ1 for d1 metres, then σ2 for d2 metres. Write the transmittance. Why is it a product and not a sum?" You can derive it at a whiteboard only if you worked the units of σ_e yourself.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - `WeatherController::apply_debug`, the `if (rainSky)` block near line 345, and the `dt` block near line 296.
> - `m_tod` and `load_time_of_day_presets()` in the same file.
> - `TimeOfDay.h` for a pure helper; `tests/test_time_of_day.cpp` for its test.
> - `RainPhysics.h` for the extinction function; `tests/test_rain.cpp` for its test.
> - `SceneParamsUniform::update` line 37 for a free lane; `lighting.frag` line 935 for the fog line.
> - `rainSkyBlend` in `DebugParams.h` as the model for a runtime-only field.
> - `exp_smooth` in [Smoothing.h:49](../../src/utils/math/Smoothing.h).

> [!hint]- Hint 2: the approach
>
> Sky. Do not rebake anything. `m_skyNits` already scales everything that comes from the sky cubes. Compute a
> "day factor" from the sun elevation of the *current time-of-day preset* (read `m_tod[...]` directly, because the
> live params are stale while it rains). Blend the sky level between a night value and today's value in log space.
> Blend the EV clamps between the weather preset's and the time-of-day preset's with the same factor. Pick the
> factor so golden hour and above give exactly 1; then noon and the release default do not change.
>
> Fog. Compute $\sigma_e$ on the CPU from the rain rate, in one function. Smooth it in `apply_debug`, where a `dt`
> already exists, and store it in a runtime field of `DebugParams` like `rainSkyBlend`. Pack it into a free lane
> of the scene-params UBO. In the shader the fog becomes one `exp`. Choose the default mist multiplier so that
> rain 1.0 gives the same fog as today.
>
> Order of work: tests for the two pure functions, then the sky (look at midnight), then the fog (look at the
> `R`-key transition).

> [!hint]- Hint 3: a snippet for the hard part
>
> The extinction function and its unit trap. $N_0 = 8000\ \text{m}^{-3}\text{mm}^{-1}$, $\Lambda$ in 1/mm, so
> $\pi N_0 / \Lambda^3$ comes out in $\text{mm}^2/\text{m}^3$. One $\text{mm}^2$ is $10^{-6}\ \text{m}^2$.
>
> ```cpp
> // RainPhysics.h (not compiled)
> // Extinction of falling rain, per metre: sigma_e = pi * N0 / Lambda^3 * 1e-6 (rain guide, chapter 4).
> inline float rain_extinction_per_m(float R) {
>     if (R <= 0.0f) return 0.0f;  // lambda clamps R to 0.1, which would leave fog in dry air
>     constexpr float kN0     = 8000.0f;                       // m^-3 mm^-1 (Marshall-Palmer)
>     constexpr float kPi     = 3.14159265358979323846f;       // this header is std-only; see the note below
>     const float     lambda  = marshall_palmer_lambda(R);     // 1/mm
>     return kPi * kN0 / (lambda * lambda * lambda) * 1.0e-6f;  // 1/m
> }
> ```
>
> `RainPhysics.h` says it is independent of GLM and Vulkan. If you would rather not type pi, include
> `utils/units/Units.h` and use `util::units::kPi`; check that the header may depend on it.

> [!question] Interview nugget: Two Sigma, D. E. Shaw
> "You smooth with `x += k*dt*(target - x)`. What happens when `k*dt` passes 1, and then 2? Why does using `1 - exp(-k*dt)` avoid it?" You meet this the first time a frame hitch makes your own fog jump.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> **1. Day factor** in `src/scene/TimeOfDay/TimeOfDay.h`, a pure function so a test can pin it.
>
> ```cpp
> // 0 at night, 1 by day. 1 from +6 degrees up, so golden hour (the release default) and noon are unchanged.
> // 0 from -6 degrees down (end of civil twilight).
> [[nodiscard]] inline float rain_sky_day_factor(float sunElevationDeg) {
>     const float t = std::clamp((sunElevationDeg + 6.0f) / 12.0f, 0.0f, 1.0f);
>     return t * t * (3.0f - 2.0f * t);
> }
> ```
>
> Add `#include <algorithm>`. Test in `tests/test_time_of_day.cpp`: 1 at 6 and 60, 0 at -6 and -40, rising between.
>
> **2. The rain block** in `WeatherController::apply_debug`. Replaces lines 345-352.
>
> ```cpp
> if (rainSky) {
>     m_clarity = 0.0f;
>     m_sunLux  = 0.0f;
>     // T does not copy the preset while it rains (apply_procedural_sky is skipped), so read it here.
>     if (!m_todLoaded) load_time_of_day_presets();
>     const int tod = glm::clamp(d.timeOfDay, 0, static_cast<int>(TimeOfDay::Count) - 1);
>     const TimeOfDayPreset& p   = m_tod[static_cast<size_t>(tod)];
>     const float            day = rain_sky_day_factor(p.sunElevationDeg);
>     // Light levels span five decades: blend in log space (in stops), not linearly.
>     const float night = std::max(d.rainNightSkyNits, 1.0e-4f);
>     m_skyNits = std::exp(glm::mix(std::log(night), std::log(std::max(m_skyNits, night)), day));
>     // EV is already a log scale: a plain mix is right.
>     m_evMin = glm::mix(p.ev100Min, m_evMin, day) - d.rainEvShift;
>     m_evMax = glm::mix(p.ev100Max, m_evMax, day) - d.rainEvShift;
>     m_debug->lampsOn = p.lampsOn;  // check: is lampsOn already kept in step somewhere else while it rains?
> }
> ```
>
> Why: `m_skyNits` reaches the shader as `camera.weather.y`, and `skyScale` multiplies the sky pixel
> (`lighting.frag:339`), the irradiance (`:626`), the reflections (`:685`) and the fog colour (`:940`). One number,
> no rebake, no new shader code. `day == 1` leaves every value exactly as it was.
>
> About `rainNightSkyNits`: a street lamp of about 1 300 cd at 8 m puts about 20 lux on the road, and asphalt of
> albedo 0.1 then shows about 0.6 cd/m². An overcast city night sky should sit a little under that, so start at
> 0.3 and tune by eye. This is reasoning, not a measurement.
>
> Unsure: whether `m_tod` is loaded in release builds. The header comment says the presets load in debug builds;
> `apply_debug` runs in both. Check that the release `time_of_day.toml` path resolves, or the midnight values will
> be the golden-hour fallback.
>
> **3. Smoothed extinction**, also in `apply_debug`, inside the block that computes `dt` (line 296).
>
> ```cpp
> // Fog follows the rain RATE within seconds; road wetness keeps its own slow integrator (RainSystem).
> const float sigma = rain_extinction_per_m(intensity_to_rain_rate(d.rainIntensity)) * d.rainMist;
> m_debug->rainAirSigma = util::math::exp_smooth(m_debug->rainAirSigma, sigma, 1.0f / d.rainAirSeconds, dt);
> ```
>
> Add to `DebugParams.h` next to `rainSkyBlend`: `float rainAirSigma = 0.0f;  // runtime, 1/m, never saved`.
> Check the namespace and the meaning of `k` in `Smoothing.h` before trusting this call.
>
> **4. Tunables** in `src/debug/Tunables.def` (check in `Tunables.h` how a new group gets its ImGui header; if a
> new group is awkward, put them in `"wet"`):
>
> ```cpp
> TUNE_F(rainMist, "wet", "rain_mist", 2.4f, 0.0f, 8.0f, "Rain mist (x drop extinction)", "%.2f", 2, NOPUSH, NOREL)
> TUNE_F(rainAirSeconds, "wet", "rain_air_seconds", 3.0f, 0.2f, 30.0f, "Rain air response (s)", "%.1f", 1, NOPUSH, NOREL)
> TUNE_F(rainNightSkyNits, "wet", "rain_night_sky_nits", 0.3f, 0.0f, 20.0f, "Rain night sky (cd/m2)", "%.2f", 2, NOPUSH, NOREL)
> ```
>
> Why 2.4: today's fog at rain 1.0 is $1/150\ \text{m} = 6.67\ \text{km}^{-1}$. The drops alone give
> $2.77\ \text{km}^{-1}$ at 25 mm/h. $6.67 / 2.77 \approx 2.4$. The multiplier stands for the mist and spray that
> come with real rain, so rain 1.0 keeps today's look.
>
> **5. Pack it** in `SceneParamsUniform::update`, line 37 (per world unit, so the shader does no conversion):
>
> ```cpp
> ubo.skyHorizonClear = glm::vec4(p.skyHorizonClear, p.rainAirSigma / util::units::kWuPerMetre);  // w = rain sigma, 1/WU
> ```
>
> **6. The shader**, `lighting.frag` line 935:
>
> ```glsl
> #define SP_RAIN_SIGMA sp.skyHorizonClear.w   // rain extinction, per WU (CPU: rain_extinction_per_m * mist)
> ...
> float fogT = (1.0 - exp(-fogDist * SP_RAIN_SIGMA)) * SP_FOG_MAX * fogClear;
> ```
>
> `fogDist63` is now unused by this line. Leave the slider or delete it; say which in the changelog. `fogClear`
> stays: it is 1 while the rain sky is latched, and the latch still waits for the road to dry. That is fine,
> because $\sigma_e$ is already 0 by then.

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| Scale `skyNits` by time of day (Solution) | One multiplier, no rebake, noon unchanged | The night sky is a dimmed day photo: wrong colour, no city underglow | First. It unblocks tasks 07 and 10 today |
| Rebake with a lower `set_hdri` exposure | Same picture, no shader path change | A cube rebake per change; cannot fade smoothly | If something reads the cube without `skyScale` |
| A dedicated night overcast HDRI | Right colour and underglow | A new asset from the Arch machine; a second swap to manage | After the look is approved with the multiplier |
| Procedural overcast (`sky.cloud = 1`) at night | Already physical, has `overcastZenithNits`, fades for free | Undoes the "any rain uses an HDRI" owner decision | Raise it with the owner before building |
| Fog: keep wetness, add a faster second integrator | Tiny diff | Two clocks for one thing; still not a rain rate | Never, really. Shown to make the point |
| Fog: $\sigma_e$ computed in GLSL from $R$ | No CPU function | A second copy of the formula; a `pow` per pixel | If the CPU side could not be touched |

The Solution uses the first row for the sky and CPU-side $\sigma_e$ for the fog. Both are the smallest change
that gives task 07 a dark sky and task 10 a single extinction number. The cost is an honest limit: the night
sky colour is still that of a day photo.

## Pattern in play

**Single source of truth**, and **one clock per phenomenon**. The extinction formula lives once, in
`RainPhysics.h`, with a test; the shader receives the result. The same idea is behind `bindings.glsl`, `Tunables.def`
and `RoadParams.h` (see [DESIGN_PATTERNS.md](../../docs/DESIGN_PATTERNS.md), section 5, DRY hotspots). The
second idea: fog follows rain rate in seconds, road wetness in minutes, the windshield on its own clock. The bug
here was two phenomena sharing one clock.

## Pitfalls

- Linear blend of sky level. At a 7 % day factor a linear mix of 0.3 and 100 000 gives 7 000 cd/m², a bright
  dusk. Blend logs.
- Reading `d.sunElevation` instead of the preset. It is stale during rain, because `T` only changes `timeOfDay`.
- Forgetting the EV clamps. A black sky with daylight exposure clamps gives a black screen, not a night.
- $\sigma_e(0) \ne 0$ because of the clamp inside `marshall_palmer_lambda`. Gate it.
- Units. $\sigma_e$ per metre, `fogDist` in WU. Convert once, on the CPU, with `kWuPerMetre`.
- Line 940 calls `normalize` on a vector that is zero straight below the camera (audit SH-25; the audit quotes
  older line numbers). You are editing these lines anyway; decide whether to fix it now and note it.
- Kill the app before rebuilding. It loads `.spv` at start (or use the hot reload from task 03).

## Resources

- **Fundamentals (read before any summary):** [PBR Book: transmittance](https://pbr-book.org/4ed/Volume_Scattering/Transmittance), [Gaffer on Games: integration basics](https://gafferongames.com/post/integration_basics/), [3Blue1Brown: differential equations](https://www.3blue1brown.com/topics/differential-equations)
- Rain guide, chapter 4 "The air" (Beer-Lambert, the $\sigma_e$ derivation, the visibility table, the night-sky
  list): [swish-rain-guide.pdf](../../docs/rain/guide/swish-rain-guide.pdf), source
  [tex/s4.tex](../../docs/rain/guide/tex/s4.tex). Plain version: [guide README](../../docs/rain/guide/README.md), sections 3 to 5.
- Marshall and Palmer (1948), the drop size distribution: <https://www.radartutorial.eu/15.weather/pubs/marshall-palmer-1948.pdf>
- Participating media lecture notes (extinction, transmittance): <https://cseweb.ucsd.edu/~tzli/cse272/wi2023/lectures/09_participating_media.pdf>
- Narasimhan and Nayar, "Shedding light on the weather": <https://cave.cs.columbia.edu/old/publications/pdfs/Narasimhan_CVPR03.pdf>
- Sources and what was checked: [research-notes.md](../../docs/rain/research-notes.md).
- Audit: [SH-25 and SH-10](../../docs/audit/shaders-lighting-and-weather/README.md).
- How to add a tunable: [RECIPES.md](../../docs/RECIPES.md). Photometric units in this project:
  [Photometry.h](../../src/utils/light/Photometry.h).

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)

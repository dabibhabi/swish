# 24. Weather over time

> **Kind:** 🌧 rain (RN10) · **Effort:** 2-3 days (estimate) · **Needs:** 05 (night sky and fog), 21 (factory and
> strategy) · **Audit ids:** none
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `src/core/App/App.cpp` at lines 39-54 and find the rain-level table and its four side effects
> - [ ] **Measure:** a noon chase-camera clip while pressing `R` from 0 to 1.0; count the frames where reflections jump
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** a rain rate that wanders on its own, a smooth lighting cross-fade, and rare lightning
> - [ ] **Done-check:** `tests/test_rain_rate.cpp` passes, and the repeated clip has no frame where reflections jump
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

Real rain is never a switch with three positions. It drifts: a shower builds, eases, comes back. Picture a dog
on a long elastic lead tied to a post. The dog wanders wherever it likes, but the further it strays, the harder
the lead pulls it home. The rain rate will be that dog, and the post is "ordinary rain". This task also makes
the light change with the weather the way it does outdoors, slowly, like a dimmer and not a light switch, and
adds a rare flash of lightning that shows the whole wet scene for an instant.

## Why it matters

Today the `R` key steps through three fixed levels. When rain starts, the sky you see fades over 20 seconds,
but the light that the sky casts on the road and the car swaps in a single frame, and the sun drops to zero in
that same frame. The eye catches that pop every time. A passing shower is also what ties the rest of the rain
work together: fog follows the rain rate at once, the road follows through its slow wetness, the windshield
through its own. Three different time scales are what make weather feel real.

## What exists today

| File | What is there now |
|---|---|
| [src/core/App/App.cpp](../../src/core/App/App.cpp) lines 39-54 | `set_rain_level`: the table `{0.0f, 0.35f, 1.0f}` (line 40), then four side effects: renderer, car, the debug slider, and a sky preset switch |
| [src/core/App/AppInput.cpp](../../src/core/App/AppInput.cpp) lines 57, 86 | `R` calls `on_cycle_rain`, which is `set_rain_level(rain_level() + 1)` |
| [src/renderer/RainSystem/RainPhysics.h](../../src/renderer/RainSystem/RainPhysics.h) lines 30-32 | `intensity_to_rain_rate`: intensity 1 = 25 mm/h, linear |
| [src/renderer/WeatherController/WeatherController.cpp](../../src/renderer/WeatherController/WeatherController.cpp) lines 280-287 | The rain-sky latch: on with any rain, off when the road wetness falls below a threshold |
| same file, lines 296-309 | The fade clock `rainSkyBlend`: fade-in only, only with the procedural sky, snaps back to 0 |
| same file, lines 345-352 | In rain: clarity 0, sun 0 lux, exposure clamp shifted. All at once |
| same file, lines 356-364 | `set_hdri` is called the moment the HDRI index changes. It refills the one set of cubes: this is the one-frame swap |
| [src/renderer/IBLManager/IBLManager.h](../../src/renderer/IBLManager/IBLManager.h) lines 46, 50-52, 62-67 | `set_hdri`, the background prefetch, cube sizes (irradiance 32, prefiltered 256 with 5 mips) |
| [shaders/common/bindings.glsl](../../shaders/common/bindings.glsl) lines 28-31 | Set 3: irradiance, prefiltered, BRDF LUT. `src/renderer/Bindings.h` includes this file |
| [shaders/lighting.frag](../../shaders/lighting.frag) lines 47-48 and 339, 626, 671, 685, 709, 931, 940 | The two cube samplers and their seven read sites. It is the only shader that reads them |
| [src/debug/SceneParamsUniform.cpp](../../src/debug/SceneParamsUniform.cpp) line 68 | `rainSkyBlend` already reaches the shader as `sp.atmoFlags.z` |
| [src/debug/DebugParams.h](../../src/debug/DebugParams.h) lines 96-101 | `rainSkyFadeSeconds = 20`, the latch threshold, the runtime blend |
| [src/utils/fsm/Fsm.h](../../src/utils/fsm/Fsm.h) lines 1-28, 127-131, 159 | The table state machine: `make_machine`, `validate`, `step` returning `{state, handled, actions}` |
| [docs/tutorials/typed-cpp/09-weather-reducer.md](../../docs/tutorials/typed-cpp/09-weather-reducer.md) | Why the whole weather state suits a reducer, and how the `R` key works today |

There is no lightning anywhere in `src/` or `shaders/`.

## Measure first

1. Record a 30 second clip, or ten `scripts/arch/snap.sh` shots two seconds apart, from the chase camera at
   noon while pressing `R` once from 0 to 1.0. Find the frame where the car's reflections and the road's ambient
   light change. Note how many frames it takes (expect one).
2. The same at midnight, and one still at rain 0 and at rain 1.0, for later comparison.
3. `Lighting` GPU time from task 01's table at rain 0 and 1.0.
4. On paper: with mean 5 mm/h and a spread of 0.85 in $\ln R$, what are the rates one and two spreads above and
   below the mean?

Prediction: "During the 20 s fade the Lighting pass costs X ms more. After it, the cost is the same as before."

## Your task

1. **A rain rate that wanders.** Model $x = \ln R$ ($R$ in mm/h) as an Ornstein-Uhlenbeck process:
   $\mathrm{d}x = -\theta\,(x-\mu)\,\mathrm{d}t + s\,\mathrm{d}W$. Advance it with the exact update, which is
   correct for any frame time:

   $$x_{t+\Delta} = \mu + (x_t-\mu)\,e^{-\theta\Delta} + s\sqrt{\frac{1-e^{-2\theta\Delta}}{2\theta}}\;\xi,
   \qquad \xi \sim \mathcal{N}(0,1)$$

   Write it as a small pure step function with a unit test. Start with $\mu = \ln 5$, $1/\theta$ of three
   minutes, and $s$ set so $R$ wanders between about 1 and 30 mm/h. The `R` key stays as an override.
2. **Cross-fade the lighting.** Keep two sets of irradiance and prefiltered cubes, clear and rain, and blend
   them with one weight: the same weight that fades the visible sky. Sun, clarity and exposure follow it.
3. **Lightning.** A strong, slightly blue directional flash from a random direction for 2 to 4 frames, rare,
   only in heavy rain.

## Done when

- [ ] `tests/test_rain_rate.cpp` passes: no noise pulls toward the mean; two half steps equal one full step;
      `dt = 0` changes nothing; a long seeded run has the right mean and spread
- [ ] In Auto mode the rain rate changes on its own over minutes; fog follows at once, road wetness lags
- [ ] `R` cycles Auto, 0, 0.35, 1.0 and the three fixed levels behave exactly as before
- [ ] The clip from "Measure first", repeated: no single frame where reflections or ambient light jump
- [ ] The fade also runs backward when the rain stops and the road dries
- [ ] A flash lights the scene for 2 to 4 frames, casts shadows from its direction, and never repeats within a second
- [ ] Rain 0 looks the same as before, by day and at night (weight 0 must sample only the first set)
- [ ] `Lighting` GPU time outside a fade is unchanged; the number during a fade is in "My notes"
- [ ] `tests/golden/release_spv.sha256` changes for `lighting.frag.spv`. Intended: record it in the changelog.
      Do not regenerate goldens just to pass
- [ ] New numbers are lines in `src/debug/Tunables.def` and rows in `docs/rain/tuning-notes.md`

## Think about it first

1. The naive update is `x += -theta * (x - mu) * dt + s * sqrt(dt) * xi`. What happens to it at 20 fps against
   240 fps? What does the exact update give for two steps of $\Delta/2$ compared with one of $\Delta$ when
   $\xi = 0$?
2. A step function that draws its own random number cannot be tested for an exact value. Where should the
   random number come from?
3. The process lives in $\ln R$, so $R$ is never zero. How does it ever stop raining?
4. The lighting shader reads the cubes at seven places. How do you blend two sets without paying for fourteen
   reads on every pixel of every frame?
5. In rain the sun is at 0 lux. What does that free up for a lightning flash, and what comes with it for nothing?

> [!question] Interview nugget: Two Sigma, D. E. Shaw
> "Write the Euler step for an Ornstein-Uhlenbeck process. At what time step does it go unstable, and why is the exact update immune?" This is a whiteboard question; only a derivation you did yourself survives it.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - The rain level and its side effects: `App.cpp` 39-54; the key: `AppInput.cpp` 57 and 86.
> - Pure rain functions and their tests: `src/renderer/RainSystem/RainPhysics.h`, `tests/test_rain.cpp`.
> - The state machine: `src/utils/fsm/Fsm.h` (the example in the header comment), `tests/utils/test_fsm_Fsm.cpp`,
>   `docs/tutorials/typed-cpp/04-fsm-engine.md` and `09-weather-reducer.md`. Pure steps: chapter 12.
> - The one-frame swap: `WeatherController.cpp` 356-364. The snap of sun and clarity: 345-352. The fade clock:
>   296-309. The early return for the procedural sky: 310-314.
> - The cubes: `IBLManager.h` 46-59 and the members below line 62; the set layout is built in `IBLManager.cpp`.
> - The read sites: `grep -n "irradianceMap\|prefilteredMap" shaders/lighting.frag`. The existing weight:
>   `sp.atmoFlags.z`.
> - Where the sun reaches the shaders: `set_weather` calls in `WeatherController.cpp` (113, 265, 353).
> - Guide chapter 4, "The sky and the weather over time".

> [!hint]- Hint 2: the approach
>
> **Rate.** A struct with one float (the state), a struct of parameters, and a function that takes the state, the
> parameters, `dt` and one standard normal number, and returns the new state. The caller owns the random
> generator. Parameterise by the long-run spread $\sigma = s/\sqrt{2\theta}$; the noise term is then
> $\sigma\sqrt{1-a^2}$ with $a = e^{-\theta\Delta}$, and no unit of $s$ has to be remembered. Map the rate to
> the 0..1 intensity with a small dry threshold so showers end.
>
> **Override.** A four-state ring on the `R` key: Auto, Dry, Light, Heavy. In Auto the app steps the process each
> frame and applies the result. In the other three it applies the fixed level, as today. Split the body of
> `set_rain_level` so "apply this intensity" is one function both paths call.
>
> **Cross-fade.** Give `IBLManager` two cube sets. The dry environment always bakes into set A, the rain HDRI
> into set B. Add two bindings to descriptor set 3. In the shader, wrap every read in a helper that returns set
> A at weight 0, set B at weight 1, and the mix in between. Make the fade clock run both ways and on both sky
> paths, and blend sun, clarity and the exposure shift by the same weight.
>
> **Lightning.** A second pure step: a countdown plus a direction. While it runs, the weather controller sends
> the flash through the sun slot (direction, lux, colour) and scales the sky. Shadows follow because every pass
> already reads the sun direction.
>
> Order: rate and test, override, two-way fade of the scalars, second cube set, lightning.

> [!hint]- Hint 3: a snippet for the hard part
>
> The exact update, parameterised by the long-run spread:
>
> ```cpp
> // x = ln(R in mm/h). xi is one standard normal sample, supplied by the caller.
> inline RainRateState rain_rate_step(RainRateState s, const RainRateParams& p, float dt, float xi) {
>     const float mu = std::log(p.meanMmH);
>     const float a  = std::exp(-std::max(dt, 0.0f) / p.relaxS);           // e^{-theta dt}
>     // s * sqrt((1 - e^{-2 theta dt}) / (2 theta)) with s = sigma * sqrt(2 theta) is sigma * sqrt(1 - a^2).
>     return {mu + (s.x - mu) * a + p.sigmaLog * std::sqrt(1.0f - a * a) * xi};
> }
> ```
>
> With $1/\theta = 180$ s and $\sigma = 0.85$: $s = 0.85\sqrt{2/180} \approx 0.090$. One spread around 5 mm/h is
> 2.1 to 11.7 mm/h; two spreads is 0.9 to 27 mm/h.

> [!question] Interview nugget: Citadel Securities
> "What is the stationary variance of your process, and the correlation between two samples taken $\Delta$ apart?" Your own seeded test already measures both, if you wrote it.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> Not compiled, not run. The `IBLManager` part is a design: its `.cpp` was not read line by line for this page.
>
> **1. The rate** (`src/renderer/RainSystem/RainRate.h`, std only, next to `RainPhysics.h`):
>
> ```cpp
> #pragma once
> #include <algorithm>
> #include <cmath>
>
> namespace swish {
>
> struct RainRateParams {
>     float meanMmH  = 5.0f;    // the "post": long-run median rate
>     float relaxS   = 180.0f;  // 1/theta: how fast it is pulled back
>     float sigmaLog = 0.85f;   // long-run spread of ln R
>     float dryMmH   = 2.0f;    // below this nothing falls
>     float fullMmH  = 25.0f;   // intensity 1, as in intensity_to_rain_rate
> };
> struct RainRateState { float x = 1.609438f; };  // ln 5
>
> // rain_rate_step: see Hint 3.
>
> inline float rain_rate_to_intensity(RainRateState s, const RainRateParams& p = {}) {
>     return std::clamp((std::exp(s.x) - p.dryMmH) / (p.fullMmH - p.dryMmH), 0.0f, 1.0f);
> }
>
> }  // namespace swish
> ```
>
> Why the exact update: it is the true distribution of the process after any $\Delta$, so 20 fps and 240 fps
> give the same weather. Why $\xi$ is an argument: the function has no hidden state, so a test can pass 0 and
> check an exact number, and a replay can feed recorded samples. Why a dry threshold: with these numbers the rate
> is below 2 mm/h about 14 % of the time ($P(z < (\ln 2 - \ln 5)/0.85)$), which gives real gaps between showers.
>
> Tests (`tests/test_rain_rate.cpp`, tag `[rain]`): `rain_rate_step({3.0f}, p, 180.0f, 0.0f).x` is
> `Approx(mu + (3 - mu) * std::exp(-1.0f))`; two steps of 5 s with `xi = 0` equal one of 10 s; `dt = 0` returns the
> input; 200 000 steps of 1 s with `std::mt19937{42}` and `std::normal_distribution<float>` give a mean within
> 0.05 of `mu` and a spread within 0.05 of 0.85.
>
> **2. The override** (in `App`, or a small header next to it):
>
> ```cpp
> namespace fsm = swish::util::fsm;
> enum class RainMode : u8 { Dry, Light, Heavy, Auto, Count };
> enum class RainEv : u8 { CycleKey, Count };
> enum class RainAct { None };
>
> inline constexpr auto kRainMode = fsm::make_machine<RainMode, RainEv, fsm::NoCtx, RainAct>(
>     RainMode::Dry,  // start dry, as AppInit does today with set_rain_level(0)
>     {{.state = RainMode::Dry}, {.state = RainMode::Light}, {.state = RainMode::Heavy}, {.state = RainMode::Auto}},
>     {{.from = RainMode::Dry, .event = RainEv::CycleKey, .to = RainMode::Light},
>      {.from = RainMode::Light, .event = RainEv::CycleKey, .to = RainMode::Heavy},
>      {.from = RainMode::Heavy, .event = RainEv::CycleKey, .to = RainMode::Auto},
>      {.from = RainMode::Auto, .event = RainEv::CycleKey, .to = RainMode::Dry}});
> static_assert(fsm::validate(kRainMode).ok());
>
> void App::on_cycle_rain() {
>     m_rainMode = fsm::step(kRainMode, m_rainMode, RainEv::CycleKey, fsm::NoCtx{}).state;
>     if (m_rainMode != RainMode::Auto) apply_rain_intensity(kRainLevels[static_cast<int>(m_rainMode)]);
> }
>
> void App::update_weather(float dt) {            // once per frame, before the renderer update
>     if (m_rainMode != RainMode::Auto) return;
>     m_rainRate = rain_rate_step(m_rainRate, m_rainRateParams, dt, m_normal(m_rng));
>     apply_rain_intensity(rain_rate_to_intensity(m_rainRate, m_rainRateParams));
> }
> ```
>
> `apply_rain_intensity(float)` is lines 43-53 of today's `set_rain_level`, unchanged. Move `kRainLevels` from inside
> that function to file scope. Keep `set_rain_level` as a
> thin wrapper if other code calls it (`AppInit.cpp` line 84 does). The enum order puts the three fixed levels at
> 0, 1, 2 so the old table still indexes. `m_rng` is a `std::mt19937` with a fixed seed, so a replay sees the same
> weather. A table machine is more than a four-state ring needs; it is used because the ring is validated at
> compile time and because the next state ("storm", "clearing") is one row. Chapter 09 of the typed-C++ tutorial
> argues the whole weather state is better as a reducer; this ring would become one of its fields.
>
> **3. The cross-fade.**
>
> - `IBLManager`: group the irradiance cube, the prefiltered cube and their views into a `struct CubeSet` and hold
>   `std::array<CubeSet, 2>`. Give `set_hdri`, `bake` and `bake_atmosphere` a `slot` argument. The environment
>   cube used during convolution is scratch and stays single. Extra memory: about
>   $256^2 \times 6 \times 8\ \text{B} \times 1.33 \approx 4.2$ MB.
> - `bindings.glsl`: `#define BIND_IBL_IRRADIANCE_B 3` and `BIND_IBL_PREFILTERED_B 4`. `Bindings.h` picks them up.
>   The set layout and the descriptor writes in `IBLManager.cpp` gain the two bindings.
> - `WeatherController`: the dry environment (preset HDRI or procedural bake) goes to slot 0, the rain HDRI to
>   slot 1. Replace the fade clock at 296-309 with a two-way one, before the early return at 310:
>
> ```cpp
> const float stepW        = dt / std::max(d.rainSkyFadeSeconds, 1.0e-3f);
> m_debug->rainSkyBlend    = std::clamp(m_debug->rainSkyBlend + (rainSky ? stepW : -stepW), 0.0f, 1.0f);
> const float w            = m_debug->rainSkyBlend;
> // ... later, replacing the block at 345-352:
> m_clarity = glm::mix(d.clarity, 0.0f, w);
> m_sunLux  = glm::mix(d.sunLux, 0.0f, w);
> m_evMin   = d.evMin - d.rainEvShift * w;
> m_evMax   = d.evMax - d.rainEvShift * w;
> ```
>
>   The latch at 280-287 switches the procedural sky off as soon as it rains. With two slots the dry sky must keep
>   baking into slot 0 while `w > 0`; read `procedural_sky_active` and line 310 with that in mind.
>
> ```glsl
> // lighting.frag. sp.atmoFlags.z is the rain-sky weight; it is uniform, so these branches are safe for texture().
> layout(set = SET_IBL, binding = BIND_IBL_IRRADIANCE_B) uniform samplerCube irradianceMapB;
> layout(set = SET_IBL, binding = BIND_IBL_PREFILTERED_B) uniform samplerCube prefilteredMapB;
>
> vec3 iblIrradiance(vec3 d) {
>     float w = sp.atmoFlags.z;
>     if (w <= 0.0) return texture(irradianceMap, d).rgb;
>     if (w >= 1.0) return texture(irradianceMapB, d).rgb;
>     return mix(texture(irradianceMap, d).rgb, texture(irradianceMapB, d).rgb, w);
> }
> vec3 iblPrefiltered(vec3 d, float lod) {
>     float w = sp.atmoFlags.z;
>     if (w <= 0.0) return textureLod(prefilteredMap, d, lod).rgb;
>     if (w >= 1.0) return textureLod(prefilteredMapB, d, lod).rgb;
>     return mix(textureLod(prefilteredMap, d, lod).rgb, textureLod(prefilteredMapB, d, lod).rgb, w);
> }
> ```
>
>   Replace the seven reads with the helpers. The sky pixel at line 339 already blends with `atmoFlags.z` for the
>   procedural sky; read that block before changing it, so the sky is not blended twice.
>
> **4. Lightning.**
>
> ```cpp
> struct LightningParams { float perMinute = 2.0f; float minIntensity = 0.6f; float flashS = 0.05f; float gapS = 1.0f; };
> struct LightningState  { float flashLeft = 0.0f; float quiet = 0.0f; float azimuth = 0.0f; };
>
> // u01 and uAz are uniform samples in [0,1) from the caller. Pure: state in, state out.
> inline LightningState lightning_step(LightningState s, const LightningParams& p, float dt, float intensity, float u01,
>                                      float uAz) {
>     s.flashLeft = std::max(s.flashLeft - dt, 0.0f);
>     s.quiet     = std::max(s.quiet - dt, 0.0f);
>     const bool strike = intensity >= p.minIntensity && s.quiet <= 0.0f && u01 < p.perMinute / 60.0f * dt;
>     if (strike) s = {p.flashS, p.gapS, uAz * 2.0f * util::units::kPi};
>     return s;
> }
> ```
>
> In `WeatherController`, after the sun is computed and while `flashLeft > 0`: direction from the azimuth at about
> 50 degrees elevation (the file's `sun_dir_from_az_el` does this), colour about `(0.8, 0.87, 1.0)`, a `flashLux`
> tunable in place of `m_sunLux`, and `m_skyNits` times a second tunable. `flashS = 0.05` is three frames at
> 60 fps; clamp it to at least two frame times. `gapS = 1` keeps flashes under three per second, the usual
> photosensitivity limit, and the effect needs an off switch in the settings. Thunder waits for task 28.
>
> **5. Tunables.** Lines in `src/debug/Tunables.def` for the five rate parameters, `lightningPerMinute`,
> `lightningLux` and `lightningSkyMul`; `rainSkyFadeSeconds` exists. Append them to `docs/rain/tuning-notes.md`.

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| Three fixed levels (today) | Predictable for screenshots and tests | No showers | Keep it as the override |
| OU process in $\ln R$, exact update (Solution) | Three numbers; frame-rate independent; testable | Never fully dry without a threshold; no fronts or seasons | Now |
| A wet/dry Markov chain plus OU while wet | Real dry spells with their own durations | More states and numbers to tune | When the threshold version feels too regular |
| Two cube sets, one weight (Solution) | Smooth; no cost outside a fade | 4 MB; two bindings; seven read sites wrapped | Now |
| Re-bake a blended environment each frame | One set of cubes | A bake per frame for 20 s (the bake is about 5 ms by the code comment) | If descriptor bindings are scarce |
| Flash through the sun slot (Solution) | Shadows and wet highlights for nothing | Only valid while the sun is at 0 lux | In rain, which is the only time it fires |

The Solution keeps the fixed levels as the override, so every earlier screenshot recipe still works. The
cross-fade is the costly part: it touches the IBL manager, one descriptor set and seven shader lines. It blocks
nothing and unblocks time-of-day cross-fades, which need the same two sets.

## Pattern in play

**Functional core, imperative shell.** `rain_rate_step` and `lightning_step` are pure: state in, state out,
randomness passed in. `App` and `WeatherController` are the shell that owns the state and the generator.
Swish already does this in `wiper_step` (`src/scene/Entity/Wiper.h`) and `gearbox_shift_step`. **State
machine as data**: the `R` ring is a validated table, like the light example in `Fsm.h`. **Cross-fade with
one weight**: one number drives the sky, the cubes, the sun and the exposure, so they cannot disagree.

## Pitfalls

- Drawing the random number inside the step. The test then needs tolerances everywhere and replay breaks.
- Intensity hovering at the dry threshold makes `preset_for_rain` flip the sky preset back and forth. Start
  rain above 2 mm/h and stop it below 1, or let the latch own the decision.
- Blending the cubes but still snapping sun and clarity. The pop moves from the reflections to the shadows.
- A flash raises scene brightness thousands of times for three frames. Check that auto-exposure does not chase
  it and that TAA does not smear it for a second.
- A high flash direction exercises the shadow cascades far from where the sun usually sits. If the near road
  goes black, lower the elevation and write it down.

> [!question] Interview nugget: IMC
> "$\ln R$ is normal with mean $\mu$. Is the mean rain rate $e^{\mu}$? If not, what is it?" Tuning `meanMmH` by hand and watching the average come out high is how this sticks.

## Resources

- **Fundamentals (read before any summary):** [Probability, Statistics and Random Processes (Pishro-Nik)](https://www.probabilitycourse.com/), [3Blue1Brown: differential equations](https://www.3blue1brown.com/topics/differential-equations), [&lt;random&gt;](https://en.cppreference.com/w/cpp/numeric/random), [std::normal_distribution](https://en.cppreference.com/w/cpp/numeric/random/normal_distribution)

- Rain guide, chapter 4 "The air", section "The sky and the weather over time":
  [swish-rain-guide.pdf](../../docs/rain/guide/swish-rain-guide.pdf); source [tex/s4.tex](../../docs/rain/guide/tex/s4.tex).
- [docs/rain/guide/README.md](../../docs/rain/guide/README.md), gaps 3 and 9, decision "Rain control".
- D. T. Gillespie, "Exact numerical simulation of the Ornstein-Uhlenbeck process and its integral", Physical
  Review E 54, 1996 (the exact update used here). No link: find it by title.
- [docs/tutorials/typed-cpp/04-fsm-engine.md](../../docs/tutorials/typed-cpp/04-fsm-engine.md),
  [09-weather-reducer.md](../../docs/tutorials/typed-cpp/09-weather-reducer.md),
  [12-pure-step-functions.md](../../docs/tutorials/typed-cpp/12-pure-step-functions.md).
- cppreference, `std::normal_distribution`: <https://en.cppreference.com/w/cpp/numeric/random/normal_distribution>.
- W3C, Web Content Accessibility Guidelines 2.1, success criterion 2.3.1 "Three Flashes or Below Threshold".
- Goldens: [tests/golden/README.md](../../tests/golden/README.md).

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)

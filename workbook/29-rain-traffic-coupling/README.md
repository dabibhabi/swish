# 29. Traffic coupling

> **Kind:** 🌧 rain (RN12) · **Effort:** 3-5 days (estimate), after traffic exists · **Needs:** NPC traffic T1
> (outside the workbook), 22 (entity manager), 17 (lit spray), 19 (windshield), 06 (forward light list) ·
> **Audit ids:** none
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `src/renderer/SpraySystem/SpraySystem.h` at lines 35-36 and 90 and find how the wheel emitters reach the spray pass
> - [ ] **Measure:** baseline shots 20 m behind task 22's second car (rain 1.0, noon and midnight, chase and cockpit) and the spray GPU times
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** the prototype only: spray from the car ahead wets your glass, the second car gets a plume, its headlights light the rain
> - [ ] **Done-check:** `tests/test_spray_hit.cpp` passes, and at 20 m behind the glass beads faster than in open rain
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

Driving behind a truck in the rain is driving through a second, dirtier rainstorm that the truck makes. Every
car on a wet road drags a cloud. If you follow one, its cloud lands on your windshield. If one comes toward
you, its headlights light up all the rain between you. Until now each rain effect in Swish knew about one car.
This task is where they start to know about each other. Most of it cannot be built until there is traffic, so
this page is mainly a design, plus three small experiments you can run today with the second car from task 22.

## Why it matters

A wet highway with traffic and no spray looks like a model railway. Spray is also what makes following
distance a decision in the rain: close in and you cannot see. And oncoming headlights through rain are the
brightest thing in a night drive, because raindrops throw light forward, toward the driver facing the lamp.

## What exists today

| File | What is there now |
|---|---|
| [tasks/todo.md](../../tasks/todo.md) lines 22, 70 | **T1** (first traffic slice) and **A0** (groundwork) are unticked. There is no NPC traffic |
| [docs/research/traffic-ai/roadmap/README.md](../../docs/research/traffic-ai/roadmap/README.md) lines 81-115 | A0: what blocks traffic today. A1: first traffic, its tests and its draw-call warning |
| [src/core/App/App.h](../../src/core/App/App.h) line 70 | One car. Task 22 replaces this with an entity manager and a second Porsche |
| [src/renderer/SpraySystem/SpraySystem.h](../../src/renderer/SpraySystem/SpraySystem.h) lines 20, 35-36, 90 | 4096 particles in total; `wheel[4]` emitters; `set_emitters(emitters, count)` |
| [src/renderer/SpraySystem/WheelSpray.h](../../src/renderer/SpraySystem/WheelSpray.h) lines 37-45, 69 | `SprayEmitter`, `kMaxWheelEmitters = 4`, `wheel_spray_rate`. Task 17 adds the mass-flow form |
| [shaders/windshield_wetness.frag](../../shaders/windshield_wetness.frag) line 83 | The only source of water on the glass: `w += p.intensity * p.dt * 0.7` |
| [src/renderer/WindshieldRainPass/WindshieldRainPass.cpp](../../src/renderer/WindshieldRainPass/WindshieldRainPass.cpp) lines 36-48, 192, 232 | The push block and where the intensity is stored and pushed |
| [src/scene/SceneTypes.h](../../src/scene/SceneTypes.h) lines 128, 136 | `MAX_POINT_LIGHTS = 32`, `MAX_SPOT_LIGHTS = 40`; the comment says 7 spots are the player's car lights and the rest go to the nearest street lamps |
| [src/scene/Entity/CarLights.h](../../src/scene/Entity/CarLights.h) lines 28, 40-48 | Headlight, tail and brake light kinds and how their intensity is derived |
| [shaders/lighting.frag](../../shaders/lighting.frag) line 940 | The rain fog colour, where a "fog instead of particles" tier would act |
| [workbook/17](../17-rain-lit-spray/README.md), "Tiers for traffic" | The plan this page builds |

**What can start now, and what cannot.** T1 is the gate (roadmap A0 and A1).

| Piece | Can start now? | Why |
|---|---|---|
| The spray-on-glass maths and its test | **Yes** | A pure function of two poses and a speed |
| `sprayHit` in the wetness map, from one lead car | **Yes**, with task 22's second car | Put the second car 20 m ahead at the player's speed |
| More than four emitters; a plume on a second car | **Yes**, with tasks 17 and 22 | The emitter array is already a count plus a list |
| One oncoming pair of headlights lighting the rain | **Yes**, with tasks 06, 07 and 22 | Turn the second car round and switch its lights on |
| The mid-range billboard | **Yes**, as a forced tier on the second car | One quad, the lighting function of task 17 |
| Choosing tiers among 30 cars; hysteresis; budgets | **No** | Needs many cars with real distances and speeds (roadmap A1) |
| Which NPC headlights get one of the 40 spot slots | **No** | Needs the traffic's lane and heading data, and a count that changes every frame |
| Plumes that follow lane changes and braking | **No** | Needs IDM and MOBIL motion (roadmap A1) |
| Cost at 40 cars | **No** | The roadmap already warns that draw calls grow as cars times submeshes |

## Measure first

1. With task 22's second car parked: screenshots at rain 1.0, noon and midnight, chase and cockpit camera, with
   the player 20 m behind it. This is the "no coupling" baseline.
2. GPU time of `SpraySim`, `SprayDraw` and `WindshieldRain` from the task 01 table, rain 1.0.
3. Count the lights in use on a lit stretch of road at night: how many of the 40 spot slots are taken? (Log
   `numSpotLights` once.)
4. On paper: a car with four 0.30 m tyres on a 1 mm film at 30 m/s, $\eta = 0.1$. How many kg/s go airborne?
   Spread evenly over a cone cross-section of radius 4 m, how does that flux compare with 25 mm/h of rain
   (which is $25\ \text{kg/m}^2$ per hour)?

Prediction: "At 20 m behind a car at 30 m/s the spray wets the glass N times faster than the heaviest rain."

## Your task

1. **A plume for every car, in tiers.** Compute particles for the nearest few cars, one lit billboard per car
   at mid range, nothing but fog beyond. Write the tier choice as a pure function with hysteresis.
2. **Spray on your glass.** Add a `sprayHit` term to the windshield wetness map. Each car ahead has a cone
   behind it; inside a cone the glass gains water at a rate proportional to that car's airborne flow
   $\eta\,\dot m$, with

   $$\dot m = \rho\, b\, h\, v$$

   and falling with distance. Pure function, unit test.
3. **Oncoming headlights light the rain.** The forward light list of task 06 must contain NPC headlights, chosen
   within the fixed light budget.
4. Write down, in "My notes", what you prototyped with the second car and what waits for T1.

## Done when

Prototype, with the second car (possible now):

- [ ] `tests/test_spray_hit.cpp` passes: zero outside the cone, zero when the lead car is stationary or the road
      is dry, largest on the axis, falling with distance, linear in speed and in water depth
- [ ] Following the second car at 20 m at rain 0.35: the windshield beads faster than in open rain; dropping
      back 80 m returns it to the rain-only rate. Screenshot pair at the same time after a wipe
- [ ] The second car has its own plume; the player's plume is not thinner than before
- [ ] The second car facing you with headlights on at midnight: the rain between you is brighter than the rain
      beside you (needs task 07)
- [ ] Rain 0 looks the same as before; on a dry road following the car adds nothing to the glass

With traffic (after T1):

- [ ] Every car within the fog distance has a plume of some tier; no car switches tier back and forth
- [ ] `SprayDraw` GPU time with 40 cars at rain 1.0 is within the budget you wrote down
- [ ] At most the budgeted number of NPC headlights are real lights; the rest are emissive only
- [ ] `tests/golden/release_spv.sha256` changes for `windshield_wetness.frag.spv` and the spray shaders.
      Intended: record it in the changelog. Do not regenerate goldens just to pass

## Think about it first

1. The spray pass has 4096 particles for one car. With six cars in range, what are the three ways to share
   them, and what does each do to the player's own plume?
2. A car sits at the boundary between "particles" and "billboard". What happens on screen if the tier is chosen
   from distance alone each frame? What is the usual cure?
3. Task 19 skips the windshield pass when it is dry and not raining. It decides that from an upper bound on the
   wetness. What must change in that bound when spray can wet the glass at rain 0?
4. With $g = 0.8$ a drop sends far more light forward than back. Which lights the rain you see more: your own
   headlights or an oncoming car's? What does that say about which NPC lamps deserve a light slot?
5. An NPC stores "road piece, distance along it, lane", not a world position (roadmap A0). Where should the
   cone test be done so the origin rebase cannot break it?

> [!question] Interview nugget: Google
> "Each frame, pick the best 8 of 200 lights under a fixed budget without flicker. Which algorithm, what cost, and how do you stop churn?" You can name the trade-offs only if you watched your own ranking pop.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - The emitter list: `SpraySystem.h` 35-36 and 90, `SpraySystem.cpp` `update`, `shaders/spray_sim.comp` (the line
>   that picks a wheel from the particle index), `App.cpp` where the four emitters are built (388-411 before task 17).
> - The glass: `windshield_wetness.frag` line 83, `WetnessPush` in `WindshieldRainPass.cpp` 36-48, and the upper
>   bound you added in task 19.
> - The lights: `SceneTypes.h` 128-160, `shaders/common/lights.glsl`, `CarLights.h`, and what task 06 built.
> - Car poses: task 22's `EntityManager::get` and the car's position and forward accessors in `CarEntity.h`.
> - The design: rain guide chapter 8, "Particles, or something cheaper at distance?" and "Spray on your glass".
> - What traffic will give you: roadmap sections A0 and A1.

> [!hint]- Hint 2: the approach
>
> **Spray on glass.** Work in the lead car's frame. Take the vector from its rear to the player's windshield.
> Its part along the car's backward axis is the distance behind; the rest is the distance off the axis. Inside
> the cone, the airborne water $\eta\,\dot m$ is spread over the cone's cross-section at that distance, which
> gives a flux in kg per m² per second. Divide by the flux of the heaviest rain and you have the spray in the
> same unit as rain intensity. Add it to the intensity the wetness shader already uses. Sum over the cars ahead.
>
> **Tiers.** Give each car a tier from its distance to the camera, with two thresholds per boundary: a car
> moves to the cheaper tier a little further out than it moves back. Cap the particle tier by count, nearest
> first. Share one particle buffer by giving each particle an emitter index; the player keeps a fixed share.
>
> **Lights.** Rank NPC headlights by how much they can matter: distance, and whether the car faces the camera.
> Give the best few a spot slot. The rest keep an emissive lens and no light.
>
> **Prototype first.** Keep the second car on a string: a fixed offset ahead of the player, same speed. Build the
> pure function and its test, then the glass term, then the second plume, then the turned-round car with lights.

> [!hint]- Hint 3: a snippet for the hard part
>
> The cone test and the flux, for one lead car. Metres and SI units throughout:
>
> ```cpp
> // How hard one car's spray hits a point, as an equivalent rain intensity (1 = the heaviest rain, 25 mm/h).
> inline float spray_hit_intensity(Vec3 leadRearM, Vec3 leadFwd, float leadSpeedMps, float filmMm, Vec3 glassM,
>                                  const SprayHitParams& p = {}) {
>     if (leadSpeedMps <= 0.0f || filmMm <= 0.0f) return 0.0f;
>     const Vec3  d      = glassM - leadRearM;
>     const float behind = glm::dot(d, -leadFwd);                       // distance behind the car
>     const float length = std::min(leadSpeedMps * p.lifeS, p.maxLengthM);
>     if (behind <= 1.0f || behind >= length) return 0.0f;
>     const float radius = behind * p.tanHalfAngle;                     // cone radius at that distance
>     const float off    = glm::length(d + leadFwd * behind);           // distance from the axis
>     if (off >= radius) return 0.0f;
>     const float mdot = p.airborne * 4.0f * kWaterDensity * p.tyreWidthM * (filmMm * 1.0e-3f) * leadSpeedMps;   // kg/s
>     const float flux = mdot / (util::units::kPi * radius * radius);   // kg/m^2/s across the cone
>     const float fade = (1.0f - behind / length) * (1.0f - (off / radius) * (off / radius));
>     return flux * fade / p.fullRainFlux;                              // fullRainFlux = 25 kg/m^2/h in kg/m^2/s
> }
> ```

> [!question] Interview nugget: D. E. Shaw
> "Your model says following a car is seven times the heaviest rain. Walk me through the units. Which input dominates the error?" A number you derived by hand you can sanity-check; a pasted one you cannot.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> Not compiled, not run. This is mostly a design. `EntityManager` names come from task 22's page; the traffic
> types do not exist yet and are described, not named.
>
> **1. Spray on glass.** The function in Hint 3, with:
>
> ```cpp
> struct SprayHitParams {
>     float airborne     = 0.10f;    // eta: tuning number, the same one as task 17
>     float tyreWidthM   = 0.30f;
>     float tanHalfAngle = 0.20f;    // a cone of about 11 degrees
>     float lifeS        = 2.0f;     // the plume is two seconds of travel long ...
>     float maxLengthM   = 60.0f;    // ... up to this
>     float fullRainFlux = 25.0f / 3600.0f;   // 25 mm/h = 25 kg/m^2 per hour
> };
> inline constexpr float kWaterDensity = 1000.0f;   // kg/m^3 (not the world-unit factor)
> ```
>
> Hand check for "Measure first": $\dot m = 1000 \times 0.30 \times 0.001 \times 30 = 9$ kg/s per tyre, 36 for
> four, 3.6 airborne. At 20 m the radius is 4 m and the area 50 m², so the flux is 0.072 kg/m²/s. Heavy rain is
> 0.0069. On the axis at 20 m of a 60 m plume the fade is 0.67, so the result is about 7: seven times the heaviest
> rain. That is why following a truck blinds you, and why the value must be clamped before it is used.
>
> Wiring:
>
> - `App` (or the traffic update later) sums `spray_hit_intensity` over the cars ahead and passes one float to
>   the renderer beside the wiper frame. Convert positions with `util::units::to_m` (check the name in `Units.h`).
> - `WindshieldRainPass`: `pc.intensity = std::min(m_curIntensity + m_sprayHit, kMaxGlassIntensity)`. The shader
>   line stays `w += p.intensity * p.dt * WS_WET_GAIN`; no new shader term is needed if the push value carries
>   the sum. Multiply only the rain part by sky-open (task 13): spray reaches you in a tunnel too.
> - Task 19's gate: use the same sum in the upper bound and in the "not raining" test, or the pass will be
>   skipped while spray is landing at rain 0 on a wet road.
> - The drop layers in `windshield_rain.frag` scale with rain intensity; give them the same sum so spray shows
>   as fresh impact beads, not only as film.
>
> Test (`tests/test_spray_hit.cpp`): the cases in "Done when". Each is one call with hand-built vectors.
>
> **2. Tiers.**
>
> ```cpp
> enum class SprayTier : u8 { Particles, Billboard, Fog };
>
> // Hysteresis: a car leaves a tier at `out` and comes back at `in` (in < out), so it cannot flicker.
> inline SprayTier spray_tier(float distM, SprayTier prev, const SprayTierParams& p = {}) {
>     const float nearEdge = prev == SprayTier::Particles ? p.particlesOutM : p.particlesInM;   // 60 / 50
>     const float farEdge  = prev == SprayTier::Fog ? p.billboardInM : p.billboardOutM;         // 180 / 220
>     if (distM < nearEdge) return SprayTier::Particles;
>     return distM < farEdge ? SprayTier::Billboard : SprayTier::Fog;
> }
> ```
>
> - **Particles.** Raise `kMaxWheelEmitters` to 10: the player's four wheels plus two rear emitters for each of
>   the three nearest cars. In `spray_sim.comp` the particle index picks the emitter; reserve the first half of
>   the buffer for the player so its plume does not thin, and split the second half among the others. If more
>   than three cars want particles, the nearest three win and the rest fall to billboards.
> - **Billboard.** One camera-facing quad per car, anchored at the rear axle, stretched backward by speed, with
>   opacity from $\eta\,\dot m$. Light it per vertex with task 17's function and fade it against scene depth the
>   same way. Draw all of them in the spray pass as instances from a small per-frame buffer.
> - **Fog.** Nothing is drawn. When the camera itself is inside a cone (the Hint 3 test with the camera as the
>   point), shift the rain fog colour toward the spray colour and pull the fog in, as MotoGP did, instead of
>   drawing more particles in front of the lens.
>
> **3. Headlights in the light list.** There are 40 spot slots and the player's car uses 7. Budget 8 for
> traffic: four cars. Score each NPC headlight pair by `facing / (1 + dist^2)`, where `facing` is how directly
> the car points at the camera, clamped to 0..1, plus a small constant so cars ahead of you still count. Take the
> best four each frame, with the same in/out margin idea as the tiers. With $g = 0.8$ an oncoming lamp lights
> the rain you see many times more strongly than your own, so facing is the right weight. The other cars keep
> emissive lenses, which bloom and reflect in the wet road through SSR, and cost no light.
>
> **4. Where it runs.** The tier, the cone test and the light ranking all read "which cars are near, where, how
> fast". Do them in one traffic-side function that returns plain data (emitters, billboards, one float for the
> glass, a list of lights), and let `App` hand that to the renderer. Scene code still never calls Vulkan. Do the
> geometry in the render frame, after the treadmill offset is applied, so an origin rebase moves everything together.
>
> **5. Prototype with the second car.** In task 22's stretch goal the second car follows the lane at a fixed
> gap. Use that: 20 m ahead, the player's speed. Feed its pose to `spray_hit_intensity`; append two emitters for
> it; force its tier with a debug tunable to see the billboard; then park it facing the player with headlights on.

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| Particles for every car | One technique | Overdraw and sim cost grow with cars; the player's plume thins | Never beyond three or four cars |
| Three tiers with hysteresis (Solution) | Bounded cost; detail where the eye is | Three things to build and match in colour | With traffic |
| Billboards for all NPCs, particles only for the player | Simplest tiering | The car right ahead looks flat | A first traffic build |
| `sprayHit` as a CPU scalar added to intensity (Solution) | No shader change; testable | The whole glass wets evenly | Now |
| Splat each cone into the wetness map | Wets one side of the glass more than the other | A projection per car in the wetness pass | If uneven wetting is visible and missed |
| Read the spray particles on the glass plane | Physically tied to the plume | GPU readback or a second sim pass | Never for this effect |
| NPC headlights as real spots, ranked (Solution) | Lights the rain and the road correctly | Uses scarce slots; ranking can pop | With task 06's list |
| Raise `MAX_SPOT_LIGHTS` | No ranking | Every lit pixel loops over more lights | Only with clustered or tiled lighting |
| Emissive only | Free | Rain and road stay dark in front of oncoming cars | Far cars, always |

The Solution keeps each coupling a pure function of car poses, so all three can be tested with two hand-built
cars before traffic exists. It is blocked on T1 for everything that needs "many". It blocks nothing.

## Pattern in play

**Level of detail by tier, with hysteresis**: spend detail where the eye is, and never let an object sit on a
boundary. Swish already does the first half for trees (`DrawCall::treeLod`: a switch distance plus a
crossfade band). **A fixed budget with ranking**: the light list has 40 slots, so somebody must choose. And
**pure functions at a seam**: traffic produces plain data, the renderer consumes it, and neither includes the
other, which is the layering rule in `CLAUDE.md`.

## Pitfalls

- Forgetting task 19's gate. Spray at rain 0 on a wet road then never reaches the glass.
- Unclamped spray intensity. Seven times the heaviest rain turns the windshield white in a frame.
- Choosing tiers or lights from distance alone. They flicker at the boundary.
- Letting NPC emitters take particles from the player. The hero plume fades as traffic arrives.
- Doing the cone test in world units with a typed `1000`. Convert once with `Units.h`.
- Building tier selection before there is traffic to tune it against. Stop at the prototype.
- A parked second car makes no spray. Give it speed, or the test proves nothing.

> [!question] Interview nugget: Jane Street, Hudson River Trading
> "The cone test reads position, forward and speed from 40 large car objects. How many cache lines does one pass touch, and how would you lay the data out instead?" Counting it against your own `CarEntity` beats any generic answer.

## Resources

- **Fundamentals (read before any summary):** [Data-Oriented Design and C++ (Acton)](https://www.youtube.com/watch?v=rX0ItVEVjHc), [What every programmer should know about memory (Drepper)](https://people.freebsd.org/~lstewart/articles/cpumemory.pdf), [std::nth_element](https://en.cppreference.com/w/cpp/algorithm/nth_element)

- Rain guide, chapter 8 "Tyre spray", sections "Particles, or something cheaper at distance?" and "Spray on
  your glass": [swish-rain-guide.pdf](../../docs/rain/guide/swish-rain-guide.pdf); source
  [tex/s8.tex](../../docs/rain/guide/tex/s8.tex). The `sprayHit` line is in the wetness listing of chapter 7
  ([tex/s7.tex](../../docs/rain/guide/tex/s7.tex)).
- [docs/rain/guide/README.md](../../docs/rain/guide/README.md), gap 8, step RN12, decision "Spray for traffic".
- [docs/research/traffic-ai/roadmap/README.md](../../docs/research/traffic-ai/roadmap/README.md), A0 and A1;
  [tasks/todo.md](../../tasks/todo.md), items T1 and A0.
- Shawn Hargreaves, [MotoGP: spray and wakes](https://www.shawnhargreaves.com/blog/motogp-spray-and-wakes.html)
  (fog instead of particles inside a plume).
- Weir, Strange, Heffley, "Reduction of adverse aerodynamic effects of large trucks", FHWA-RD-79-84, 1978
  ([catalogue record](https://rosap.ntl.bts.gov/view/dot/753)); Flintsch and others, "Splash and Spray Assessment
  Tool Development Program", FHWA, 2014 ([record](https://rosap.ntl.bts.gov/view/dot/40866)). Only the records
  were read for the research notes; no measured $\eta$ was found.
- Workbook tasks [17](../17-rain-lit-spray/README.md) and [22](../22-patterns-entity-manager/README.md).
- [docs/DESIGN_PATTERNS.md](../../docs/DESIGN_PATTERNS.md).

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)

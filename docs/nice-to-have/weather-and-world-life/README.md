---
status: idea (not a commitment, nothing here is built)
written: 2026-11-26
owner: docs-scribe
---

# Weather and world life: storms, fog, snow, seasons, live NYC weather

> **Idea, not a plan.** Nothing on this page is built or scheduled. What exists today: falling rain, windshield
> drops and wipers, a wetness map, puddles, GPU road spray for the player's car, SSR + IBL reflections, a
> raymarched sky with haze from turbidity ([atmosphere.glsl](../../../shaders/common/atmosphere.glsl)) and six
> time-of-day presets ([TimeOfDay.h](../../../src/scene/TimeOfDay/TimeOfDay.h)). See [rain/README.md](../../rain/README.md) and
> [realism-features.md](../../realism-features.md). AI-assisted draft; check the facts before you build on them.
> Back to the [nice-to-have index](../README.md).

## 1. In plain words

The weather changes while you drive. A summer storm rolls in: the wind pushes the car, lightning lights the whole
expressway for a frame and the thunder comes a few seconds later. Morning fog hides the far exits and makes
headlights glow. In winter, snow falls, settles on the verge and the car's roof, and the road gets slippery.
Trucks ahead throw spray onto your windshield, and the oncoming headlights smear into long streaks on the wet
road. Trees change colour through the year, and if you want, Swish can copy today's real New York weather.

## 2. How it works (rigor)

### 2.1 One weather state drives everything

A small `WeatherState` (rain rate, wind vector, fog density and height, cloud cover, temperature, snow rate,
lightning rate) blends toward a target over minutes. Every system reads it; nothing reads its own copy.

```mermaid
graph LR
    SRC[preset, timeline, or live feed] --> WS[WeatherState: blended over minutes]
    WS --> RN[rain and snow particles]
    WS --> WT[wetness and snow cover maps]
    WS --> SK[sky: cloud cover, turbidity]
    WS --> FG[height fog]
    WS --> GR[tire grip factor]
    WS --> LT[lightning flashes]
    WS --> AI[traffic v0 and police sight range]
```

### 2.2 Storms: wind and lightning

- **Wind** gusts as filtered noise on a mean wind vector; the lateral force on the car is
  $F_y = \tfrac12\,\rho_\text{air}\,C_y\,A_\text{side}\,v_\text{rel,y}^2$ with $\rho_\text{air}\approx 1.2$ kg/m³. Rain
  streaks lean with the wind as they already lean with the car velocity.
- **Lightning:** a Poisson process with rate $\lambda_\text{L}$. A strike adds a short directional light and sky
  emission (two or three pulses over 0.2 s). Thunder arrives after $\Delta t = d / 343\ \text{m/s}$ for a strike at
  distance $d$ (needs [presentation](../presentation/README.md) audio). Auto-exposure must not chase the flash: hold
  it for the flash frames.

### 2.3 Fog

**Analytic height fog** first. With density $\rho(h) = \rho_0\,e^{-h/H}$ and a view ray from height $h_0$ with
vertical direction component $d_y$ over length $t$, the optical depth is closed-form:

$$\tau = \int_0^t \rho_0\,e^{-(h_0 + d_y s)/H}\,\mathrm ds
= \rho_0\,H\,e^{-h_0/H}\,\frac{1 - e^{-d_y t/H}}{d_y},\qquad T = e^{-\tau}$$

(use the limit $\rho_0 e^{-h_0/H}\,t$ when $d_y \to 0$). Blend $C = C_\text{scene}\,T + C_\text{fog}\,(1-T)$ in the
lighting or composite pass, with $C_\text{fog}$ lit by the sun phase function and the sky ambient so it matches the
atmosphere. **Volumetric fog** (froxels: a camera-aligned 3D grid filled and integrated in compute) is the
upgrade that lets headlights and street lamps make visible cones. The god-ray pass already covers sun shafts.

Gameplay: fog lowers $v_0$ for NPC drivers and the police line-of-sight range.

### 2.4 Snow

- **Falling snow** reuses the rain particle system with a terminal speed of about 1 m/s (rain is several m/s), a
  sideways flutter and bigger, softer sprites.
- **Cover:** snow builds where the surface faces up and sees the sky: $c \mathrel{+}= k\,r_\text{snow}\,\max(0, n_y)\,V_\text{sky}\,\Delta t$,
  with $V_\text{sky}$ from [SkyVisibility.h](../../../src/utils/light/SkyVisibility.h), so nothing settles under
  overpasses or in the tunnel. On the road, traffic clears the wheel paths (the same wheel-path idea as the rut
  shader, [ruts.glsl](../../../shaders/common/ruts.glsl)).
- **Grip:** packed snow $\mu \approx 0.2\text{–}0.3$, ice about 0.1, as a factor next to the wet-grip term
  ([WetGrip.h](../../../src/scene/Entity/WetGrip.h)).
- **Tracks:** the skid-mark ring buffer from [damage-and-physics](../damage-and-physics/README.md) doubles as tire
  tracks in snow.

### 2.5 Spray and splashes from NPCs

The spray system is single-car today ([SpraySystem.h](../../../src/renderer/SpraySystem/SpraySystem.h); the traffic
skill warns not to call the player setters N times). Generalise it to a list of emitters (one per wheel of the
nearest 8-16 cars), with emission $\propto v \cdot$ water depth. When the player is within about 30 m behind a car
(longer for a truck), add to the windshield wetness ([LensWetness.h](../../../src/renderer/WindshieldRainPass/LensWetness.h))
so the wipers have a real job.

### 2.6 Wet reflections of NPC lights

There is **no ray tracing** on MoltenVK, so reflections are IBL + SSR. SSR only reflects what is on screen:
oncoming headlights in view do reflect, but the long vertical streaks seen on real wet roads come from rough,
anisotropic microfacets at grazing angles that SSR does not stretch enough. Two cheap ways:

| Approach | Idea | Cost |
|---|---|---|
| Streak sprites | for each nearby NPC lamp, draw a vertical additive quad at its mirror point on the road plane, length growing with wetness and grazing angle, masked by puddles | tiny; works for off-screen lamps too |
| Stretched SSR | sample SSR with a kernel stretched along the screen vertical where the road is wet | one more blur pass |

A full planar reflection (render the scene mirrored about the road plane) is correct only on flat road and
doubles the geometry cost. Not recommended.

### 2.7 Seasons

- Sun path by date: declination $\delta \approx -23.44^\circ \cos\!\big(\tfrac{360^\circ}{365}(N + 10)\big)$ for day of year
  $N$, then elevation from latitude 40.7° (New York). Today the presets are fixed times of day only.
- Foliage: a hue and density shift on the tree leaf cards (green, autumn, bare), a snow variant in winter.
- World life: fewer pedestrians in the cold, holiday lights on the city blocks in December.

### 2.8 Live NYC weather (opt-in)

At start, a background thread fetches current conditions for a New York point from a public weather API (the US
National Weather Service API at api.weather.gov, no key needed; Open-Meteo is an alternative) and maps precipitation,
visibility, wind, temperature and cloud cover to a `WeatherState` target. Rules: **off by default**, a generic
client name in the request headers (no personal data), a timeout and a silent fallback to the preset, never block
the render thread, and the release build stays unchanged unless the owner turns it on.

### 2.9 Budgets and MoltenVK notes

- Height fog: a few ALU per pixel in an existing pass. Froxel fog: a 160 x 90 x 64 grid in compute, about 1 ms.
- Snow cover: a low-resolution mask updated a few times per second.
- MoltenVK: no geometry shaders, so streaks and particles are instanced quads from the vertex stage; compute,
  3D textures and indirect draws are fine.

### 2.10 Sources

- S. Hillaire, "A Scalable and Production Ready Sky and Atmosphere Rendering Technique", EGSR (2020).
- B. Wronski, "Volumetric Fog: Unified compute shader based solution to atmospheric scattering", SIGGRAPH
  Advances in Real-Time Rendering course (2014).
- J. S. Marshall, W. McK. Palmer, "The distribution of raindrops with size", *Journal of Meteorology* 5 (1948).
- NOAA / NWS public API documentation (api.weather.gov).

## 3. Choices for you

| Choice | Option 1 | Option 2 | Recommendation |
|---|---|---|---|
| **A. Fog** | analytic height fog | froxel volumetric fog | **Analytic first**; froxels when headlight cones are the goal. |
| **B. Weather source** | presets and a timeline | live NYC feed | **Presets first**; the live feed is a small opt-in extra later. |
| **C. Light streaks** | streak sprites | stretched SSR | **Sprites.** Cheap, and they work for off-screen lamps. |
| **D. Snow** | visual only | visual + grip + tracks | **Both at once**: grip is one factor, and snow without grip feels fake. |

**Smallest first step (1-2 days):** analytic height fog driven by one slider, plus lightning flashes (a Poisson
timer, a sun-direction flash and sky emission, exposure held). Two strong mood changes, no new systems.

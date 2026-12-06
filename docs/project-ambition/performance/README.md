# Ambition 5: how GTA VI holds 30 fps, and what that means for Swish

> Largely AI-generated (Claude), 2026-11-27. Back to the [project ambition index](../README.md).
> **Labels.** *Fact*: a primary or checked source. *Reported*: press summarising Digital Foundry; I did not
> watch the video or open the article. **Guess**: my reasoning. Rockstar has published nothing on GTA VI's
> technology. Nothing here is built, and **Swish has not been profiled**: its own numbers below are arithmetic
> from settings, not measurements.

**Picture version:** [performance-dark.pdf](performance-dark.pdf) (dark mode, diagrams and code).

This page builds on, and does not repeat:
[the perf plan: ten ranked cuts](../../../tasks/perf-todo.md) ·
[render pipeline, pass by pass](../../render-pipeline.md) ·
[the traffic ambition page: tiers and density](../traffic/README.md) ·
[papers](../papers/README.md#5-performance-how-a-dense-world-holds-30-fps).

> **Workbook overlap.** [Task 01 (GPU baseline table)](../../../workbook/01-gpu-baseline/README.md) is yours to
> build by hand, and it is the first step this page recommends. This page gives no solution to it.

## In plain words

Thirty frames a second means the console gets 33 milliseconds to do everything: move every car and person,
decide what is visible, and draw it. GTA VI spends that whole budget on purpose. It draws fewer pixels than the
screen has and scales the picture up. It shows less detail the further away something is, chosen so you cannot
see the swap. It only keeps the nearby world in memory. And it thinks hard about nearby things and rarely
about far ones.

None of these is a secret technique. The lesson for Swish is about choices: today Swish is set to draw about
thirteen times more pixels per second than GTA VI does.

## What the sources say

| Finding | Label | Source |
|---|---|---|
| All four consoles target 30 fps; none has a 60 fps mode | Reported | [Techtroduce](https://www.techtroduce.com/gta-6-digital-foundry-ps5-pro-performance-review), [VGTimes](https://vgtimes.com/gaming-news/175004-ray-tracing-realistic-physics-and-30-fps-digital-foundry-takes-a-technical-deep-dive-into-gta-6.html) |
| PS5 and PS5 Pro render at about 1440p internally. The Pro reconstructs to near-4K with Sony's machine-learning upscaler; the base PS5 uses a simple spatial upscale with no dynamic resolution, so it looks soft | Reported | VGTimes; [Sixth Star](https://sixthstar.net/guides/gta-6-graphics/) |
| PS5 Pro holds 30 fps with even frame pacing. Base PS5 drops into the 20s in city traversal, heavy traffic and explosions. Series S sits at 25-30 fps and can fall to about 20 in vehicle destruction | Reported | Techtroduce; [Pure Xbox](https://www.purexbox.com/news/2026/11/three-big-takeaways-from-digital-foundrys-gta-6-analysis-for-xbox-series-xs) |
| Ray-traced global illumination and reflections on both PlayStations; ray-traced shadows on the Pro only. Reflections can be noisy | Reported | VGTimes; Sixth Star |
| "Level-of-detail transitions are virtually imperceptible, even at long" range. Traffic, pedestrians and street lamps run to the horizon | Reported | VGTimes; Sixth Star |
| The world is tuned to fill the console's CPU and GPU at 30 fps; a 40 fps mode would cut the frame from 33.3 ms to 25 ms and need cuts to traffic, crowds or physics | Reported | Sixth Star; [earlier coverage](../traffic/README.md) |
| GTA V (2013-15) for comparison: deferred rendering; a low-detail environment cube map re-rendered **every frame** for reflections, about 30 draw calls per face, scenery only; four shadow cascades in one 1024 x 4096 texture; objects fade between detail levels with a dither pattern | Fact (a frame-by-frame study of the PC version) | [Courrèges, GTA V graphics study](https://www.adriancourreges.com/blog/2015/11/02/gta-v-graphics-study/) |
| Metro Exodus' engine streams and budgets textures, meshes and memory explicitly; Horizon's clouds fit a 2 ms budget by updating a fraction of the pixels each frame | Fact (talks, title pages checked today) | [papers](../papers/README.md#5-performance-how-a-dense-world-holds-30-fps) |

## How it probably works: maths and code guesses

Everything here is a **guess** unless a row above backs it. Numbers were computed today.

### 1. The budget is time, and it is fixed

$$ t_\text{frame} = \frac{1000}{\text{fps}}\ \text{ms}: \qquad 30 \to 33.3, \quad 40 \to 25.0, \quad 60 \to 16.7 $$

Going from 30 to 40 fps removes a quarter of the time. Everything that runs once per frame (moving cars,
animation, deciding what to draw) has to fit in what is left, which is why Digital Foundry expects no 60 fps
mode: the simulation fills the frame, not only the graphics.

### 2. Draw fewer pixels, then scale up

A 1440p image has 3.69 million pixels; 4K has 8.29 million. Rendering 1440p and scaling up shades **44 %** of
the pixels. Pixel work is the largest GPU cost in a deferred renderer, so this roughly halves it.

The useful measure is pixels shaded per second:

| | Pixels per frame | Frames per second | Pixels per second |
|---|---|---|---|
| GTA VI, PS5 | 3.69 M | 30 | 111 M |
| Swish today (2.0 supersampling on a maximised Retina window, 60 fps cap) | about 24 M | 60 | 1,440 M |
| Swish at 1.5 supersampling | 13.5 M | 60 | 810 M |
| Swish at 1.0 (native) | 6.0 M | 60 | 360 M |

Swish's default asks for **13 times** GTA VI's pixel rate. Native resolution is still 3.3 times. This is not a
fault: Swish draws one car on one road and can afford it on a desktop GPU. But it is where the fan noise comes
from, and it is the first dial to reach for. The perf plan already lists it (P1, the F3 key).

### 3. Detail you cannot see is not drawn

A simpler model differs from the full one by some error $e$ (metres). On screen that error is
$e \cdot f / d$ pixels at distance $d$, where $f$ is the focal length in pixels. Swap to the simpler model once
the error is under one pixel:

$$ d_\text{swap} = e \cdot f $$

For a 2560-wide image and a 70° lens, $f$ = 1,828 pixels:

| Simplification error | Safe to swap beyond |
|---|---|
| 1 cm | 18 m |
| 5 cm | 91 m |
| 25 cm | 457 m |

That is what "imperceptible transitions" means in numbers: every swap happens where it is smaller than a pixel.
GTA V also dithered the fade between levels so the swap is never a pop.

```cpp
// guess: pick a detail level so the error stays under one pixel
int pick_lod(const Mesh& m, float distance, float focal_px) {
    for (int lod = m.lod_count - 1; lod > 0; --lod)            // coarsest first
        if (m.error_m[lod] * focal_px / distance < 1.0f) return lod;
    return 0;                                                   // full detail
}
```

### 4. Only the nearby world is loaded

If you can see $R$ metres and move at $v$, the world enters view at $2Rv$ square metres per second. At
$R$ = 500 m and $v$ = 60 m/s that is 60,000 m² a second. If a 100 m by 100 m piece of city is 1 MB, the game
must load **6 MB a second**. A console SSD reads thousands of MB a second, so the disk is not the limit;
unpacking the data and handing it to the GPU is. This fits the Reddit commenters who rejected the idea that
traffic exists to slow you down for loading.

What the load does need is a head start. If a piece takes 2 s from request to ready, at 80 m/s it must be
requested 160 m before it is needed. Swish's treadmill already loads and drops road chunks around the player.

### 5. Think hard nearby, rarely far away

A cost that runs for every car every frame grows with the crowd. Update far things less often:

$$ \text{updates per frame} = N_\text{near} + \frac{N_\text{far}}{k} $$

With 150 cars, 30 near and 120 far updated every 8th frame, that is 45 updates per frame, not 150. The traffic
page's three tiers are this idea. Horizon's clouds do the same in space: update a fraction of the pixels each
frame and reuse the rest.

```cpp
// guess: spread the far cars over k frames
for (Car& c : near_cars) update(c, dt);
for (size_t i = frame % k; i < far_cars.size(); i += k) update(far_cars[i], dt * k);
```

### 6. Even frames matter more than fast ones

*Reported:* the PS5 Pro has "perfect frame pacing". On a 60 Hz screen, 30 fps is right when every frame is shown
for exactly two refreshes. If frames arrive unevenly (one refresh, then three), the average is still 30 but the
picture judders: 16.7 ms, then 50 ms. Swish had this exact bug and fixed it on 2026-11-26
([CL-04](../../audit/core-loop-input-and-timing/README.md): a 60 fps sleep cap on top of vsync gave uneven
pacing, most visible in turns). A future 30 fps cinema mode must hold each frame for a whole number of
refreshes, or the bug comes back.

## What this means for Swish

Swish is not GTA VI and does not need its tricks yet. It needs to **measure first**, then spend its frame on
what the player sees.

| Step | What | Where it already lives |
|---|---|---|
| 1 | Measure milliseconds per pass at rain 0 and rain 1 | [workbook task 01](../../../workbook/01-gpu-baseline/README.md) (yours to build) |
| 2 | Choose the supersampling default by eye with the A/B key | perf plan P1 |
| 3 | Skip work nobody can see: shadows with the sun off, reflections when dry, god-rays in rain, windshield copies at rain 0 | perf plan P3, P4, P7, P8 |
| 4 | Keep frame pacing even (already fixed); re-check it for any 30 fps mode | audit CL-04, fixed |
| 5 | Before traffic: a frame budget table, so every new system has a number to stay under | new (below) |
| 6 | With traffic: the three tiers and time-slicing | [traffic page](../traffic/README.md) |
| later | Detail levels for city blocks and trees by pixel error; a cheaper environment cube for reflections | new |

**A budget table to fill in after task 01.** One row per system, a target and the measured value. The targets
are placeholders for a 60 fps frame (16.7 ms), to be replaced by your measurements:

| System | Target (ms) | Measured |
|---|---|---|
| Shadows + G-buffer | 3.0 | |
| Lighting + sky | 3.0 | |
| Reflections, ambient occlusion, god-rays | 2.5 | |
| Rain, spray, windshield | 2.5 | |
| Post (anti-aliasing, bloom, composite) | 2.0 | |
| Traffic and police (CPU) | 1.0 | |
| Headroom | 2.7 | |

**Smallest first slice (0.5 day, after task 01):** fill the table from the profiler at 2.0, 1.5 and 1.0
supersampling, at rain 0 and rain 1, and pick the default. Pass test: one table in the changelog, and a default
chosen with a reason.

**What to copy, what to avoid.**

- Copy: a written frame budget; render scale as a deliberate choice; detail swaps under one pixel; far things
  updated less often; even frame pacing.
- Avoid: optimising before measuring; copying ray tracing (not available on macOS, and the reported result is
  noisy even on consoles); chasing 60 fps in a cinema or photo mode where 30 with blur looks better.

**Engine limits.** MoltenVK has no hardware ray tracing and no mesh shaders, so Nanite-style geometry is out;
the cluster-culling and error-based level selection ideas still apply on the CPU. Any change to the release
build's default output needs the golden tests and a sign-off.

## Open questions

- Every GTA VI number here is second-hand. The Digital Foundry article and video would settle the details
  (see [context to-do](../context-todo.md)).
- Swish's real frame cost is unknown until task 01 is done. The 13x figure compares pixel rates only; GTA VI
  does far more work per pixel and per frame.
- How GTA VI streams and what its detail levels are built from is not public.

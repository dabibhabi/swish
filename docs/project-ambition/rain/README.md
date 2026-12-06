# Ambition 4: rain like Project Cars

> Largely AI-generated (Claude), 2026-11-27. Back to the [project ambition index](../README.md).
> **Labels.** *Fact*: a primary or checked source. *Reported*: a developer interview or press. **Guess**: my
> reasoning about how it probably works. Slightly Mad Studios published no paper or talk on its rain. Nothing
> here is built.

**Picture version:** [rain-dark.pdf](rain-dark.pdf) (dark mode, diagrams and code).

This page builds on, and does not repeat:
[the rain guide: how drops, streaks, glass and wet roads are drawn](../../rain/guide/README.md) ·
[rain research notes](../../rain/research-notes.md) ·
[how rain is wired in Swish](../../rain/README.md) ·
[the workbook's rain tasks RN1-RN12](../../../workbook/README.md) ·
[papers](../papers/README.md#4-rain-the-project-cars-look).

> **Workbook overlap.** Tasks [14 (height-field puddles)](../../../workbook/14-rain-height-field-puddles/README.md)
> and [24 (weather over time)](../../../workbook/24-rain-weather-over-time/README.md) are yours to build by
> hand. This page is the idea that could come **after** them. It gives no solution to either task.

## In plain words

Most games paint rain: the road gets shiny everywhere at once, and puddles sit where an artist put them.
Project Cars 2 treats water as **stuff that sits on the track**. Rain adds it. The ground soaks some up. The
rest runs downhill and collects in the low spots, which are the same low spots as on the real circuit. The sun
and passing cars remove it, so a dry line appears where cars drive. The picture and the grip both read the same
water.

That is why its rain feels real: the puddle you see is the puddle that makes you slide, and it is there because
of the shape of the road.

Swish is unusually well placed to copy this. Its road already has real heights (from elevation data), its grip
already reads a wetness value and a puddle mask, and its rain already has a rate.

## What the sources say

| Finding | Label | Source |
|---|---|---|
| Rain is absorbed by the surface; porous ground (dirt, gravel) takes more than tarmac; once saturated, water pools | Reported (developer Andy Tudor; the game's launch post) | [GamingBolt interview](https://gamingbolt.com/project-cars-2-interview-with-andy-tudor-livetrack-3-0-esports-functions-career-mode-project-scorpio-and-more), [Xbox Wire](https://news.xbox.com/en-us/2017/09/22/project-cars-2-available-now-xbox-one/) |
| Water flows "down the track to its lowest point" and forms dynamic puddles; because tracks match the real ones, water pools "at the exact same spots" as in real life | Reported (same) | same |
| Drying depends on temperature and shade: hot days dry fast, tree shade is slow to develop a dry line | Reported (launch post) | Xbox Wire |
| The racing line dries faster as cars drive it and lay rubber; overtaking on a drying track means going onto the wet part | Reported (launch post; developer) | Xbox Wire; GamingBolt |
| The same system (LiveTrack 3.0) drives snow, ice, mist and wind, and affects grip on every track | Reported | Xbox Wire |
| A tyre blocking a drain made water pool more | Reported (one hands-on) | [Engadget](https://www.engadget.com/2017-06-14-project-cars-2-hands-on.html) |
| iRacing's rain is "all physically driven": track wetness, puddles, water pulled up by the cars' aerodynamics and thrown by the tyres. It contrasts this with "canned puddles where the look is entirely shader-driven" | Fact (the developer's own update) | [iRacing, Feb 2024](https://www.iracing.com/iracing-development-update-february-2024/) |
| Why the racing line is **slipperier** in the wet: asphalt has peaks and valleys; traffic polishes the peaks; water fills the valleys first and then becomes a film; a polished line has less room for water to hide | Fact (same update) | same |
| A small studio's cheap version: blend puddles in by a track mask and a wetness value, with a ripple normal map and sky reflections | Fact (developer blog) | [Brownmonster, 2026](http://www.brownmonster.co.uk/blog/2026/002_puddles/index.html) |
| No paper or conference talk exists for Project Cars' rain or LiveTrack | gap (searched twice) | |

Note the two games disagree on purpose: Project Cars says the line **dries** first; iRacing says the line is
**slicker** when wet. Both are true, at different moments of a shower.

## How it probably works: maths and code guesses

Everything here is a **guess** unless a row above backs it. The formulas are standard road-drainage and tyre
physics; the numbers were computed today. Code is illustrative C++.

### 1. Water is a number per patch of road

Split the road into cells (say 5 m long, one per lane). Each holds a water depth $h$ in millimetres and how
soaked the surface is. One balance equation per cell:

$$ \frac{dh}{dt} = \underbrace{R}_{\text{rain}} - \underbrace{I(s)}_{\text{soak in}} - \underbrace{E(T, \text{sun}, \text{wind})}_{\text{dry off}} - \underbrace{\nabla\!\cdot q}_{\text{run off}} - \underbrace{k\,n_\text{tyres}\,h}_{\text{cars}} $$

Tarmac soaks in almost nothing, so on a road the first three seconds of a shower already leave a film.

### 2. Run-off: water goes downhill, faster when deeper

Road engineers use Manning's formula for a thin sheet of water of depth $h$ on a slope $S$ (roughness
$n \approx 0.013$ for asphalt):

$$ v = \frac{1}{n}\, h^{2/3}\, S^{1/2} $$

On a normal 2 % cross-slope:

| Film depth | Speed of the sheet | Time to cross a 3.6 m lane |
|---|---|---|
| 0.5 mm | 0.069 m/s | 53 s |
| 1.0 mm | 0.109 m/s | 33 s |
| 2.0 mm | 0.173 m/s | 21 s |

Under steady rain the film settles where inflow equals outflow, $R\,x = v\,h$, so at the low edge of a lane of
width $x$:

$$ h = \left(\frac{n\,R\,x}{\sqrt S}\right)^{3/5} $$

| Rain | Steady film at the lane edge |
|---|---|
| light, 5 mm/h | 0.16 mm |
| heavy, 25 mm/h | 0.41 mm |
| violent, 50 mm/h | 0.63 mm |

So a well-drained road never gets deep. **Depth comes from shape**: a dip where the slope is zero. A dip fed by
200 m of two-lane road in heavy rain receives 10 litres a second; a 5 m by 3 m puddle with a blocked drain
rises about 40 mm a minute. That is the "puddle at the bottom of the hill" from the interviews, and it is why
real geometry gives real puddles for free.

```cpp
// guess: one step of the water strip. Cells run along the road; `z` is road height from the elevation data.
auto sheet = [](float h_mm, float slope) {                               // Manning, metres per second
    return std::pow(h_mm * 1e-3f, 2.0f / 3.0f) * std::sqrt(slope) / kManning;
};
for (int i = 1; i + 1 < n; ++i) {
    Cell& c = cell[i];
    c.h += (rain_mm_s - soak(c) - evaporation(c)) * dt;                  // add and remove in place
    c.h -= c.h * std::min(1.0f, sheet(c.h, kCrossfall) * dt / kLaneWidth);        // off the side, to the gutter
    int lower = z[i + 1] < z[i - 1] ? i + 1 : i - 1;                     // along the road, to the lower cell
    float drop = (z[i] + c.h * 1e-3f) - (z[lower] + cell[lower].h * 1e-3f);
    if (drop > 0) {
        float moved = c.h * std::min(1.0f, sheet(c.h, drop / kCellLength) * dt / kCellLength);
        c.h -= moved;  cell[lower].h += moved;
    }
    c.h *= 1.0f - kPerTyre * tyres_this_step[i];                         // cars clear the line
}
```

I ran this model in a short script: 600 m of road falling at 1 % into a dip and rising again, heavy rain
(25 mm/h) for 10 minutes, the gutter blocked for 25 m at the bottom. The drained road settled at **0.41 mm**,
matching the table, and the dip reached **20.6 mm**. The deepest cell was the lowest one.

### 3. Drying, and the dry line

Evaporation in real life is slow, roughly 0.1 to 1 mm per hour depending on heat, sun and wind (a rough range,
not sourced). A 0.5 mm film would take 30 to 150 minutes to dry on its own. Games speed this up.

Cars are much faster than the sun. If each tyre pass removes a fraction $k$ of the water under it, the film
after $N$ passes is $h_N = h_0 (1-k)^N$:

| $k$ per pass | Passes to cut the film to a tenth |
|---|---|
| 0.05 | 45 |
| 0.10 | 22 |
| 0.20 | 11 |

On a road with traffic that is a minute or two. The dry line is not painted: it is the cells cars drove over.

### 4. One water value, two readers

The picture and the grip must read the same $h$. Grip falls as the film fills the road's texture
(the iRacing explanation), then collapses when the tyre rides up onto the water:

$$ \mu(h) = \mu_\text{wet} + (\mu_\text{dry} - \mu_\text{wet})\,e^{-h/h_0} $$

With Swish's own $\mu_\text{dry} = 1.05$, $\mu_\text{wet} = 0.60$ and a texture depth $h_0 = 0.3$ mm: 1.05 dry,
0.92 at 0.1 mm, 0.77 at 0.3 mm, 0.62 at 1 mm. Hydroplaning starts near the NASA (Horne) speed

$$ v_p \approx 10.35\,\sqrt{p_\text{psi}}\ \text{mph} $$

which is 62 mph (27.9 m/s) at 250 kPa. Swish already uses 28 m/s in
[`WetGrip.h`](../../../src/scene/Entity/WetGrip.h); softer tyres plane sooner (53 mph at 180 kPa).

### 5. Spray is the water the tyre moved

A tyre of width $w$ rolling at $v$ through a film $h$ displaces $\dot m = \rho\,w\,h\,v$: **9 kg of water a
second** per tyre at 30 m/s through 1 mm, 18 kg through 2 mm. So spray should scale with the local $h$ and
with speed, and should vanish on the dry line. Swish's spray already exists; it needs the local depth as input.

## How Swish makes this real

| Piece | Swish today | What the idea adds | Effort |
|---|---|---|---|
| Wetness | one number for the whole world, rising at 0.08/s and falling at 0.012/s | a **water strip**: a depth per 5 m of each lane, in road coordinates | 2-3 days |
| Puddles | a noise mask, the same in the shader and in the grip code | puddle depth from the strip: water collects where the real road dips | with the strip |
| Road height | real, from elevation data; grade is known at every point | used as the "downhill" for run-off | none |
| Drying | the global fall rate | per-cell: sun and time of day, shade under overpasses and in tunnels, and tyres | 1-2 days |
| Dry line | none | needs traffic (T1): every car clears the cells it drives over | with T1 |
| Grip | reads wetness and the puddle mask | reads the local depth $h$ | small |
| Spray | exists | scaled by local depth | small |

Size: the whole 30-mile corridor at 5 m cells and 6 lanes is about 58,000 numbers (226 KB). Only the 2 km
around the player needs updating each step: 2,400 cells.

**Smallest first slice (2 days, after workbook task 14):** a one-lane water strip on the LIE that fills from
rain, drains off the side by the cross-slope, and runs downhill along the road using road height. Draw it as a debug overlay coloured by depth. Pass test: with
steady rain the deepest water appears at the lowest point of a known dip (the Greenpoint Avenue cut), and a
flat stretch settles at a fraction of a millimetre, as the table predicts.

**What to copy, what to avoid.**

- Copy: water as a per-place amount; one value for the picture and the grip; puddles from real shape; drying by
  sun, shade and cars.
- Avoid: a full 2-D fluid simulation (the 1-D strip along each lane gives the visible result); real-life drying
  speed (too slow to notice); a dry line painted by hand.

**Engine limits.** The strip is CPU data in road coordinates, so it survives the treadmill's origin rebase. To
reach the shader it must be uploaded as a small texture or buffer along the visible road; that is new plumbing.
The puddle look itself (mirror roughness, ripples, reflections of the sky cube) is already in the rain guide.

## Open questions

- No technical source for LiveTrack. Whether it is a 2-D fluid, a 1-D strip or baked flow maps is unknown; the
  developer's phrase is "fluid dynamics".
- The evaporation range and the per-tyre clearing fraction are mine.
- Group 4 of [the Reddit list](../reddit-todo.md) would add what sim racers say makes the rain convincing.

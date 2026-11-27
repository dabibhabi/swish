---
written: 2026-11-26
status: guide (AI-assisted; code facts read from source, nothing was run; designs are untested)
---

# Making it rain: the Swish rain guide

> **Largely AI-generated (Claude), owner review pending.** Swish is named for the sound of tyres on a wet road, so
> rain is the project's signature. This folder explains what makes rain look real and what to build next.
> Labels used here and in the PDF: **Fact** (a cited source backs it), **Practice** (a widely used technique),
> **Reasoning** (this guide's own argument or derivation, untested in Swish).

| File | What it is |
|---|---|
| [swish-rain-guide.pdf](swish-rain-guide.pdf) | The full guide: 36 pages, 14 TikZ diagrams and plots, 17 numbered equations with derivations, 7 code listings, 22 references |
| [tex/](tex/) | The LaTeX source, one file per chapter. Rebuild with `pdflatex main.tex` three times in that folder |
| [../research-notes.md](../research-notes.md) | The research behind it: every source, what was opened, what could not be verified |
| [../README.md](../README.md) | How the rain code is built today (architecture). Some of its numbers are out of date, see below |
| [../tuning-notes.md](../tuning-notes.md) | Knobs and measurements from each rain phase so far |

## 1. In plain words

**Rain is a costume the whole scene puts on.** Almost everything you would call "rain" is what water does to
light, and very little of it is the falling drops.

- **The road becomes a dark mirror.** Water fills the rough surface, so the road gets darker and shinier. Looked
  at from a low angle, as a driver does, it reflects almost everything.
- **Every light grows a long tail on the road.** The tiny bumps on a wet road each act as a little mirror. Along
  the line between you and a lamp, many of them can catch the light. Off to the side, few can.
- **The air glows.** Rain between you and a lamp knocks some of its light sideways, so far lamps wear soft halos
  and the distance fades to grey.
- **A raindrop is a tiny glass marble.** It shows a small picture of everything around it. So drops are bright
  near lamps and in headlight beams, and almost invisible in the dark between.
- **Drops on the windshield are little magnifying glasses.** Each one shows the street upside down. Small ones
  stick, big ones run down, and at speed the wind pushes the middle-sized ones up the glass.
- **Tyres are squeegees.** A wide tyre at highway speed moves several litres of water every second. Part of it
  becomes the cloud behind the car. That cloud is the "swish".
- **Water finds the low ground.** Real puddles sit in the wheel tracks and at the low edge of the road, and rain
  stops under a bridge.

**Where Swish stands.** The physics under the rain is already right: drop sizes, fall speeds, how much the road
darkens, how reflective water is. What is missing is mostly **light** and **place**: rain that is lit by the
lamps it falls past, water that knows where the roof is and where the road dips, and air that glows.

## 2. What is built

Read from the code on 2026-11-26. Nothing was run. "Both" means release and debug builds.

| Part | How it works now | Build |
|---|---|---|
| Falling rain | Up to 8192 instanced quads in two depth layers, in a 20 m box round the camera. Sizes follow Marshall-Palmer, speeds the Gunn-Kinzer fit, intensity 1 = 25 mm/h. Wind with gusts, minus the car's velocity. **Unlit**, one constant colour | both |
| Windshield | Procedural drop height field, refraction of a copy of the frame, a wetness map that flows down at rest and up at speed, rigged wipers | both |
| Wet road | One global wetness value. Lekner-Dorf darkening, roughness × 0.35, water F0 0.02, flattened normals, noise puddles, wheel ruts, procedural ripples, anisotropic lamp streaks, SSR gated by wetness | both |
| Tyre grip | Friction 1.05 dry, 0.60 wet, 0.08 hydroplaning above 28 m/s in standing water. Same puddle mask as the picture | both |
| Spray | 4096 compute particles, unlit. One emitter in release, four wheel emitters in debug | both / debug |
| Splashes | Ring and droplet sprites on a flat plane at car height | debug |
| Car body | Static beads that do not move | both |
| Sky | Rain swaps to an overcast HDRI, sun to 0 lux, rain fog. Same daytime sky at night | both |

**Documents that have fallen behind the code** (found while reading):

- [tasks/todo.md](../../../tasks/todo.md) says "Rain round 3 … not started". P1 to P4 are done.
- Ruts, ripples, lamp streaks and Lekner-Dorf are labelled "debug-only" in `Tunables.def` and the tuning notes.
  They run in release since batch 4A.
- [../README.md](../README.md) lists drop density 85, refraction 0.070 and other values. The code has 60 (unused),
  0.095 and different masks.
- A comment in `SpraySystem.cpp` says release cannot get wet. The `R` key works in release.

## 3. The ten gaps

| # | Gap | PDF chapter |
|---|---|---|
| 1 | Rain falls through overpasses and inside the tunnel; the road is wet under roofs | 3 |
| 2 | Streaks and spray are not lit by headlights or lamps; no light scattering in beams | 3, 4 |
| 3 | Rain at night uses a daytime sky; the lighting swaps in one frame | 4 |
| 4 | Puddles are noise; they ignore the road's crown, ruts and drains | 5 |
| 5 | No splash when a wheel hits a puddle; splashes are debug-only and unlit | 6 |
| 6 | Drops only on the windshield; none on side glass, hood or roof; no runs on paint | 7 |
| 7 | Wipers leave no film or streaks; the view behind wet glass is not blurred properly | 7 |
| 8 | No spray from other cars, none landing on your glass (needs traffic) | 8 |
| 9 | Three fixed rain levels; no passing showers; no lightning | 4 |
| 10 | No sound | 9 |

## 4. Twelve steps, each with something to see

Effort is an **estimate** in focused days and leaves out review and in-app checks. Check each step the way the
project already requires: build on the Arch machine, capture with `scripts/arch/snap.sh`, compare rain at 0 and at
1.0, by day and at night.

| Step | Build | Demo: what you will see | Days |
|---|---|---|---|
| RN1 | Night rain sky; fog tied to rain rate | At midnight the sky is near black and every light stands out. Fog clears when the shower stops while the road stays wet | 1-2 |
| RN2 | Lit streaks | Rain sparkles in your headlight beams and glows round lamps; nearly invisible in the dark between | 1-2 |
| RN3 | Roof map | In the tunnel: streaks stop, the road dries over a few metres, the windshield stops collecting drops | 2-4 |
| RN4 | Rain glow and headlight cones | Distant lamps wear halos; your beams are visible cones in the wet air | 1-2 |
| RN5 | Height-field puddles | Water sits in the wheel ruts and at the low edge, grows with rain, shrinks back to the same places. Grip follows | 2-3 |
| RN6 | Splashes in release | Small lit crowns near the car; a sideways burst when a wheel hits a pool; none in the tunnel | 2-3 |
| RN7 | Lit spray, four emitters in release | A plume behind each wheel that brightens when lit from behind and thickens through puddles | 1-2 |
| RN8 | Windshield: gating, blur, wiper film | Lamps bloom softly through wet glass; a smear follows the blade for half a second; no cost when dry | 3-4 |
| RN9 | Side glass and moving water on paint | Beads streak backward on side windows at speed; runs on the doors | 3-5 |
| RN10 | Varying rain, lighting cross-fade, lightning | Showers build and pass over minutes; the light changes smoothly | 2-3 |
| RN11 | Rain sound (needs an audio library) | Tyre hiss rising with speed and water depth; drumming on the roof that stops in the tunnel | 3-5 |
| RN12 | Traffic coupling (needs NPC traffic) | Every car drags a plume; following one wets your glass; oncoming headlights light the rain | 3-5 |

Total 24 to 39 days. **RN1 to RN5 are about one to two weeks and change the night look the most.** They need
nothing that does not already exist.

```mermaid
graph LR
    RN1[RN1 night sky, fog] --> RN2[RN2 lit streaks]
    RN2 --> RN4[RN4 glow, cones]
    RN1 --> RN10[RN10 weather over time]
    RN3[RN3 roof map] --> RN5[RN5 puddles]
    RN5 --> RN6[RN6 splashes]
    RN6 --> RN7[RN7 lit spray]
    RN2 --> RN7
    RN3 --> RN8[RN8 windshield]
    RN8 --> RN9[RN9 side glass, paint]
    AUD[audio library] --> RN11[RN11 rain sound]
    TRF[NPC traffic] --> RN12[RN12 traffic coupling]
    RN7 --> RN12
```

## 5. The maths in one table

Derivations are in the PDF. $R$ is rain rate in mm/h, $D$ drop diameter in mm.

| What | Formula | Meaning |
|---|---|---|
| How many drops | $N(D) = 8000\,e^{-\Lambda D}$, $\Lambda = 4.1\,R^{-0.21}$ | mostly tiny drops, a few big ones; heavier rain adds big ones |
| Fall speed | $v_t = 9.65 - 10.3\,e^{-0.6D}$ m/s | a 2 mm drop falls at 6.5 m/s |
| Apparent angle | $\theta = \arctan(v_\text{car}/v_t)$ | at 30 m/s rain comes at the glass 78° from vertical |
| Scattering | $p(\theta) = \dfrac{1-g^2}{4\pi(1+g^2-2g\cos\theta)^{3/2}}$, $g \approx 0.8$ | drops throw light forward: oncoming headlights dazzle, your own barely show |
| Shelter | test the roof map at $(x,z) - \dfrac{h_r - y}{v_t}\,\mathbf{u}$ | the dry patch under a bridge shifts downwind |
| Haze | $T = e^{-\sigma_e d}$, $\sigma_e = \pi N_0/\Lambda^3$ | 25 mm/h: about 2.8 per km from the drops alone |
| Wet albedo | $A_w = \dfrac{(1-R_l)(1-p)A_d}{1-pA_d}$ | asphalt 0.12 becomes 0.066; pale paint darkens less |
| Water reflectance | $F_0 = \left(\tfrac{0.33}{2.33}\right)^2 = 0.02$, $F = F_0 + (1-F_0)(1-\cos\theta)^5$ | 2 % head-on, 57 % at 10 m ahead, 88 % at 50 m |
| Light streaks | sideways tilt turns the reflection by $2\delta\tan\varepsilon$, forward tilt by $2\delta$ | at a 5° grazing angle the highlight is 11 times longer than wide |
| Puddle depth | $d = \max(0,\ \ell - z)$ | water level minus road height |
| Impacts | $\Phi = N_0\left[\tfrac{9.65e^{-\Lambda D_0}}{\Lambda} - \tfrac{10.3e^{-(\Lambda+0.6)D_0}}{\Lambda+0.6}\right]$ | 25 mm/h: about 2500 visible drops per m² per second |
| Ring speed | $c = \sqrt{\tfrac{g\lambda}{2\pi} + \tfrac{2\pi\gamma}{\rho\lambda}} \ge 0.23$ m/s | ripples spread at 25 to 50 cm/s |
| Bead sticks while | $mg\sin\alpha \le k\,w\,\gamma(\cos\theta_R - \cos\theta_A)$ | beads up to about 5 mm stay put; bigger ones run |
| Spray | $\dot m = \rho\,b\,h\,v$ | a 0.3 m tyre on 1 mm of water at 30 m/s meets 9 kg of water per second |

## 6. Engineering decisions

| Decision | Options | Recommendation |
|---|---|---|
| Roof map source | render a top-down depth pass; bake from the corridor | Bake first: the data exists and the tunnel is the worst case. Render later, when trucks need it |
| Streak lighting | per pixel; per vertex with a short light list | Per vertex, 4-8 nearest lights |
| Headlight beams | ray-march; cone mesh | Cone mesh now; march inside the god-rays pass once traffic has headlights |
| Puddles | noise mask; road height field | Height field feeding the same shared mask, so shading, SSR and grip stay in step |
| Lamp streaks | anisotropic lobe; plain GGX | Check that plain GGX gives streaks first; keep the anisotropic lobe as a strength control |
| Reflections | SSR only; SSR plus analytic lights | Analytic lights for every lamp and car light, SSR for the rest. There is no ray tracing on this platform |
| Splash count | physical; representative | Representative: 1-3 per m² near the camera, scaled by rain rate |
| Spray for traffic | particles for all; tiers | Particles for the nearest few cars, billboards mid-range, fog beyond |
| Rain control | three levels; varying rate | Varying rate, with the `R` key as an override |
| Drop pattern code | keep the Heartfelt-derived pattern; rewrite | Keep while private; rewrite before any commercial use (its licence is reported as non-commercial) |
| Release or debug | ship in release; debug first | Debug first with tunables in `Tunables.def`; promote when it holds at rain 0 and 1.0 |

## 7. Example code

The PDF has seven listings, each tied to a step. They are illustrations to adapt: **not in the repository, not
compiled.**

| Listing | Step | Chapter |
|---|---|---|
| A lit streak (phase function, ambient cube, nearest lights) | RN2 | 3 |
| Roof test for streaks and road wetness | RN3 | 3 |
| Depth-aware rain glow in the bloom combine | RN4 | 4 |
| A road height field and the water on it | RN5 | 5 |
| One ripple ring as a normal offset | RN6 | 6 |
| One update of the windshield wetness map | RN8 | 7 |
| Lit soft spray particle | RN7 | 8 |

## 8. What to look into

1. Sébastien Lagarde, "Water drop" series: [1](https://seblagarde.wordpress.com/2012/12/10/observe-rainy-world/) (what rain looks like, the best checklist), [2a](https://seblagarde.wordpress.com/2012/12/27/water-drop-2a-dynamic-rain-and-its-effects/), [2b](https://seblagarde.wordpress.com/2013/01/03/water-drop-2b-dynamic-rain-and-its-effects/) (rain, splashes, ripples, puddles, costs), [3a](https://seblagarde.wordpress.com/2013/03/19/water-drop-3a-physically-based-wet-surfaces/), [3b](https://seblagarde.wordpress.com/2013/04/14/water-drop-3b-physically-based-wet-surfaces/) (wet surfaces), [4a](https://seblagarde.wordpress.com/2013/09/08/water-drop-4a-reflecting-wet-world/) (why reflections stretch).
2. Natalya Tatarchuk, [Artist-directable real-time rain rendering in city environments](https://advances.realtimerendering.com/s2006/Chapter3-Artist-Directable_Real-Time_Rain_Rendering_in_City_Environments.pdf), SIGGRAPH 2006 course.
3. Sarah Tariq, [Rain](https://developer.download.nvidia.com/SDK/10/direct3d/Source/rain/doc/RainSDKWhitePaper.pdf), NVIDIA, 2007.
4. Garg and Nayar, [Photorealistic rendering of rain streaks](https://www.cs.columbia.edu/CAVE/publications/pdfs/Garg_TOG06.pdf) (2006) and [Vision and rain](https://www.cs.columbia.edu/CAVE/publications/pdfs/Garg_IJCV07.pdf) (2007).
5. Narasimhan and Nayar, [Shedding light on the weather](https://cave.cs.columbia.edu/old/publications/pdfs/Narasimhan_CVPR03.pdf), CVPR 2003: glow round lights.
6. Shawn Hargreaves, [MotoGP: spray and wakes](https://www.shawnhargreaves.com/blog/motogp-spray-and-wakes.html), 2009.

No developer talk on rain was found for Driveclub, Gran Turismo, Forza Horizon or Project CARS. Only short press
posts exist, so none is used as a technique source.

## 9. Limits of this guide

- Code facts come from reading the source. The app and tests were not run; no timing was measured.
- The terminal-speed formula was read from a secondary source. Lekner and Dorf was read through an annotated copy.
- The Heartfelt shader page could not be opened; its licence is from third-party quotes.
- No measured value was found for how much tyre water becomes airborne, or for windshield drop thresholds. Those
  are tuning numbers.
- Derivations marked Reasoning (extinction from the size distribution, the highlight elongation ratio, the
  shelter test, the rain-rate consistency check) were worked out for this guide and checked by hand, not against
  measurements.
- Three of the fourteen diagrams were redrawn after a visual check; the final version of two of them was checked
  again, the dependency diagram's last layout fix was not.

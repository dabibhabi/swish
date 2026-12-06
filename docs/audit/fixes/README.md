---
verified: 2026-11-26
owner: docs-scribe
tags: [audit, fixes]
---

# Audit fixes log: what was fixed, explained

[← Back to Master Audit Index](../README.md) · Findings: [visual-realism](../visual-realism/README.md) ·
[queens-network](../queens-network/README.md) · [vehicle-physics-and-assets](../vehicle-physics-and-assets/README.md) ·
[core-loop-input-and-timing](../core-loop-input-and-timing/README.md) · Backlog: [Future visual issues](../Future%20visual%20issues.md)

Each fix below has four parts:
- **In plain words:** what was wrong and what changed, for someone who doesn't read code.
- **Rigor:** the mechanism, with the maths where it matters.
- **Code:** the change itself.
- **Proof:** before and after screenshots from the same spot, camera and time of day.

**How everything was tested:** all builds, tests and game runs happen on the Arch Linux box (RTX 3060), never on the Mac. `scripts/arch/snap.sh` copies the tree there, builds it and runs the game on a headless Hyprland output. Spots are set with `SWISH_SPAWN=road,s_m,dir,lane`, the camera with `SWISH_CAMERA`, and the time of day with `SWISH_TOD` (0 dawn, 2 noon, 3 golden hour, 4 dusk, 5 midnight). Screenshots are from the debug build (`-DSWISH_DEBUG_UI=ON`).

## Batch 1: artifacts (2026-11-26)

**Test result (Arch):** the debug build passes `ctest` **565/565** and the release build **539/539**. In each build the two golden tests skip, because they are bound to Release + Clang on the Mac. No new first-party warnings. Status per fix:

| Fix | Finding | Status |
|---|---|---|
| [1](#1-choppy-turning-the-60-fps-sleep-fought-the-monitor) | `CL-04` choppy turning | ✅ fixed, built, tests green (frame pacing can't be judged from a screenshot) |
| [2](#2-lamps-and-glass-now-lean-with-the-body) | `VP-07` lamps and glass detached | ✅ fixed |
| [3](#3-tail-and-brake-lamps-light-up) | `VR-01` lamps never lit | ✅ fixed |
| [4](#4-no-grass-slab-in-the-midtown-tunnel) | `QN-04` grass in the tunnel | ✅ fixed |
| [5](#5-street-lamps-stop-blooming-into-discs) | `VR-02` lamp discs at night | ✅ fixed |
| [6](#6-sharp-road-at-grazing-angles-mipmaps-and-anisotropic-filtering) | `VR-04` no mipmaps / anisotropic filtering | ✅ fixed |
| [7](#7-white-led-street-lamps) | `VR-06` orange night | ✅ fixed |
| [8](#8-no-blocky-reflections-on-the-hood) | `VR-08` SSR on the car paint | ✅ fixed |
| [9](#9-dusk-is-no-longer-magenta-ozone-colour) | `VR-07` magenta dusk | ✅ fixed (the cause was not the one first guessed) |
| [10](#10-dawn-black-block-and-navy-slopes-the-contrast-grade-crushed-dark-pixels) | `VR-03`, `VR-05` dawn block, navy slopes, black shadows | ✅ fixed (real cause: the contrast grade; first guesses reverted) |
| [11](#11-lie-profile-in-long-island-city-viaduct-and-level-cut-qn-05-partly) | `QN-05` LIE viaduct and cut | 🟡 profile fixed; piers and walls still missing (`FV-12`, `FV-13`) |
| [13](#13-building-facades-window-grid-and-textured-brickconcrete-vr-12) | `VR-12` glass towers have no windows | ✅ fixed (debug build; release unchanged) |
| [14](#14-city-blocks-vr-10) | `VR-10` Long Island City is empty | ✅ fixed (debug build; release unchanged) |

---

### 1. Choppy turning: the 60 fps sleep fought the monitor

**In plain words.** The game drew a frame and then slept so it never went above 60 frames a second. Your monitor refreshes 144 times a second, so frames landed on the screen at uneven gaps, alternating long and short. The camera is locked to the car, so in a turn the whole world jerked. Now the game draws a frame each time the monitor is ready for one.

**Rigor.** With a cap of $T_c = 1/60\,\text{s}$ and vsync at $T_v = 1/144\,\text{s}$, each frame waits for the next vblank after its deadline, so the gaps between frames shown on screen alternate:

$$\frac{T_c}{T_v} = 2.4 \;\Rightarrow\; \Delta t_\text{shown} \in \{2T_v,\,3T_v\} = \{13.9,\,20.8\}\,\text{ms}$$

The simulation still advances by the measured `dt`, so the yaw per displayed frame alternates $\omega\cdot 13.9$ and $\omega\cdot 20.8$ ms. That 50 % jump is visible judder. With FIFO alone every frame is $T_v$.

**Trade-off.** On a 120–144 Hz panel the GPU now renders 2–2.4× more frames. The 2026-11-21 cap was added to quiet the fan. If the fan matters more than smoothness, the alternative is to cap at a whole fraction of the refresh rate (72 fps on 144 Hz).

```cpp
// src/core/App/App.cpp: the sleep_until deadline loop is gone
// CL-04: FIFO vsync alone paces the loop; a 60 Hz sleep on a 144 Hz panel alternated 2- and 3-vblank frames.
GLFWwindow* const win = m_window->getHandle();
```

### 2. Lamps and glass now lean with the body

**In plain words.** When the car leans in a turn or dips under braking, the body moved but the lamp lenses, windows, headlight beams and wiper rain stayed put. That is why the lights looked "not connected to the car". They now move with the body.

**Rigor.** The opaque parts were drawn with $M_\text{body} = M_\text{car}\,M_\text{attitude}$, where the attitude is the pitch, roll and heave from the suspension. The glass, windshield, spot lights, wiper frame and steering gizmo used $M_\text{car}$ alone. A roll $\phi$ at height $h$ above the roll centre moves a lamp sideways by about $h\sin\phi$. At 3° and 0.5 m that is about 26 mm: the lens visibly slides off its housing. The fix is one virtual `get_body_model_matrix()` on `ModelEntity`. A plain entity returns its model matrix; `CarEntity` returns $M_\text{car}M_\text{attitude}$.

```cpp
// src/scene/Entity/Entity.h
virtual Mat4 get_body_model_matrix() const { return get_model_matrix(); }
// src/scene/Entity/CarEntity.h
Mat4 get_body_model_matrix() const override { return get_model_matrix() * m_body_attitude; }
// used by: get_glass_draw_calls, get_windshield_draw_calls, get_spot_lights,
//          get_steering_wheel_pivot_world, App::update_wiper (frame.carModel)
```

### 3. Tail and brake lamps light up

**In plain words.** The car model marks its lamp lenses as see-through glass. Glass is drawn by a separate shader that has no "glow" input, so the lamps never lit, at night or under braking. The glowing parts (emitters, red tail and brake lenses) are now drawn as solid parts that can glow. Only the clear headlight cover stays glass. The model's lamp material is white, so tail and brake parts are tinted red, as on a real 993.

**Rigor.** Every `*_Lens` / `*_Emitter` material in `porsche_rigged.glb` is `alphaMode: BLEND`, so `ModelManager` sent them to `glassSubmeshes`. `glass.frag` writes only a Fresnel tint and the sun disc. The lamp glow `m_lens_nits` lives in the G-buffer path: `gbuffer.frag` stores it in the normal target's alpha, and `lighting.frag` adds $L_e = \rho\,E_\text{nits}$. Moving these submeshes to the opaque list puts them on that path. The red tint $\rho \mathrel{*}= (1, 0.06, 0.04)$ gives a luminance factor of $Y \approx 0.26$, which keeps the brake light ($12{,}000\,\text{cd/m}^2$) from saturating to white.

```cpp
// src/scene/ModelManager/ModelManager.cpp
// VR-01: glowing lamp parts (emitters, red tail/brake lenses) go to the G-buffer, which carries emissive;
// only the clear headlight lens stays glass over its lit emitter.
if (sm.lens != 0 && !(sm.lens == 1 && node.name.find("_Lens") != std::string::npos)) sm.is_glass = false;
...
if (isGlass && !sm.is_glass) {  // a lamp moved to the G-buffer draws solid
    sm.color.a = 1.0f;
    if (sm.lens >= 2) sm.color *= Vec4(1.0f, 0.06f, 0.04f, 1.0f);
}
```

| Before (dusk) | After (dusk) |
|---|---|
| ![](img/b2_car_rear_before.jpg) | ![](img/b2_car_rear_after.jpg) |

*Re-shot after the red tint: tail and brake parts glow red. At midnight under braking the core of the bar still clips to white, because $12{,}000\,\text{cd/m}^2$ is far above the exposure (see fix 5).*

### 4. No grass slab in the Midtown Tunnel

**In plain words.** The ground is one big grass sheet whose height follows the land around the roads. Inside the tunnel the code skipped the road entirely, so the grass height was borrowed from nearby streets and landed between the road and the tunnel ceiling. Now the tunnel holds the ground above its roof.

**Rigor.** The ground height is $y = \operatorname{clamp}\big(\text{dem}(x,z) - 0.3\,\text{m},\ lo,\ hi\big)$. Here `dem` is an inverse-distance average of samples taken along every road, $hi$ comes from the bands that lie under pavement (*bound*) and $lo$ from the verges (*fill*). For tunnel stations (`s < portal`) the loop used `continue` before adding either, so the field over the tunnel was the average of streets up to 300 m away, which falls inside $(0.16, 4.46)\,\text{m}$. The tunnel stations now add a band at $y_\text{road} + 4.3 + 1.5\,\text{m}$ that is both bound and fill, so the ground is pinned above the ceiling.

```cpp
// src/scene/Corridor/CorridorGround.cpp
if (r == 0 && al.has_ends() && s < al.ends().portal) {  // QN-04: the tube pins the ground over its roof
    const float top = al.surface_y(s, 0.0f) + m(road::ends::kCeilH + 1.5f);
    m_pave.add({sm.x, sm.z, top, al.outer_edge(sm) + m(road::ends::kWalkW + 2.0f), 0.0f, -1.0f, 0, true, true});
    continue;
}
```

| Before | After |
|---|---|
| ![](img/b1_tunnel_chase_before.jpg) | ![](img/b1_tunnel_chase_after.jpg) |

### 5. Street lamps stop blooming into discs

**In plain words.** At night each lamp head turned into a huge soft white ball. The glow effect took the lamp's full brightness, which was about a thousand times brighter than the screen can show, and spread all of it. The glow a single pixel can feed in is now capped. There is a slider for the cap: *Grade → Bloom max*.

**Rigor.** The extract kept $c\,\frac{x}{x+1}$ with $x = \max(Y_\text{exp} - \tau, 0)$, so the output luminance grows without bound with the input. A $20{,}000\,\text{cd/m}^2$ head at night exposure gives $Y_\text{exp} \sim 10^3$, and the 1/32-resolution pyramid level spreads it into a disc about 120 px wide. The new cap limits what each pixel passes on:

$$c_\text{out} = c\,k\,\min\!\Big(1,\ \frac{B_\text{max}}{Y_\text{exp}\,k}\Big),\qquad k = \frac{x}{x+1},\quad B_\text{max} = 16$$

```glsl
// shaders/bloom_extract.frag
// VR-02: cap what one pixel feeds the blur; a 20,000-nit lamp head at night was ~1000x display white.
float fed = brightness * contribution;
outColor  = vec4(color * contribution * min(1.0, params.bloom_max / max(fed, 1e-4)), 1.0);
```

The cap goes in the spare `PostProcessParams::_pad2` lane (renamed `bloom_max`). Release uses the literal 16.

| Before (midnight) | After (midnight) |
|---|---|
| ![](img/r_night_chase_before.jpg) | ![](img/r_night_chase_after.jpg) |

### 6. Sharp road at grazing angles: mipmaps and anisotropic filtering

**In plain words.** A texture seen far away needs smaller, pre-blurred copies (mipmaps), or it shimmers into noise. Seen at a low angle it also needs *anisotropic filtering*, or it smears. The release build had no mipmaps, and no build had anisotropic filtering, so the road looked like brown static from the bumper camera. Both are now on in every build.

**Rigor.**
- **Mip chain in every build.** It was debug-only. It is now averaged in linear light for sRGB textures, $\ell = \text{sRGB}^{-1}(b)$, $b' = \text{sRGB}\big(\tfrac14\sum \ell_i\big)$. A raw byte average darkens the distance, because $\text{sRGB}(\bar\ell) \ge \overline{\text{sRGB}(\ell)}$ for the concave encode.
- **Anisotropic filtering.** The device enables `samplerAnisotropy` when it is supported, and the sampler uses $\min(16, \text{maxSamplerAnisotropy})$.
- **Why it matters at grazing angles.** At angle $\theta$ from the surface, a pixel's footprint is stretched by $1/\sin\theta$. Isotropic trilinear filtering picks its mip from the long axis and blurs; 16× anisotropic filtering takes up to 16 samples along that axis.

```cpp
// src/renderer/Pipeline/Device/Device.cpp
deviceFeatures.samplerAnisotropy = supportedCore.samplerAnisotropy;  // VR-04
// src/renderer/TextureManager/TextureManager.cpp
samplerInfo.anisotropyEnable = feats.samplerAnisotropy;
samplerInfo.maxAnisotropy    = feats.samplerAnisotropy ? std::min(16.0f, props.limits.maxSamplerAnisotropy) : 1.0f;
samplerInfo.maxLod           = VK_LOD_CLAMP_NONE;
```

| Before (golden hour, bumper cam) | After |
|---|---|
| ![](img/r_golden_bumper_before.jpg) | ![](img/r_golden_bumper_after.jpg) |

### 7. White LED street lamps

**In plain words.** The street lamps were old orange sodium lamps (2100 K), so at night everything, the white car included, turned orange. New York's highways now use white LEDs, so the lamps are 4000 K.

**Rigor.** The spot colour comes from `kelvin_to_rgb(4000)`. At 2100 K the blackbody is about $(1, 0.55, 0.16)$, so with only $0.2\,\text{lux}$ of moonlight the lamps decide the colour of the whole frame. At 4000 K it is about $(1, 0.82, 0.64)$: warm-neutral, and the car's paint colour survives. See the midnight shots in fix 5.

### 8. No blocky reflections on the hood

**In plain words.** The screen-space reflection effect is meant for wet roads. In the debug build it also ran on the car's paint, using rough, blocky steps, which smeared road pieces across the hood. It now runs only on wet surfaces in every build. The paint reflects the sky lighting, which is smooth.

**Rigor.** The gate $r \mathrel{*}= \operatorname{smoothstep}(0.02, 0.20, w)$ was inside `#ifndef SWISH_DEBUG_UI`, and is now unconditional. The car is excluded from wetness, so $w = 0$ and the 40-step march (each step 1.4× longer, with no refinement) never runs on the paint.

### 9. Dusk is no longer magenta: ozone colour

**In plain words.** At dusk the sky and the road turned purple-pink. Real twilight overhead is blue, because ozone high up absorbs orange light. Our ozone absorbed green most, which leaves red plus blue: magenta. The ozone colour now matches its real absorption at the screen's red, green and blue.

**Rigor.**
- **The bad coefficients.** The ozone absorption coefficients were Hillaire's 680/550/440 nm values, $(0.650, 1.881, 0.085)\times10^{-3}\,\text{km}^{-1}$, which make green the most absorbed.
- **Where the sRGB primaries sit.** Their dominant wavelengths are about 612/549/465 nm. There the Chappuis band's cross-sections are about $4.7/3.2/0.6\times10^{-21}\,\text{cm}^2$, so red is absorbed more than green.
- **The new coefficients.** Scaling to the same green value gives $(2.76, 1.881, 0.35)\times10^{-3}\,\text{km}^{-1}$.
- **Checked numerically** with a port of the shader's ray-march; values are the zenith $rgb/Y$:

| Sun elevation | Old zenith $rgb/Y$ | New zenith $rgb/Y$ |
|---|---|---|
| 60° | (0.53, 1.03, 2.09) | (0.52, 1.03, 2.09): noon unchanged |
| 0° | (1.08, 0.95, 1.26) | (0.77, 1.04, 1.29) |
| −4° | **(1.44, 0.81, 1.62)**: magenta | **(0.73, 1.00, 1.80)**: blue |

- **The planned approach didn't work.** The plan was a multiple-scattering term. Prototyped, it made −4° *redder*, $(1.49, 0.82, 1.36)$, because its light source is the reddened grazing sun, so it was dropped. The real cause was the ozone spectrum.
- **The C++ copy.** [`src/utils/light/Atmosphere.h`](../../../src/utils/light/Atmosphere.h) carries the same constants, and the `L2` atmosphere tests still pass.

```glsl
// shaders/common/atmosphere.glsl
// VR-07: ozone's Chappuis band at the sRGB primaries (~612/549/465 nm: 4.7/3.2/0.6e-21 cm^2), scaled to 1.881e-3 at
// green. The old 680/550/440 nm values absorbed green most, which turned the twilight sky magenta, not blue.
const vec3  ATM_OZONE     = vec3(2.76e-3, 1.881e-3, 0.35e-3);
```

See the dusk car shots in fix 3: the purple cast on the road and the houses is gone.

### 10. Dawn black block and navy slopes: the contrast grade crushed dark pixels

**In plain words.** Two different-looking problems had one cause: the colour-grading step at the very end.
- **The "contrast" setting.** It stretched brightness around a mid-grey point, but did the maths on the wrong brightness scale. With contrast at 1.12, every pixel darker than about a quarter of the screen's range went to pure black.
- **At dawn,** dark asphalt fell under that line and the concrete ahead did not, hence the hard black block.
- **Shaded surfaces** (bridge slopes, the strip by the guardrail, the car's shadow) went black too, and the grade then added back only their colour tint. That blue sky tint is what showed as navy.
- **The fix:** contrast now works on the brightness scale the screen uses, and the colour tint shrinks with the brightness it sits on.

**Rigor.**
- **Where the grade runs.** After AgX, `mapped` is linear (the AgX EOTF applies $c^{2.2}$). The grade was
$$Y' = (Y - 0.5)\,c + 0.5,$$
which is zero for $Y < 0.5 - 0.5/c = 0.054$ at $c = 1.12$. In display terms that is $0.054^{1/2.2} \approx 0.27$, about 68/255.
- **How the tint survived.** The output was $\operatorname{clamp}(Y' + \chi)$ with chroma $\chi = \text{mapped} - Y$. For a crushed pixel that is just $\chi$, a pure hue. The slope's sky fill has $\chi \approx (-0.01, 0.0, +0.03)$, which shows on screen as (0, 14, 42): navy, with the red channel at exactly 0 as the tell.
- **The fix.** It pivots in display space and scales chroma with luma:
$$Y' = \Big(\operatorname{clamp}\big((Y^{1/2.2} - 0.5)\,c + 0.5\big)\Big)^{2.2},\qquad \text{out} = \operatorname{clamp}\!\Big(Y' + \chi\,\frac{Y'}{Y}\Big)$$
  Now $Y' > 0$ for all $Y > 0.5 - 0.5/c$ in display space, a bound only very dark pixels reach. Hue is kept, because $\chi/Y$ is unchanged.
- **How it was proven.** A diagnosis run with debug colours on the Arch box showed shadow visibility = 1, the correct cascade, sky visibility = 1 and the correct material over both artifacts. Forcing contrast to 1.0 removed both.
- **Retracted guesses.** The first attempts were a normal-offset shadow bias (`VR-03`) and an earth-coloured lower sky plus more ground bounce (`VR-05`). Neither changed the artifacts, so both were **reverted**.

```glsl
// shaders/composite.frag
// VR-03/VR-05: contrast pivots on display-encoded luma; about linear 0.5 it zeroed every luma under
// 0.5 - 0.5/c (5.4 % at 1.12): dawn asphalt went black and shadowed slopes kept only their navy sky tint.
float gGradedLuma = pow(clamp((pow(gLuma, 1.0 / 2.2) - 0.5) * params.contrast + 0.5, 0.0, 1.0), 2.2);
gGradedLuma += params.brightness;                                // brightness: luma only
// chroma scales with the luma it rides on, so a darkened pixel keeps its hue instead of going navy
mapped = clamp(gGradedLuma + gChroma * (gGradedLuma / max(gLuma, 1e-5)), 0.0, 1.0);
```

| Dawn, before | Dawn, after |
|---|---|
| ![](img/r_dawn_hood_before.jpg) | ![](img/r_dawn_hood_after.jpg) |

| Noon, before (navy slopes, black car shadow) | Noon, after |
|---|---|
| ![](img/r_noon_chase_before.jpg) | ![](img/r_noon_chase_after.jpg) |

| Side, before | Side, after (interior and shadow detail back) |
|---|---|
| ![](img/r_side_car_before.jpg) | ![](img/r_side_car_after.jpg) |

What is left at dawn is a real change of road surface from asphalt to concrete at one station, logged as `FV-16`. The release build changes on purpose here; see *Golden note* below.

### 11. LIE profile in Long Island City: viaduct and level cut (`QN-05`, partly)

**In plain words.** The expressway's height came only from ground-height data, so through Long Island City it ran at ground level. Then it climbed a hill toward the BQE. That hill was the cemetery ridge (and the interchange) showing up in the height data. Two hand-set stretches now fix the shape:
- **The viaduct:** the road is lifted 9 m over ground from 21st St to Van Dam St.
- **The cut:** the road is held level from Greenpoint Ave to the BQE, so it stays under the BQE.

**Rigor.**
- **The profile rows,** keyed by real longitude in `config/lie_corridor.toml [elevation]`:
  - `["viaduct", h]` sets $z_i \leftarrow z_i + h$.
  - `["cut"]` sets $z_i \leftarrow z_a + (z_b - z_a)\frac{s_i - s_a}{s_b - s_a}$, a straight line between the ground at the row ends: about 9.6 m to 8.9 m, instead of the DEM's 29 m peak at lon −73.921.
- **Smoothing still applies.** The usual 300 m box smooth, the 5 % grade cap and the vertical-acceleration limit still run, so a 9 m rise ramps in over at least $9/0.05 = 180$ m.
- **The re-bake.** Only `assets/corridor/lie_corridor_full.bin` was re-baked.

```python
# tools/lie_corridor.py :: load_elevation
for lo, hi, kind, h in cfg["elevation"].get("profile", []):
    k = [i for i, v in enumerate(lon) if lo <= v <= hi]
    a, b = k[0], k[-1]
    for i in k:
        ez[i] = ez[i] + h if kind == "viaduct" else ez[a] + (ez[b] - ez[a]) * (es[i] - es[a]) / (es[b] - es[a])
```

```toml
# config/lie_corridor.toml [elevation]
profile = [[-73.9515, -73.9350, "viaduct", 9.0], [-73.9340, -73.9128, "cut", 0.0]]
```

| Helicopter, before | Helicopter, after |
|---|---|
| ![](img/qn05_heli_before.jpg) | ![](img/qn05_heli_after.jpg) |

| Viaduct stretch, before | After |
|---|---|
| ![](img/qn05_via_before.jpg) | ![](img/qn05_via_after.jpg) |

| Cut stretch, before | After |
|---|---|
| ![](img/qn05_cut_before.jpg) | ![](img/qn05_cut_after.jpg) |

**Still missing, so marked "partly":** the LIE asset has no ground (GRND) block, so the verges and the grass follow the road's height.
- The viaduct reads as a 9 m embankment, with no piers or open ground under the deck (`FV-13`).
- The cut has no retaining walls or hill beside it (`FV-12`).
- Both need the Queens roads' structure machinery wired up for road 0.

### 12. LIE viaduct piers and cut walls (`FV-12`, `FV-13`)

**In plain words.** Fix 11 gave the expressway the right height, but the grass beside it rose and fell with the road. So the viaduct looked like a 9 m dirt bank, and the cut looked like flat ground. The LIE now carries the real ground height in Long Island City, and the structure code the Queens roads already use draws what belongs there:
- **The viaduct** (21st St to Van Dam St): concrete parapets, a deck edge, pier bents every 30 m, and open ground at true height under the deck. The cross streets now pass under it at street level, not in a dug pit. The service roads run at street level beside it.
- **The cut** (Greenpoint Ave to the BQE): concrete retaining walls on both sides, up to the ground at the top, with the hill beyond them.

**Rigor.**
- **The ground block.** The baker now writes a ground (`GRND`) block for the LIE: the road profile minus the profile rows' offset, smoothed with the same filter as the road:
  $$g_i = y_i + \mathrm{box}^2\!\left(z^\text{DEM}_i - z^\text{prof}_i\right)$$
  Outside the two rows $z^\text{DEM} = z^\text{prof}$, so $g_i = y_i$ exactly and nothing changes there. Inside: $y - g \approx +9$ m on the viaduct, $-12.7$ m at the deepest point of the cut.
- **Structure spans.** `road_structures()` marks a viaduct where $y - g > 3$ m and a trench where $y - g < -1.5$ m. For the LIE it adds the crossroad dip back first. Without that step, each of the 20 diamond dips on the graded LIE would read as a trench. Result: two spans, 1560–2470 m (viaduct) and 2570–3860 m (trench).
- **What stays off.** The NJ median, the parapet sign posts and the D5 far-strip cut-off still belong to the network roads only. `has_terrain()` is now `network road && has_dem()`, so the LIE keeps its own look.
- **Things placed on the DEM ground.** Diamond paths (service roads, ramp ends), D4 bridge ground and the D4 under-street floor now use `terrain_y()`. On the LIE outside the rows, `terrain_y()` equals `ground_y()`. Under a viaduct, the street floor is $\min(y_\text{low}, g)$, so it runs at grade. A street over the cut sits at $\max(y_\text{hi} + \text{clearance}, g)$. A street at grade gets no U-walls.
- **Release.** The structures, ground field, bridges and paths are debug-only. In release, the LIE has no network ground, so it looks as it did after fix 11. Only the asset grew by the 19 KB `GRND` block.

```python
# tools/lie_corridor.py :: cmd_bake
off = box_smooth(box_smooth([d - p for d, p in zip(fvals[3], fvals[2])], half), half)
fground = [y + d for y, d in zip(fy, off)]
```

```cpp
// src/scene/Corridor/CorridorViaduct.cpp :: road_structures
const float h = al.surface_y(s, 0.0f) + al.dip(s) - al.terrain_y(s);  // a crossroad dip is a cut slope (C2b)
```

| Viaduct, before (fix 11) | After |
|---|---|
| ![](img/qn05_via_after.jpg) | ![](img/fv13_via_after.jpg) |

| Helicopter over the viaduct, before | After |
|---|---|
| ![](img/qn05_heli_after.jpg) | ![](img/fv13_heli_after.jpg) |

| Cut, before | After |
|---|---|
| ![](img/qn05_cut_after.jpg) | ![](img/fv12_cut_after.jpg) |

| Helicopter over the cut and the BQE junction | |
|---|---|
| ![](img/fv12_heli_after.jpg) | |

**Still rough:**
- The cut walls are as tall as the DEM says, up to about 13 m, because the cemetery ridge is in the height data.
- Short stretches of the north service road dip under the ground field. The ground is sampled every 100 m, and the service road's ground height is taken at the centreline.
- Street lamps on the viaduct's outer edge are gone with the verge. Only the median lamps remain.

### 13. Building facades: window grid and textured brick/concrete (VR-12)

**In plain words.** The glass towers in Long Island City were one flat dark-blue colour, and the brick and office blocks were a painted picture. Now:
- **Glass towers** have a window grid drawn by the shader: thin aluminium frames every 1.5 m, a solid band at each floor, and panes that differ a little in tint and shine. Some have blinds pulled part way down. The grid is laid out in the world, not on the texture, so the floors line up around the corners and stay the same size on a 60-storey tower.
- **At night** about a quarter of the windows are lit warm white, each room a little brighter or dimmer than the next. They turn on with the street lamps.
- **Brick slabs and offices** now use real photo textures (brick, and smooth precast concrete, both free CC0 sets from ambientCG) with punched windows or ribbon windows cut in by the same grid.
- Houses, warehouses and barns keep their painted look. All of this is in the debug build only; the release build is unchanged.

**Rigor.**
- **World grid.** For a wall with normal $\hat n$, $\hat t = \mathrm{normalize}(\hat y \times \hat n)$ runs along it. The cell coordinate is $\mathbf c = (\mathbf p\cdot\hat t / b,\; p_y / s)$ with bay $b$ and storey $s$ in world units. Floors share $p_y$, so they meet at the corners, and tall towers do not stretch.
- **No moire.** Frames are bands of width $w$ on the integer lines. The shader box-filters them over the pixel footprint $\Delta = \mathrm{fwidth}(x)$ with the integral of the pulse train:
  $$F(x) = \left\lfloor x + \tfrac w2 \right\rfloor w + \min\!\left(\mathrm{fract}\!\left(x + \tfrac w2\right), w\right), \qquad B = \frac{F(x+\Delta/2) - F(x-\Delta/2)}{\Delta} \xrightarrow{\Delta\to\infty} w$$
  Up close the frame is sharp. At range it settles to the average frame share instead of beating against the pixel grid. Per-pane variation (tint, roughness, tilt, blinds, which panes are lit) fades to its mean the same way once a pane is under a pixel: $v = \mathrm{mix}(\bar v, v_i, d)$ with $d = 1 - \mathrm{smoothstep}(0.25, 0.75, \max\Delta)$.
- **Lit windows.** The emissive written to the G-buffer is $E = g\,L\,(1 - 0.5\,b)\,k\,N_\text{win}\,\text{preExposure}$: glass share $g$, lit mask $L$ (share `facade_lit`, 0.25), blind cover $b$, room brightness $k \in [0.4, 1.6]$ with mean 1. It is zero by day, because the draw's emissive scale follows the street lamps. $N_\text{win} = 4$ cd/m². Real windows are 5 to 60 cd/m², but at this night exposure (road about 1 cd/m²) 12 cd/m² already clipped to white and bloomed into a halo that darkened the rest of the frame.
- **Release.** The new draws come only from the D5 dressing (debug asset) and the N8 landmarks (debug network). The shader branch and push values are inside `#ifdef SWISH_DEBUG_UI`. The two new textures sit in `assets/structures/`, which only the debug build loads. Release `ctest` is unchanged at 542/542, apart from the new unit test.

```glsl
// shaders/common/facade.glsl
float facadeBand(float x, float w, float fw) {
    fw = max(fw, 1e-4);
    return (facadeBandInt(x + 0.5 * fw, w) - facadeBandInt(x - 0.5 * fw, w)) / fw;
}
```

```cpp
// src/scene/Corridor/CorridorDressing.cpp: walls of these types leave the atlas for their own draw
const FacadeKind kFacades[] = {
    {dr::Bldg::Tower, MAT_DEFAULT, Vec4(0.13f, 0.17f, 0.2f, 1.0f), dr::kCurtain},  // blue-grey low-E glass
    {dr::Bldg::Apartment, MAT_FACADE_BRICK, Vec4(1.0f), dr::kBrickPunched},
    {dr::Bldg::Office, MAT_FACADE_CONCRETE, Vec4(1.0f), dr::kConcreteRibbon},
};
```

| LIC towers, noon chase (`lie,1550`, `SWISH_TOD=2`), before | After |
|---|---|
| ![](img/vr12_lic_noon_before.jpg) | ![](img/vr12_lic_noon_after.jpg) |

| Midnight chase (`SWISH_TOD=5`), before | After |
|---|---|
| ![](img/vr12_lic_night_before.jpg) | ![](img/vr12_lic_night_after.jpg) |

| Helicopter, noon, before | After |
|---|---|
| ![](img/vr12_lic_heli_before.jpg) | ![](img/vr12_lic_heli_after.jpg) |

| Side view, noon: brick slab (left) and glass tower | Houses at exit 26 (`lie,8000`, dusk): unchanged, as intended |
|---|---|
| ![](img/vr12_lic_side_after.jpg) | ![](img/vr12_houses_after.jpg) |

**Still rough:**
- Storeys are world-anchored, so a building's top floor can end part way through a window (the base heights differ).
- Houses, warehouses and barns are still the painted atlas, and their windows never light up at night (`FV-17`).
- Glass reads a little matte: it reflects the sky but not the city, because there is no SSR or local probe on far facades (`FV-18`).
- The Terminal B mezzanine, kiosk and control-tower cab are still flat `kGlass`: they are shop windows and a cab, not curtain walls.

### 14. City blocks (VR-10)

**In plain words.** Western Queens was flat grass with a few cross streets. Only a thin row of buildings stood beside the road. The land near the LIE and the Queens roads is now filled with city blocks, built by district:
- **Long Island City** (from the tunnel portal): warehouses, concrete offices, brick blocks and a few glass towers.
- **Sunnyside / Woodside** (north of Calvary) and **Maspeth**: 2 to 6 storey brick rowhouses and walk-ups, with low warehouses mixed in.
- From Woodhaven Blvd east, the old roadside houses carry on unchanged.

Buildings never stand on a road, ramp, service road, bridge approach or verge. They never stand under a viaduct or in the cut, and they never cover the cemetery. The trees and the old roadside rows now keep off the new blocks. Everything is generated from a seed, so a spot looks the same every run. Each 800 m square of the city is drawn in at most four draw calls. The layout numbers are in `config/city.toml`. This is in the debug build only; the release build is unchanged.

**Rigor.**
- **Grid.** One block grid for the whole city. Its axis is the LIE chord over the districts, $\hat u = \frac{P(s_1) - P(s_0)}{\lVert P(s_1) - P(s_0)\rVert}$, with $\hat v \perp \hat u$, from the first district's exit station $s_0$ to the last row's station $s_1$. The block centre is $C_{ij} = P(s_0) + (i+\tfrac12)\,p_u\,\hat u + (j+\tfrac12)\,p_v\,\hat v$, with pitch $p = \text{block} + \text{street}$ (150 x 64 m blocks, 20 m streets). Each block holds two lot rows back to back. Lot frontages are drawn from the district's range until the block is full. Every random value is a stateless hash of $(2i + \text{row},\ 64j + n,\ \text{salt})$, so placement never depends on the order of the loops.
- **Where blocks go.** A block is kept only if some pavement lies within `reach` of it: $c(C_{ij}, R) \le \text{reach}$ with $R = \text{reach} + r_\text{block}$. It must also lie within `max_lie` of the LIE centreline and past the district's start. Its district is $k = \max\{q : s_q \le s(C_{ij})\}$, the same "last kit at or before" rule as `dress_kit`. A block within `grave_clear` of a cemetery stretch (a D5 kit with headstones) on any road is dropped whole.
- **Keep-out test.** `CorridorGround::clearance` gives $c(\mathbf p) = \min_k \left(\lVert \mathbf p - \mathbf q_k\rVert - w_k\right)$ over the pavement samples $\mathbf q_k$ (half width $w_k$). A lot is built only if
  $$c(\mathbf p_\text{lot}) - r_\text{lot} \ \ge\ \text{setback}, \qquad r_\text{lot} = \tfrac12\sqrt{\ell^2 + d^2}.$$
  The samples are discs, so between two of them, spaced $\Delta$ apart, the union misses at most $w - \sqrt{w^2 - \Delta^2/4}$ of the band ($0.54$ m at $\Delta = w = 4$ m), far less than the 15 m setback. The samples now include the LIE's own diamond ramps and service roads (every 4 m), its crossroad stubs, and the roads over it out to the approach end, $|t| = \text{reach} + h_w + 195$ m along the skewed axis $s = s_b + t\tan\theta$. The network ramps, viaduct decks (no piers inside them), trench lanes and N8 landmark keep-outs were already in the field. Each lot is then added as a disc of radius $r_\text{lot}$, which the D5 trees and roadside buildings and the network dressing already avoid through `blocked()`.
- **Base height.** Near the dipped LIE, the network ground field slopes down to the mainline. The ground you see there is the LIE's own verge and level D5 far strip. So each lot stands on $y = \min_\text{corners}\max\!\left(H_\text{field},\ y_\text{LIE verge or strip}\right) - 0.3$ m. The first try used the field only, and in Maspeth the roofs lay on the grass.
- **Cost.** With the shipped TOML: 1,496 buildings in 15 tiles, 49 draws and 48k vertices in total, at most 4 draws per tile. Placement plus the network load runs in 2.7 s in the test harness. The frame rate stayed at 60 fps in every shot, before and after, but the swapchain is FIFO, so 60 is a cap, not a measurement.
- **Release.** The network and `net.dress()` only run in the debug build, so release builds no city. Release `ctest` is 543/543 (542 + the new test).

```cpp
// src/scene/Corridor/CorridorCity.cpp :: city_lots
if (g.clearance(l.x, l.z, -1) - l.radius() < m(p.setback)) continue;
```

```cpp
// src/scene/Corridor/CorridorNetwork.cpp :: dress
m_city = city_lots(*this, cp, density, graves);
for (const CityLot& l : m_city) m_ground.keep_out(l.x, l.z, l.radius());  // trees and roadside rows clear them
```

**Test.** `VR-10: city lots fill western Queens and never stand on a road, ramp or LIE path` (`tests/test_queens_network.cpp`) checks every fifth lot against independent geometry: each road by `project_global`, every network ramp point, the LIE's diamond paths, and the skewed approaches of the roads over the LIE. It also checks that every tile has at most 4 draws. Flipping the sign of the skew in the bridge keep-out makes it fail (8 assertions).

| LIC viaduct, helicopter (`lie,2000`, `SWISH_HELI=250,90,20`, noon), before | After |
|---|---|
| ![](img/vr10_lic_heli_before.jpg) | ![](img/vr10_lic_heli_after.jpg) |

| LIC viaduct, chase (`lie,1900`, noon), before | After |
|---|---|
| ![](img/vr10_lic_chase_before.jpg) | ![](img/vr10_lic_chase_after.jpg) |

| Midnight chase (`lie,1900`, `SWISH_TOD=5`), before | After |
|---|---|
| ![](img/vr10_lic_night_before.jpg) | ![](img/vr10_lic_night_after.jpg) |

| BQE by Calvary, helicopter (`bqe,1200`), before | After: the cemetery stays clear |
|---|---|
| ![](img/vr10_bqe_heli_before.jpg) | ![](img/vr10_bqe_heli_after.jpg) |

| Maspeth, helicopter (`lie,4200`), before | After: the 69th St approach stays clear |
|---|---|
| ![](img/vr10_maspeth_heli_before.jpg) | ![](img/vr10_maspeth_heli_after.jpg) |

| The cut (`lie,2700`, chase), before | After: nothing leans over the walls |
|---|---|
| ![](img/vr10_cut_chase_before.jpg) | ![](img/vr10_cut_chase_after.jpg) |

**Still rough:**
- The streets between blocks are grass: no asphalt, sidewalks or curbs (`FV-20`).
- There is one grid axis for the whole city, so blocks beside the BQE and other diagonal roads sit at an angle to them (`FV-21`).
- Glass towers are plain prisms with no podium or setback, so the LIC skyline repeats (`FV-22`).
- The new warehouses still use the D5 atlas and never light up at night (`FV-17`).

### 15. Real trees with LOD (VR-11)

**In plain words.** The roadside trees were two crossed flat cards. Up close they looked like cardboard, and with the sun behind them they went almost black. Now:
- **Near the road** (within 250 m of the camera and 100 m of the centreline) every tree is a real low-poly 3D tree: a trunk with branches and a crown of leaf clusters. There are four kinds, one per species the district kits already pick: oak, maple, pitch pine and scrub oak. They come from Quaternius's free (CC0) Stylized Nature MegaKit, thinned and re-exported with Blender on the Arch box ([`tools/bake_trees.py`](../../../tools/bake_trees.py)).
- **Far away** the old cards stay as the far LOD. Between 230 m and 270 m the tree dissolves pixel by pixel from one to the other, so nothing pops.
- **Leaves** are lit from both sides. Light wraps a little past the shaded side, and some sunlight shines through, so a backlit tree is green, not black.
- **Shadows.** The 3D trees cast sun shadows on the road and the verge. The cards never did.
- Placement is unchanged: same spots, species, heights and turns. The settings live in [`config/trees.toml`](../../../config/trees.toml). This is in the debug build only; the release build is unchanged.

**Rigor.**
- **Instancing.** A tree of height $H$ is the species mesh (height $h$, in metres) under
  $$M = T(\mathbf b)\,R_y(\psi)\,S(k),\qquad k = \frac{H}{h}\ \text{[WU per model metre]}$$
  with the tile-local base $\mathbf b$ and yaw $\psi$ the cards already used. Each species part goes into a tile's mesh once, and each tree is a draw of it with its own $M$. The cull sphere is centred on $M\,(0, h/2, 0)$ with radius $k\,r$. The first version merged every tree's vertices into the tile, about 130 kB per tree. Over the whole prebuilt 30-mile corridor that ran the Arch box out of memory (the kernel's OOM killer stopped the game).
- **Crossfade.** For a fragment at distance $d$ from the camera, with switch range $R$ and band $F$:
  $$t = \operatorname{clamp}\!\left(\frac{d - R}{2F} + \frac12,\ 0,\ 1\right),\qquad \text{mesh keeps the pixel iff } t < \xi,\quad \text{card iff } t \ge \xi$$
  $\xi$ is interleaved gradient noise (Jimenez 2014), close to uniform on $[0,1)$. Then $P(\text{mesh}) + P(\text{card}) = (1-t) + t = 1$, and no pixel is drawn twice. TAA smooths the dither. A whole draw is culled on the CPU once its sphere lies outside its half of the band: mesh if $d_c - r > R + F$, card if $d_c + r < R - F$.
- **Foliage light** (`lighting.frag`). For the sun direction $L$, albedo $\rho$, transmission $\tau$ and shadow visibility $V$:
  $$E_\text{wrap} = \max\!\left(\frac{N\cdot L + w}{1 + w},\,0\right),\quad w = 0.5,\qquad L_\text{trans} = \frac{\rho}{\pi}\,\tau\,\max(-N\cdot L,\,0)\;E_\text{sun}\;\big(0.4 + 0.6\,V\big)$$
  Wrap lighting follows Green, *GPU Gems* 1 ch. 16. The $0.4$ floor is the outer leaf layer of a crown that shadows itself in the CSM. The G-buffer flags foliage in the spare albedo alpha as $a = 0.625 + 0.375\,\tau$. Retroreflective paint is $0.5$, the wet car is $[0, 0.25]$; lighting.frag tells them apart at 0.4 and 0.6.
- **Two-sided leaves.** Leaf triangles are indexed twice, once in each winding. Back faces then draw and cast shadows with back-face culling still on, and the asset's crown-outward normals light both sides the same.
- **Budget.** Tris per tree: oak 1,200 bark + 2 x 968 leaf, maple 1,200 + 2 x 920, pitch pine 488 + 2 x 881, scrub oak 1,200 + 2 x 916; 2.2k to 3.1k drawn. With `lateral` unbounded (every tree within 270 m as a mesh) the side view fell to 40 fps. At `lateral = 100` m all three shots hold 59-60 fps, the FIFO cap, as before (60/60/60).
- **Release.** `tree_models()` returns null outside `SWISH_DEBUG_UI`, the cull and push changes are `#ifdef`'d, and the dressing never runs on the release asset. Release `ctest`: 544/544.

```glsl
// shaders/gbuffer.frag: mesh and card dissolve into each other across range +- fade
float t = clamp((distance(fragWorldPos, push.pave2.xyz) - abs(push.pave.y)) / (2.0 * push.pave.z) + 0.5, 0.0, 1.0);
float d = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));  // Jimenez IGN
if ((t >= d) == (push.pave.y > 0.0)) discard;
```

```cpp
// src/scene/Corridor/CorridorDressing.cpp :: tree_meshes, one draw per tree part
d.model        = glm::scale(glm::rotate(glm::translate(Mat4(1.0f), t.base), t.yaw, kUp), Vec3(k));
d.boundsCenter = Vec3(0.0f, 0.5f * tm.height[t.sp], 0.0f);  // model space; the cull applies d.model
d.boundsRadius = k * tm.radius[t.sp];
```

**Test.** `vr11: near trees become mesh instances with a card far LOD; the card set is unchanged` (`tests/test_corridor.cpp`) dresses a wooded tile with and without stand-in tree models. The card geometry stays the same. Every mesh tree keeps its 24 card indices in the LOD card draw. Every instance carries the mesh LOD tag and a height of 3-22 m.

| Dense tree line, side cam (`lie,12000`, noon), before | After |
|---|---|
| ![](img/vr11_side_before.jpg) | ![](img/vr11_side_after.jpg) |

| Exit 26, chase (`lie,8000`, golden hour), before | After: meshes near, cards past 250 m |
|---|---|
| ![](img/vr11_chase_before.jpg) | ![](img/vr11_chase_after.jpg) |

| BQE at dawn, hood (`bqe,1200`, `SWISH_TOD=0`, backlit), before: black cards | After: lit through |
|---|---|
| ![](img/vr11_hood_before.jpg) | ![](img/vr11_hood_after.jpg) |

**Still rough:**
- Leaf cards cast whole quads into the shadow map (the depth pass has no alpha test) (`FV-23`).
- One draw per tree part, and every tile keeps its own copy of the species meshes. Real GPU instancing would allow meshes out to the full 250 m on both sides (`FV-24`).
- The trunks are stylised (thick, flared), and the mesh crowns are narrower than the cards, so trees thin a little across the LOD band (`FV-25`).
- `lateral` is measured from the LIE centreline, not the nearest pavement (`FV-26`).

### 16. Glossy car paint (batch 3)

**In plain words.** At noon the silver Porsche looked like grey clay: flat, the same from every angle, with hardly any sky in the paint. The cause was the car's own paint settings. The model's paint is 31% metal over a mid-grey colour, so about two thirds of its light is plain matte (diffuse) light, and matte light looks the same from everywhere. The glossy clear coat on top, the only sharp reflection, was also turned down to 35%. Now, in the debug build:
- The body paint starts on the **Metallic** finish from the car showcase panel (it was there already, just not the default): mostly metal flakes, so the paint brightens and darkens with the angle, reflects the sky on its upper panels and sparkles in the sun.
- The **clear coat** on the body paint is a full layer (1.0). A new slider, "Paint clearcoat", sets it. The tyres, glass and cabin keep their old weak coat.
- A side bug: the car's **material fixes** (no metal in the tyres, chrome for chrome) never applied, because the model's own values overwrote them a few lines later. They apply now.
- The release build is unchanged; promoting this is batch 4.

**Rigor.**
- **Measured, not guessed.** A temporary `lighting.frag` wrote single terms of the car's pixels to the screen, with a calibration bar so the tonemapped 8-bit value maps back to pre-exposed HDR. Side view, noon (`lie,12000`), green channel:

| Spot | Specular before | Rest before | Specular after | Rest after |
|---|---|---|---|---|
| Door | 0.017 (28%) | 0.043 | 0.034 (67%) | 0.017 |
| Lower door | 0.006 (12%) | 0.043 | 0.022 (56%) | 0.017 |
| Roof | 0.009 (8%) | 0.097 | 0.030 (41%) | 0.043 |

  Ruled out in the same runs: SSAO and specular occlusion are 1.0 on the body, roughness is 0.20 (the asset's 0.157 plus specular AA), the env mip is $0.2\times4 = 0.8$, coat strength arrives as 0.35, metalness as 0.32. The mirror environment at the door is a soft blue-grey gradient: the sky probe has no scene in it.
- **Why it looked like clay.** For metalness $m$ and base colour $\rho$ the base layer splits into
  $$F_0 = 0.04\,(1-m) + \rho\,m,\qquad L_\text{diffuse} = (1-m)\,(1-F)\,\frac{\rho}{\pi}\,E$$
  The asset has $m = 0.315$, $\rho = 0.46$: 68% of the base is Lambert, which does not depend on $V$. The Metallic finish has $m = 0.7$ and roughness $\times1.8$: Lambert falls to 30% and $F_0$ rises from 0.17 to 0.33, so most of the light follows the view.
- **The coat.** With strength $s$ and coat roughness 0.045,
  $$L = (1 - F_c)\,L_\text{base} + s\,L_\text{env}(R)\,(0.04\,A + B),\qquad F_c = s\,\big(0.04 + 0.96\,(1-N\cdot V)^5\big)$$
  A real clear coat is a whole layer, so $s = 1$. At $s = 0.35$ even a grazing reflection stopped at 35%.
- **Tried and dropped.** Replacing the sky's lower half (a dimmed copy of the blue horizon) with a grey Lambert ground of albedo 0.12 and a sharp horizon: the ground came out about as bright as the horizon sky at noon, the lower body lost contrast, and it read *less* glossy. Reverted.
- **Clipping.** Pixels at 250+ on the car: side noon 11 to 944 (the sun glint on the front wing and the flakes), chase golden hour 0 to 0. Mean car brightness falls by 2-7 levels (of 255); nothing blows out at dusk.

```cpp
// src/renderer/SceneGeometry/SceneGeometry.cpp: body paint takes its own coat, like its flakes
float clearcoat =
    (dc.isPaint ? paint.paintClearcoat : default_clearcoat_strength(dc.material)) * paint.clearcoatMul;
```

```cpp
// src/scene/Entity/CarEntity.cpp: the asset value first, then the fixes (they were overwritten before)
dc.metalness    = s.metalness;  // before the fixes, which override it
if (m_material_fixes) {
    if (s.fixMetalness >= 0.0f) dc.metalness = s.fixMetalness;
```

**Test.** `Showcase: finishes go from mirror to matte` (`tests/test_car_looks.cpp`) now also checks that a gloss finish keeps the paint's own coat. Arch: debug `ctest` 570/570, release 544/544 (the two golden tests skip in each).

| Side, noon (`lie,12000`, `SWISH_TOD=2`), before | After |
|---|---|
| ![](img/car_side_noon_before.jpg) | ![](img/car_side_noon_after.jpg) |

| Chase, noon, before | After |
|---|---|
| ![](img/car_chase_noon_before.jpg) | ![](img/car_chase_noon_after.jpg) |

| Side, golden hour (`SWISH_TOD=3`), before | After |
|---|---|
| ![](img/car_side_golden_before.jpg) | ![](img/car_side_golden_after.jpg) |

| Chase, golden hour, before | After |
|---|---|
| ![](img/car_chase_golden_before.jpg) | ![](img/car_chase_golden_after.jpg) |

| Side, dusk (`SWISH_TOD=4`), before | After |
|---|---|
| ![](img/car_side_dusk_before.jpg) | ![](img/car_side_dusk_after.jpg) |

| Chase, dusk, before | After |
|---|---|
| ![](img/car_chase_dusk_before.jpg) | ![](img/car_chase_dusk_after.jpg) |

**Still rough:**
- The paint mirrors only the sky. Trees, rails and bridges never appear in it, because the IBL cube is the procedural sky and SSR is road and wet only (`FV-28`).
- The coat reflects with the base normal, so orange peel and coat-only normal detail are not modelled.

### 17. Car contact shadow and clean shadow edge (batch 3, FV-08)

**In plain words.** The car's shadow at noon was a black blob with a jagged, speckled rim, and at golden hour the car hardly looked like it was sitting on the road. There were three separate things wrong:
- **The jagged rim** was the shadow map's square pixels. Each of the 16 soft-shadow samples was a plain yes/no, so the edge drew the pixel grid. Each sample now blends its four nearest shadow pixels, and the blur never shrinks below 1.5 shadow pixels. The rim is a smooth ramp now. TAA is not needed for this.
- **The darkening under and around the car** came from 8 fixed test rays per pixel. That drew hard, lopsided bands up to 3 m from the car. It is now worked out exactly from the car's box shape, so it is smooth: darkest under the sills and bumpers, fading out over about a metre. It dims only the sky light, not the sun, and it no longer stacks with SSAO (the screen-space AO), because both were counting the same car body.
- **The black inside of the noon shadow is not the car.** With the car darkening and SSAO both switched off, it was still black. Every sun shadow on near asphalt at noon gets only 6-8% of the sun's light from the sky, and the final contrast step clips that to zero. This is logged as `FV-31` for a global look pass.
- All of this is in the debug build only. The release build's lighting shader compiles to the same bytes as before; promoting it is batch 4.

**Rigor.**
- **Diagnosis by experiment** (`~/swish-diag` on Arch, debug colours written straight from `lighting.frag`; noon chase `lie,12000`):

| Experiment | Result |
|---|---|
| R = sun visibility, G = car box sky visibility, B = SSAO | In the blob the sun visibility is 0 and SSAO about 0.9. The box sky visibility is about 0.1-0.3 just behind the bumper, with polygon-shaped bands (top view) |
| Sun visibility alone, with the blocker-search early-out removed | Same image: the early-out is not the cause. The edge is texel stair-steps |
| Bilinear (gather) compare per tap, minimum radius 1 and 2 texels | Stair-steps gone. 1.5 picked: 2 looks out of focus |
| Car AO off and SSAO off (open sky) | Blob still (0, 0, 0). False-colour exposure view: < 0.01 inside, the sunlit road 0.05-0.14 |
| Ambient / unshadowed-sun ratio bins | Road at noon 0.05-0.1; at golden hour > 0.2 |
| Car AO 0 vs 1, golden side | Road beside the car (17-21) vs (11-13) of 255: the AO works where the sky dominates |

- **Bilinear PCF.** One `textureGather` per Poisson tap gives the four depth compares $c$; they are blended by the tap's sub-texel offset $f$:
$$v_\text{tap} = \operatorname{lerp}\big(\operatorname{lerp}(c_{00}, c_{10}, f_x),\ \operatorname{lerp}(c_{01}, c_{11}, f_x),\ f_y\big),\qquad r = \max(r_\text{PCSS},\ 1.5)\ \text{texels}$$
  The physical penumbra of the sun disc ($0.27^\circ$) under a car is under 1 texel, so the old minimum of 1 texel showed the grid.
- **Exact box AO.** The hidden share of the sky's cosine-weighted irradiance is the box's form factor. For a road point below the box bottom, add the faces it can see (bottom, plus the end and side it is outside of), each by Lambert's polygon formula:
$$F = \frac{1}{2\pi}\sum_\text{faces}\Big|\sum_i \arccos(\mathbf v_i\!\cdot\!\mathbf v_{i+1})\ \mathbf n\cdot\frac{\mathbf v_i\times\mathbf v_{i+1}}{|\mathbf v_i\times\mathbf v_{i+1}|}\Big|,\qquad V_\text{sky} = 1 - k\,F,\quad k = 0.8$$
  $F \to 1$ under the middle of the car, $F \approx 0.5$ at the sill line, and about 0.2 at 1 m out. $k < 1$ because the hidden part of the sky looks at the car body, which still sends some light back. A first try, a product of two 2D strip factors, was dropped: it drew a plus-shaped cross along the car's axes.
- **No double counting:** $\text{ao} = \min(\text{ssao}, V_\text{sky})$.

```glsl
// shaders/lighting.frag (debug PCSS): each tap blends its 2x2 compares
vec2 f   = fract(suv / tx - 0.5);
vec4 lit = step(vec4(sc.z - kShadowBias), textureGather(shadowMap, suv, 0));  // texels (0,1)(1,1)(1,0)(0,0)
vis += mix(mix(lit.w, lit.z, f.x), mix(lit.x, lit.y, f.x), f.y);
```

```glsl
// shaders/lighting.frag: car box sky occlusion (replaces 8 rays)
if (lo.y < -h.y)  // below the box bottom: the whole box is above an up-facing point's horizon, no clipping
    carVisD = 1.0 - SP_CAR_AO * carBoxFormFactor(lo, vec3(dot(N, fwd), N.y, dot(N, rgt)), h);
...
ssao = min(ssao, carVisD);  // FV-08: SSAO sees the same body; min, not product, so it is not counted twice
```

New debug tunables in `Tunables.def` group `car_shadow` (under the "Shadows" header): `car_ao` 0.8 and `min_blur` 1.5 texels. Tuning notes: [docs/lighting-l2-l10.md](../../lighting-l2-l10.md). Arch: debug `ctest` 570/570, release 544/544 (the two golden tests skip in each). Release `lighting.frag` SPIR-V is byte-identical (Mac `glslc`, sha1 `a7630db0…` before and after).

| Shadow edge, noon, before (zoomed) | After |
|---|---|
| ![](img/shadow_edge_noon_before.jpg) | ![](img/shadow_edge_noon_after.jpg) |

| Car AO from above, before (debug colour: magenta = sky hidden, 8 rays) | After (grey = sky visibility, exact form factor) |
|---|---|
| ![](img/shadow_ao_top_before.jpg) | ![](img/shadow_ao_top_after.jpg) |

| Chase, noon (`lie,12000`, `SWISH_TOD=2`), before | After |
|---|---|
| ![](img/shadow_chase_noon_before.jpg) | ![](img/shadow_chase_noon_after.jpg) |

| Chase, golden hour, before | After |
|---|---|
| ![](img/shadow_chase_golden_before.jpg) | ![](img/shadow_chase_golden_after.jpg) |

| Chase, dusk, before | After |
|---|---|
| ![](img/shadow_chase_dusk_before.jpg) | ![](img/shadow_chase_dusk_after.jpg) |

| Side, noon, before | After |
|---|---|
| ![](img/shadow_side_noon_before.jpg) | ![](img/shadow_side_noon_after.jpg) |

| Side, golden hour, before | After |
|---|---|
| ![](img/shadow_side_golden_before.jpg) | ![](img/shadow_side_golden_after.jpg) |

| Side, dusk, before | After |
|---|---|
| ![](img/shadow_side_dusk_before.jpg) | ![](img/shadow_side_dusk_after.jpg) |

**Still rough:**
- The inside of noon sun shadows on near asphalt is black everywhere, not only under the car (`FV-31`).
- A little lit grain stays in the car's sun shadow next to the rear tyres: probably the depth bias letting light leak where the tyre is close to the road *(code-read)* (`FV-32`).
- At golden hour from the side, the full-frame difference is small: the old 8-ray AO darkened about as much near the car. What changed is the shape (smooth, no bands), not the strength.

### 18. Shadow fill at noon (FV-31) and brake-lamp glow (FV-19)

**In plain words.**
- **Noon shadows were pure black.** Three things stacked up:
  - The final contrast step still turned the darkest pixels to exactly black. It is now a smooth S-curve that only reaches black at black.
  - The sky gave the ground only half the light a real clear sky gives. The sky model leaves out light that bounces around in the air more than once, and the stand-in for it was too small. It is doubled, which matches published clear-sky measurements. Shadows now get about 15-20 % of the sun's light, as outdoors.
  - Most of the dark patch behind the car in the chase view is road *under* the rear bumper: the camera looks under it. That part should stay dark.
- **Brake lights painted the road red.** The brake and tail lamps lit a 70° cone, so the road 1-2 m behind the car got as much red light as the street lamps give. Real lamps aim their light within about 10° of level, so the cone is now 15° (*Car lights → Tail/brake cone*). The lamp brightness itself was checked against the regulations and is fine, so it is unchanged.
- In the debug build the sky and the lamp cone change. The contrast curve changes in both builds.

**Rigor.**
- **Diagnosis by experiment** (`~/swish-diag` on Arch, noon chase `lie,12000`, debug colours written from `lighting.frag`):

| Experiment | Result |
|---|---|
| Contrast 1.0 (no grade) | Car shadow (0, 0, 0) becomes (1, 2, 4) of 255: the grade clipped it, but the light itself was almost nothing |
| Sun off (`sunShadow = 0`): sky light only | Open road (6, 17, 31), car shadow (1, 2, 6) |
| Sky-only / unshadowed-sun ratio, bands at 0.10 / 0.15 / 0.20, AO off | Open road 0.15-0.25, as predicted by $1.3 \times E_\text{sky}/E_\text{sun}$ |
| Car-box AO alone vs SSAO alone in the shadow | Car box (1, 5, 12), SSAO (4, 12, 24): the box dominates there |
| Footprint of the car box (`lo` inside $\pm h$) | Covers the visible road just below the rear bumper: the camera sees under the overhang, where $F \approx 1$ |
| CPU sky integral (`Atmosphere.h`, lift 1.2) | 6,500 lux diffuse at 60°; IES clear sky 15,200 lux; zenith 1,560 nits vs CIE about 3,200 |

- **The grade.** Fix 10 moved the contrast pivot to display space, but the stretch $(d - 0.5)\,c + 0.5$ is still zero for $d < 0.5 - 0.5/c = 0.054$, and AgX puts an exposed 0.005 at $d = 0.055$. The S-curve keeps slope $c$ at mid-grey and pins both ends:
$$s = \tfrac12\big(2\min(d,\,1-d)\big)^{c},\qquad d' = s\ (d<0.5),\quad 1-s\ (d \ge 0.5)$$
- **The sky.** The IES clear-sky formulas give the diffuse and direct light on the ground:
$$E_{kh} = 0.8 + 15.5\sqrt{\sin\alpha}\ \text{klx},\qquad E_{dn} = 127.5\,e^{-0.21/\sin\alpha}\ \text{klx}$$
  At $\alpha = 60^\circ$ the diffuse light is 17.5 % of the direct. The model at lift 1.2 gave 6,500 / 82,300 = 7.9 %; at 2.4 it gives 13,000 lux (15.8 %), and 6,600 / 11,700 lux at 6° / 30° against IES 5,800 / 11,800.
- **The brake cone.** With the lamp $h = 0.59$ m above the road, a road point $d$ metres behind gets $E = I h / (d^2 + h^2)^{3/2}$: 12 lux at 2 m from two 95 cd lamps inside the old 35° inner cone. SAE J586 and ECE R7 test a stop lamp only within $\pm10^\circ$ vertical. With a 15° cone the road nearer than $h/\tan 15^\circ = 2.2$ m gets nothing, and the peak is about 3 lux at 3.4 m.
- **Lens luminance, checked and kept.** The brake emitter's projected area is 0.005-0.011 m². At $Y = 12{,}000 \times 0.26 = 3{,}100$ cd/m² that is $I = YA \approx 16$-$34$ cd, already under the 60 cd (R7) / 80 cd (J586) minimum. The white core is AgX taking a source hundreds of times display white to white, and the halo is the fix 5 bloom (capped at 16 per pixel, about 1-9 % of the energy). Both are what a camera does at that exposure.

```glsl
// shaders/composite.frag
// FV-31: an S-curve (slope c at mid-grey, ends pinned at 0 and 1); the linear stretch still zeroed display luma
// under 0.5 - 0.5/c, i.e. every noon sun shadow.
float gD          = pow(gLuma, 1.0 / 2.2);
float gS          = 0.5 * pow(max(2.0 * min(gD, 1.0 - gD), 1e-6), params.contrast);
float gGradedLuma = pow(gD < 0.5 ? gS : 1.0 - gS, 2.2);
```

```glsl
// shaders/common/atmosphere.glsl (and kAtmMultiScatter in src/utils/light/Atmosphere.h)
const float ATM_MS_LIFT   = 2.4;   // stands in for multiple scattering; FV-31: 1.2 gave half the IES clear-sky diffuse lux
```

```cpp
// src/scene/Entity/CarLights.h
// FV-19: ECE R7 / SAE J586 aim tail and stop light within +-10 deg vertical; 70 lit the road red.
float tailOuterDeg = 15.0f;
```

New debug tunable: `car_lights.tail_outer_deg` (15°). Tuning notes: [docs/lighting-l2-l10.md](../../lighting-l2-l10.md).

**Test.** `FV-31: clear-sky diffuse lux on the ground matches the IES clear-sky formula` (`tests/utils/test_light_Atmosphere.cpp`) integrates the sky at 6°, 30° and 60° and requires the IES value ±30 %; at lift 1.2 it fails. Arch: debug `ctest` 571/571, release 545/545 (the two golden tests skip in each).

| Noon chase (`lie,12000`, `SWISH_TOD=2`), before | After |
|---|---|
| ![](img/fill_noon_chase_before.jpg) | ![](img/fill_noon_chase_after.jpg) |

| Noon chase, behind the bumper (zoomed), before | After |
|---|---|
| ![](img/fill_noon_zoom_before.jpg) | ![](img/fill_noon_zoom_after.jpg) |

| Noon side, before | After (the car's shadow, right of the post) |
|---|---|
| ![](img/fill_noon_side_before.jpg) | ![](img/fill_noon_side_after.jpg) |

| Dawn hood (`bqe,1200`, `SWISH_TOD=0`), before | After |
|---|---|
| ![](img/fill_dawn_hood_before.jpg) | ![](img/fill_dawn_hood_after.jpg) |

| Dusk chase (`lie,8000`, `SWISH_TOD=4`, brake held), before | After |
|---|---|
| ![](img/fill_dusk_chase_before.jpg) | ![](img/fill_dusk_chase_after.jpg) |

| Midnight chase (`lie,1900`, `SWISH_TOD=5`, brake held), before | After |
|---|---|
| ![](img/brake_midnight_chase_before.jpg) | ![](img/brake_midnight_chase_after.jpg) |

Golden hour after (`SWISH_TOD=3`), for the wash-out check: ![](img/fill_golden_chase_after.jpg)

The brake was held for the dusk and midnight shots by a temporary default (`brake_force = true`) in the diagnosis copy only.

**Still rough:**
- The shadow fill is a deep blue, not a pale blue-grey: the grey lift keeps the hue of single Rayleigh scattering (`FV-33`).
- `ibl_diffuse` is still 1.3. With the sky corrected, 1.0 is the physical value; 1.3 now gives about 20 % fill at noon. Left for the batch 4 look pass, because it also scales the rain HDRI.
- The release build changes on purpose (the contrast curve); the procedural sky and the car lights are debug-only.

### 19. Release build gets the realism look (batch 4A, VR-09 part)

**In plain words.** `make run` (the release build) used to show only part of what the debug build shows: a photo sky (HDRI #0) whose sun did not match the shadows, dark lamps, a clay-like car, hard shadows and a road that only turned grey in the rain. Owner decision: promote the proven look, quality over fps. Now, in release:
- **Sky:** the procedural sky with time of day starts at **golden hour**, and **T** steps through dawn, morning, noon, golden hour, dusk and midnight (it was a debug-only key). Rain still swaps to the overcast rain photo sky, as in debug. The HDRI can still be picked in the debug panel.
- **Car lamps:** head, tail and brake lenses glow, the lamps light the road (spot lights with the low-beam cutoff), and lane paint shines back at your own headlights (retroreflection).
- **Car paint:** the metallic finish with a full clear coat and flakes (fix 16), and GGX energy compensation (rough metals no longer too dark).
- **Shadows:** soft PCSS edges with the smooth 2x2 filter and the car's contact darkening (fix 17), blended cascade seams, a stable fit that stops edges crawling, the sun-side light camera, and no fake shadow floor: the sky fill from fix 18 lights the shadows.
- **Wet road:** the wet gloss (roughness 0.35), Lekner-Dorf darkening, wheel-track ruts, rain ripples on standing water, and lamp streaks on the wet road.
- Still debug-only (batch 4B): SSAO, TAA, depth of field, the wide bloom, the SSR "replace" mode (`FV-34`), and world content (full corridor bake, street lamps, city, trees, facades). The ImGui panel stays debug-only.

**Rigor.**
- **How release now feeds `lighting.frag`.** Before, the release shader compiled without set 4 and read `#define SP_X <literal>` values; most of the realism code sat in `#ifdef SWISH_DEBUG_UI` blocks. Flipping literals could not reach code that was not compiled, so the simplest correct path is: build and bind the set-4 `SceneParamsUBO` in release too, fed by a plain `DebugParams` (no panel, the App still writes it: time of day, car lights, paint look). The release `#else` literal block is deleted; `SP_*` always reads the UBO, so the registry is the one source for both builds.
- **What stayed gated in the shader:** only the SSAO texture (release uses `ssao = 1`, the car box AO still applies through `min`) and the HDR alpha that hands the env reflection to the debug SSR swap.
- **G-buffer alphas.** Release wrote 1.0 into the albedo and normal alphas. With the debug lighting path those mean "foliage, full transmission" and "emissive 1.0" on every pixel, so `gbuffer.frag` had to be promoted with it: alpha = $0.5$ for retroreflective paint, else $0.25\times$ car wetness; normal alpha = pre-exposed emissive; road tag $0.55 + 0.45\,\text{rut}$. The C++ push block already carried `extra` in both builds.
- **Lights UBO.** `LightsUBO` grows by the spot lights, rect lights and the car box in release ($40\cdot64 + 16\cdot64 + 4\cdot16 = 3{,}648$ B more per frame); all rows are vec4, so std140 matches.
- **Defaults flipped** in `DebugParams.h` (`kDebugBuild ? on : off` to on): `skyProcedural`, `shadowStableFit`, `cascadeBlend` 0.12, `energyCompensation`, `paintFlakeDensity` 0.3, `paintClearcoat` 1.0, `paintFinish` Metallic, `retroGain` 8, `headlightCutoff`, `adaptivePreExposure` (the night presets need it), `shadowFloor` 0. `timeOfDay` is 3 in release, 2 in debug. `wetRoughness` lost its release override (1.0 to 0.35).
- **Cost.** Release title: 60 fps before and after at the default start (the headless output is 60 Hz, FIFO caps it). GPU busy after: about 50 % (debug: about 95 %), so release keeps headroom.
- **Debug unchanged:** the debug re-shoot at `lie,12000` chase, golden hour has a mean pixel difference of 0.001 / 255 from before.

```glsl
// shaders/lighting.frag: one set-4 block for both builds; only the SSAO read stays gated
#ifdef SWISH_DEBUG_UI
    float ssao   = texture(gbAo, fragUV).r;
#else
    float ssao   = 1.0;  // no SSAO pass in release yet (batch 4B)
#endif
```

```cpp
// src/renderer/Renderer/Renderer_Frame.cpp
    apply_debug_params();  // both builds: time of day / procedural sky / rain sky (WeatherController)
    ...
    m_sceneParams.update(m_currentFrame, m_debugParams);  // the live "look" tunables into set 4 (both builds)
```

```cmake
# CMakeLists.txt: the set-4 owner is the one src/debug/ file release compiles
list(APPEND SWISH_SOURCES ${CMAKE_SOURCE_DIR}/src/debug/SceneParamsUniform.cpp)
```

**Test.** `Tunables: lighting.frag reads every SP_* from set 4 (no release literals)` replaces the old literal diff (it would now find nothing to diff) and fails if a numeric `SP_*` define comes back; the registry test drops the `wetRoughness` release override. Arch: debug `ctest` 571/571, release 545/545 (the two golden tests skip in each), no new warnings.

| Release, default start (cockpit), before | After (golden hour, procedural sky) |
|---|---|
| ![](img/rel4a_cockpit_before.jpg) | ![](img/rel4a_cockpit_after.jpg) |

Release after, other views (taken with a temporary Arch-only build that honours `SWISH_CAMERA` / `SWISH_TOD` in release; not in the repo):

| Chase, golden hour | Side, golden hour |
|---|---|
| ![](img/rel4a_chase_golden_after.jpg) | ![](img/rel4a_side_golden_after.jpg) |

| Chase, noon | Chase, midnight (lamps, beams, retroreflective paint) |
|---|---|
| ![](img/rel4a_chase_noon_after.jpg) | ![](img/rel4a_chase_midnight_after.jpg) |

| Debug regression check, `lie,12000` chase, `SWISH_TOD=3`, before | After |
|---|---|
| ![](img/rel4a_debug_chase_golden_before.jpg) | ![](img/rel4a_debug_chase_golden_after.jpg) |

**Still rough:**
- Release rain SSR adds on top of the env reflection instead of replacing it (`FV-34`).
- Release still drives on the short corridor bake with no street lamps, so midnight is lit only by the car (batch 4B, world content).
- Looking straight into the low golden-hour sun from the cockpit, haze and god-rays veil the cabin; same as debug, but it is the first thing `make run` shows now.

### 20. Release build gets SSAO, TAA and the full world (batch 4B, VR-09)

**In plain words.** `make run` used to start on a bare, flat stretch of road with grass to the horizon: release loaded the short 18 mi corridor and built none of the world that debug shows. Now release starts where debug starts, at the Queens-Midtown Tunnel portal, and shows the same world:
- **World:** the 30 mi LIE bake with elevation, the tunnel and both route ends, diamonds and service roads (drivable), sound walls, overpasses and bridges, signs and gantries, mile markers, landmarks, the Queens network (BQE, GCP, Van Wyck, Clearview, Cross Island) with its viaducts, cuts and work zones, city blocks, real trees, the facade window grid and textures, the skyline card, street lamps at night and the tunnel lights. Traffic signals cycle and work-zone arrow boards flash.
- **Passes:** SSAO (applied to indirect light only, as in debug), TAA with the car velocity buffer, now **on by default in both builds**, and the wide bloom.
- **Fixed on the way:** release SSR used a flipped normal in its Fresnel term, so the cockpit dash showed bright bars reflected from the tunnel walls. God-rays now treat only the cleared sky (depth 0) as a light source, so far buildings no longer leak shafts.
- **Still debug-only:** the ImGui panels, the HUD and minimap, shader hot-reload, the GPU profiler, frame capture, depth of field (off), the lighting lab and lookdev worlds, the corridor rebuild sliders, and the `[corridor]` log line.

**Rigor.**
- **One code path.** The world gates were removed rather than mirrored: `build_road_scene` reads the same `DebugParams` in both builds (release has no panel, so it runs on the defaults, and the registry has no `.release` overrides for the corridor keys). `kDebugBuild` now only picks the start time of day (noon in debug, golden hour in release, owner decision in fix 19).
- **Push constants.** `PushConstantData` gains `pave`/`pave2` in release ($128 \to 160$ B, still a 16-byte multiple). That is above the Vulkan minimum of 128 B, but debug has used 160 B on MoltenVK and the RTX 3060 since D1.
- **SSAO.** The AO target is `R16G16_SFLOAT` in both builds (r = AO, g = view depth for the depth-aware blur). `composite.frag` no longer multiplies the whole frame by AO; `lighting.frag` applies it to the indirect terms, combined with the car box AO by `min`.
- **TAA test.** The car was driven on Arch by holding Up through Hyprland's `send_key_state` (about 115 km/h). Three frames, 0.25 s apart, were taken with TAA forced on and off, in the tunnel (chase and cockpit) and on open road (`lie,4000`, golden hour). No trails behind the car and no smear on the lane paint; the car's silhouette sparkle goes away. Wall tiles beside the cockpit are slightly softer. The judgment is from stills, not from watching motion (`FV-38`).
- **Cost.** RTX 3060, 1920x1080 headless 60 Hz (FIFO caps the title at 60). Release default start before: 60 fps, GPU about 49 % busy. After: 56-61 fps, GPU 92-100 % busy (cockpit at golden hour 56 fps). Debug at the same spot: 55-60 fps, 93-99 %. Release is now GPU-bound at about the 60 Hz cap, like debug (`FV-36`).
- **Release vs debug.** Same spot, same time of day: mean pixel difference 0.8-1.1 / 255, with the HUD and minimap masked out.

```cpp
// src/core/App/AppInit.cpp: one corridor for both builds
    // Both builds drive the 30 mi tunnel-to-Riverhead bake with elevation (batch 4B, VR-09).
    m_corridor_alignment.load(util::paths::asset_dir() + "corridor/lie_corridor_full.bin");
```

```cpp
// src/renderer/Passes/PassList.def: SSAO, velocity, TAA and the wide bloom are release passes now
PASS(Ssao, make_ssao_pass)
PASS(AoBlur, make_ao_blur_pass)
PASS(Lighting, make_lighting_pass)
PASS(Velocity, make_velocity_pass)  // only records when TAA is on
```

**Test.** The pass-order tests now pin the 19-pass release list (Ssao, AoBlur, Velocity, Taa and BloomPyramid added) and check that TAA before Velocity is caught. The screenshot hooks (`SWISH_SPAWN`, `SWISH_CAMERA`, `SWISH_TOD`, `SWISH_HELI`) now work in release too, so `BIN=build/swish` shots can use them. Arch: debug `ctest` 571/571, release 545/545 (the two golden tests skip in each), no new warnings.

| Release, default start (cockpit), before | After (golden hour) | Debug, same spot |
|---|---|---|
| ![](img/rel4b_cockpit_before.jpg) | ![](img/rel4b_cockpit_after.jpg) | ![](img/rel4b_debug_cockpit.jpg) |

| Release chase, golden hour, before | After | Debug, same spot |
|---|---|---|
| ![](img/rel4b_chase_before.jpg) | ![](img/rel4b_chase_after.jpg) | ![](img/rel4b_debug_chase.jpg) |

| Release chase, noon, after | Debug, same spot | Release cockpit, noon, after |
|---|---|---|
| ![](img/rel4b_chase_noon_after.jpg) | ![](img/rel4b_debug_chase_noon.jpg) | ![](img/rel4b_cockpit_noon_after.jpg) |

| Driving at about 115 km/h, `lie,4000` chase, TAA off | TAA on |
|---|---|
| ![](img/rel4b_taa_off_drive.jpg) | ![](img/rel4b_taa_on_drive.jpg) |

The chase "before" is the batch 4A shot (`rel4a_chase_golden_after.jpg`): the release build before this change did not read `SWISH_CAMERA`.

**Still rough:**
- Some smaller debug-only look items remain gated: spray v2 mist, windshield bead lensing and rim, the glass sun disc, SSR rut water, the SSR swap (`FV-34`) and the SSR stride override (`FV-37`).
- Re-test whether SSAA 2.0 is still needed with TAA on (`FV-36`).

### 21. Facade windows no longer slide at an origin rebase (VR-15), and `snap.sh` with no settings (BP-21)

Round 5 fixes, 2026-11-27. AI-written; built and tested on Arch, **not yet viewed in the app** (no screenshots).

**VR-15.** The window grid used the fragment's render-frame position, so it moved whenever the world was shifted back toward $z = 0$. The grid is now measured from the draw's own origin, which moves with the shift:

$$c_x = \frac{\big(\mathbf P - (0, 0, z_\text{origin})\big)\cdot\mathbf T}{\text{bay}}, \qquad z_\text{origin} = z_\text{chunk} + \text{shift}$$

A rebase adds the same amount to $P_z$ and to $z_\text{origin}$, so $c_x$ does not change. The value stays small (a position inside one chunk), so it keeps full float precision. [`SceneGeometry.cpp`](../../../src/renderer/SceneGeometry/SceneGeometry.cpp) passes the origin in `extra.w`, which facade draws did not use; [`gbuffer.frag`](../../../shaders/gbuffer.frag) subtracts it. Side effect: each chunk's grid is offset by a constant compared with before, so windows sit in slightly different places than in older screenshots.

**BP-21.** [`scripts/arch/snap.sh`](../../../scripts/arch/snap.sh) builds the quoted settings only when there are any. Checked: no arguments gives `OUT=... bash ...`; `SWISH_TOD=5 "A=b c"` gives `SWISH_TOD=5 A=b\ c OUT=...`.

**What to check in the app (owner):**
- [ ] At night in Long Island City, watch one tower's lit windows while driving east for 2-3 km (past at least one rebase). They must not jump or reshuffle.
- [ ] The brick and concrete wall textures on the same drive must not slip.
- [x] `scripts/arch/snap.sh /tmp/a.png` (no settings) takes a shot. Owner ran it 2026-11-27: saved, 32 fps in the title.

### Golden note

The release build changed on purpose: `composite.frag`, `bloom_extract.frag`, `atmosphere.glsl` (ozone), lamp routing, mipmaps, anisotropic filtering, frame pacing and the LIE bake. The `.spv` hashes in `tests/golden/release_spv.sha256` are tied to the Mac's Vulkan SDK `glslc` (1.4.321.0), and the mesh and trajectory goldens to Release + Clang on Apple Silicon. All of these skip on the Arch box, so none of them could be checked there. To refresh them on the Mac as an intended change, run `SWISH_UPDATE_GOLDENS=1` and the `shasum` line in [`tests/golden/README.md`](../../../tests/golden/README.md).

Batch 4A (fix 19) changes the release build again on purpose: `lighting.frag`, `gbuffer.frag` and `lights.glsl` now compile the debug look (set 4 bound), and the release defaults moved. Refresh the Mac `.spv` hashes as an intended change.

Batch 4B (fix 20) changes the release build again on purpose: `gbuffer.frag` (pavement, facades, tree LOD), `ssao.frag`, `ao_blur.frag`, `composite.frag` (no AO multiply), `lighting.frag` (SSAO read), `ssr.frag` (normal sign), `godrays.frag` and `bloom_extract.frag` now compile the debug path. Refresh the Mac `.spv` hashes as an intended change. `CarEntity` keeps last frame's model matrices in release now; that does not change the trajectory.

Round 5 (fix 21) changes `gbuffer.frag` again on purpose (the facade grid origin, `VR-15`). The Mac `.spv` hashes were already stale for 10 shaders before this change and were not refreshed.

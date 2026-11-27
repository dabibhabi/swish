# Lighting L2 to L10: sky, shadows, materials, emissive, lamps, retroreflection (as built)

What chapters L2 to L10 of the lighting plan ([`tasks/todo.md`](../tasks/todo.md)) put into the code, where each control lives, and what is still open. L0 and L1 are in [`lighting-l1.md`](lighting-l1.md); the test world is in [`lighting-lab.md`](lighting-lab.md).

*Written with Claude Code from the source as of 2026-11-15. None of this was looked at in the app by its author; the check list is at the end. Photometric figures are typical values, not measurements.*

## The rule: debug first

Everything here is **on in `make debug` and off in `make run`**. `DebugParams` defaults use `kDebugBuild`, and the shader code sits under `#ifdef SWISH_DEBUG_UI`. Release keeps its HDRI look. Of the 33 release shaders only `ibl_sky.frag` changed (it gained an atmosphere mode that release never selects). To promote an item to release, see "Promoting" below.

## What was built

| Item | Built | Where |
|------|-------|-------|
| L2.1 sky model | Raymarched Rayleigh + Mie + ozone single scattering, no lookup tables | [`atmosphere.glsl`](../shaders/common/atmosphere.glsl), [`Atmosphere.h`](../src/utils/light/Atmosphere.h) |
| L2.3 presets as data | Six time-of-day tables loaded from [`config/time_of_day.toml`](../config/time_of_day.toml) | [`TimeOfDay.h`](../src/scene/TimeOfDay/TimeOfDay.h), `WeatherController::apply_procedural_sky` |
| L2.4 rebake on switch | One synchronous rebake when the sky's inputs change | `IBLManager::bake_atmosphere` |
| L2.5 visible sky | Sky pixels evaluate the model directly, plus the sun or moon disc and stars | `lighting.frag` |
| L2.6 one sun disc | Glass reflects the same physical disc | `glass.frag` |
| L2.7 moon and night | Moonlight as the directional light, airglow, stars | `apply_procedural_sky`, `lighting.frag` |
| L2.8 HDRI override | "Procedural sky" off returns to the HDRI weather presets | panel |
| L3.1, L3.2 | Stable light up vector, texel-snapped cascades, slope-scaled bias | `GeometryProducer.cpp`, [`ShadowFit.h`](../src/utils/light/ShadowFit.h), `lighting.frag` |
| L3.3 | Cascade blend band | `lighting.frag` `cascadePcf3` |
| L3.4 | PCSS penumbra from the sun's real angular radius | `lighting.frag` |
| L3.5 | Shadow floor 0 in debug (the sky fills shadows now) | `DebugParams::shadowFloor` |
| L4.1 | Multiscatter GGX energy compensation | `lighting.frag` |
| L4.2 | Wet sheen bounded by Fresnel | `lighting.frag` |
| L4.3 | Metallic flakes on body paint | `Submesh::is_paint`, `DebugParams::paintFlakeDensity` |
| L4.4 | Karis-weighted 4-tap bloom extract (firefly suppression) | `bloom_extract.frag` |
| L5.1 | Emissive strength in the normal buffer's alpha (16-bit float); retro flag in albedo alpha | `gbuffer.frag`, `PushConstantData::extra` |
| L5.2 | Car lenses glow while their lamp is on | `Submesh::lens`, `CarEntity::set_lens_nits` |
| L5.3 | Street-lamp heads glow (corridor and lab) | `DrawCall::emissiveNits` |
| L6.1 | Lamps on the corridor median every 60 m | `build_corridor_segments(al, withLamps)` |
| L6.2 | 2,100 K sodium colour, downward spot cones | `kelvin_to_rgb`, `CorridorScene.cpp` |
| L6.4 | Low-beam cutoff; headlights use the cone rule | `lighting.frag`, [`CarLights.h`](../src/scene/Entity/CarLights.h) |
| L6.5 | Nearest-first selection for world spots, 40 slots, a read-out of the count | `CameraUniforms.cpp`, panel |
| L6.6 | Lamps and car lights follow the preset's `lamps_on` | `DebugParams::lampsOn` |
| L8.1, L8.2 | Lane markings tagged retroreflective; a retro lobe in the spot loop | `CorridorScene.cpp`, `lighting.frag` |
| L9.1 to L9.3 | All six presets selectable (T key, panel) | panel |
| L10.1 | Rain fog takes the sky's colour; optional wet car exterior | `lighting.frag`, `DebugParams::carWettable` |

## How the sky works

```mermaid
graph LR
    TOML[time_of_day.toml] --> TOD[preset: sun az/el, lux, moon, turbidity, EV clamps, lamps]
    G[weather G key] --> CC[cloud cover]
    TOD --> APS[apply_procedural_sky]
    CC --> APS
    APS --> LIGHT[directional light: sun, or moon when the sun is down]
    APS --> SP[SkyParams + cube scale]
    SP --> BAKE[ibl_sky.frag atmosphere mode -> cubes]
    SP --> VIS[lighting.frag sky pixels: atmSky + disc + stars]
    BAKE --> AMB[sky ambient and reflections]
    TOD --> EV[auto-exposure clamps]
    TOD --> LAMPS[lamps and car lights]
```

The model marches the view ray through air, haze and ozone and sums what the sun scatters toward the eye. With phase functions $p_R$, $p_M$, scattering coefficients $\beta$, densities $\rho$ and transmittance $T$:

$$
L(\mathbf{v}) = E_{\text{toa}} \int_0^{d} T(\mathbf{o}\to\mathbf{x})\,T(\mathbf{x}\to\text{sun})\,\bigl[\beta_R\,\rho_R(h)\,p_R(\mu) + \beta_M\,\rho_M(h)\,p_M(\mu)\bigr]\,ds
$$

If the ray from a sample toward the sun hits the planet, that sample is in shadow. That is what makes twilight: the model stays correct with the sun below the horizon. The steps are spaced quadratically so they are dense near the eye, where the air is. A constant 1.2 stands in for multiple scattering.

Numbers from the C++ copy (pinned by `tests/utils/test_light_Atmosphere.cpp`): direct sun at the ground is about 111,000 lux at 60 degrees and 19,000 lux at 2 degrees, the noon zenith is about 1,570 cd/m², the horizon is several times brighter, sunset is red toward the sun, and at -6 degrees the zenith is under 1 cd/m².

**Units and the cube.** The baked cube stores sky nits divided by a per-bake scale, ten times the zenith luminance, so the cube's zenith is about 0.1 at noon and at midnight alike (half-float safe). That scale is `skyNits` in the camera UBO, so the shader's `cube x skyNits x preExposure` is unchanged from L1. The sun disc is not in the cube: the sun is an analytic light.

**The light.** `sun_lux` from the TOML is the direct light's amount; the model supplies its tint (transmittance, normalised). When the sun is down and `moon_lux` is above zero, the moon (opposite the sun, 45 degrees up, cool white) becomes the directional light, so the same CSM shadows apply. In twilight there is no directional light and the sky does the lighting.

**Weather.** With the procedural sky on, the G key only sets cloud cover: PartlyCloudy 0.3, Cloudy 0.6, VeryCloudy 0.9, GoldenHour 0. Cloud blends the sky toward a grey CIE overcast sky and removes direct sun (little below 0.3, almost all at 1).

## Controls

| Control | Where | Notes |
|---------|-------|-------|
| T key | anywhere in debug | Next time of day; turns the procedural sky on |
| "Time of day / Sky model" | panel | The six presets, then live sliders: sun elevation and azimuth, direct sun lux, moon lux, turbidity, cloud cover, stars, lamps |
| "Lighting L3-L10 (debug first)" | panel | Shadow fit, cascade blend, sun angular radius, energy compensation, flake density, lens luminances, lamps, lamp output, beam cutoff, retro gain, wet car, spot count |
| "Procedural sky" checkbox | panel | Off returns to the HDRI weather presets and the legacy scale |
| Preset values | `config/time_of_day.toml` | Read at start-up. A preset is copied into the sliders once when selected |

## Changing things

| I want to | Edit |
|-----------|------|
| Tune a time of day | Its table in `config/time_of_day.toml` |
| Change the air (bluer, hazier) | The constants at the top of `atmosphere.glsl` **and** `Atmosphere.h`. They must match; the tests pin the C++ |
| More or fewer march steps | `ATM_VIEW_STEPS` / `kAtmViewSteps` (both files) |
| Lamp spacing, height, output | `kCorridorLampSpacingM`, `kCorridorLampHeightM`, `kCorridorLampLumens` in `CorridorScene.h` |
| Lamp colour | `kelvin_to_rgb(2100.0f)` in `CorridorScene.cpp` |
| Lens brightness | `lensNitsHead`, `lensNitsTail`, `lensNitsBrake` in `DebugParams.h` |
| Which material is body paint | The name test in `ModelManager.cpp` (`"paint"` or `"_ext1"`) |
| Retro strength or tightness | `retroGain`; the exponent 64 in the spot loop of `lighting.frag` |
| Beam cutoff softness | The `smoothstep(-0.01, 0.03, ...)` in the spot loop |
| More spot lights | `MAX_SPOT_LIGHTS` in `SceneTypes.h` and the `[40]` in `shaders/common/lights.glsl` |

## Promoting an item to release

1. Change its `DebugParams` default from `kDebugBuild ? x : y` to the value you want in both builds.
2. Move its shader code out of `#ifdef SWISH_DEBUG_UI`. If it reads `sp.` (the debug scene-params UBO), the value needs a release path: a literal in the `#else` branch of the `SP_*` block, or a lane in the camera UBO.
3. Re-record the changed lines of `tests/golden/release_spv.sha256` and add a changelog entry.

The spot-light loop, `SpotLightData` and the upload are still wholly debug-only, so L6.3 (car lights in release) means un-gating those in `SceneTypes.h`, `CameraUniforms.cpp`, `lights.glsl` and `lighting.frag` together.

## Still open

| Item | Why |
|------|-----|
| L2.2 procedural sky as the release default | Debug first |
| L3.4 PCSS in release, L4.5 SSAO in release (or drop the release multiply), L6.3 car lights in release | Debug first |
| L4.4 bloom mip pyramid | Only the Karis extract was built. The bloom is still one quarter-resolution level with one blur; a pyramid needs new images and passes |
| L4.6 owner sign-off | Yours |
| L7 lamp and headlight shadows, L8.3 signs, L9.4 mesopic look, L10.2 lens rain and the layered wet BRDF | Left out by decision |
| "Bake made cheaper" | Not done. The irradiance convolution is shared with release, so it was left alone; a preset switch costs the same hitch as today's G key |

## Known limits

- **Not seen by its author.** Unit tests cover the pure parts only.
- **No multiple scattering.** The sky is somewhat dark and a little too saturated compared with a measured one; the 1.2 lift is a stand-in.
- **A hitch on every sky change.** Dragging the sun slider rebakes each time the value changes.
- **Glass sun disc in debug is always the physical one**, also with the HDRI sky, because the glass pass has no access to the debug UBO.
- **Lens glow needs opaque lens meshes.** A lens that the loader classifies as glass is drawn by the glass pass and will not glow.
- **Paint detection is by material name.** A car whose paint material is named differently gets no flakes.
- **Windshield rain and the wet-lamp halos ignore the time of day**, so they are too bright at dusk and night.
- **Lamp poles are always built in debug**, lit or not. The lab's lamps are point lights and are always on.
- **Asset metalness.** The rigged car's tyre material carries `metallicFactor` 0.62, which L0.9 now honours.

## Check list (owner, `make debug`)

1. Start-up: procedural sky at noon, blue overhead and paler at the horizon, a small sharp sun. `make run` is unchanged.
2. T through all six presets: dawn and golden hour warm and low, evening a twilight glow with no sun, midnight dark with a moon, stars and lamps. Note the hitch on each switch.
3. G changes cloud cover: the sky greys and the sun's shadows fade.
4. Shadows: raise the sun to the zenith (the old blackout case); drive and watch shadow edges for crawling; look for a line where cascades meet; look for acne on the road at golden hour.
5. Car: paint sparkles in the sun (flakes); metal parts are not too dark; lenses glow when the lights are on (evening, midnight) and bloom.
6. Corridor at evening and midnight: lamp poles on the median, pools of orange light on both carriageways, glowing heads, "Spot lights uploaded" below 40.
7. Headlights at midnight: light on the road with a cutoff above; lane markings brighten ahead of the car and fade to the sides.
8. Rain at 0 and 1 in at least noon and midnight; tick "Rain wets the car's exterior" and judge it.
9. The lab (`SWISH_LAB=1 make debug`) still works, now with the six presets.

## Tuning notes: glossy car paint (VR-13, 2026-11-26)

The car read as grey clay at noon. Measured on the side door (pre-exposed HDR, debug build): the specular terms were
0.017 against 0.043 for everything else, and the mirror environment there was a soft blue-grey gradient. The cause is the
asset's paint: `rsVehicle_Exterior_mm_ext1` has `metallicFactor` 0.315, `roughnessFactor` 0.157 and a 0.46 grey base
colour, so 68% of it is Lambert diffuse, which looks the same from every angle. The clear coat was 0.35 strength,
on every car material.

| Knob | Where | Debug | Release | Range | What it does |
|---|---|---|---|---|---|
| Paint finish | Car showcase panel (`paintFinish`) | 2 Metallic | 0 (looks not applied) | 0-5 | Metallic: metalness 0.7, roughness x1.8, flakes 0.45 |
| Paint clearcoat | "Lighting L3-L10", Materials (`paintClearcoat`) | 1.0 | 0.35 | 0-1 | Coat strength on body paint only; gloss finishes take it too |
| Clearcoat mul | "Clearcoat / Flake" (`clearcoatMul`) | 1.0 | 1.0 | 0-2 | Multiplies every coat, paint included |
| Clearcoat roughness | same (`clearcoatRoughness`) | 0.045 | 0.045 | 0.01-0.3 | Coat lobe and env mip; keep below 0.08 or the coat goes satin |

Base layer split, for metalness $m$ and base colour $\rho$:
$$F_0 = 0.04\,(1-m) + \rho\,m,\qquad L_\text{diffuse} = (1-m)\,(1-F)\,\frac{\rho}{\pi}\,E$$
At $m = 0.315$, $\rho = 0.46$: diffuse weight 0.685, $F_0 = 0.17$. At $m = 0.7$: diffuse weight 0.30, $F_0 = 0.33$, so
most of the light now follows the view (silver metallic).

Coat on top (strength $s$, roughness 0.045, dielectric $F_0 = 0.04$):
$$L = (1 - F_c)\,L_\text{base} + s\,L_\text{env}(R)\,(0.04\,A + B),\qquad F_c = s\,\big(0.04 + 0.96\,(1 - N\cdot V)^5\big)$$
$A, B$ are the split-sum LUT terms. A real coat is a whole layer, so $s = 1$; at 0.35 the grazing reflection could
never pass 35%.

What to look at: noon side view (lower body darker than the shoulder, sky blue on the upper panels, flake glints
on the front wing), golden hour and dusk (warm sky in the roof and deck, no white blow-out). Measured spec share on
the door: 28% before, 67% after. The car's IBL holds only the sky, so trees and rails never appear in the paint;
that needs a local probe (`FV-28`).

Sources: Pharr, Jakob and Humphreys, *Physically Based Rendering*, 4th ed., ch. 9.5 (layered BSDFs);
Burley, "Physically Based Shading at Disney", SIGGRAPH 2012 course notes; Google Filament, "Clear coat model"
(Kelemen-style coat over a base lobe); Günther et al., "Effective Acquisition of Car Paint", Univ. Bonn / MPI, VMV 2005.

## Tuning notes: car contact shadow and clean shadow edge (FV-08, VR-14, 2026-11-26)

The car's sun shadow had a stair-stepped, dithered edge, and the old 8-ray box occlusion under the car made
faceted, lopsided bands up to 3 m out. Both are debug-only paths (PCSS and the car box), so release is unchanged.

| Knob | Where | Debug | Range | What it does |
|---|---|---|---|---|
| Sun shadow min blur | "Shadows" header (`shadowMinBlur`, TOML `[car_shadow] min_blur`) | 1.5 texels | 0.5-4 | Smallest PCSS filter radius. Below 1 the texel grid shows; 2+ looks out of focus |
| Car contact AO | same (`carAo`, `[car_shadow] car_ao`) | 0.8 | 0-1 | How dark the sky the car's box hides is. 0 = off; 1 = the blocked sky goes fully black |
| Grounding shadow | Car showcase (`groundingShadow`) | on | on/off | Turns the car box off (this AO and the area-light grounding) |
| Light size (PCSS) | "Shadows" (`shadowLightSize`) | 2.0 | 0-20 | Blocker-search radius (x4 texels); 0 = no sun shadow filtering in debug |

**Bilinear PCF tap.** Each of the 16 Poisson taps compares the 2x2 texels around it (one `textureGather`) and blends the
four results with the tap's sub-texel position $f$:
$$v = \operatorname{lerp}\big(\operatorname{lerp}(c_{00}, c_{10}, f_x),\ \operatorname{lerp}(c_{01}, c_{11}, f_x),\ f_y\big),\qquad c = [z - b \le d]$$
A binary tap jumps by 1/16 when it crosses a texel edge, which draws the texel grid. The blended tap changes
continuously, so the edge becomes a ramp about $2r$ texels wide.

**Car contact AO.** The share of the sky's cosine-weighted irradiance the car's box hides from a road point is the box's
form factor. For a point below the box bottom it is the sum over the faces the point sees (bottom, plus the end and the side
it is outside of), each by Lambert's polygon formula:
$$F = \frac{1}{2\pi}\sum_{\text{faces}}\Big|\sum_{i} \gamma_i\,\big(\mathbf n\cdot\hat{\mathbf c}_i\big)\Big|,\qquad \gamma_i = \arccos(\mathbf v_i\cdot\mathbf v_{i+1}),\quad \hat{\mathbf c}_i = \frac{\mathbf v_i\times\mathbf v_{i+1}}{|\mathbf v_i\times\mathbf v_{i+1}|}$$
The sky term then keeps $V = 1 - k\,F$ with $k$ = `carAo`. Under the middle of the car $F \to 1$ (box bottom at 0.12 m), at the
sill $F \approx 0.5$, and it falls to about 0.2 at 1 m out. Combined with SSAO by $\min(\text{ssao}, V)$, not a product, because
both see the same body.

What to look at: noon chase (the shadow edge is a smooth ramp with no stair-steps or speckle); golden hour and dusk side and
chase (a dark band right under the sill and bumper, fading out over about 1 m). **Known limit:** at noon the inside of any
sun shadow on near asphalt is still black. That is not the car: with the car AO and SSAO both off it is still black. The sky
fill is about 6-8% of direct sun, about 0.005 after exposure, and the composite contrast clamps display luma below 0.054 to
zero (`FV-31`).

Sources: Baum, Rushmeier and Winget, "Improving Radiosity Solutions Through the Use of Analytically Determined Form-Factors",
SIGGRAPH 1989 (Cornell); J. R. Howell, *A Catalog of Radiation Heat Transfer Configuration Factors*, Univ. of Texas at Austin
(polygon and parallel-rectangle factors); Reeves, Salesin and Cook, "Rendering Antialiased Shadows with Depth Maps",
SIGGRAPH 1987 (PCF); R. Fernando, "Percentage-Closer Soft Shadows", NVIDIA, SIGGRAPH 2005 sketch.

## Tuning notes: noon shadow fill and brake-lamp glow (FV-31, FV-19, 2026-11-26)

**Shadow fill.** At noon every sun shadow on near asphalt was pure black. Three causes stacked, found by experiment
(debug colours from `lighting.frag` on the Arch box, noon chase `lie,12000`):
1. **The contrast grade clipped.** Contrast pivots on display luma $d$ at 0.5, and the linear stretch $(d - 0.5)\,c + 0.5$ is
   zero for $d < 0.5 - 0.5/c = 0.054$. AgX maps an exposed 0.005 to $d = 0.055$, so every shadow under about 0.005 went to 0.
   With contrast 1.0 the shadow came back, but only to (1, 2, 4) of 255: the grade was not the whole story.
2. **The sky was half as bright as a real clear sky.** With the sun off (`sunShadow = 0`) the open road was lit by the sky alone.
   The single-scatter model with a 1.2 multiple-scattering lift gives 6,500 lux of diffuse light on the ground at 60 degrees;
   the IES clear-sky formula gives 15,200 lux, and the zenith (1,560 nits) was half the CIE clear-sky value (about 3,200 nits).
3. **The car hides the sky.** Most of the dark patch behind the car in the chase view is road *under* the rear overhang:
   the camera looks under the bumper, where the car's box form factor is near 1. That part is meant to be dark.

| Knob | Where | Value | Range | What it does |
|---|---|---|---|---|
| Multiple-scattering lift | `ATM_MS_LIFT` (`shaders/common/atmosphere.glsl`) = `kAtmMultiScatter` (`src/utils/light/Atmosphere.h`) | 2.4 (was 1.2) | 1.5-3 | Scales all scattered skylight. Keep the GLSL and C++ values equal; the test pins the result to the IES formula ±30 % |
| Contrast | "Grade" (`contrast`) | 1.12 | 0-2 | Slope at display mid-grey. Now an S-curve: the ends stay at 0 and 1, so nothing clips |
| IBL diffuse | "Reflection" (`ibl_diffuse`) | 1.30 | 0-3 | Unchanged. With the corrected sky, 1.0 is the physical value; 1.3 gives about 20 % fill at noon |

Clear-sky diffuse illuminance on a horizontal surface (IES Lighting Handbook, daylight availability), sun elevation $\alpha$:
$$E_{kh} = 0.8 + 15.5\,\sqrt{\sin\alpha}\ \text{klx},\qquad E_{dn} = 127.5\,e^{-0.21/\sin\alpha}\ \text{klx (direct normal)}$$
At $\alpha = 60^\circ$: $E_{kh} = 15.2$ klx against $E_{dn}\sin\alpha = 86.8$ klx, a fill of 17.5 %. The model now gives:

| Sun elevation | Model, lift 1.2 | Model, lift 2.4 | IES clear sky |
|---|---|---|---|
| 6° | 3,300 lux | 6,600 lux | 5,800 lux |
| 30° | 5,800 lux | 11,700 lux | 11,800 lux |
| 60° | 6,500 lux | 13,000 lux | 15,200 lux |

The contrast S-curve, with $d$ the display-encoded luma and $c$ the contrast:
$$s = \tfrac12\,\big(2\min(d,\,1-d)\big)^{c},\qquad d' = \begin{cases} s & d < 0.5\\ 1 - s & d \ge 0.5\end{cases}$$
It has slope $c$ at $d = 0.5$ (mid-tones look as before), keeps $d' = 0$ only at $d = 0$, and $c = 1$ is the identity.

What to look at: noon side (the car's shadow on the road is dark grey with the asphalt grain visible), noon chase (distant
overpass shadows have detail; directly under the bumper stays darkest), dawn and dusk (no wash-out; the exposure absorbs the
brighter sky). **Known limit:** the shadow fill is very blue (sRGB about (3, 8, 15) in the noon side shadow). A grey lift
keeps the deep blue of single Rayleigh scattering; a real sky is paler because of multiple scattering and light bounced off
the ground (`FV-33`).

**Brake-lamp glow.** At night under braking the road went red several metres behind the car, and so did the median wall.

| Knob | Where | Debug | Range | What it does |
|---|---|---|---|---|
| Tail/brake cone | "Car lights" (`carTailOuterDeg`, TOML `[car_lights] tail_outer_deg`) | 15° (was 70°, the asset's cone) | 5-90° | Outer half-angle of the tail and brake spot lights; the inner edge is half of it |
| Brake flux | same (`carBrakeLumens`) | 300 lm | 0-1000 | Unchanged: $I = \Phi/\pi = 95$ cd per lamp, inside SAE J586 (80-300 cd) and ECE R7 S1 (60-185 cd) |
| Brake lens luminance | `lensNitsBrake` (`DebugParams.h`) | 12,000 | — | Unchanged; see the check below |

- **Cause: the cone.** A stop lamp's photometric field is $\pm 10^\circ$ vertical and $\pm 20^\circ$ horizontal (SAE J586, ECE R7);
  the lens optics throw almost nothing at the road. The spot light had a 70° outer cone and a 35° inner one, so the road 1-2 m
  behind got the full on-axis intensity. With the lamp at height $h = 0.59$ m, a road point at distance $d$ gets
  $$E(d) = \frac{I\,\cos\theta_i}{r^2} = \frac{I\,h}{(d^2 + h^2)^{3/2}}$$
  which is 12 lux at 2 m for the two brake lamps, about as much as the street lighting. With a 15° cone the road nearer than
  $h/\tan 15^\circ = 2.2$ m gets nothing, and the peak is about 3 lux at 3.4 m, masked by the street lamps.
- **Not the cause: the lens brightness.** The brake emitter is $0.133 \times 0.083$ m (projected area $A \approx 0.005$-$0.011$ m²),
  and the red tint gives luminance $Y = 12{,}000 \times 0.26 = 3{,}100$ cd/m². So $I = Y A \approx 16$-$34$ cd, under the 60-80 cd
  minimum. Lowering it would make the lamp too weak by regulation.
- **Not changed: the white core and red halo.** At the night exposure the bar is hundreds of times display white, so AgX takes
  it to white (as a camera sensor clips) and the bloom (capped at 16 per pixel, fix 5) spreads about 1-9 % of it. That is the
  look of a camera at that exposure, not a bug.

Sources: IES Lighting Handbook, 10th ed., ch. "Daylighting" (clear-sky availability formulas); CIE S 011/E:2003, *Spatial
distribution of daylight: CIE standard general sky*; Hillaire, "A Scalable and Production Ready Sky and Atmosphere Rendering
Technique", EGSR 2020 (why single scattering underestimates the sky); SAE J586 (stop lamps) and J585 (tail lamps); UNECE
Regulation No. 7 (position, stop and end-outline lamps), photometric tables in Annex 4.

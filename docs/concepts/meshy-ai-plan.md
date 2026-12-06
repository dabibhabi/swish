# Swish Visual Upgrade — Deep Dive Plan

Goal: make the game look like the concept edits in
`meshy-ai-analysis/` (rain-weather, queens-corridor, physics, landmarks)
without losing frame rate, road accuracy, or real-world landmark scale.

## Ground rules

- The concept images are look targets, not specs. Match the *reads* (depth, contrast, material variety, readable landmarks), not every pixel.
- Change one system at a time. Re-shoot the same fixed cameras after every change.
- Release and debug should look the same: promote debug-only effects when they are finished.
- Keep real-world positions and scale for landmarks and roads.

Size key: **S** = small, tuning or one shader · **M** = new material or shader feature · **L** = new geometry or system

---

## Phase 0 — Screenshot harness (do this first) [S–M]

Why: without repeatable shots, every "improvement" is a guess.

Add:
- Startup environment variables next to the existing `SWISH_CAMERA` / `SWISH_SPAWN` / `SWISH_HELI` / `SWISH_TOD` (`src/core/App/AppInit.cpp`):
  `SWISH_RAIN=0|1|2`, `SWISH_WIPER=off|low|high`, `SWISH_WEATHER=<preset>`, `SWISH_SHOT_AT=<seconds>`
- An auto-capture that saves a frame after N seconds and quits (reuse the F12 capture path).
- A shot list file (e.g. `config/shots.toml`), one entry per location below, at a fixed camera, time of day and weather.

Shot list (matches the concepts):
1. Queens LIE, Francis Lewis Blvd, chase, heavy rain
2. Queens LIE, chase, after rain (dry sky, wet road)
3. Golden hour, cockpit, facing the sun
4. Queens–Midtown Tunnel, cockpit
5. LeFrak City, chase, noon
6. LIE–Van Wyck flyover, chase, low sun
7. Flushing Meadows (Unisphere/Pavilion), chase, noon
8. Close exterior of the car in rain (paint beads)

**Done when:** one command regenerates all 8 shots into a dated folder for side-by-side review.

---

## Phase 1 — Lighting and exposure foundation [S–M]

Everything later depends on this. Fixes the "washed out" and "flat" look.

### 1.1 Golden-hour windshield glare (FV-35)
- Problem: a yellow veil covers dash, road and pillar when facing a low sun.
- Split and tune the three contributors separately:
  - `shaders/glass.frag` → glass sun-disc reflection (reduce spread, keep a tight hot spot)
  - `shaders/bloom_extract.frag` → raise threshold so only the sun and lamps bloom
  - `bloom_blur` / `bloom_combine` → smaller radius / lower mix at low sun
  - god-ray pass (if enabled) → lower intensity near the horizon
- **Done when:** shot 3 shows a bright sun with a tight halo AND readable gauges and lane lines.

### 1.2 SSR composite (`shaders/ssr.frag`)
- Today reflections are environment + SSR (too bright where SSR hits).
- Change to: `L = L_env * (1 - hitMask) + L_ssr`.
- **Done when:** wet-road reflections are no brighter than the objects they reflect.

### 1.3 Clear coat on paint only (FV-29)
- Give default clear coat only to body-paint submeshes (`Submesh::is_paint`); 0 for tyres, glass, leather.
- **Done when:** tyres and cabin stop looking glossy in rain.

### 1.4 Car contact shadow
- Add the analytic underbody occluder sketched in `docs/rain/tuning-notes.md` (P2c), using `lights.carBoxCenter`. Darken sky light under the car.
- **Done when:** the car looks planted, not floating, in overcast and rain.

### 1.5 Promote debug-only looks (FV-37)
- Windshield bead lensing/rim, spray v2 mist, glass sun disc, SSR rut water, SSR stride.
- Promote one at a time with a before/after shot.

---

## Phase 2 — Sky and weather [M]

Targets: storm-front, after-the-rain, Queens LIE rain concepts.

### 2.1 Better rain panoramas (no code)
- Heavy rain → Storm Sky catalog entry (`rainEnvironmentHdri`). Light rain → Misty Morning.
- Reject panoramas with a baked-in treeline, ridge or buildings (`quarry_cloudy` shows a fake ridge).
- Check each in the sky, in the windshield and in the wet road, not just above the horizon.

### 2.2 Cloud layer for the procedural sky (`shaders/common/atmosphere.glsl`, `shaders/lighting.frag`)
- Today: cloud cover only blends toward a flat grey overcast; no cloud shapes.
- Add two tiling greyscale cloud masks (large shapes + detail), scrolled by wind, sampled on a sky dome. Use `cloudCover` to threshold them.
- Feed the same coverage into `WeatherController`'s `sunThrough` so a cloud over the sun dims direct light and shadows.
- New assets: 2 tiling cloud-noise textures, 1024², greyscale.

### 2.3 After-rain state (`src/renderer/WeatherController/WeatherController.cpp`)
- Let sky clearing and road drying run on separate timers. The `rainSkyClearWetness` latch exists; add a "clearing" phase where `cloudCover` drops and the sun returns while road wetness is still high.
- **Done when:** shot 2 shows sun breaking through while the road still has reflections.

### 2.4 Rain at night
- Rain uses the daytime Misty panorama at all times. Scale or swap a darker rain panorama by time of day.

### 2.5 Distance haze and horizon
- Rain fog exists (`SP_FOG_*`). Add a far horizon band of low-contrast tree/building silhouettes (cards or low-poly strips) so long straights don't end in a blank grey line.

---

## Phase 3 — Road surface [M]

Targets: Queens LIE rain, LeFrak, flyover concepts (patched, varied pavement).

Files: `shaders/common/pavement.glsl`, `shaders/lighting.frag`, `textures/asphalt_*`, `assets/Asphalt012_1K-JPG`

- **3.1 Puddle mask** (the single biggest realism win in rain): a world-space greyscale texture (or procedural noise) that says where water collects — wheel tracks, low spots near edges, patches. Damp areas keep grain; only masked areas get near-mirror roughness (existing puddle/rut paths).
- **3.2 Repair patches and seams:** darker rectangular patches and crack-seal lines as a tiling decal mask, varied per segment.
- **3.3 Roughness variation:** break up uniform roughness with large-scale noise so reflections are not one even sheen.
- **3.4 Lane-marking wear:** worn edges and dirt in paint; keep retroreflection (`pavement.glsl` already models bead loss).

New assets: 1 puddle/wetness mask, 1 patch/crack decal mask (tiling, 1–2K).

**Done when:** in shot 1, reflections sit in wheel tracks and puddles; the rest of the road is darker but textured.

---

## Phase 4 — Rain on the car and glass [S–M]

- **4.1 Windshield** (`shaders/windshield_rain.frag`, `windshield_wetness.frag`; `src/debug/Tunables.def`): finer, more varied bead sizes; keep refraction inside each bead; minimal fog veil. Wiper clear area stays driven by real blade motion; tune rebuild rate so the sweep reads.
- **4.2 Paint beads** (`carWet` block in `shaders/lighting.frag`): drive `carWet` from rain wetness (`carRainWet`) in gameplay, not only the showcase. Vary cell size (smaller beads), fewer on vertical panels, more on hood/roof.
- **4.3 Spray and lit rain** (`spray_sim.comp`, `spray.frag`, `rain.frag`): softer rear spray, stronger visibility of rain streaks inside headlight and streetlight cones.

**Done when:** shot 8 shows small glinting beads that move with light; shot 1 shows rain lit by the lamps.

---

## Phase 5 — Queens–Midtown Tunnel [M–L]

Target: tunnel-interior concept.
Files: `emit_tunnel` (called from `src/scene/Corridor/CorridorScene.cpp`), bloom shaders, `lighting.frag`

- **5.1 Fixtures:** replace broad glowing cones with modelled linear fixture strips (emissive, small).
- **5.2 Light pools:** overlapping soft pools on ceiling and walls (repeated analytic tube/spot lights or a baked light pattern along the tunnel length).
- **5.3 Tile material:** tile texture with grout normal map, slight per-tile variation, keep blue/yellow bands.
- **5.4 Grime:** dark wet staining band at the wall base; dirty ceiling panels.
- **5.5 Glare:** lower bloom inside the tunnel so fixtures read as lines, not blobs.

New assets: tunnel tile set (albedo/normal/roughness), grime mask, fixture mesh.

**Done when:** shot 4 shows individual fixtures, readable grout, and the road ahead is not washed out.

---

## Phase 6 — Bridges and the LIE–Van Wyck flyover [M–L]

Target: van-wyck-flyover concept.
Files: `src/scene/Corridor/CorridorViaduct.cpp`, `CorridorBridges.cpp`, `textures/concrete_*`, `assets/Concrete012_1K-JPG`

- **6.1 Girders:** model visible girder lines under the deck, pier caps and bearings (only where visible from the road).
- **6.2 Concrete material:** panel seams, slight colour variation per span.
- **6.3 Runoff stains:** vertical streak mask below deck edges and joints (world-space, gravity-aligned).
- **6.4 Shade lighting:** stronger ambient occlusion under the deck with a cooler fill, warm light at the openings.

**Done when:** shot 6 reads as a heavy concrete structure with ribs, not a flat ceiling.

---

## Phase 7 — Buildings (LeFrak City and the Queens skyline) [M–L]

Target: lefrak-city concept.
Files: `src/scene/Corridor/CorridorCity.cpp`, `assets/structures/facade_*`, `assets/Bricks054_1K-JPG`, `assets/Bricks066_1K-JPG`

- **7.1 Window depth without geometry:** interior-mapping or parallax shader for windows (fake rooms/recess).
- **7.2 Variation:** per-building brick tint, window layout, AC-unit/curtain variation.
- **7.3 Near-road hero blocks:** real recessed windows and entrance geometry for buildings closest to the highway.
- **7.4 Grounding:** AO and a dirt band at building bases; tree shadows on facades.
- **7.5 Night:** emissive windows with random on/off pattern.
- Keep building footprints, heights and positions.

**Done when:** shot 5 shows depth in the facades and the towers sit on the ground.

---

## Phase 8 — Landmarks (Unisphere, NYS Pavilion, others) [M–L]

Target: flushing-meadows concept (but keep real scale and position).
Files: `src/scene/Corridor/CorridorLandmarks.cpp` (`unisphere()`, `pavilion()`), `CorridorNetLandmarks.cpp`

- **Option A — improve the procedural meshes:** thinner steel ribs, open lattice, clearer continent plates, weathered concrete on Pavilion towers, proper roof ring.
- **Option B — hero meshes:** generate or model the landmark, reduce to a game budget, add 2–3 LODs, place at mapped coordinates.
- Use B only for landmarks seen up close; A is enough at highway distance.

**Done when:** in shot 7 the Unisphere and towers are recognisable at a glance at their current size.

---

## Phase 9 — Vegetation and roadside dressing [M]

Files: `src/scene/Corridor/CorridorTreeModels.cpp`, `assets/trees`, `CorridorDressing.cpp`

- More species and colour variation, layered canopies, shrubs at fences.
- Distant tree belts as low-cost cards so the horizon has depth.
- Grass verge colour variation and dirt edges along kerbs.

---

## Phase 10 — Performance, LOD and release parity [S–M]

- GPU budget per frame (release is already near the 60 Hz cap; test SSAA 1.5/1.0 with TAA — FV-36).
- LODs for all new geometry; texture sizes 1–2K, shared tiling sets.
- Re-shoot all 8 shots in release and debug; differences must be intentional.

---

## Recommended order

1. Phase 0 — screenshot harness
2. Phase 1 — lighting foundation (glare, SSR, clear coat, contact shadow)
3. Phase 2.1 rain panoramas + Phase 3.1 puddle mask ← biggest visible win in rain
4. Phase 5 — tunnel ← fills the screen, reusable lighting/tile work
5. Phase 6 — flyover / bridges
6. Phase 2.2–2.3 — cloud layer + after-rain state
7. Phase 4 — car and glass rain polish
8. Phase 7 — buildings
9. Phase 8 — landmarks
10. Phase 9 — vegetation, then Phase 10 checks

## Asset shopping list

**Textures**
- 2 tiling cloud masks (greyscale)
- Puddle/wetness mask, patch/crack decal mask
- Tunnel tile set (albedo/normal/roughness) + grime mask
- Concrete runoff-stain mask
- Window interior atlas for facades

**3D**
- Tunnel fixture strip
- Girder / pier cap kit for viaducts
- Optional hero meshes: Unisphere, NYS Pavilion (with LODs)
- Horizon tree/building silhouette strips

**Panoramas**
- Storm (heavy rain), soft overcast (light rain), a darker rain panorama for night

## Limits

The concept images are photographic; a real-time version will be cleaner and less detailed in places, especially clouds. Phase 0 is what tells you whether each change actually moved the game toward the targets.

---

## Appendix — what the Vulkan app can change (2026-11-28)

The panels in `meshy-ai-analysis/` are edits of saved frames. The app that has to grow toward them is the deferred chain already in the binary: G-buffer, [shaders/lighting.frag](../../shaders/lighting.frag), SSR, sun god-rays, bloom, AgX. MoltenVK has no ray tracing. A wet road reflects by IBL + SSR, plus one analytic term for the hero car's own lamps. Nothing below asks for a new renderer.

### Already built — do not rebuild it

| Read in the concept | Already in the app | Why the saved frame still misses |
| --- | --- | --- |
| Blue-to-orange sky, sun disc | Rayleigh + Mie in [shaders/common/atmosphere.glsl](../../shaders/common/atmosphere.glsl) | No cloud shapes, so the sky is a smooth gradient. Scattering is not the gap. |
| Streetlamp pools that fall off | 32 nearest point lights, inverse-square, in [shaders/common/lights.glsl](../../shaders/common/lights.glsl) | The night shot's twin orbs are bloom of a hot source. [shaders/bloom_extract.frag](../../shaders/bloom_extract.frag) already caps a firefly (`bloom_max`) because a 20,000-nit head was about 1000× display white. Falloff is there; the kernel is too wide. |
| Headlight beam with a cutoff | `headlightCutoff` in [src/debug/DebugParams.h](../../src/debug/DebugParams.h), default on | The night capture is blown out above the cutoff, so the beam never reads. |
| Sun shafts through a gap | [shaders/godrays.frag](../../shaders/godrays.frag): 48-tap radial blur toward **one** sun UV, sky pixels only, half resolution | It cannot make a streetlamp cone. It also fires on an empty sky, which is the golden-hour veil. |
| Wet road no brighter than what it reflects | Debug SSR **replaces** the env term ([shaders/ssr.frag](../../shaders/ssr.frag), Rain P2d): \(L = L_{env}(1-m) + L_{ssr}\) | Release still **adds** \(L_{env} + L_{ssr}\). Phase 1.2 is a promote, not a new formula. |
| Car planted on the road | Underbody sky occlusion from `lights.carBoxHalf` in `lighting.frag` (Rain P2c, FV-08) | Phase 1.4 is done. |
| Reflections in the wheel tracks | Rain P3 ruts (debug) | Release wetness is still closer to one sheen. Puddle noise must be sampled in true-frame xz or it jumps on an origin rebase. |
| Drops on the glass, a wiper arc | Stick-slip beads, trails, blade in [shaders/windshield_rain.frag](../../shaders/windshield_rain.frag) | Drops fall in screen space. The concept wants airflow up and outward, and merging streaks. The grey veil is the wet-glass blur in that same shader. |
| Body roll at speed | Quarter-car roll (Phase B2) | The dynamics comparison is a **0 mph** capture. Roll, blur and smoke cannot show until the shot is taken while moving. |
| Background streaking | TAA pass ([src/renderer/Passes/PassList.def](../../src/renderer/Passes/PassList.def)); release runs it when TAA is on (batch 4B) | Same cause: the car is parked in the source frame. |
| Taillight glow on asphalt | Brake-lamp road glow (FV-19) | The long red/blue streaks in the chase edit are that glow, motion-blurred, from lamps that flash. Flashing police lenses are still open (tasks/todo.md R10): a nits toggle, not a new light type. |

### Changes that stay inside the current passes

1. **Golden hour (phase 1.1).** Split three contributors that already exist: the sun disc in [shaders/glass.frag](../../shaders/glass.frag), the bloom threshold, and `godrays.frag`'s weight when the sun is near the horizon. No new pipeline. Done when gauges and lane lines survive a low sun.
2. **Release SSR.** Lift the debug replace out of `SWISH_DEBUG_UI`. This is the "reflections too bright" fix in every rain panel.
3. **Clouds that gate the sun (phases 2.2–2.3).** Two tiling greyscale masks in the sky shader, thresholded by `cloudCover`. Multiply the sun visibility the god-ray pass already reads, so shafts appear only through gaps. A new rain panorama (phase 2.1) fixes the flat HDRI; it cannot open a hole for the sun. The after-rain shot is this gate plus the existing wetness latch, on separate timers.
4. **Pavement variety (phase 3).** One puddle mask and one patch mask in [shaders/common/pavement.glsl](../../shaders/common/pavement.glsl), stable across rebase. D1 already draws joints and patches in debug — extend that, do not add a third road shader. Reflections stay on the ruts; the rest of the lane keeps grain.
5. **Lamp heads (night panel).** A small emissive mesh on the fixture that [src/scene/RoadScene/RoadScene_Furniture.cpp](../../src/scene/RoadScene/RoadScene_Furniture.cpp) already builds (the cobra head is about 2 ft wide). Keep the point light. Raise the bloom threshold at night so the head is a point and the pool is the inverse-square light.
6. **Tunnel (phase 5).** Short emissive strips instead of one continuous bright band, plus a few spots inside the 32-nearest upload. Tile and grout are a material. A tunnel flag raises the bloom threshold so the strips stay lines. A lightmap is unnecessary while the nearest-32 set covers the visible tube.
7. **Flyover (phase 6).** Girder lines in the viaduct mesh, a gravity-aligned stain on the concrete material, and the existing roof volumes (`kMaxRoofVolumes` is 12) so the sky is dimmer under the deck. SSAO is already in the release look (batch 4B) and supplies the contact darkening.
8. **Facades (phase 7).** Window grid and brick shipped (VR-12). Recess is interior mapping or parallax in the facade shader, not new geometry, except a hero block on the near row. Footprints stay mapped.
9. **Landmarks (phase 8).** Denser ribs in [src/scene/Corridor/CorridorLandmarks.cpp](../../src/scene/Corridor/CorridorLandmarks.cpp), or a GLB on the static draw path. No renderer feature. Keep the mapped size; the concept redraws them larger.
10. **Windshield airflow (phase 4.1).** Bias the stick-slip direction by a glass-space wind vector (up, and outward from the centre) and let a neighbour share the trail so streaks merge. The blade pivot is already there. Turn the wet-glass blur down so the dash stays readable.
11. **Lit rain streaks (phase 4.3).** [shaders/rain.frag](../../shaders/rain.frag) is a forward billboard. Multiply streak brightness by a few of the nearest point and spot lights from the same UBO. That is the headlight and streetlamp cone on the drops.

### One new trick worth adding, and one to refuse

Streetlamp and headlight shafts in the storm and night concepts are **not** `godrays.frag`. That pass has a single sun position. The cheap version that fits this pipeline is an analytic cone in the fog term, for the headlights and the nearest lamps:

$$E = \frac{I}{d_m^2}\,\exp(-d_m / \lambda)\,\mathrm{smoothstep}(\cos\theta_{out}, \cos\theta_{in}, \hat{L}\cdot\hat{D})$$

with one or two samples along the view ray. \(I\) is the candela already stored on the light, \(d_m\) is metres, \(\lambda\) is a short mean free path in rain (tens of metres) and a long one when dry so the cone disappears at rain 0.

Refuse a froxel grid until that cone has been shot at rain 0 and rain 1 and the frame is still on the 60 Hz cap. A 3D froxel texture plus clustered lights is a new pass and a new light layout. The concepts do not require it if the cone is soft and the bloom kernel is tight.

### What a frame cannot copy from the JPEG

- A lamp behind the camera, mirrored in the road. SSR only sees the G-buffer. The hero car's own tail lamps can use a planar term from the spot lights. Everything else falls back to IBL.
- Photographic cloud detail. Two octaves of noise will read as storm or as sun breaking through. It will not match the concept pixel for pixel.
- A parked frame edited to 72 mph. Roll, blur, spray and tyre smoke need the car moving. Smoke is a short-lived billboard on the spray system when slip is high (Phase C already has wheelspin). Do not add a second particle sim.
- An AI-redrawn Unisphere at a different apparent size. Keep the mapped scale.

### Order, given this pipeline

The phase order above still holds, with one correction. Phase 1.2 and phase 1.4 are partly done. Promote the debug SSR replace and the rain ruts into the release look, tighten bloom on the lamp heads, then add the cloud mask that gates the god-ray pass. Those three move every comparison. Tunnel fixtures, girders and landmarks come after, because they are lit by the same pass.

```mermaid
graph LR
  gb[G-buffer] --> light[lighting.frag]
  light --> ssr[SSR replace]
  light --> gr[sun god-rays]
  light --> cone[analytic lamp cones]
  ssr --> bloom[bloom threshold]
  gr --> bloom
  cone --> bloom
  bloom --> agx[AgX]
```

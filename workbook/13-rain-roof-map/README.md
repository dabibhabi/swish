# 13. Roof map: rain stops under cover

> **Kind:** 🌧 rain (RN3) · **Effort:** 2-4 days (estimate) · **Needs:** 12 (descriptor allocator; only stage 2 uses it) ·
> **Audit ids:** none
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `lighting.frag` at line 384 and read the roof loop; then find where `wetness` is used at 407-419
> - [ ] **Measure:** rain 1.0 screenshots inside the tube and at the portal (chase and hood), plus open road at noon and midnight
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** one "is this point sheltered from rain?" test, used by the road, the streaks and the windshield
> - [ ] **Done-check:** in the tube at rain 1.0, no streaks, a dry road a few metres in, and the windshield stays clear
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

Drive into the Queens-Midtown Tunnel in the rain today and it keeps raining inside. Streaks fall through the
ceiling, the road stays a wet mirror, rings spread on puddles, and drops keep landing on the windshield.

Think of a bus shelter in slanting rain. The dry patch is not straight under the roof. It is pushed downwind,
and the upwind edge of the floor gets wet. To know whether a spot gets rain, follow the drop backwards, up and
against the wind, and ask whether it passed through the roof. This task teaches that one rule to the streaks,
the road wetness, the ripples and the windshield.

## Why it matters

This is gap 1 in the rain guide, and the tunnel is where it looks worst. Done right it is a strong cue: the
wipers clear the glass and it stays clear until you come out. Later tasks lean on the same test: puddles
(task 14), splashes (task 16) and the windshield work (task 19).

## What exists today

| File | What is there now |
|---|---|
| [SkyVisibility.h:24-37](../../src/utils/light/SkyVisibility.h) | `kMaxRoofVolumes = 12`. `RoofVolume`: an axis-aligned box, a fade distance, `openAxis` (0, 2, 3, 4, or -1 for a closed room), a `floor` |
| [SkyVisibility.h:47-65](../../src/utils/light/SkyVisibility.h) | `roof_sky_visibility`, `sky_visibility`: how much **sky light** reaches a point. Tested in `tests/utils/test_light_SkyVisibility.cpp` |
| [CorridorEnds.cpp:96-121](../../src/scene/Corridor/CorridorEnds.cpp) | `corridor_tunnel_roofs`: the tube in 25 m chunks ([RoadParams.h:153](../../src/scene/RoadScene/RoadParams.h)), the 12 nearest the car. Interior chunks are closed rooms (`-1`), the portal chunk is open at its -Z end (`4`). Fade 20 m, floor 0.002. Each box runs from 1 m under the road to 0.3 m above the ceiling |
| [CorridorDriver.cpp:317-319](../../src/scene/Corridor/CorridorDriver.cpp), [DebugParams.h:434-435](../../src/debug/DebugParams.h) | Copies those roofs into `dp.labRoofs` / `labRoofCount` every frame. I saw no `SWISH_DEBUG_UI` guard round it |
| [SceneParamsUniform.cpp:38-39, 55-63, 79](../../src/debug/SceneParamsUniform.cpp) | Packs the roofs into set-4 rows `roofMin`, `roofMax`, `roofInfo`, `roofCount`. Free lanes: `roofInfo.yzw`, `skyZenithOvercast.w`, `skyZenithClear.w` (all written as zero). Line 79: the binding is `FRAGMENT` only, so a vertex shader cannot read it |
| [lighting.frag:384-403](../../shaders/lighting.frag) | The GLSL copy of the roof loop. It gives `skyVis` and `roofSun`, which dim sky light and the sun. **Nothing here touches wetness** |
| [lighting.frag:326, 407-419, 457-461](../../shaders/lighting.frag) | `wetness` is one global number (`camera.camPos.w`). Puddles, rut water and `wetLocal` scale with it. Ripples run wherever `puddle` is non-zero |
| [rain.vert:53-65, 107](../../shaders/rain.vert) | A drop's fall speed, velocity and world position; `fragAlpha`. No roof test |
| [RainSystem.cpp:62-69](../../src/renderer/RainSystem/RainSystem.cpp), [RainSystem.h:143-144](../../src/renderer/RainSystem/RainSystem.h) | `gustWind` is the wind over the ground (base 4.5 and 1.2 m/s). The shader gets `gustWind - u.carVelocity`: the wind **as seen from the car** |
| [WindshieldRainPass.cpp:93](../../src/renderer/WindshieldRainPass/WindshieldRainPass.cpp), [IRenderPass.h:49-51](../../src/renderer/Passes/IRenderPass.h) | The windshield steps with `u.state.wetness` and `u.state.rainIntensity` from the `FrameState` blackboard, wherever the car is |
| [CorridorBridges.h:11-16](../../src/scene/Corridor/CorridorBridges.h) | Overpass decks exist in **debug builds only**, and nothing makes a `RoofVolume` for them |

The roof data already reaches the lighting shader. Missing: a second question ("does rain reach here?").

## Measure first

Use `scripts/arch/snap.sh`. The tube is stations 0 to the portal on the LIE: start with
`SWISH_SPAWN=lie,150,1,0.5` and move the station until you are inside (see the script header).

1. Rain 1.0 inside the tube (chase and hood cameras) and at the portal, looking in and looking out.
2. Rain 1.0 on open road, noon and midnight. Rain 0 on open road and in the tube. These must not change.
3. From task 01: Lighting and Rain pass times at rain 1.0.
4. Debug build: one shot under an overpass deck at rain 1.0. It will still rain there after stage 1.

Prediction: "Inside the tube there will be no streaks. The road will dry over the first few metres past the
portal, with the dry line pushed about 3 m by the wind. The windshield will stop collecting drops at once."

## Your task

Stage 1, analytic volumes:

1. Write one function that answers "is this point sheltered from rain?" for the existing roof volumes, with
   the wind shift. For a roof at height $h_r$, a drop that reaches $(x, y, z)$ crossed roof height at
   $$(x,z) - \frac{h_r - y}{v_t}\,\mathbf{u}$$
   where $\mathbf{u}$ is the horizontal wind and $v_t$ the fall speed. Once in C++ with tests, once in GLSL.
2. Use it in `lighting.frag` to make wetness local: under cover the road, puddles and ruts dry and the
   ripples stop.
3. Use it in `rain.vert` so sheltered streaks fade out. Decide how the vertex shader gets the roof volumes.
4. Use the C++ version to stop new drops arriving on the windshield under cover.
5. Add tunables: how wet a sheltered road stays, and the width of the soft edge.
6. Stage 2, optional: decide whether you need a top-down height texture for what volumes cannot describe
   (overpass decks now, trucks later), and whether to bake or render it. Write the decision down either way.

## Done when

- [ ] In the tube at rain 1.0: no streaks, a dry road a few metres in, no ripples, the windshield clears and
      stays clear. Screenshots saved next to the "before" set.
- [ ] At the portal the dry line is offset from the roof edge. Triple the base wind: it grows. Then revert.
- [ ] Open road at rain 1.0, noon and midnight: same as before. Rain 0 looks the same as before everywhere.
- [ ] `make test` passes with new cases in `tests/utils/test_light_SkyVisibility.cpp`: covered deep inside,
      open outside, and the wind shift at an open end in both directions.
- [ ] Lighting pass GPU time within noise (a second loop over at most 12 boxes). No new validation messages.
- [ ] `release_spv.sha256` fails for `lighting.frag.spv` and `rain.vert.spv` only. Intended: say so in the changelog.
      Do not regenerate goldens for any other reason ([tests/golden/README.md](../../tests/golden/README.md)).
- [ ] A line in "My notes" on the overpass shot: still raining, and what you decided for stage 2.

## Think about it first

1. `skyVis` fades over 20 m and bottoms out at 0.002. Why is that the wrong curve for rain, even though it
   comes from the same box?
2. The rain shader's wind has the car's velocity subtracted. At 30 m/s, where would the dry patch go if you
   used that wind? Which wind does a drop falling onto the road feel?
3. The road is wet from rain over the last minutes; a streak exists right now. Should both use the same wind?
4. The interior chunks are 25 m boxes side by side. A shifted test point leaves one box and lands in the
   next. What must your function do so there is no wet stripe at every chunk boundary?

> [!question] Interview nugget: Jane Street, Google
> "Two boxes share a face. Why does taking the max of their covers leave no seam, and what breaks with min?" Writing the boundary test yourself is what makes this a one-line answer.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - `roof_sky_visibility` in `SkyVisibility.h`, and its tests.
> - `lighting.frag` 384-403 (the loop to copy the shape of), 407-419 and 457-461 (where wetness is used).
> - `SceneParamsUniform::update` lines 38-39 and 55-63, and the matching rows at `lighting.frag` 65-87.
> - `RainSystem::beginFrame` 62-69 (the two winds); `gunn_kinzer_speed` at `RainPhysics.h:28`; `rain.vert` 53, 65, 107.
> - `FrameState` in `IRenderPass.h`, and `WindshieldRainPass::update` line 93.
> - The forward block from task 06, which its page calls "a place to grow (ambient, later roofs)".
> - Rain guide chapter 3, "A roof for the rain": the proposition, the listing, the decision box.

> [!hint]- Hint 2: the approach
>
> Ask a different question of the same boxes. For rain only the footprint matters: shift the point upwind by
> (roof height minus point height) times wind over fall speed, then ask whether the shifted point is under any
> box. Take the maximum over the boxes, so neighbours form one roof. Soft edge of a metre, only at an open end.
>
> Two winds. Streaks exist now: gusting ground wind, each drop's own fall speed. Road wetness builds up over
> minutes: mean wind, one typical fall speed (a 2 mm drop, 6.5 m/s). Neither uses the car-relative wind.
>
> Three consumers, cheapest first. The lighting shader has the boxes: add the function, two free lanes for the
> drift, and a local wetness in the puddle, rut and film lines. The windshield is CPU only: compute "sky open
> above the car" once per frame, publish it on the blackboard, scale the intensity the windshield receives. The
> streaks need the boxes in a vertex shader: put them where every forward pass can read them.

> [!hint]- Hint 3: a snippet for the hard part
>
> The CPU function, built on what exists. A volume with a 1 m fade and a floor of 0 turns `roof_sky_visibility`
> into the edge you want: 1 outside, 0 once you are a metre in, 0 everywhere in a closed room.
>
> ```cpp
> // SkyVisibility.h (not compiled)
> // How much of the rain a roof stops at `p`: 1 = fully sheltered, 0 = open sky.
> // drift = horizontal wind / fall speed, world (x, z), dimensionless. GLSL copy: shaders/common/roof.glsl.
> [[nodiscard]] inline float roof_cover(std::span<const RoofVolume> volumes, const glm::vec3& p, const glm::vec2& drift,
>                                       float edgeWu) {
>     float cover = 0.0f;
>     for (const RoofVolume& v : volumes) {
>         if (p.y > v.max.y) continue;                 // above this roof
>         const float     rise = v.max.y - p.y;        // h_r - y
>         const glm::vec3 q(p.x - drift.x * rise, 0.5f * (v.min.y + v.max.y), p.z - drift.y * rise);
>         RoofVolume      edge = v;                    // same box, a rain-sized edge
>         edge.fadeWu          = edgeWu;
>         edge.floor           = 0.0f;
>         cover = std::max(cover, 1.0f - roof_sky_visibility(edge, q));  // max: neighbours make one roof
>     }
>     return cover;  // q.y is mid-box, so only the footprint is tested
> }
> ```

> [!question] Interview nugget: Hudson River Trading, Tower Research
> "This loop runs for every pixel and every drop over 12 boxes. Estimate the cost. When does one texture lookup win?" Only your own pass timings from task 01 turn that into a number.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> **1. CPU.** `roof_cover` from Hint 3. Tests with a box `min (0, 0, 0)`, `max (10 m, 5 m, 50 m)`, open at -Z
> (`openAxis = 4`), edge 1 m: `(5 m, 0, 25 m)` gives 1; `(5 m, 0, -5 m)` and `(5 m, 6 m, 25 m)` give 0. At
> `(5 m, 0, 0.5 m)` a drift of `(0, +0.5)` moves the test point to z = -2 m, so 0 (wind into the mouth wets the
> first 2.5 m); a drift of `(0, -0.5)` gives z = 3 m, so 1. Two closed boxes side by side give 1 on both sides
> of the shared face, with any drift.
>
> **2. Shared constants.** Move the base wind from `RainSystem.h` to `RainPhysics.h` as `kRainBaseWindX`,
> `kRainBaseWindZ` (WU/s over the ground), and add `kShelterDropDiaMm = 2.0f` (`gunn_kinzer_speed(2)` is 6.5 m/s).
>
> **3. Shared GLSL**, new file `shaders/common/roof.glsl`. The includer says where the rows live.
>
> ```glsl
> // roof.glsl -- GLSL copy of util::light::roof_cover. Define first: ROOF_COUNT, ROOF_MIN(i), ROOF_MAX(i), ROOF_EDGE_WU.
> #ifndef SWISH_ROOF_GLSL
> #define SWISH_ROOF_GLSL
> float roofCover(vec3 P, vec2 drift) {  // 1 = sheltered, 0 = open sky; drift = wind / fall speed, world xz
>     float cover = 0.0;
>     for (int i = 0; i < ROOF_COUNT; ++i) {
>         vec3 lo = ROOF_MIN(i).xyz, hi = ROOF_MAX(i).xyz;
>         if (P.y > hi.y) continue;
>         vec2 q = P.xz - drift * (hi.y - P.y);                 // where the drop crossed roof height
>         if (q.x < lo.x || q.x > hi.x || q.y < lo.z || q.y > hi.z) continue;
>         float open = ROOF_MAX(i).w;                           // same codes as lighting.frag:392-398
>         float dx = min(q.x - lo.x, hi.x - q.x), dz = min(q.y - lo.z, hi.z - q.y);
>         float depthIn = open < -0.5 ? 1.0e9 : open < 1.0 ? dx : open > 3.5 ? q.y - lo.z : open > 2.5 ? min(dx, dz) : dz;
>         cover = max(cover, smoothstep(0.0, ROOF_EDGE_WU, depthIn));
>     }
>     return cover;
> }
> #endif
> ```
>
> **4. Road wetness**, `lighting.frag`. After the UBO block (line 87):
>
> ```glsl
> #define ROOF_COUNT       int(sp.roofCount.x)
> #define ROOF_MIN(i)      sp.roofMin[i]
> #define ROOF_MAX(i)      sp.roofMax[i]
> #define ROOF_EDGE_WU     sp.roofInfo[0].z                                   // soft edge (WU)
> #define SP_SHELTER_DAMP  sp.roofInfo[0].y                                   // wetness left under cover
> #define SP_RAIN_DRIFT    vec2(sp.skyZenithOvercast.w, sp.skyZenithClear.w)  // mean wind / fall speed
> #include "roof.glsl"
> ```
>
> In `main`, lines 407-419 use a local value in place of `wetness`:
>
> ```glsl
>     float skyOpen = 1.0 - roofCover(fragWorldPos, SP_RAIN_DRIFT);
>     float wetHere = wetness * mix(SP_SHELTER_DAMP, 1.0, skyOpen);   // tyres drag a little water in
>     float puddle  = puddleAmount(fragWorldPos.xz, SP_PUDDLE_COVERAGE, road) * smoothstep(0.05, 0.5, wetHere);
>     float rutWater = rut * SP_RUT_WATER * smoothstep(0.1, 0.6, wetHere) * wettable;
>     puddle         = max(puddle, rutWater);
>     float wetLocal = max(wetHere * wettable, puddle);
> ```
>
> Add `&& skyOpen > 0.05` to the ripple test on line 458: rings need falling drops. Leave the uses of `wetness`
> on lines 362 and 686 alone; they describe the weather, not this spot. Pack in `SceneParamsUniform::update`:
>
> ```cpp
> const float     fall  = gunn_kinzer_speed(kShelterDropDiaMm) * util::units::kWuPerMetre;  // WU/s
> const glm::vec2 drift = glm::vec2(kRainBaseWindX, kRainBaseWindZ) / fall;                 // dimensionless
> ubo.skyZenithOvercast = glm::vec4(p.skyZenithOvercast, drift.x);
> ubo.skyZenithClear    = glm::vec4(p.skyZenithClear, drift.y);
> // in the roof loop:
> ubo.roofInfo[i] = glm::vec4(v.floor, p.shelterDamp, util::units::m(p.shelterEdgeM), 0.0f);
> ```
>
> Reading row 0 for two global values is a shortcut that saves a UBO row; with no roof `skyOpen` is 1 and they
> are unused. `lighting.frag` reads the zenith rows as `.rgb` only (lines 91-92), so `.w` is free.
>
> **5. Streaks.** The roofs go into the forward block of task 06, so splashes (task 16) and spray get them too.
> In `SceneTypes.h` append `Vec4 roofMin[kMaxRoofVolumes]` (w = soft edge, WU) and `roofMax` (w = open sides) to
> `ForwardLightsUBO`, use `count.y` for the number of roofs, and update the `static_assert`. Add
> `set_roofs(std::span<const util::light::RoofVolume>, float edgeWu)` to `CameraUniforms` in the style of
> `set_world_spot_lights` (`CameraUniforms.h:41`) and call it next to `m_sceneParams.update(...)` at
> [Renderer_Frame.cpp:156](../../src/renderer/Renderer/Renderer_Frame.cpp). Mirror the arrays in
> `forward_lights.glsl`. Then in `rain.vert` (a fourth UBO row after task 07's third):
>
> ```glsl
>     vec4 shelter;      // new RainUBO row: xy = ground wind xz (WU/s, NOT car-relative)
> #define ROOF_COUNT   int(fwd.count.y)
> #define ROOF_MIN(i)  fwd.roofMin[i]
> #define ROOF_MAX(i)  fwd.roofMax[i]
> #define ROOF_EDGE_WU fwd.roofMin[0].w
> #include "roof.glsl"
> ...
>     fragAlpha *= 1.0 - roofCover(worldPos, rain.shelter.xy / dropSpeed);   // each drop has its own fall speed
> ```
>
> In `RainSystem::beginFrame` keep `gustWind` in a member and write it into `ubo.shelter` in both layer fills.
>
> **6. Windshield.** `FrameState` gets `float rainShelter = 1.0f;  // sky open above the car`. In
> `RainSystem::beginFrame`:
>
> ```cpp
> const float     fall  = gunn_kinzer_speed(kShelterDropDiaMm) * util::units::kWuPerMetre;
> const glm::vec2 drift = glm::vec2(gustWind.x, gustWind.z) / fall;
> const std::span roofs(u.tune.labRoofs.data(), static_cast<size_t>(u.tune.labRoofCount));
> u.state.rainShelter = 1.0f - util::light::roof_cover(roofs, u.carPosition + Vec3(0.0f, util::units::m(1.2f), 0.0f),
>                                                      drift, util::units::m(u.tune.shelterEdgeM));
> ```
>
> and `WindshieldRainPass::update` passes `u.state.rainIntensity * u.state.rainShelter` as the intensity. `u.tune`
> is the renderer's own `DebugParams` in both builds (`Renderer::tune()`); the comment at `IRenderPass.h:95` is stale.
>
> **7. Tunables**, `"wet"` group:
>
> ```cpp
> TUNE_F(shelterDamp, "wet", "shelter_damp", 0.1f, 0.0f, 1.0f, "Wetness left under a roof", "%.2f", 2, NOPUSH, NOREL)
> TUNE_F(shelterEdgeM, "wet", "shelter_edge_m", 1.0f, 0.1f, 5.0f, "Roof rain edge (m)", "%.1f", 1, NOPUSH, NOREL)
> ```
>
> **Stage 2, as a plan.** One `R16F` texture, 512 x 512 over about 128 m, holding top-surface height in WU,
> centred on the car and snapped to whole texels. Fill it on the CPU as chunks stream in, from
> `corridor_tunnel_roofs` and the deck footprints behind `corridor_bridges` (I read only that header), with a
> sampler from task 12's allocator. `roofCover` becomes the guide's two-lookup `skyOpen`; no call site changes.
>
> Unsure: whether `debug/` may include `renderer/RainSystem/RainPhysics.h` under the layering rules (it is std-only).

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| A CPU fade from the camera position only | Twenty lines. No shader change | All rain switches off at once; from inside you see no rain beyond the portal; the road stays wet | A one-evening stop-gap |
| Analytic volumes in the shaders (Solution, stage 1) | The data, the UBO rows and a tested CPU function exist. No new texture or pass. Exact soft edge and wind shift | 12 axis-aligned boxes: fine for a tube, poor for skewed decks, useless for trucks. A loop per pixel and per drop | Now. The tunnel is the worst case and the boxes fit it |
| A height texture baked from the corridor (stage 2) | Near zero per frame; any footprint; one lookup instead of a loop | A second description of geometry that can drift; scrolling as the treadmill moves; a sampler in two shaders | When decks ship in release, before traffic |
| A height texture rendered top-down when the car moves a texel | Covers everything drawn, trucks included; cannot drift from the real geometry | A depth pass over nearby geometry; one more pass to keep working on MoltenVK | When traffic arrives (task 29): a truck is a moving roof |

The decision is where the roof data comes from. The Solution takes row two and plans row three, as the guide
recommends. It blocks shelter under decks; it unblocks tasks 14, 16 and 19, which call `roofCover` either way.

## Pattern in play

**One question, one function, several callers**, with the data source hidden behind it. `roofCover` is a
small **strategy** seam: boxes now, a texture later, same signature. Swish does this for the sky (HDRI or
procedural behind `skyScale`) and for passes (`IRenderPass`). The task also repeats the **CPU twin with a
test** from task 07, as `SkyVisibility.h` already pairs with `lighting.frag`, and **one clock per phenomenon**
from task 05: mean wind for the road, gust wind for the streaks. See
[DESIGN_PATTERNS.md](../../docs/DESIGN_PATTERNS.md), sections 3 and 5.

## Pitfalls

- Using `skyVis` for rain. Its 20 m fade leaves the first 20 m of the tunnel half wet, with streaks.
- Using the car-relative wind. At speed the dry patch slides tens of metres and follows the throttle.
- `min` instead of `max` over the boxes. You get a wet stripe every 25 m.
- Scaling the global wetness when the car is under cover. The whole world dries the moment you enter.
- The SSR pass has its own wet mask (`FrameState::wetness`, the puddle mask). If the dry tunnel floor still
  mirrors, `ssr.frag` needs the same gate. Tyre grip and spray also still think the tunnel is wet: note it.
- Drift is dimensionless. A wind in WU/s over a speed in m/s gives a 1000-fold shift.

## Resources

- **Fundamentals (read before any summary):** [guide: mapping data to shaders](https://docs.vulkan.org/guide/latest/mapping_data_to_shaders.html), [GLSL specification 4.60](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.4.60.pdf), [Giesen, A trip through the graphics pipeline](https://fgiesen.wordpress.com/2011/07/09/a-trip-through-the-graphics-pipeline-2011-index/), [std::span](https://en.cppreference.com/w/cpp/container/span)
- Rain guide, chapter 3, "A roof for the rain" (the shelter proposition and its proof, the roof-test listing,
  the render-or-bake decision box): [swish-rain-guide.pdf](../../docs/rain/guide/swish-rain-guide.pdf), source
  [tex/s3.tex](../../docs/rain/guide/tex/s3.tex). Decision table: [guide README](../../docs/rain/guide/README.md), sections 5, 6.
- Sébastien Lagarde, "Water drop 2a: dynamic rain and its effects" (2b follows it):
  <https://seblagarde.wordpress.com/2012/12/27/water-drop-2a-dynamic-rain-and-its-effects/>
- Project: [lighting-lab.md](../../docs/lighting-lab.md) (roof volumes), [endless-road.md](../../docs/endless-road.md)
  (the tunnel and overpasses), [RECIPES.md](../../docs/RECIPES.md) (a render pass, for the rendered option).
- Sources and what was checked: [research-notes.md](../../docs/rain/research-notes.md).

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)

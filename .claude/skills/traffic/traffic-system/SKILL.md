---
name: traffic-system
description: Build, extend, or debug AI traffic — multiple simultaneous vehicles on the endless LIE corridor. Covers spawning/despawning against the chunk treadmill, the render-frame vs true-frame coordinate trap, lane math, per-car draw-call submission through the single dynamic-geometry slot, culling bounds, material-slot and point-light budgets, and IDM/MOBIL behaviour models. Use whenever the task mentions traffic, NPC/AI cars, multiple cars, other vehicles, convoys, lane changes, following distance, or spawning vehicles.
---

# Traffic — multiple vehicles on the endless road

Swish today renders **exactly one vehicle**: the player's Porsche, an `App`-owned `CarEntity`
occupying the renderer's single `m_dynamicGeometry` slot. Everything below is what you must know
to put N more cars on the road without breaking the treadmill, the culler, or the frame budget.

## 1. Read these first

| File | Why |
|---|---|
| [`src/core/App/App.cpp`](src/core/App/App.cpp) (`update_car`) + [`AppInit.cpp`](src/core/App/AppInit.cpp) (`load_car`) | The only place a vehicle is loaded, updated, and submitted (App.cpp was split 2026-09-29; use symbols, not line numbers). Traffic hooks in here. |
| [`src/scene/Treadmill/Treadmill.h`](src/scene/Treadmill/Treadmill.h) / `.cpp` and [`src/scene/Corridor/CorridorDriver.h`](src/scene/Corridor/CorridorDriver.h) | Origin rebase + chunk window. `CorridorDriver` is the active road path, `Treadmill` is vestigial. **The single biggest source of traffic bugs.** |
| [`src/scene/RoadGeometry/RoadGeometry.h`](src/scene/RoadGeometry/RoadGeometry.h) | Lane/bound constants and `road_surface_y(x)`. |
| [`src/renderer/SceneGeometry/SceneGeometry.h`](src/renderer/SceneGeometry/SceneGeometry.h) | `upload` / `update_draw_calls` / `record_draws` / `record_depth` + `CullParams`. |
| [`src/scene/SceneTypes.h`](src/scene/SceneTypes.h) | `DrawCall`, `Submesh`, `WheelFrame`, `MaterialId`, `MAX_POINT_LIGHTS`. |
| [`docs/endless-road.md`](docs/endless-road.md) | The corridor as built: chunks, service roads, ribbons, interchanges. |

## 2. The submission model — one mesh, many matrices

`SceneGeometry` holds **one VBO/IBO plus a `std::vector<DrawCall>`**. Each `DrawCall` carries its
own `model` matrix and an `(indexOffset, indexCount)` range into that shared index buffer.
`Renderer::update_dynamic_draw_calls(draws)` *replaces the whole vector* — it does not re-upload
geometry.

**Path A — traffic reuses the player's GLB (strongly preferred to start).**
Zero renderer changes. In `App::run`, build one combined vector per frame:

```cpp
std::vector<DrawCall> dyn = m_car->get_draw_calls();          // player
for (const auto& t : m_traffic)                                // NPCs
    for (DrawCall dc : t.entity->get_draw_calls())             // same index ranges,
        dyn.push_back(dc);                                     // different dc.model
m_renderer->update_dynamic_draw_calls(dyn);
```

Every NPC re-uses the player's uploaded vertex/index buffers because the index ranges are
identical — only the matrices differ. Vary paint per car via `dc.color` (per-draw push constant),
not via new materials.

**Path B — a second, different vehicle model.** Requires a new `SceneGeometry` member on
`Renderer` plus an `upload_*` / `update_*` pair, and a matching `record_draws` call in
`recordGBufferPass` **and** a `record_depth` call in the per-cascade loop of `recordShadowPass`.
Miss the second one and traffic renders but casts no shadow. Also see the material-slot limit (§6).

**Path C — true GPU instancing** (`vkCmdDrawIndexed` with `instanceCount > 1` + a per-instance
matrix buffer) needs `basic.vert` and the vertex input layout changed. Only reach for this past
~30–50 simultaneous cars; measure before you do.

## 3. THE trap: render frame vs true frame

The treadmill keeps the car's rendered Z small for float32 precision by shifting the whole world
back toward 0 in whole chunk lengths:

$$ z_{\text{render}} = z_{\text{true}} + \text{origin\_shift} $$

A rebase fires when `|renderZ| > kRebaseThreshold` (1 200 000 WU ≈ 1.2 km) and moves the origin by
a whole multiple of `kChunkLen` (300 000 WU = 300 m), so the periodic tile looks identical and the
jump is invisible — *for anything that gets shifted*. `Treadmill::update` already shifts the intro
lamp point-lights for exactly this reason (`m_sceneLights`).

**Traffic must be handled the same way.** Two valid designs — pick one and be explicit about it:

- **Store true Z, convert at draw time.** `renderZ = trueZ + m_treadmill.origin_shift()`. Cleanest;
  the AI never sees a discontinuity. `origin_shift()` is a `double` — do the add in double, store
  the result in the float model matrix.
- **Store render Z, subtract the rebase delta** every time the treadmill rebases. Requires the
  treadmill to publish the delta (it currently does not expose one — you'd add it).

Symptom of getting this wrong: traffic teleports ~300 m up or down the road roughly every 1.2 km of
driving, or NPCs slowly drift out of their lanes relative to the road tiles.

## 4. Lane geometry (WU; `util::units::kWuPerMetre` = 1000, 1 m = 1000 WU)

From `RoadGeometry` (values in `scene/RoadScene/RoadParams.h`) — `kFt = util::units::kWuPerFt` = 304.8 WU:

| Constant | Value | Meaning |
|---|---|---|
| `kBarrierRight` | ≈ 1728 WU | median barrier edge; EB roadway starts here |
| `kLaneWidth` | ≈ 3962 WU (13 ft) | one lane |
| `kLaneCount` | 4 | lanes per direction |
| `kEbRoadRight` | ≈ 20626 WU | outer edge of the EB roadway |
| `kEbInnerBound` / `kEbOuterBound` | `kBarrierRight + 100` / `kEbRoadRight − 100` | drivable clamp fed to `CarEntity::set_road_bounds` |
| `kEbServiceInner` / `kEbServiceOuter` | ≈ 35866 / 48667 WU | frontage-road corridor |
| `kChunkLen` | 300 000 WU (300 m) | canonical tile length |
| `kChunksAhead` / `kChunksBehind` | 8 / 2 | active window ≈ 2.4 km ahead, 600 m behind |
| `kCameraFar` | 2 400 000 WU | far plane — matches the chunk window |

Lane centre for EB lane `i ∈ [0,4)`:

$$ x_i = \texttt{kBarrierRight} + (i + 0.5)\cdot\texttt{kLaneWidth} $$

Westbound is the mirror (negative X, `kWbInnerBound` / `kWbOuterBound`) and travels the opposite
way — oncoming traffic must have its heading flipped (`rotation.y = −90` vs the player's `+90`).

**Always set Y from `RoadGeometry::road_surface_y(x)`**, never a constant. The road is crowned
(`kCrownSlope = 0.02`); a flat Y sinks the outer-lane wheels into the asphalt. `App::run` does this
for the player every frame *after* `update()` — do the same for traffic, in the same place.

## 5. Spawn / despawn against the chunk window

Tie the traffic population to the same window the treadmill uses, in true-frame coordinates:

- **Spawn** just beyond the far edge of the visible window (≈ `kChunksAhead · kChunkLen` ahead, and
  behind the player for overtaking traffic), never inside the frustum — a car popping into existence
  at 400 m is the classic tell.
- **Despawn** past `kChunksBehind · kChunkLen` behind. Recycle entries in a fixed-size pool rather
  than allocating; the per-frame draw-call vector should not reallocate either (`reserve` once).
- Keep the population **and** its spacing bounded so a slow player doesn't accumulate a queue.

## 6. Budgets you will hit, in the order you'll hit them

**Draw calls.** `record_draws` binds a descriptor set, pushes 96 bytes, and issues one
`vkCmdDrawIndexed` **per draw call**, with no material sorting and `instanceCount = 1`. Cost per
frame is roughly:

$$ N_{\text{draws}} = N_{\text{cars}}\times N_{\text{submeshes}} \times (1 + \texttt{NUM\_CASCADES}) $$

The `+ NUM_CASCADES` (3) is the shadow pass: `m_dynamicGeometry.record_depth` sits **inside** the
per-cascade loop in `recordShadowPass`, so every car is re-submitted once per cascade. A car GLB
with tens of submeshes therefore costs ~4× its submesh count per frame. Merge distant traffic to a
single low-detail submesh, or skip their shadow submission entirely, before adding cars.

**Culling.** `DrawCall::boundsRadius` defaults to **−1.0 = "unbounded, never cull"**, and the
player's car deliberately keeps that default. If you leave traffic at −1, *every* NPC draw is
submitted every frame regardless of distance or frustum. **Give traffic real
`boundsCenter`/`boundsRadius`** (object-space, conservative — the culler transforms the centre by
`model` and adds `originOffset`, and applies no scale to the radius, so with the car's ×1000 entity
scale the radius must be expressed in the same WU the transformed centre lands in). Note the debug
readout (`cullMainSubmitted` / `cullMainTotal`) **excludes** negative-radius draws entirely — an
uncounted car is an unculled car.

**Material slots.** Car materials occupy `MAT_CAR_0 … MAT_CAR_19` (20 slots), assigned by
`ModelManager::load_car` as `MAT_CAR_0 + prim.material`. A second distinct GLB will collide with the
Porsche's slots unless you partition the range or extend `MaterialId`/`MAT_COUNT` and call
`Renderer::rebuild_material_descriptors()` after loading. Reskinning via `DrawCall::color` avoids
this entirely.

**Point lights.** `MAX_POINT_LIGHTS = 32`, and `CameraUniforms` keeps only the 32 lights nearest the
camera each frame. Tail-lights/headlights on traffic compete directly with the intro lamp posts —
budget them, or nearby street lighting will visibly drop out as traffic approaches.

## 7. Passes that are player-only — do not feed traffic into them

- `update_windshield_draw_calls` — the refractive windshield-drop pass renders the **player's**
  windshield from a wetness map stepped for the player's POV. Adding NPC windshields makes every
  car wear the player's rain trails.
- `set_car_position` / `set_car_velocity` — these drive the GPU road-spray spawn origin and the rain
  streak lean. They are single-vehicle inputs. Traffic spray would need the spray system extended,
  not these setters called N times.
- Glass (`update_glass_draw_calls`) *does* work for traffic sharing the same VBO/IBO — it's a plain
  forward blend pass — but it is unsorted alpha, so heavy traffic glass will show ordering artifacts.

## 8. Behaviour model

Follow the project's existing physics convention: **pure, GPU-free, SI-unit headers that ctest can
exercise** — the pattern set by the [`CarPhysics.h`](src/scene/Entity/CarPhysics.h) umbrella (topic headers
`Longitudinal.h`, `Bicycle.h`, ...) and [`WheelKinematics.h`](src/scene/Entity/WheelKinematics.h). Put traffic behaviour
in something like `src/scene/Entity/TrafficModel.h`, add its test to `tests/CMakeLists.txt`, and unit-test it. Use
`util::units` for conversions; do not re-type `1000` or `0.3048`.

**Longitudinal — IDM (Intelligent Driver Model)** gives collision-free, human-looking car following:

$$ \dot v = a\left[1 - \left(\frac{v}{v_0}\right)^{4} - \left(\frac{s^*(v,\Delta v)}{s}\right)^{2}\right],
\qquad s^*(v,\Delta v) = s_0 + vT + \frac{v\,\Delta v}{2\sqrt{ab}} $$

with gap $s$, approach rate $\Delta v = v - v_{\text{lead}}$, desired headway $T \approx 1.5$ s,
jam distance $s_0 \approx 2$ m, comfortable $a \approx 1.5$, $b \approx 2.0$ m/s².
Work in **SI**, convert at the WU boundary exactly as `CarEntity::update` does.

**Lateral — MOBIL** for lane changes (change if the incentive to the changer exceeds the politeness-
weighted disadvantage to the new follower, subject to a safe-braking limit). Steering into the new
lane should be a smooth lateral target, not a teleport.

Reuse `longitudinal_accel` from `Longitudinal.h` only if you want NPCs to obey the same power/drag
envelope; the IDM acceleration is usually clamped well inside it, so it is often simpler to
integrate IDM directly and skip the force model for NPCs. Say which you chose and why.

**Do not** give NPCs the full dynamic bicycle model by default — it costs a per-car integration with
a 1/vₓ singularity below 5 m/s for no visible gain at traffic speeds. A kinematic yaw
(`r = (v/L)·tan δ`) is right for NPCs; see the `car-physics` skill for the trade-off.

## 9. Verification (definition of done)

Building clean is **not** done for anything visible — see [`tasks/lessons.md`](tasks/lessons.md).

1. `make test` stays green (56/56) and any new traffic math ships with its own cases.
2. `make debug`, drive, and **look**: screenshot the window only
   (`screencapture -R <window bounds>`, never the full display).
3. Drive **past a rebase** — at least ~2 km of road — and confirm traffic does not jump, drift, or
   pop. This is the test that catches §3, and it cannot be done from a static frame.
4. Check the debug cull readout: traffic should appear in `cullMainTotal` and be culled at distance.
5. Watch the frame time before/after with the same population you intend to ship.
6. Any live-tuning UI (density, speed spread, headway) must be `#ifdef SWISH_DEBUG_UI` gated so the
   release build is unchanged.
7. Append a dated `CHANGELOG.md` entry with a file-change table (project convention).

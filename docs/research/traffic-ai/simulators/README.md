---
status: research (nothing here is built)
written: 2026-11-26
---

# Traffic AI: simulators, libraries and datasets survey

> **In plain words: what this page is.** Other people have already built traffic simulators and recorded real
> drivers. This page asks three things: can Swish reuse their code (mostly no: rewrite the two small rules), can
> it use their recordings to set the driver numbers (yes, with licence limits), and what will it cost per frame
> (about a millisecond for a thousand cars, an estimate). Section 1 is the summary; section 4 is the recommended
> path. The build order is in [roadmap/](../roadmap/README.md).

> **AI-generated research draft (largely written by Claude, reviewed by nobody yet).** Every link in the
> sources table was opened or returned by a search on 2026-11-26. Numbers marked *estimate* are mine, not
> from a source. Check licences yourself before you copy code or data. Companion to the design idea in
> [npc-traffic-ai/README.md](../../../nice-to-have/npc-traffic-ai/README.md).

## 1. In plain words

Nobody has to invent highway traffic AI for Swish. The maths the plan already picked (IDM for speed, MOBIL
for lane changes) is the same maths used by highway-env, MetaDrive, Waymax, nuPlan and SUMO. CARLA's Traffic
Manager shows how to wrap that maths in an engine: a staged per-frame pipeline, full physics only near the
player ("hybrid physics radius", default 50 m) and teleported kinematic cars farther away, and per-car knobs
like "drive X % faster than the limit" and "keep Y m to the leader". Those knobs map one-to-one onto Swish's
planned personas.

Nothing on this list should be linked into Swish. The engines (CARLA, BeamNG, MetaDrive) are whole
simulators; SUMO's libsumo is C++ but is EPL-2.0 and runs its own world model; the clean reference code
(highway-env) is Python. The cheap path is to **re-implement IDM + MOBIL in about 300-500 lines of C++**,
copy the structure from CARLA TM and the constants from highway-env, and calibrate personas against highD
(German autobahn, free for non-commercial use) and NGSIM (US freeways, CC BY-SA 3.0). SUMO is useful
offline as a validation oracle: import the same OSM extract with `netconvert` and compare flows.

Cost is not the risk. SUMO's update cost is a few microseconds per car, so a few hundred cars cost well
under 1 ms of CPU. In CARLA the frame rate collapses because of server round-trips, physics and drawing,
not the driver model. For Swish the expensive parts will be drawing (instancing through the single
dynamic-geometry slot) and shadows, not IDM.

## 2. Per-tool notes

### 2.1 CARLA Traffic Manager (C++, MIT code / CC-BY assets)

**What it is.** Open-source Unreal driving simulator (UE4.26 branch and a UE5 branch). Code is MIT,
CARLA-specific assets are CC-BY. The Traffic Manager (TM) is plain C++ inside `LibCarla`.

**Architecture** (from the TM docs and the
[`LibCarla/source/carla/trafficmanager`](https://github.com/carla-simulator/carla/tree/master/LibCarla/source/carla/trafficmanager)
folder):

| Stage | File | Job | Swish analogue |
|---|---|---|---|
| ALSM (Agent Lifecycle and State Management) | `ALSM.cpp` | only stage that talks to the server; registers, removes and snapshots vehicles | spawner / pool on the bubble edge |
| In-memory map | `InMemoryMap.cpp`, `SimpleWaypoint.cpp` | dense waypoint graph built from the OpenDRIVE map | lane graph from `CorridorNetwork` (`NetPos`, `s`) |
| Localization | `LocalizationStage.cpp` | builds each car's short future path (buffer of waypoints) | per-car `(piece, s, lane)` plus look-ahead to next piece |
| Collision | `CollisionStage.cpp` | extends bounding boxes along the paths, flags real overlap risk | IDM leader search per lane + junction/merge check |
| Traffic light | `TrafficLightStage.cpp` | hazards at red/yellow and stop signs; FIFO at unsignalled junctions | not needed on the LIE mainline; ramps/meters later |
| Motion planner | `MotionPlanStage.cpp`, `PIDController.h` | turns target speed/path into throttle, brake, steer via PID | IDM acceleration directly (kinematic), PID only in the physics tier |
| Vehicle lights | `VehicleLightStage.cpp` | blinkers, brake lights, headlights | `CarLights` emissive per NPC |

**Hybrid physics.** `set_hybrid_physics_mode(True)` + `set_hybrid_physics_radius(r)`, default 50 m around
the actor tagged `role_name='hero'`. Outside the radius cars are teleported (no physics). This is Swish's
decided hybrid design almost exactly. Swish's Tier 0 (300 m) is far bigger than CARLA's 50 m; CARLA's
choice suggests physics is only worth it where the player can touch the car.

**Behaviour knobs** (per vehicle and global): `distance_to_leading_vehicle()`,
`vehicle_percentage_speed_difference()` (negative = faster than the limit; default target is 70 % of the
limit), `ignore_lights_percentage()`, `auto_lane_change()`, forced lane change, `update_vehicle_lights()`.
Also dormant-vehicle respawn with `set_boundaries_respawn_dormant_vehicles(lower, upper)` (minimum 20 m)
and deterministic mode via `set_random_device_seed()` in synchronous mode.

**Map to Swish personas:** `percentage_speed_difference` = $v_0$ multiplier; `distance_to_leading_vehicle`
= $s_0$ (plus $T$); `auto_lane_change` off = truck/distracted lane discipline; respawn boundaries = bubble
edges; deterministic seed = Swish's "seeded hash of car id" jitter.

**Performance** (official benchmark, Jan 2021 dev build, Xeon E5-1620 v3 + GTX 1080 Ti):

| Vehicles | Phy off, TM off | Phy on, TM off | Phy off, TM on | Phy on, TM on |
|---:|---:|---:|---:|---:|
| 0 | 1220 | 1102 | 702 | 729 |
| 10 | 473 | 223 | 119 | 98 |
| 50 | 179 | 64 | 37 | 26 |
| 100 | 92 | 34 | 22 | 15 |
| 250 | 37 | 11 | 12 | 6 |

FPS, not ms. Lesson: with TM and physics both on, 100 cars cost ~65 ms/frame, but even "physics off, TM
off" drops to 37 FPS at 250 actors: actor and draw overhead dominate. CARLA TM is client/server with RPC;
Swish has no such boundary, so this is an upper bound on what *not* to do.

**ScenarioRunner** (MIT): Python scenario engine on top of CARLA, partial OpenSCENARIO 1.0 support, used to
prepare agents for the CARLA Leaderboard. Relevant later for scripted police set-pieces, not for ambient
traffic.

**Reuse level:** study the structure, re-implement. Copying MIT code is allowed with the notice, but TM is
tied to CARLA's actor/RPC model.

### 2.2 SUMO (Eclipse, C++, EPL-2.0 with GPL-2.0+ secondary)

**What it is.** The standard open microscopic traffic simulator. C++. Code in `src/` and `tools/` is EPL-2.0
with GPL-2.0-or-later as a secondary licence option since 2017.

**Car-following models** (`carFollowModel`): Krauss (default), IDM, IDMM, EIDM, Wiedemann, W99, ACC, CACC,
and more. Krauss defaults: `accel` 2.6 m/s², `decel` 4.5 m/s², `emergencyDecel` 9.0 m/s², `sigma` 0.5,
`tau` 1.0 s, `minGap` 2.5 m, `length` 5.0 m. Krauss picks a speed that always keeps `minGap` and treats
`decel` as a hard limit; `sigma` is "dawdling", a random speed reduction = driver imperfection. SUMO warns
that `tau` below the reaction time causes unsafe driving; `actionStepLength` decouples decision rate from
sim step (same idea as Swish Tier 1 at 10 Hz).

**EIDM** (Salles, Kaufmann, Reuss, SUMO 2020): combines published IDM extensions, built for sub-second
steps, smaller safe gaps than IDM, realistic drive-off profiles. A 2024 follow-up reports 17.78 % lower
calibration error than IDM on drone data. Worth reading if plain IDM looks too "robotic" at a standing start
(work-zone queues, ramp meters).

**Lane change:** LC2013 (default), SL2015 (sublane: `--lateral-resolution`, `latAlignment`, `lcSublane`,
`maxSpeedLat`; continuous lateral motion), DK2008 (old). Tunables `lcCooperative` (0-1), `lcSpeedGain`,
`lcKeepRight`, `lcAssertive` (divides required gap). These are good names for Swish persona fields:
`lcKeepRight` = the MOBIL $a_\text{bias}$, `lcAssertive` = lower $b_\text{safe}$ / threshold.

**Heterogeneity:** `speedFactor` default for passenger cars is `normc(1,0.1,0.2,2)` (normal, mean 1, sd 0.1,
clipped 0.2-2); `speedDev` 0.1 (0.05 for trucks). `vTypeDistribution` draws types by probability. Swish's
±10 % jitter matches SUMO's default spread.

**libsumo:** C++ library exposing the TraCI API in-process (`Simulation::start/step/close`), faster than
socket TraCI. One simulation per process, no multi-client.

**Could Swish embed libsumo?** Technically yes, but no:
- SUMO owns its own network (`.net.xml`) and positions; Swish would have to mirror `CorridorNetwork` into
  SUMO edges and copy positions back every frame (a second source of truth, against project rules).
- No hooks for persona moods, road rage or player-reactive behaviour without patching SUMO's C++.
- EPL-2.0 is weak copyleft: linking is fine, but modified SUMO files must be published under EPL. Not a
  blocker, but a cost.
- Build weight (Xerces-C, PROJ, FOX for GUI) on both macOS and Linux.

**netconvert from OSM:** `netconvert --osm-files x.osm.xml -o x.net.xml`, recommended flags
`--geometry.remove --ramps.guess --junctions.join` (+ `--osm.turn-lanes`). `--ramps.guess` adds acceleration
and deceleration lanes OSM often lacks; Swish's OSM bake has the same gap. Use: **offline validation**. Bake
the same LIE/Queens extract into SUMO, run IDM with Swish's persona mix, and compare lane flows, mean speed
and density with Swish's own traffic. No runtime dependency.

**Performance:** a METS-R benchmark page (third-party) quotes SUMO at ~100k vehicle-updates/s at 1 GHz and
~300-400k on a 3-4 GHz workstation; SUMO devs say cost is roughly linear in vehicle-seconds. That is
~2.5-3.3 µs per vehicle update *including* routing and junction logic.

### 2.3 highway-env (Python, MIT) — best reference code

Leurent's RL environment, now Farama Foundation. `highway_env/vehicle/behavior.py` holds `IDMVehicle` with
both IDM and MOBIL in ~200 readable lines. Constants worth copying as starting values:

| Constant | Value | Meaning |
|---|---|---|
| `ACC_MAX` | 6.0 m/s² | hard max acceleration |
| `COMFORT_ACC_MAX` | 3.0 m/s² | IDM $a$ |
| `COMFORT_ACC_MIN` | -5.0 m/s² | IDM $b$ (harsh; Swish plan uses 2-3.5) |
| `DISTANCE_WANTED` | 5.0 m + car length | IDM $s_0$ measured centre to centre |
| `TIME_WANTED` | 1.5 s | IDM $T$ |
| `DELTA` | 4.0 (random 3.5-4.5) | IDM exponent |
| `POLITENESS` | 0.0 | MOBIL $p$ |
| `LANE_CHANGE_MIN_ACC_GAIN` | 0.2 m/s² | MOBIL $\Delta a_\text{th}$ |
| `LANE_CHANGE_MAX_BRAKING_IMPOSED` | 2.0 m/s² | MOBIL $b_\text{safe}$ |
| `LANE_CHANGE_DELAY` | 1.0 s | MOBIL evaluated once per second, not per frame |

Also `AggressiveVehicle` / `DefensiveVehicle` (linear controllers with different gap weights and merge
gains) — a precedent for "personality = parameter set". The 1 s `LANE_CHANGE_DELAY` is the key cost trick:
MOBIL, the expensive part, runs at 1 Hz per car.

**Reuse:** port the logic (MIT, keep the notice if code is copied line by line).

### 2.4 Other research simulators

| Tool | What | Traffic model | Notes for Swish |
|---|---|---|---|
| **MetaDrive** (Li et al. 2021, Apache-2.0, Panda3D) | procedural maps + real-log replay for RL | IDM for reactive traffic (`--reactive_traffic`) | claims 1000+ FPS on a PC; procedural road blocks are a cousin of Swish's corridor |
| **Waymax** (Waymo, JAX, non-commercial licence) | multi-agent sim on Waymo Open Motion | log playback or IDM agents | proves IDM is still the default "reactive agent" baseline; licence bars reuse |
| **nuPlan devkit** (Motional, Apache-2.0 code) | planning benchmark | `IDMPlanner`, "smart agents" | same baseline again; dataset terms separate |
| **CommonRoad** (TUM) | motion-planning benchmarks, lanelet maps | SUMO interface (`commonroad-sumo`) | Scenario Designer converts OSM / OpenDRIVE to lanelets: a reference for OSM to lane graph |
| **BeamNG.tech** (commercial; academic licence on request) | soft-body sim | AI `set_mode('traffic')`, traffic API | best crash physics, closed engine; study only |
| **AirSim** (Microsoft) | UE drone/car sim | none for traffic | archived, successor is Project AirSim (aerospace). Skip |
| **TORCS / Speed Dreams** (GPL) | open racing sims | C++ "robots" per car | racing-line AI for pursuits; GPL means study only |
| **Apollo** (Baidu) / **Autoware** (Apache-2.0) | full AV stacks | planners for one ego car | far too heavy; Autoware behaviour planners are a reference for merge/yield logic |
| **OpenDRIVE / OpenSCENARIO** (ASAM, free to use) | road and scenario standards | n/a | **esmini** (MPL-2.0) plays them; an OpenDRIVE export of `CorridorNetwork` would unlock CARLA/esmini/SUMO tooling |
| **Duckietown** | robotics education | n/a | not relevant; not researched |

### 2.5 Datasets for calibrating drivers

| Dataset | Content | Licence | Use for Swish |
|---|---|---|---|
| **highD** (levelXdata) | 147 h, 110,500+ vehicles, 6 German autobahn sites, drone, <10 cm error | free non-commercial; no redistribution | fit $v_0$, $T$, $s_0$ distributions per class (car/truck) |
| **exiD** (levelXdata) | ~69,430 road users, 7 autobahn entries/exits, ~420 m sections | same | on-ramp merge gaps, MOBIL merge politeness |
| **inD / rounD** | intersections / roundabouts | non-commercial | later, for the open-world city |
| **NGSIM** (FHWA) | US-101, I-80, Lankershim, Peachtree; 10 Hz | CC BY-SA 3.0 | the only *US* freeway set; known noise, smooth before fitting |
| **Waymo Open Motion** | 103,354 segments × 20 s at 10 Hz | non-commercial | US driving incl. NY-style aggressiveness? only via research terms |
| **Argoverse 2** | motion forecasting | CC BY-NC-SA 4.0 data, MIT code | same |
| **INTERACTION** | merges, roundabouts, multiple countries | site down at time of check; not verified | — |

Only NGSIM is redistributable. For a hobby/non-commercial Swish, fitting parameters from highD and shipping
the *numbers* (an "abstract derivative") fits levelXdata's terms; shipping raw tracks does not.

Calibration literature: a TIB/SUMO paper found default SUMO parameters match the *median* of measured
values but miss the distribution's shape; a 2023 arXiv paper (2307.03340) fits IDM on highD with Bayesian
inference for inter-driver spread. Fit distributions, not single values.

### 2.6 Game-side and small open-source references

| Project | Licence | What to take |
|---|---|---|
| traffic-simulation.de / `movsim/traffic-simulation-de` (Treiber, JS) | GPL-3.0 | `models.js`: the IDM/ACC/MOBIL reference by the model's author; read, do not copy |
| MovSim (Java) | GPL-3.0 | full multi-model simulator by Kesting/Treiber; read only |
| `tsaglam/TrafficSimulation` (C++, OpenMP) | no licence file seen | C++ IDM+MOBIL; no licence = cannot copy |
| `SaintPepsi/traffic-microsim` (JS) | MIT | single-file IDM+MOBIL with "data-driven driver personalities" |
| Godot Road Generator (`RoadLaneAgent`) | MIT (asset library) | lane-follow agent on generated roads |
| TM:PE (Cities: Skylines mod, C#) | MIT | lane connectors, lane arrows; city traffic is path-finding, not IDM |
| OpenTTD `roadveh_cmd.cpp` | GPL-2.0 | grid-based overtaking check; too simple for highway use |

No permissively licensed, maintained C++ IDM+MOBIL library turned up. The model is small enough that this
does not matter.

## 3. Comparison

| Tool | Language | Licence | Traffic model | Reuse level | Link |
|---|---|---|---|---|---|
| CARLA TM | C++ | MIT (code), CC-BY (assets) | PID path follow + collision stage, hybrid physics | **study structure** | [docs](https://carla.readthedocs.io/en/latest/adv_traffic_manager/) |
| SUMO | C++ | EPL-2.0 / GPL-2.0+ | Krauss, IDM, EIDM; LC2013, SL2015 | **offline validation**; params | [docs](https://sumo.dlr.de/docs/) |
| highway-env | Python | MIT | IDM + MOBIL | **port code + constants** | [repo](https://github.com/Farama-Foundation/HighwayEnv) |
| MetaDrive | Python (Panda3D) | Apache-2.0 | IDM | study | [repo](https://github.com/metadriverse/metadrive) |
| Waymax | Python (JAX) | non-commercial | log / IDM | study | [repo](https://github.com/waymo-research/waymax) |
| nuPlan devkit | Python | Apache-2.0 (code) | IDM planner | study | [repo](https://github.com/motional/nuplan-devkit) |
| CommonRoad | Python | see repos | via SUMO | study OSM to lanelet | [site](https://ce.cit.tum.de/cps/software/commonroad) |
| BeamNG.tech | closed | commercial / academic | built-in AI | none | [docs](https://documentation.beamng.com/beamng_tech/) |
| Speed Dreams | C++ | GPL | racing robots | study (pursuit AI) | [project](https://sourceforge.net/p/speed-dreams/) |
| esmini | C++ | MPL-2.0 | OpenSCENARIO player | maybe later | [repo](https://github.com/esmini/esmini) |
| traffic-simulation.de | JS | GPL-3.0 | IDM, ACC, MOBIL | read | [repo](https://github.com/movsim/traffic-simulation-de) |
| highD / exiD | data | non-commercial | — | **calibrate** | [highD](https://levelxdata.com/highd-dataset/) |
| NGSIM | data | CC BY-SA 3.0 | — | **calibrate (US)** | [catalog](https://catalog.data.gov/dataset/next-generation-simulation-ngsim-vehicle-trajectories-and-supporting-data) |

## 4. Feasibility: recommended path for Swish

```mermaid
graph LR
    N[CorridorNetwork NetPos + s] --> L[per-lane sorted arrays]
    L --> A[ALSM: spawn/despawn on bubble edge]
    A --> LOC[localize: leader/follower by binary search]
    LOC --> IDM[IDM accel, every tick]
    LOC --> MOB[MOBIL, 1 Hz per car, staggered]
    IDM --> INT[ballistic integrate s, v]
    MOB --> LC[min-jerk lateral blend]
    INT --> PHY{within physics radius?}
    PHY -- yes --> PID[PID to player-style dynamics]
    PHY -- no --> K[kinematic pose at draw time]
```

1. **Re-implement, do not embed.** `src/scene/Traffic/` with IDM and MOBIL as pure functions in
   `utils/` (testable, std-only), constants from highway-env §2.3, persona table from the plan doc.
   *Estimate:* 300-500 lines plus tests.
2. **CARLA TM stage order, single-threaded.** ALSM (pool + spawner), localization (lane arrays sorted by
   `s`), collision/leader search, motion (IDM + MOBIL), lights. No RPC, no threads until profiling says so.
3. **Lane graph from `CorridorNetwork`.** Each piece × carriageway × lane is one sorted array; ramps join
   through `NetRamp`. Same role as CARLA's `InMemoryMap`, but Frenet-native so no waypoint resampling.
4. **Hybrid physics like CARLA**, radius small (CARLA uses 50 m). Kinematic everywhere else. Physics cars
   follow the IDM target speed through a PID (CARLA's `MotionPlanStage` pattern).
5. **Personas as SUMO-style vTypes.** Fields named after SUMO (`speedFactor`, `tau`, `minGap`, `lcKeepRight`,
   `lcAssertive`, `sigma`) so SUMO validation runs use the same numbers. Draw per car from a
   `vTypeDistribution`-like table weighted by time of day.
6. **Calibrate.** Fit $v_0$, $T$, $s_0$, $a$, $b$ distributions per class from highD (cars vs trucks),
   merge behaviour from exiD, cross-check US headways against NGSIM US-101/I-80. Ship only the fitted
   numbers in `config/*.toml`.
7. **Validate offline with SUMO.** `netconvert --osm-files <LIE extract> --ramps.guess --junctions.join`,
   same persona mix with `carFollowModel="IDM"`, compare speed-flow curves with a headless Swish run. A
   Catch2 test can pin simpler invariants (no collisions, no negative speed, queue discharge rate).

### 4.1 Performance budget

| Item | Number | Source |
|---|---|---|
| SUMO full vehicle update | ~2.5-3.3 µs (300-400k updates/s) | METS-R benchmark page (third-party) |
| CARLA, 100 cars, TM + physics | ~65 ms/frame (15 FPS) | CARLA benchmark |
| CARLA, 100 cars, TM on, physics off | ~45 ms/frame (22 FPS) | CARLA benchmark |
| highway-env MOBIL rate | 1 Hz per car | `LANE_CHANGE_DELAY` |

*Estimate for Swish* (plan tiers: Tier 0 at 60 Hz, Tier 1 at 10 Hz, MOBIL at 1 Hz), using SUMO's
per-update cost as a pessimistic bound for an IDM step:

$$t_\text{frame} \approx c_\text{upd}\Big(N_0 + \tfrac{10}{60}N_1\Big) + c_\text{mobil}\,\tfrac{1}{60}(N_0+N_1)$$

| $N_0$ (60 Hz) | $N_1$ (10 Hz) | updates/frame | CPU at 3 µs | MOBIL at ~10 µs × 1 Hz |
|---:|---:|---:|---:|---:|
| 40 | 200 | 73 | 0.22 ms | 0.04 ms |
| 80 | 400 | 147 | 0.44 ms | 0.08 ms |
| 150 | 1000 | 317 | 0.95 ms | 0.19 ms |

So **≤ 1 ms of CPU for ~1000 cars** is realistic. The budget that actually limits traffic is GPU and
draw submission: CARLA loses most of its FPS to actors even with TM and physics off. Swish needs instanced
NPC drawing (one draw per mesh LOD), shadows only for Tier 0, and lamp sprites for Tier 1, before the
car count goes past a few dozen. Measure with a 1000-car headless test before believing these numbers.

## 5. Sources

| # | What | URL |
|---|---|---|
| 1 | CARLA Traffic Manager docs | https://carla.readthedocs.io/en/latest/adv_traffic_manager/ |
| 2 | CARLA TM source folder | https://github.com/carla-simulator/carla/tree/master/LibCarla/source/carla/trafficmanager |
| 3 | CARLA repo (licence) | https://github.com/carla-simulator/carla |
| 4 | CARLA benchmark table | https://carla.readthedocs.io/en/0.9.13/adv_benchmarking/ |
| 5 | ScenarioRunner docs | https://scenario-runner.readthedocs.io/ |
| 6 | SUMO vehicle/vType definitions | https://sumo.dlr.de/docs/Definition_of_Vehicles%2C_Vehicle_Types%2C_and_Routes.html |
| 7 | SUMO car-following models | https://sumo.dlr.de/docs/Car-Following-Models/index.html |
| 8 | SUMO EIDM | https://sumo.dlr.de/docs/Car-Following-Models/EIDM.html |
| 9 | EIDM paper (SUMO 2020) | https://eclipse.dev/sumo/documents/2020/SUMO2020_paper_28.pdf |
| 10 | EIDM + vehicle dynamics (2024) | https://arxiv.org/abs/2408.03722v1 |
| 11 | SUMO sublane model | https://sumo.dlr.de/docs/Simulation/SublaneModel.html |
| 12 | libsumo | https://sumo.dlr.de/docs/Libsumo.html |
| 13 | SUMO licences | https://sumo.dlr.de/docs/Libraries_Licenses.html |
| 14 | netconvert OSM import | https://sumo.dlr.de/docs/Networks/Import/OpenStreetMap.html |
| 15 | SUMO throughput (third-party) | https://umnilab.github.io/METS-R_doc/performance.html |
| 16 | highway-env repo | https://github.com/Farama-Foundation/HighwayEnv |
| 17 | highway-env `behavior.py` | https://raw.githubusercontent.com/Farama-Foundation/HighwayEnv/master/highway_env/vehicle/behavior.py |
| 18 | highway-env behaviour docs | https://highway-env.farama.org/dynamics/vehicle/behavior/ |
| 19 | MetaDrive repo | https://github.com/metadriverse/metadrive |
| 20 | MetaDrive paper | https://arxiv.org/abs/2109.12674 |
| 21 | Waymax | https://github.com/waymo-research/waymax |
| 22 | nuPlan devkit | https://github.com/motional/nuplan-devkit |
| 23 | CommonRoad | https://ce.cit.tum.de/cps/software/commonroad |
| 24 | CommonRoad-SUMO interface | https://pypi.org/project/commonroad-sumo/ |
| 25 | BeamNG.tech docs | https://documentation.beamng.com/beamng_tech/ |
| 26 | AirSim (archived) | https://github.com/microsoft/airsim |
| 27 | Speed Dreams | https://sourceforge.net/p/speed-dreams/ |
| 28 | Autoware licence | https://docs.autoware.org/main/contributing/license/ |
| 29 | ASAM OpenDRIVE 1.7 | https://www.asam.net/fileadmin/Standards/OpenDRIVE/ASAM_OpenDRIVE_BS_V1-7-0.html |
| 30 | ASAM OpenSCENARIO 1.2 guide | https://www.asam.net/fileadmin/Standards/OpenSCENARIO/ASAM_OpenSCENARIO_BS-1-2_User-Guide_V1-2-0.html |
| 31 | esmini | https://github.com/esmini/esmini |
| 32 | highD | https://levelxdata.com/highd-dataset/ |
| 33 | exiD | https://www.levelxdata.com/exid-dataset/ |
| 34 | NGSIM (data.gov) | https://catalog.data.gov/dataset/next-generation-simulation-ngsim-vehicle-trajectories-and-supporting-data |
| 35 | Waymo Open Dataset | https://waymo.com/open/about |
| 36 | Argoverse | https://www.argoverse.org/about.html |
| 37 | IDM paper (Treiber et al. 2000) | https://arxiv.org/abs/cond-mat/0002177 |
| 38 | MOBIL paper listing (TRR 2007) | https://scilit.net/publications/822b6138e400676803965bb0204a4a24 |
| 39 | traffic-simulation.de source | https://github.com/movsim/traffic-simulation-de |
| 40 | MovSim | https://github.com/movsim/movsim |
| 41 | Empirical CF distributions (TIB) | https://www.tib-op.org/ojs/index.php/scp/article/download/214/417 |
| 42 | IDM on highD, Bayesian | https://arxiv.org/abs/2307.03340 |
| 43 | tsaglam/TrafficSimulation (C++) | https://github.com/tsaglam/TrafficSimulation |
| 44 | traffic-microsim (JS, MIT) | https://github.com/SaintPepsi/traffic-microsim |
| 45 | Godot Road Generator | https://godotengine.org/asset-library/asset/1934 |
| 46 | TM:PE | https://github.com/CitiesSkylinesMods/TMPE |
| 47 | OpenTTD `roadveh_cmd.cpp` | https://docs.openttd.org/source/dc/d22/roadveh__cmd_8cpp_source.html |

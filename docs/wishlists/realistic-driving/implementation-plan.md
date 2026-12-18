# Research and implementation plan: rain, traffic and pursuit

**Status:** researched proposal, not scheduled or implemented. Decisions agreed on 2026-12-06. File-level suggestions below are starting points, not a promise that every named seam is ready. Reinspect code before each phase; workbook solutions are unverified. [Wishlist](wishlist.md) · [Workbook](../../../workbook/README.md)

## Companion deep dives

| Read | Question to answer before building |
|---|---|
| [Rain and wet materials](rain-and-materials.md) | How can the windshield, asphalt and ruts show the same daylight storm? |
| [Wet driving](wet-driving.md) | What should the car do when only its left tires enter water? |
| [Highway traffic](highway-traffic.md) | How do following, merging and rare impatient drivers create a queue? |
| [Police pursuit](pursuit.md) | How does an observed violation lead to a warning or escalating chase? |
| [Performance on Mac](performance.md) | Which visible improvements justify their cost on this route? |

## Direction and ownership

The first finished experience is one car on a short Long Island highway in a controllable rain preset: **daylight first, then night**. Driving is believable and learnable, with longer braking, reduced cornering grip and recoverable puddle effects. Start on the Mac; Arch follows later. Measure the current Mac before choosing a frame-time target, and allow quality-first experiments while reporting their cost. Later phases add believable highway traffic, rare event-driven road rage, then cinematic police escalation and modest collision consequences.

Codex researches sources, derives and explains the math, prepares workbook-style exercises and can implement the math with explanations. The owner can implement from hints or delegate a particular step; decide per step. Each exercise starts with a question and observable test, then progressive hints; full worked answers stay separate from the initial challenge. Preserve existing workbook numbering: 01 and 14 now, planned 29 and 33–38 later; do not present the planned pages as written.

## Evidence and current seams

- [CarEntity.cpp](../../../src/scene/Entity/CarEntity.cpp) samples `film_over_tread` at the car center and computes an existing hydroplane approximation. [WetGrip.h](../../../src/scene/Entity/WetGrip.h) describes proxy film depth and an existing hard film threshold. This is not measured water depth. The [lighting shader](../../../shaders/lighting.frag) additionally adds rut water, so a visually wet rut need not match the physics sample. Debug wheel spray already samples wheel locations in [App.cpp](../../../src/core/App/App.cpp). Inspect all paths and callers before changing the contract.
- Existing wet BRDF, puddles, windshield and spray are a starting point; measure them before replacing anything. [Workbook 14](../../../workbook/14-rain-height-field-puddles/README.md) already discusses water/grip, while tasks 33–38 are planned in [the workbook](../../../workbook/README.md). [CorridorNetwork](../../../src/scene/Corridor/CorridorNetwork.h), [CorridorAlignment](../../../src/scene/Corridor/CorridorAlignment.h) and [CorridorDriver](../../../src/scene/Corridor/CorridorDriver.h) are candidate road and rebase seams, not proof of a usable lane graph.
- Existing [police chase plan](../../../tasks/heist-police-chase.md) is an older proposal. For this wishlist, its suggested fixed-speed trigger and busted outcome give way to an observed violation, a chance to pull over and a warning; fleeing escalates. Aggressive patrol behavior is **gameplay inspiration**, not a claim about New York, Georgia or Arkansas policy. Real agencies' pursuit policies differ; see [DOJ pursuit management guide](https://portal.cops.usdoj.gov/resourcecenter/Home.aspx?item=cops-r1134).

## Phase 0 — Reproducible baseline

1. Use [workbook 01](../../../workbook/01-gpu-baseline/README.md) and record Mac model/GPU, resolution, build, commit, fixed route/camera, rain preset and duration. Capture daylight dry and full rain first, then the same scenes at night. Collect GPU pass times, CPU frame time, frame-time median and 95th percentile, and memory where available. Record run-to-run variance; select a target only after measuring. Image quality is the first experimental priority, but every comparison reports its cost.
2. Add or use deterministic controls for a straight braking run, constant-radius turn and one-sided puddle crossing; record speed, position, yaw, water samples, grip and steering. Keep equal initial conditions and fixed simulation steps. Capture a dry baseline before changing physics.
3. Build a real-reference set of daytime wet Long Island highway video/photos with source and lighting conditions, then night examples. Match camera and weather rather than judging a montage. For each run inspect road, glass, lighting, motion and any visual discontinuity.

**Pass:** repeat runs produce comparable captures and telemetry; document variation and known gaps. A clean build alone is not visual verification. No new simulation model is required for this phase.

## Phase 1 — Daylight rain and road agreement

1. **Map the existing contract.** Trace procedural road puddles, rut water, rain state and CPU `film_over_tread`, including chunk/rebase coordinates and both kinematic and dynamic paths in `CarEntity.cpp`. Use the current road mask before adding storage. A debug overlay should show the visible patch and the value at the car and each wheel; add it only if current tooling cannot show them.
2. **Prove a single patch.** Decide, using measurements, whether the existing shared procedural mask can express the desired result or whether a bounded road-local grid is justified. Specify coordinates, units, range, interpolation, streaming and rebase behavior before wiring CPU and GPU consumers. Separate *visual wetness* from an estimated film/depth proxy; do not label normalized mask values as millimeters.
3. **Compare materials.** Compare dry, damp and puddled asphalt at near and grazing angles; check texture scale, albedo, normal and roughness, with real daylight references. Existing water-layer response should be assessed for excessive uniform gloss, unstable reflection and inconsistent material identity. Compare actual CPU and GPU samples with tolerances; identical formulas can diverge. Four samples alone are not per-wheel physics unless the tire model consumes them. Add only the smallest necessary change. [Jensen et al.](https://graphics.stanford.edu/~henrik/papers/egwr99/egwr99.pdf) describe surface and subsurface wet-material effects; they do not prescribe Swish's tuning.
4. **Atmosphere and glass.** Check roof shelter, streak visibility, windshield drops, wipers, splash and spray against the same weather preset. Match changes to existing workbook tasks 05–19 and 23–24; keep a controlled static rain setting before dynamic accumulation and drainage.

Illustrative contract, not an API or finished solution:

```text
for each fixed physics step:
    for each tire contact position in stable world/road coordinates:
        sample = road_surface.sample(position, weather)
        record(sample, tire)             # same field/definition seen by rendering
    integrate tire forces using the samples actually available to the tire model
```

**Pass:** on the test patch, independently inspect visualization and four-wheel samples while the car and camera move and the corridor rebases; explain any mismatch. Dry output remains stable. Capture and inspect dry/full-rain daylight views, report GPU cost, and test the actual GPU path. The existing shader rut mask and CPU physics cannot be assumed equivalent.

## Phase 2 — Wet driving and hydroplaning

1. Preserve the existing dry invariants in [WetGrip.h](../../../src/scene/Entity/WetGrip.h) and locate all `CarEntity` callers and tests. Exercise the existing speed/film response first: sweep speed and film across the hard gate and record any discontinuity. Compare with daylight reference and vehicle telemetry.
2. Prototype per-wheel sampling and force response only when the contact model can consume it. Investigate partial loss of tire contact, lateral/longitudinal combined slip, load transfer and asymmetric water drag separately; introduce one effect at a time. Do not manufacture a guaranteed spin or claim a calibrated physical model without tire and surface data. Hydroplaning depends on water depth, pavement, speed, tread and pressure ([TxDOT overview](https://www.txdot.gov/content/txdotoms/us/en/manuals/des/hyd/chapter-10--storm-drains/section-4--pavement-drainage/hydroplaning.html)); FHWA notes limitations in empirical predictions ([FHWA report](https://highways.dot.gov/sites/fhwa.dot.gov/files/2022-07/fhwasa17046.pdf)).
3. A useful sanity check, not a tire model: for constant friction-limited deceleration, $d \approx v^2/(2\mu g)$. Real braking includes reaction time, load transfer, ABS, road grade and changing friction. Use it to detect wrong units or trends, not to set final stopping distances. Derive the approximation in the workbook exercise and compare it with controlled runs.

**Pass:** no change to dry invariant; bounded and finite forces; repeatable dry versus wet braking and cornering trends; speed/film sweep and split-water left/right tests; timestep sensitivity checked; recoverability assessed through actual driving. Document proxy assumptions and measured data gaps. Work maps to planned workbook 33 and existing wheel physics tasks.

## Phase 3 — Night and quality review

After daylight is accepted, reproduce the same routes at night: headlights on wet surfaces and rain, reflections, glare, windshield visibility and exposure transitions. Use the existing [rain workbook](../../../workbook/README.md) and [render pipeline](../../render-pipeline.md) before adding passes. Compare the same camera and weather on Mac with daylight and night dry/full-rain captures. Check reflection fallback and moving-camera stability; record timings and any budget regression. **Pass:** the owner can see the same patch and driving effects at both times of day, and night lighting does not obscure the cues needed to drive. This completes the first one-car milestone; dynamic storms and other traffic are later work.

## Phase 4 — Highway traffic and driver behavior

**4A. Road and deterministic harness.** Build a small two-lane fixture from existing corridor geometry, with directed lane connectivity, longitudinal distance, lane boundaries and explicit merge relationships. Test forward/reverse direction, gaps, ramp connection and large-coordinate rebasing before relying on it. Avoid a separate permanent road source of truth. A fixed timestep, seed, stable update order, known spawns and inputs are all required for reproducibility; seed alone is insufficient ([CARLA deterministic mode](https://carla.readthedocs.io/en/0.9.15/adv_traffic_manager/)). CARLA's [staged Traffic Manager](https://carla.readthedocs.io/en/latest/adv_traffic_manager/) is an architectural reference, not a library to paste into Vulkan.

**4B. Following and traffic flow.** Start with a kinematic NPC behind a leader, then a platoon. Use per-lane longitudinally sorted vehicles to locate neighbors; profile sorting, insertion and merging rather than assuming free lookup. Treat the player as a road participant. Candidate IDM, from its [authors' description](https://traffic-simulation.de/info/info_IDM.html):

$$\dot v=a\left[1-\left(\frac{v}{v_0}\right)^\delta-\left(\frac{s^*}{s}\right)^2\right],\qquad s^*=s_0+\max\left(0,vT+\frac{v\Delta v}{2\sqrt{ab}}\right).$$

Here $v$ is follower speed, $\Delta v=v-v_{leader}$, $s$ is bumper gap, $v_0$ desired speed, $T$ desired headway, $s_0$ minimum gap, and $a,b>0$ acceleration/comfortable braking, in SI units. Validate parameters and handle zero or negative gaps, timestep and collisions explicitly; IDM alone does not guarantee safety ([limitations](https://arxiv.org/abs/2104.02583)). Exercise: predict the follower response to a slowing leader, then plot measured gap and acceleration.

**4C. Lane changes and merges.** Evaluate target-lane follower safety before a MOBIL-style incentive calculation, considering both old and new followers and driver politeness ([original MOBIL paper](https://mtreiber.de/publications/MOBIL_TRB.pdf)). Route-required merges need a separate deadline rule. Animate a finite-time maneuver and account for occupancy of both lanes, including concurrent lane changes; [SUMO's sublane model](https://sumo.dlr.de/docs/Simulation/SublaneModel.html) illustrates this issue. Test a rapidly closing follower, blocked merge, simultaneous merges, stop-and-go and rebasing.

**4D. Congestion and personality.** Add a bottleneck or blocked lane and measure flow, queue length, average speed, upstream brake wave and recovery. A queue should arise from simulated demand and capacity rather than a scripted traffic-jam animation ([FHWA bottlenecks](https://ops.fhwa.dot.gov/publications/fhwahop18013/appa.htm)). Vary desired speed, headway, patience and reaction time with seeded, bounded profiles. Rare aggressive behavior can be triggered by a perceived cut-off, follow with tailgating or an unsafe *attempt* to pass, then decay with cooldown; test the event log and neighboring reactions. Do not force collisions or let drivers know unseen player actions. Tune frequency after observing runs.

**4E. Rain and traffic.** Reuse road weather inputs for traffic perception, desired headway and available braking; validate against the player under the same local conditions. Add tire spray only after stable NPC transforms exist (workbook 29). Compare AI and player stopping scenarios rather than assuming identical parameters imply identical outcomes.

**Pass:** repeatable seeded runs; stable finite speeds and safe handling of impossible gaps; visible queue formation/clearance at a configured bottleneck; no lane teleport or rebase jump; rare behavior is observable and bounded. Measure CPU/frame and memory versus vehicle count before adding distant simulation or lower update rates. Workbook 35, 36 and 38 own the learning exercises.

## Phase 5 — Police, escalation and modest consequences

Build after basic traffic, but use an empty-road harness first. Keep the state machine observable in a debug view and event log:

```mermaid
stateDiagram-v2
    [*] --> Patrol
    Patrol --> StopSignal: observed violation
    StopSignal --> Warning: driver stops safely
    Warning --> Patrol: test interaction ends
    StopSignal --> Pursuit: driver flees after opportunity
    Pursuit --> Search: sight lost
    Search --> Pursuit: sight reacquired
    Search --> Lost: search expires
    Pursuit --> Warning: driver stops safely
    Lost --> Patrol
```

1. **Stop and warning.** Detect one observable test violation and signal the player; give a clear pull-over opportunity. A safe stop ends in a warning, with no ticket or car loss in this test case. Include a manual scenario trigger for repeatable testing; normal gameplay uses observed violations.
2. **Pursuit and information.** Fleeing advances an explicit level with elapsed time and behavior as candidate inputs, calls bounded backup, and assigns roles. Track each officer's line of sight, last observed position/time and delayed shared reports; search from known information, never the hidden current position. Test stop, flee, obstacle occlusion, search expiry, reacquisition and surrender. The [Driver: San Francisco AI paper](https://cdn.aaai.org/ojs/12499/12499-52-16021-1-2-20201228.pdf) describes short-horizon safe pathfinding and behavior trees; it does not document Swish's design.
3. **Tactics.** Add one intercepting unit, then coordinated backup and telegraphed roadblocks as separate experiments. A short predicted target position $p+v\tau$ is a candidate only while line of sight is current; constrain routes to the lane graph and bound the horizon. For cinematic PIT attempts, use contact dynamics and measured gameplay scenarios after vehicle-to-vehicle collision work (planned workbook 34); gate attempts by game state, proximity and surrounding traffic. Do not use a scripted automatic spin. Police can be aggressive yet still fail, lose contact or be delayed by traffic.
4. **Modest impacts.** Begin with bounded velocity impulses, a simple damage state and possible handling degradation; preserve stable simulation and keep deformation, injuries and pedestrians out of this milestone. Traffic slows, queues or routes around a blocked lane if the road graph supports it. Verify repeat contacts do not accumulate energy or produce NaNs and that cars can recover or clear safely.

**Pass:** deterministic tests cover each transition, warning, escalation, dispatch limit, loss/reacquisition and surrender; visual playtests establish that signals and hazards are legible. Test PIT-like contact on dry and wet roads and in surrounding traffic after collision work exists. Report CPU cost and unreasonable behavior. This is a cinematic game model, not legal or operational police guidance. Planned workbook 37 covers steering and interception; 34 covers collisions.

## Workbook-style learning prompts

- **Water:** If the left wheels cross a puddle and the right wheels stay dry, what values must the renderer and physics agree on? Trace the current center sample and the separate rut contribution before proposing storage.
- **Tires:** Why does doubling speed roughly quadruple the idealized stopping distance? Which assumptions make that prediction fail on a real wet road?
- **Traffic:** Predict how increasing desired headway changes a platoon's response to a slower leader; then use telemetry to test it. Explain why zero gap needs explicit handling.
- **Police:** Trace what each unit knows after the player goes behind an overpass. Which facts can be shared, when, and how should search expire?

For each, Codex can provide sources, derivation, progressively stronger hints, tests and an explained implementation when requested. No workbook task should be marked complete merely because code compiles.

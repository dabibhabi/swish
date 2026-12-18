---
status: wishlist (ideas, not commitments or verified implementation status)
written: 2026-12-06
effort: XL (multiple independent projects; estimate each experiment separately)
owner: owner
---

# Wishlist: a believable rainy drive

Rain is Swish's first priority: make the road, car and atmosphere respond to the same storm. Then build traffic that behaves like drivers, and police that pursue using information they could plausibly have. Preserve the owner's hands-on math work in the [workbook](../../../workbook/README.md). These are research-backed proposals, not claims that the features are missing or already work.

## Research and implementation plan

See the [detailed phased plan](implementation-plan.md) for the agreed daylight-first Mac milestone, math, file seams, workbook exercises, tests, highway traffic, driver behavior and police pursuit. It takes precedence where older ideas below imply a different order. Start with controlled dry/damp/heavy rain; night follows daylight. Traffic and police are researched in depth but come after the one-car rain milestone.

## Obsidian deep dives

Open a note in Reading view. Each pairs a TikZ drawing with a Mermaid diagram, worked equations and a driving experiment. The vault has TikZJax enabled.

| Read | Question to answer before building |
|---|---|
| [Rain and wet materials](rain-and-materials.md) | How can the windshield, asphalt and ruts show the same daylight storm? |
| [Wet driving](wet-driving.md) | What should the car do when only its left tires enter water? |
| [Highway traffic](highway-traffic.md) | How do following, merging and rare impatient drivers create a queue? |
| [Police pursuit](pursuit.md) | How does an observed violation lead to a warning or escalating chase? |
| [Performance on Mac](performance.md) | Which visible improvements justify their cost on this route? |

## What players notice

Reddit posts are individual opinions, not representative surveys or evidence of proprietary engine internals. They suggest things to test, not features to copy blindly.

| Reference | Observation to investigate | Swish experiment |
|---|---|---|
| [Driveclub: rain and light](https://www.reddit.com/r/Driveclub/comments/1d7fzl5/) | Players admire a convincing rainy atmosphere. | Compare lighting, haze, reflections and wet glass together in a fixed storm scene. |
| [NFS: wet roads](https://www.reddit.com/r/needforspeed/comments/13r3lom/) | Road reflections can look overly uniform. | Compare rough damp asphalt, shallow film and distinct puddles. |
| [Project CARS 2: standing water](https://www.reddit.com/r/ProjectCARS_2/comments/yj34u8/) | Players discuss standing water and wet-weather AI. | Check accumulation, drainage and player/AI behavior in the same storm. |
| [Gran Turismo: wet weather](https://www.reddit.com/r/GranTurismo7/comments/1x36s8a/post_update_wet_weather_updates/) | Players discuss drying and AI pace. | Test drying lines and comparable braking conditions for AI and player. |
| [GTA V: visual feedback](https://www.reddit.com/r/GrandTheftAutoV_PC/comments/1qc3iyr/my_gta_v_right_now_what_do_you_think_i_can_improve/) | Community discussion of modded visuals is a reminder to inspect transitions. | Move the camera and stream the road while checking puddle stability. |
| [GTA VI: police ideas](https://www.reddit.com/r/GTA6/comments/1rb5194/do_we_have_any_faith_for_a_solid_policewanted/) | Players discuss fair wanted systems and police knowledge. | Show last sighting and search area; avoid unexplained omniscience. |
| [NFS: pursuit](https://www.reddit.com/r/patientgamers/comments/1qhc2j4/need_for_speed_most_wanted_2005_and_the_value_of/) | Players value tense chases and tactical obstacles. | Test telegraphed roadblocks and routes that permit meaningful escape. |

Individual posts may change or disappear; do not infer the state of any game's simulation from them.

## Ideas and experiments

| Priority | Wishlist idea and smallest proof | Builds on |
|---|---|---|
| 1 | **Coherent surface water.** Prototype a bounded world-space field with separate dampness and standing-water depth. Compare visual wetness and the samples at all four tires while driving over the same patch; protect continuity at chunk boundaries. Start with one road segment and inspect memory and update cost. | [Puddles, 14](../../../workbook/14-rain-height-field-puddles/README.md); [rain notes](../../rain/research-notes.md) |
| 1 | **Believable materials.** Use material-specific dry/wet response: porous asphalt darkens, smooth paint retains its identity, puddles reflect more sharply than damp road. Check albedo, normal and roughness scale in daylight and at night, including grazing angles and moving cameras. Compare against real references and existing layered wet shading before changing it. | [Realism features](../../realism-features.md); [wet-surface rendering](https://seblagarde.wordpress.com/2013/03/19/water-drop-3a-physically-based-wet-surfaces/) |
| 1 | **Rain that belongs to the scene.** Couple shelter, rain intensity, splashes, spray, windshield clearing and lighting; test dry and full rain by day and night. Add accumulation and drainage only after a stable static test. | Workbook tasks 05–19, 23–24 and 29 in [the path](../../../workbook/README.md) |
| 2 | **Consequences at each tire.** Sample local water per wheel; experiment with smooth, calibrated reductions in tire forces and asymmetric water drag. Water on one side may pull the car; do not make every puddle cause a scripted spin. Plot lateral/longitudinal grip, speed, tire load and water depth, and compare controlled dry, uniformly wet and split-water runs. | [Workbook task 33](../../../workbook/README.md); [existing vehicle notes](../../../tasks/todo.md); [FHWA pavement report](https://www.fhwa.dot.gov/pavement/pubs/hif17011.pdf) |
| 2 | **Traffic fundamentals.** Build a small lane graph and deterministic scenarios; use per-lane ordered vehicles to find leaders and followers. Experiment with IDM following and MOBIL lane-change incentive plus safety checks; model intersections and varying driver parameters. Check standstill, zero gap, merges and emergency braking explicitly. | Workbook tasks 35, 36 and 38; [traffic research](../../research/traffic-ai/) |
| 3 | **Weather-aware traffic.** Give AI the same road conditions and physical limits as the player where practical, with cautious headways and reduced visibility. Test stopping distance, jams, wet merges and response to a stopped car; calibrate rather than assume matching parameters yield matching outcomes. | Workbook tasks 29, 33, 35–36 |
| 3 | **Understandable pursuit.** Start with one police car and explicit patrol, pursue, search and lost states. Track line of sight, last sighting and delayed reports; use lane-graph routes and predicted intercepts. Add extra units, coordination, roadblocks and siren yielding only after the single-car scenario works. Test escapes behind cover, reacquisition and fair spawning. | Workbook task 37; [chase plans](../../project-ambition/chases/) |
| Ongoing | **Quality within a budget.** Record GPU pass timings, CPU simulation time, frame-time percentiles, memory and visible artifacts for fixed scenarios. Profile before introducing lower-frequency distant AI, culling, LOD or cheaper reflections; check transitions and simulation continuity. | [GPU baseline](../../../workbook/01-gpu-baseline/README.md); [performance ambitions](../../project-ambition/performance/) |

## Math and data structures to explore

- **Surface:** a world-space grid or road-local tiles can store film and depth; update accumulation and drainage with bounded time steps. A coarse field is an approximation, not a fluid simulation. Decide how shelter, streaming and wheel samples map to the same coordinates before implementing it.
- **Tires:** per-wheel water, velocity, load, tread and pavement all matter. FHWA describes hydroplaning as dependent on multiple road and tire factors; a single universal speed threshold is not a physical model. Separate reduced grip from asymmetric drag, and fit the approximation against measured or documented data before calling it realistic.
- **Traffic:** IDM computes longitudinal acceleration from speed, gap and closing speed; MOBIL evaluates the benefit of a lane change against effects on neighbors and a safety condition. Both require calibration and edge-case handling; they do not guarantee collision-free behavior by themselves ([IDM limitations](https://arxiv.org/abs/2104.02583), [MOBIL paper](https://scispace.com/pdf/modeling-lane-changing-decisions-with-mobil-ldr7f5brw4.pdf)). Sorted per-lane arrays make adjacent-neighbor queries cheap after ordering; measure updates and merges rather than assuming a complexity win.
- **Pursuit:** lane graphs and shortest-path search can generate reachable intercepts; bounded prediction, line-of-sight queries and a last-known-position search make knowledge inspectable. [Driver: San Francisco's AI paper](https://cdn.aaai.org/ojs/12499/12499-52-16021-1-2-20201228.pdf) is a useful game-AI case study, not a specification for Swish.
- **Architecture to study:** [CARLA's Traffic Manager](https://carla.readthedocs.io/en/latest/adv_traffic_manager/) describes staged localization, collision and traffic-light handling, motion planning and batched control. It is a reference for separating decisions and measuring them, not a drop-in Vulkan solution. Its [hybrid physics and deterministic settings](https://carla.readthedocs.io/en/0.9.15/adv_traffic_manager/) are candidates to study only after a baseline.

## First useful experiment

Use workbook task 01 to record the existing dry and full-rain baseline, then choose one short road patch for task 14. Capture matching camera views and log each wheel's position and water sample while crossing it. The proof is that the visual patch and sampled values stay aligned during movement and chunk transitions; record GPU/CPU cost and behavior before deciding whether a larger water field is worthwhile. No new physics behavior is implied by this first experiment.

## Decisions (2026-12-06 grilling)

- **Order of new areas:** audio, then cockpit and night optics, then spray. Deep-dive notes for these are not written yet.
- **Audio:** hybrid. Recorded rain bed; procedural tire hiss, wipers and sirens (Doppler). Swish has no audio code today.
- **Camera:** cockpit and chase views are equal; every visual feature must look right from both.
- **Spray:** player first; NPC cars behind a quality toggle, sized after the Mac profiler numbers.

### More ideas chosen (2026-12-06 grilling, round 2)

- **Small:** fog (depth haze plus a visibility drop that traffic and police react to), dashcam view with timestamp overlay, tunnels and overpasses (rain shelter, exposure change at the portal, echo).
- **Medium:** wind (bends rain streaks, lateral push at overpass gaps and trucks), tire wear (tread depth feeds the hydroplaning model), visual damage (dents, cracked windshield, broken lights, small handling change), road wear and potholes (feed the puddle height field), police radio chatter (exposes what officers know), replay and photo mode (doubles as the regression harness).
- **Ambitious:** construction zones with lane closures (road geometry, merging, pursuit routes), cinematic chase cameras that switch between views like racing games.
- **Not chosen:** snow and ice, driver fatigue, insurance and incident reports.

### More ideas chosen (2026-12-06 grilling, round 3)

- **Small:** light gameplay goals (destination exit, smooth-driving score on wet roads), dawn and dusk in rain (reuses the sky and T-key time of day), live debug overlay for grip, water depth and AI state (existing ImGui panels), scenario presets (full rain, night, pursuit), accessibility options (reduced flashing and shake, colour-safe police lights, subtitles for radio chatter), police car with working lightbar and siren sync.
- **Medium:** trucks as NPCs (heavy spray, wind shadow), second drivable car (needs per-car grip and mass parameters on top of the car build kit).
- **Ambitious:** second location beyond the Long Island Expressway (new geometry and traffic rules).
- **Seasons:** summer to fall only (leaf and tint variation); no winter, salt or snow.
- **Not chosen:** scenario missions, seasonal winter looks, manual gearbox, mod and hot-reload story.

## Risks and open questions

- Physical realism requires tire, road and weather data; an attractive approximation is not validation. Tune for credible, learnable control and document sources and assumptions.
- Screen-space reflections miss off-screen objects; use existing fallbacks and compare artifacts before adding expensive techniques. Vulkan/MoltenVK hardware and frame budgets constrain quality choices.
- Fine water grids, per-agent physics and all-pairs neighbor searches can become expensive. Establish a repeatable representative scene before choosing resolution or fidelity tiers.
- Police and traffic share roads but have different goals. Keep police knowledge and decisions inspectable, and test that gameplay remains fair and understandable.
- Workbook solutions are explicitly unverified; inspect the current code and revalidate dated plans before implementation.

### Open questions from the 2026-12-06 grilling

- **Audio implementer:** who builds the audio layer (owner, Claude, Codex), and which parts count as workbook math (DSP, Doppler) versus plumbing (mixer, device)?
- **Night optics quality bar:** what does "good enough" look like for headlight reflections, glare and wet-road night shots, and which reference images or screenshots judge it?
- **Test harness:** does the fixed-seed drive and golden-trace harness join this round, or wait until after the daylight-rain phase?
- **Audio samples:** where does the recorded rain bed come from, and is its license compatible with the repo (see `assets/CREDITS.md`)?

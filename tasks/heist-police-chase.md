# Heist: The Blue-and-Red Job (police chase)

Plan drafted by AI on 2026-11-28 (heist-fixer trial run). The owner reviews it before anything starts.
Sources: [tasks/todo.md](todo.md) "Car repair: unmarked police Durango" and "NPC traffic AI",
[tasks/claude-todo.md](claude-todo.md) section 3, [workbook/README.md](../workbook/README.md) planned 35-39,
[CLAUDE.md](../CLAUDE.md) "Who does what", [docs/research/traffic-ai/roadmap/README.md](../docs/research/traffic-ai/roadmap/README.md) (A0, A5-A7).

## The vault

**At night on the LIE, a black unmarked Durango with a flashing red-and-blue light bar pulls out when the Porsche
passes 100 mph, chases it with lead steering on a pursuit camera, and a roadblock of two parked Durangos and cones
waits ahead.**

| Target image | What we steal from it |
|---|---|
| [08_heli_hellcat_chase.jpg](../docs/concepts/meshy-ai-analysis/grokbot-concepts/08_heli_hellcat_chase.jpg) | Durango alongside the Porsche at speed, high rear chase camera, small grille strobes lit in daylight |
| [09_night_pursuit_cam.jpg](../docs/concepts/meshy-ai-analysis/grokbot-concepts/09_night_pursuit_cam.jpg) | Camera low behind the Durango, roof light bar lit red/blue, red/blue spill on the asphalt, Porsche tail lamps ahead |
| [11_roadblock.jpg](../docs/concepts/meshy-ai-analysis/grokbot-concepts/11_roadblock.jpg) | Two Durangos parked across two lanes, light bars on, orange cones, spike strips on the road, dusk |

**Not stealing (out of reach or out of this heist):**

- The helicopter that concept 08's file name promises (todo P3 / roadmap A7). Not in the picture; later heist.
- PIT, box-in and real tyre puncture from spikes. PIT needs car contact (roadmap A3, workbook 34). Spikes here are props.
- Siren sound. Swish has no audio system (no `miniaudio`/OpenAL in `src/` or `CMakeLists.txt`, checked 2026-11-28);
  siren audio is roadmap C3, after an audio library exists.
- The AI-rendered polish in concept 09 (soft wet-road reflections of the light bar). macOS/MoltenVK has no ray
  tracing; we get SSR + IBL only.
- The release HUD pill (speed, road, exit) in all three images. It is the separate "Release speed overlay" item in
  `tasks/claude-todo.md` section 3. Side job, not part of this vault.

## Casing notes: what is stale or already done

| Item | Listed as | Reality | Evidence |
|---|---|---|---|
| Durango repair R1-R5b, R8, R9, R12, R7 | header says "waiting for the owner's go" | Done; header is stale | todo.md:49-58, outputs up to `assets/durango/fable/*-v18-fable.*` |
| R9 Durango drives | done | Done, but only as the **player** car (profile picked by mesh name) | `src/core/App/AppInit.cpp:439-457` |
| R6 load in Swish | open | Validator and Arch load done (49 fps); only the owner's drive test is left | todo.md:55 |
| R4 police kit | done | 22 `PoliceLight_*` meshes exist but are unlit | todo.md:52 |
| R10 sirens | open | Not started. Note the structural blocker: lens slots 1-3 are already head/tail/brake | `src/scene/Entity/CarEntity.h:60-63`, `:438` (`std::array<float, 4> m_lens_nits`) |
| Traffic research R1-R3 | open | Docs are written (11 files); what is open is the owner's decision, not the reading material | `docs/research/traffic-ai/`, commits `dd5b7e8`, `4a785fd` |
| T1-T5, P1-P3, workbook 35-39, claude-todo section 3 | open | Not started; no traffic, police, IDM, MOBIL or siren code in `src/` or `tests/` | grep 2026-11-28, no workbook `3x-*` folders |
| Roadmap A0 gaps | "checked 2026-11-26" | Still true: `place(int r, double s)` has no lane index; one dynamic geometry slot, "the car" | `src/scene/Corridor/CorridorNetwork.h:116`, `src/renderer/GeometryProducer/GeometryProducer.h:98` |
| `assets/sirens/` | - | 5 light-bar `.blend` files and 2 PNGs, none loaded by code | `ls assets/sirens` |

**Correction to roadmap A0:** "Path A, no renderer change" covers NPCs that share the Porsche's mesh. A Durango NPC
is a second mesh, so the single `m_dynamic` slot needs a real multi-mesh change. Treat it as a renderer change with
golden checks.

## Crew split

The owner's learning goals ([CLAUDE.md](../CLAUDE.md) "Who does what") include the math of traffic and police AI. In
this heist that means pursuit steering, intercept prediction, and the roadblock placement rule. Heat is a fixed 100 mph trigger for now (owner, 2026-11-28).
Claude (fixer) takes the assets, wiring, props, cameras, lights, triggers and docs.

| Item | Owner | Split |
|---|---|---|
| R6 Durango drive test | safecracker (only they can judge it) | - |
| R10 light bar flashing (lens channel, key, pattern table) | fixer | - |
| Light bar cast light (red/blue spill), in this heist (owner, 2026-11-28) | fixer | - |
| Durango as an NPC (multi-mesh dynamic draw) | fixer | - |
| `place()` lane index + headless agent step | mixed | socket: fixer (API, lane offset, test harness). Plug: workbook 38 data layout (Traffic heist) |
| Pursuit steering + intercept prediction | safecracker | workbook 37a; fixer builds the `PursuitInput -> {steer, throttle, brake}` socket and scenario harness |
| Pursuit trigger: fixed 100 mph threshold in `Tunables.def` (owner, 2026-11-28); heat meter deferred | fixer | - |
| Spawn out of view, BUSTED state machine | fixer | - |
| Pursuit cam (09), high chase cam (08) | fixer | - |
| Roadblock | mixed | socket: fixer (cones, spike-strip props, parked Durangos, credits). Plug: workbook 37b placement rule |
| Chase in live traffic | safecracker + fixer | needs the Traffic heist (workbook 35, 36, 38, T1 plumbing) first |

## Approach

Every safecracker mission can be played **silent** (default: the workbook page first, then hints one level at a
time, Claude reviews and debugs their code) or **loud** (asked twice, or "just show me": the full answer, smaller
take). Every brief to an agent that touches the owner's files carries this rule, and no agent writes workbook code.

## Setup missions (dependency order)

Gates are run by `verifier` (unit tests, goldens, builds) or by the owner on Arch (anything seen on screen; agents
never launch the app). Every gate below is **not run** until its mission starts.

| # | Mission | Who | Needs | Go / no-go gate |
|---|---|---|---|---|
| S0 | Baseline: measure frame time on Arch at night on the LIE (Porsche only), record `ctest` result and golden hashes | fixer + owner | - | Numbers written into this file; `make test` green |
| S1 | Close R6: owner drives the Durango v18 as the player car | safecracker | - | Owner ticks R6; `scripts/swish_logdb.py` drive view shows sane mph/rpm/gear |
| S2 | R10 light bar flashing: widen the lens id past 2 bits, tag `PoliceLight_*` red/blue, key toggle, flash pattern as a data table | fixer (`car-asset-engineer`, `debug-ui-engineer` for the tunable) | S0 | Unit test: every `PoliceLight_*` submesh gets a police lens id; pattern returns 0 nits when off. Goldens unchanged, or changed on purpose with a changelog entry. Owner night shot, key off vs on |
| S3 | Light bar cast light: alternating red/blue point lights from the existing array | fixer (`lighting-materials-engineer`) | S2 | Light count stays within `MAX_POINT_LIGHTS = 32` (`SceneTypes.h:128`); frame time vs S0 within +0.5 ms; owner shot shows red/blue spill like concept 09 |
| S4 | Durango as an NPC: multi-mesh dynamic draw, `place()` lane index, headless `step(dt, net)` socket at constant speed | fixer (`gpu-pipeline-engineer`, `traffic-engineer`) | S0 | Roadmap A0 test: 100 agents at constant speed, none leaves the network. Release render with zero NPCs byte-identical (goldens). Owner shot: Durango beside the Porsche, composition of concept 08 |
| S5 | **Workbook 37a**: pursuit steering + intercept prediction | safecracker | S4; fixer writes the wb37 page from `workbook/TEMPLATE.md` when asked, plus the harness | Harness, empty road: cruiser closes to under 15 m of a 100 mph straight-line target without leaving the road; after a target lane change it settles with no oscillation; it never exceeds the Porsche's grip or power (roadmap "the rule") |
| S6 | Trigger and states: cruiser spawns out of view when the player passes 100 mph, chases, BUSTED when stopped beside it; thresholds in `Tunables.def` | fixer | S5 | Unit test of the state machine (idle, pursuit, busted, lost); spawn point outside the view frustum in every test case |
| S7 | Cameras: pursuit cam (09) and high chase cam (08) | fixer | S4 | Unit test: target stays in frustum; frame-to-frame angular change bounded at 100 mph. Owner shots next to concepts 08 and 09 |
| S8 | Roadblock socket: cone and spike-strip props (licences in `assets/CREDITS.md`), two parked Durangos with bars on | fixer (`world-engineer`) | S2, S4 | Props draw without culling pop; frame time vs S0 within +1.0 ms with all three Durangos; owner shot next to concept 11 |
| S9 | **Workbook 37b**: roadblock placement rule (where ahead on the network, from the player's forecast) | safecracker | S5, S8 | Harness: block lands ahead by at least the player's stopping distance at current speed, on the player's route, never inside the view at spawn |
| S10 | Finale prerequisite: **Traffic heist** (workbook 35 IDM, 36 MOBIL, 38 data layout, T1 plumbing) | other heist | - | That heist's own gates |
| S11 | Finale: chase in traffic at night | owner drives, fixer gates | S1-S10 | Owner's checklist below passes; frame time vs S0 within +1.5 ms; `make test` and goldens green |

S2, S3, S4, S7 and S8 do not depend on traffic and can run before the Traffic heist. The locked build order is
"traffic first, then police" (todo.md:134), so the finale waits for S10. Running the chase on an empty road first
is a deviation from that order. **Decided 2026-11-28 (owner): empty road first.** S2-S9 run before the Traffic
heist, the cruiser chases on an empty road, and only the finale S11 waits for S10.

**Owner checklist for the finale (on Arch, `make debug` and `make run`):** light bar flashes on its key and in
pursuit; red/blue spill on the road at night; cruiser never pops into view; it keeps up only by steering, never by
cheating speed; BUSTED shows when stopped beside it; roadblock appears ahead with cones and two bars lit; release
build shows the same chase.

## Heist fields

| Field | Value |
|---|---|
| Name | The Blue-and-Red Job |
| Skill | Pursuit and interception math: lead steering on a forecast, intercept prediction, placement on a road network |
| Setup missions | S0-S11 above; workbook 37a (S5), 37b (S9); depends on workbook 35, 36, 38 through the Traffic heist |
| Risk | 4/5. Touches the dynamic geometry slot, the G-buffer lens path, the light arrays and goldens |
| Days | Owner hand work 5-9 days (wb37a, 37b). Fixer plumbing 9-14 days. Traffic heist not counted. Estimate |
| Fixer preps first | S0 baseline, S2 flashing bar, S4 Durango NPC and lane socket, the wb37 page and scenario harness |
| Go / no-go gate | Per mission in the table; the heist is green only when S11's checklist passes with S0's budgets held |
| The take | A night chase that looks like concepts 09 and 11, driven by a controller the owner wrote and can explain |
| Crew cut | Owner 35% / Claude 65% |
| Finale | Unlocks roadmap A6 (search and hide), A7 tactics (box-in, PIT after workbook 34, helicopter), siren audio C3, the heli and replay cameras. Needs the Traffic heist |
| Interview payoff | "Your cruiser leads a forecast of the target. The target brakes hard at 100 mph. What does your intercept point do in the next 100 ms, and how did you stop the cruiser oscillating?" |

## Abort conditions

Stop and re-plan if any of these happens:

- Frame time on Arch rises more than 1.5 ms over the S0 baseline with the chase running, or more than the per-mission
  budget, with no visible gain.
- A release golden (`tests/golden/release_spv.sha256` or intro mesh hashes) changes without an intended changelog entry.
- The cruiser appears inside the view, teleports, or beats the Porsche's grip or power in the harness.
- A mission is marked done without its gate output, or a visual gate is claimed without the owner's shot.
- A comparison shot gets worse than before the change (for example light-bar bloom washes out the scene).
- Any agent writes workbook 35-39 code.

## Open questions for the owner

1. ~~Chase on an empty road first, or strictly traffic first?~~ **Empty road first** (owner, 2026-11-28).
2. ~~Heat meter or fixed trigger?~~ **Fixed 100 mph trigger for now**; the heat meter is a later workbook add-on (owner, 2026-11-28).
3. ~~Light bar cast light or lenses only?~~ **Cast light, in this heist (S3)** (owner, 2026-11-28).

All three questions are answered. Next: S0 baseline (fixer + owner) and S1 Durango drive test (owner).

---
status: ideas (not commitments, nothing here is built or scheduled)
written: 2026-11-26
owner: docs-scribe
---

# Nice to have: what Swish could become

> **These are ideas, not a plan.** Swish started as a rain visualiser and grew into a Vulkan 1.3 / MoltenVK driving
> sim: a glossy Porsche 911 on a real ~30 mile Long Island Expressway plus the Queens network (BQE, GCP, Van Wyck,
> Clearview, Cross Island), with deferred PBR, a procedural sky and time of day, rain, wet roads and a windshield,
> city blocks, trees and facades. This folder collects "what if" directions in the spirit of GTA and Need for Speed.
> None of it is committed. Live status is in [tasks/todo.md](../../tasks/todo.md) and the [changelog](../../CHANGELOG.md).
> AI-assisted draft; check the facts before you build on them.

Every idea page has the same three layers: **In plain words** (what you see), **How it works** (algorithms, math,
where it plugs into Swish, budgets, MoltenVK limits, sources) and **Choices for you** (options, a recommendation,
and a 1-2 day smallest first step).

Fixed facts every page respects: **no hardware ray tracing on macOS / MoltenVK** (reflections are IBL + SSR only);
C++20 and Vulkan 1.3; one player car today; **no NPC traffic yet**.

## The ideas

Effort for one person with agents: **S** up to 2 days, **M** 1-2 weeks, **L** about a month, **XL** more.

| Idea | What you'd see | Effort | Depends on | Wow |
|---|---|---|---|---|
| [NPC traffic AI](npc-traffic-ai/README.md) | cars that follow, change lanes, merge, and react to you (yield, brake-check, road rage) | L (first slice S) | network lanes, origin rebase | very high |
| [Project ambition: GTA-style traffic](../project-ambition/traffic/README.md) | traffic to the horizon that never pops in: two spawn radii, density per road, light-point impostors far away | S on top of T1 | NPC traffic T1 | very high |
| [Police pursuit](police-pursuit/README.md) | heat levels, radar, line of sight, box-ins, roadblocks, PIT, spikes, a helicopter, cooldown | XL (first slice S) | NPC traffic; contact physics for PIT | very high |
| [Project ambition: GTA VI-style police](../project-ambition/police/README.md) | police who know only what was reported: six leads you can remove, a recognition meter, heat that stays on a place, units sent from ahead | S on top of P1-P2 | police P1; traffic T1 | very high |
| [Open world](open-world/README.md) | leave the expressway onto real Queens streets, districts by day and night, pedestrians, radio, missions | XL (first slice S) | OSM bake pipeline, streaming; traffic for life | very high |
| [Damage and physics](damage-and-physics/README.md) | collisions with barriers and cars, dents, scratches, grime and streaks, tire smoke, skid marks | L (skid marks S) | traffic for car-to-car | high |
| [Presentation: photo mode](presentation/README.md#21-photo-mode) | pause, free camera, focus, poster screenshots | S | DoF promotion | high |
| [Presentation: replays and director](presentation/README.md#22-replays-and-cinematic-cameras) | TV-style replays from trackside cameras | M | state snapshots | high |
| [Project ambition: Hot Pursuit look](../project-ambition/chases/README.md) | a low wide pursuit camera, film motion blur, cars lit by a changing sky, a slow-motion takedown cutaway | S (camera + blur toggle), M (cutaway) | cutaway needs traffic T1 | very high |
| [Presentation: release HUD](presentation/README.md#23-hud-and-minimap-in-release) | speedometer, minimap, heat meter in the release build | M | SDF text renderer | medium |
| [Presentation: audio](presentation/README.md#24-audio) | flat-six engine, rain on the roof, tire squeal, sirens with Doppler | L | an audio library | very high |
| [Presentation: motion design](presentation/README.md#25-motion-design-for-hud-and-menus) | springy needle, gear flick, pulsing heat stars | S | release HUD | medium |
| [Presentation: showcase mode](presentation/README.md#26-showcase--trailer-mode) | dawn-to-storm trailer, live or rendered frame by frame | M | director, weather timeline | high |
| [Weather: storms and fog](weather-and-world-life/README.md) | wind gusts, lightning and thunder, height fog | M (first slice S) | WeatherState | high |
| [Project ambition: water that sits on the road](../project-ambition/rain/README.md) | puddles where the real road dips, a dry line where cars drive, grip and spray from the same water depth | M (first slice S) | workbook task 14; dry line needs traffic T1 | very high |
| [Project ambition: a frame budget](../project-ambition/performance/README.md) | a quieter fan and room for traffic: measured ms per system, render scale chosen on purpose, detail swapped under one pixel | S (budget table), M (detail levels) | workbook task 01 | medium |
| [Weather: snow and seasons](weather-and-world-life/README.md#24-snow) | falling and settling snow, slippery road, autumn trees | L | snow cover map, grip factor | high |
| [Weather: NPC spray and light streaks](weather-and-world-life/README.md#25-spray-and-splashes-from-npcs) | trucks throwing spray, headlight smears on wet asphalt | M | NPC traffic | very high |
| [Weather: live NYC feed](weather-and-world-life/README.md#28-live-nyc-weather-opt-in) | today's real weather, opt-in | S | WeatherState | medium |

## Suggested order

```mermaid
graph LR
    T1[traffic slice: IDM cars on the LIE] --> T2[traffic: MOBIL, personas, ramps, bubble]
    T2 --> P1[police slice: one cop, pure pursuit]
    T2 --> C1[contact physics: walls and cars]
    P1 --> P2[pursuit: heat, LOS, tactics]
    C1 --> P2
    C1 --> D1[dents, scratches, grime]
    SK[skid marks and sparks] --> D1
    T2 --> W2[NPC spray and light streaks]
    F1[height fog and lightning] --> W1[WeatherState, storms, snow]
    W1 --> W3[live NYC weather]
    PH[photo mode] --> R1[state-snapshot replays and director]
    R1 --> TR[showcase trailer mode]
    W1 --> TR
    AU[audio] --> P2
    H1[release HUD and motion design] --> P2
    T2 --> O1[open world slice: 1 km² of OSM streets]
    O1 --> O2[streaming, districts, pedestrians, missions]
```

A sensible path for the most fun soonest:

1. **Quick wins (each S):** photo mode, skid marks and sparks, height fog and lightning.
2. **The big unlock:** NPC traffic (slice, then MOBIL, personalities and the bubble). Almost everything GTA-like
   needs it.
3. **The NFS layer:** police slice, then contact physics, then heat, line of sight and tactics. Audio and the release
   HUD make pursuits readable, so they come alongside.
4. **The world:** NPC spray and light streaks, storms and snow, replays and the showcase mode.
5. **The GTA horizon:** the open-world slice around one exit, then streaming, districts and missions.

## How each idea builds on what exists

| Idea | Existing pieces it reuses |
|---|---|
| NPC traffic | `NetPos` road coordinates in [CorridorNetwork.h](../../src/scene/Corridor/CorridorNetwork.h), the origin rebase, Path A draws of the Porsche GLB, the [traffic-engineer agent](../../.claude/agents/traffic-engineer.md) and its [traffic-system skill](../../.claude/skills/traffic/traffic-system/SKILL.md) (IDM / MOBIL already outlined), the planned traffic pool in [DESIGN_PATTERNS.md](../DESIGN_PATTERNS.md), the state-machine engine [Fsm.h](../../src/utils/fsm/Fsm.h) |
| Police pursuit | traffic agents with a police brain, the player force model ([Bicycle.h](../../src/scene/Entity/Bicycle.h)), tire grip for spikes, sign gantries and overpasses as radar sites, sky visibility for the helicopter, the debug HUD feed |
| Open world | the OSM bake tools ([tools/lie_corridor.py](../../tools/lie_corridor.py), [tools/queens_network.py](../../tools/queens_network.py)), cross-street stubs and signals, city blocks ([CorridorCity.h](../../src/scene/Corridor/CorridorCity.h)), facades, the network hand-over, time of day |
| Damage and physics | [SlipVisuals.h](../../src/scene/Entity/SlipVisuals.h) skid flag, [RigidChassis.h](../../src/scene/Entity/RigidChassis.h), corridor barrier polylines, the Dusty car finish, the GPU spray system |
| Presentation | debug HUD and minimap, debug record / replay, DoF, [CameraController](../../src/core/CameraController/CameraController.h), [Smoothing.h](../../src/utils/math/Smoothing.h), powertrain rpm |
| Weather and world life | rain, wetness, puddles, spray, windshield, [atmosphere.glsl](../../shaders/common/atmosphere.glsl), [TimeOfDay.h](../../src/scene/TimeOfDay/TimeOfDay.h), [SkyVisibility.h](../../src/utils/light/SkyVisibility.h), [WetGrip.h](../../src/scene/Entity/WetGrip.h), trees with LOD |

## Rules if an idea becomes real

Follow [FEATURE_RULES.md](../FEATURE_RULES.md) (spec, build it dark, prove it, turn it on): debug-UI gating so the
release build is unchanged until promoted, pure SI headers with Catch2 tests for the math, units from `Units.h`, a
changelog entry, and the owner checks it in the app.

## Decided so far (2026-11-26 grilling)

NPC traffic comes first (hybrid kinematic/physics, a realistic NYC mix of personalities, density by time of day, owner-sourced Sketchfab models with credits). Police pursuits come next, NFS-realistic. The first slice is calm IDM/MOBIL traffic on the LIE. Live plan: [tasks/todo.md](../../tasks/todo.md) "NPC traffic AI".

---
written: 2026-11-26
status: proposed roadmap (AI-assisted; the owner has not approved the order or the estimates)
---

# Roadmap: from an empty expressway to a directed chase

> **Largely AI-generated (Claude), owner review pending.** Decided in the 2026-11-26 grilling session: ordered
> milestones, each ending in something you can see on screen, with rough effort in days. Effort numbers are
> **estimates** for focused work, not promises, and they do not include the owner's review and app-testing time.
> The live plan is [tasks/todo.md](../../../../tasks/todo.md); this page explains it. If the two disagree, the
> todo file wins.

## 1. In plain words

There are three tracks. They mostly do not block each other, so you can switch between them when one is stuck.

- **Track A, traffic and police.** Put cars on the road, make them drive like people, let them touch you, then
  add police. This is the long track and everything dramatic depends on it.
- **Track B, camera and capture.** Photo mode, a film look, replay, an offline renderer and a camera director.
  The first three steps need no traffic at all, so they can start today.
- **Track C, sound.** There is no audio yet. The engine comes first; traffic and police sounds follow their
  milestones on track A.

Each milestone has a **demo**: one sentence describing what you will see when it is done. If you cannot see the
demo, the milestone is not done, whatever the tests say.

**The order in one line:** groundwork → 30 cars that keep their gaps → drivers with habits → cars you can bump
→ a road that looks busy → one police car → police that search → police that work together. In parallel:
stills → film look → replay → rendered clip → director, and engine sound → traffic sound → sirens.

## 2. The map

```mermaid
graph LR
    subgraph A[Track A: traffic and police]
        A0[A0 groundwork] --> A1[A1 first traffic]
        A1 --> A2[A2 drivers are people]
        A2 --> A3[A3 touch]
        A3 --> A4[A4 a busy road]
        A2 --> A5[A5 one cruiser]
        A5 --> A6[A6 search and hide]
        A3 --> A7[A7 tactics]
        A6 --> A7
        A4 --> A8[A8 drama director]
    end
    subgraph B[Track B: camera and capture]
        B1[B1 photo mode] --> B2[B2 film look]
        B2 --> B3[B3 pose replay]
        B3 --> B4[B4 offline render]
        B4 --> B5[B5 camera director]
    end
    subgraph C[Track C: sound]
        C1[C1 engine + road] --> C2[C2 traffic sounds]
        C2 --> C3[C3 sirens + radio]
    end
    A1 --> B3
    A1 --> C2
    A2 --> B5
    A5 --> C3
    A1 --> R[R4 calibrate + realism score]
    R --> A4
```

## 3. Track A: traffic and police

| # | Milestone | Demo (what you see) | Effort | Plan items |
|---|---|---|---|---|
| A0 | Groundwork | coloured dots moving along every lane on the debug minimap; no cars yet | 2-3 days | part of T1 |
| A1 | First traffic | 30 repainted Porsches on the LIE keep their gaps, brake with red lamps, change lanes | 5-8 days | T1 |
| A2 | Drivers are people | blinkers before moves, cars part for you, one cuts you off from the blind spot and jerks back, an anger number over each car | 6-10 days | T2 |
| A3 | Touch | nudge a car: it swerves with real physics, recovers and rejoins its lane | 5-8 days | T3 |
| A4 | A busy road | different car models; 8 a.m. is packed with red waves, 3 a.m. has one truck | 4-6 days plus model sourcing | T4, T5, R4 |
| A5 | One cruiser | pass 100 mph: a police car pulls out, chases with lead steering, and "BUSTED" shows when you stop beside it | 4-6 days | P1 |
| A6 | Search and hide | break line of sight under an overpass; cops drive to where they last saw you and search past you; the cooldown fills | 6-9 days | P2 |
| A7 | Tactics | a box forms around you one car at a time; a PIT spins you; a helicopter light finds you | 8-12 days | P3 |
| A8 | Drama director | a logged tension curve that rises and falls over minutes; the gap you aim for sometimes closes | 3-5 days | new |

About 43 to 67 working days for the whole track (**estimate**). A1 alone already changes how the game feels.

### A0. Groundwork (2-3 days)

**Why first.** Three things in the code block traffic today (checked 2026-11-26):

| Gap | Where | What to add |
|---|---|---|
| `place(r, s)` gives a pose in the right-hand lane only; there are lane counts but no per-lane arrays | [CorridorNetwork.h:61](../../../../src/scene/Corridor/CorridorNetwork.h), [CorridorAsset.h:69](../../../../src/scene/Corridor/CorridorAsset.h) | a lane index and lateral offset on `place()`; a per-lane array of NPCs sorted by station |
| the app owns one car, and the renderer has one dynamic geometry slot | [App.h:70](../../../../src/core/App/App.h), [GeometryProducer.h:61](../../../../src/renderer/GeometryProducer/GeometryProducer.h) | "Path A": many draw-list entries sharing the Porsche's mesh buffer, each with its own matrix and colour. No renderer change |
| traffic must run with no window, for tests and for the realism score | (new) | a traffic update that takes `dt` and the network and touches no renderer type |

**Done when:** a unit test spawns 100 agents on a lane array, steps them with a constant speed, and none leaves
the network; the debug minimap shows the dots.

**Deep dive: road coordinates.** An NPC stores *which road piece, how far along it, which lane, how far off the
lane centre*. It never stores a world position. The world pose is computed at draw time by adding the
treadmill's origin offset in double precision. That is how the cars survive the origin rebase without jumping,
and it is also what makes the replay format small ([cinematic/](../cinematic/README.md) section 4.3).

### A1. First traffic (5-8 days)

**Build:** IDM as a pure function, then MOBIL, then the spawner on the edge of a bubble around the player, out
of view. Brake lamps from IDM's acceleration. All parameters in `config/*.toml` and live in `Tunables.def`.

**Tests (Arch, `make test`):** IDM never gives a negative speed; a 22-car ring of 230 m forms a jam with the
"phantom jam" numbers and stays smooth with the "stable" numbers (both are in the artifact's IDM demo); MOBIL
never forces the new follower to brake harder than `b_safe`; a 10-minute headless run has zero collisions.

**What to check in the app:**
- Cars do not jump when the treadmill rebases (drive 5 km).
- No car appears or vanishes in view.
- Brake lamps come on before you feel the car ahead slow.
- Frame time with 40 cars against 0 cars.

**What can go wrong.** Draw calls grow as cars × submeshes × (1 + shadow cascades). If 40 Porsches cost too
much, shadows on the nearest cascade only, and a merged low-detail mesh beyond 100 m, come before any AI work.

### A2. Drivers are people (6-10 days)

**Build, in this order** (each is a first step from [brainstorm/](../brainstorm/README.md)):

1. Personas as parameter draws (calm, aggressive, distracted, truck).
2. Turn signals: two new fields in the light state, an amber pulse, and the signal-then-recheck delay.
3. The player forecast, drawn as a ghost car; then calm drivers yield from it.
4. View cones and the delayed-state buffer; then MOBIL on the perceived world, with the abort rule.
5. The anger integrator and states; flash and yield reactions. Brake checks stay off.

**Tests:** a signalling car cancels when a follower closes fast; the forecast's lane probabilities sum to 1; a
car in the blind-spot wedge is "unseen" and one in the mirror cone is "seen"; anger decays to zero.

**What to check in the app:** can you predict lane changes from blinkers at noon and at midnight; does the
parting happen ahead of you at 40 m/s over the limit; how often are you cut off in ten minutes (target: one to
three times).

**What can go wrong.** Too many reactions at once reads as chaos. Add one behaviour, drive for ten minutes, then
add the next.

### A3. Touch (5-8 days)

**Build:** promote an NPC to the dynamic bicycle model ([Bicycle.h](../../../../src/scene/Entity/Bicycle.h))
inside about 60 m or on predicted contact; a contact impulse between car boxes; demote back to rails when calm
for 2 s, blending to the lane centre.

**Deep dive: the invisible switch.** At the switch, copy speed, heading and side-slip from one model to the
other so the car's motion is continuous (the artifact's first section has the mapping). Use hysteresis on the
radius (promote at 60 m, demote at 80 m) so a car pacing you at the edge does not flip back and forth. Cap
promoted cars at about 8.

**What can go wrong.** This is the riskiest milestone on the track. A promoted car that the controller cannot
hold in its lane will weave. Start with promotion only on contact, and add the radius later.

### A4. A busy road (4-6 days, plus the owner's model sourcing)

**Build:** the model and credits pipeline; instanced drawing if the car count needs it (measure first); lamp
sprites for far cars; density by time of day; the realism score's histograms once R4 has reference data.

**Deep dive: density makes the waves.** Red waves appear only when a stretch is past the peak of the flow curve
(about 1800-2200 vehicles per hour per lane). The density curve must reach that at 8 a.m. and 5 p.m. on some
stretches and stay well under it at night.

**Licences.** Each model needs a credit and a licence check (the todo already says so). highD data may calibrate
the numbers but its tracks may not be stored in the repo.

### A5 to A7. Police (18-27 days)

| Step | Core build | Brainstorm ideas it uses |
|---|---|---|
| A5 | heat as a leaky integrator, one unit, pure pursuit on the lane path, intercept on the forecast | 3 |
| A6 | view cones with occluders, last known position, belief on the network, search, the three meters (evade, cooldown, busted) | 2, 5, 9 |
| A7 | slots for the box-in, rolling roadblock, PIT (needs A3's contact), spikes, helicopter | 5 |

**The rule to hold through all three:** police drive with the same grip and power as you, see only what their
cones see, and never appear in view.

### A8. Drama director (3-5 days)

Log the tension value first and plot it against a recorded drive. Only then let it nudge spawns and timing.
See [brainstorm/](../brainstorm/README.md) idea 8 and [cinematic/](../cinematic/README.md) section 3.

## 4. Track B: camera and capture

| # | Milestone | Demo | Effort | Needs |
|---|---|---|---|---|
| B1 | Photo mode | press a key: the world freezes, you fly around the car, a PNG is written | 1-2 days | nothing |
| B2 | Film look | a "cinema" preset: motion blur on, vignette, grain, letterbox, one grade per look; spring-follow chase camera | 2-4 days | nothing |
| B3 | Pose replay | drive a minute, press replay, watch it from any camera | 3-5 days | NPC part needs A1 |
| B4 | Offline render | a replay rendered to a folder of frames at 24 fps with depth of field, joined into a clip on Arch | 2-3 days | B3 |
| B5 | Camera director | the replay cuts between cameras by itself and is on the wheel camera when the near miss happens | 3-5 days | B3; better with A2 |

About 11 to 19 working days (**estimate**). B1 and B2 can start now. [replay/](../replay/README.md) breaks
B3 to B5 into nine finer steps (camera rig, pose ring and instant replay, trackside cameras, drone, recording
NPCs and police, timeline, frame export, follow-me director, polish) at 26 to 38 days in all; its steps 1-4
and 7 need no traffic.

**Deep dive: why record poses, not inputs.** Replaying inputs only works if every float in the simulation
repeats exactly, including every traffic decision. Recording poses is about 6 MB per minute with 60 near cars,
needs nothing from the simulation, and stores NPCs in road coordinates so the origin rebase does not matter.

**Deep dive: why offline.** The offline renderer steps the replay at a fixed time step and writes a frame per
step. It may take a second per frame. That removes the frame-time limit: depth of field (debug only today),
supersampling and clean motion blur (render at 120 fps, average five frames into one 24 fps frame) all become
affordable.

**Debug gating.** Depth of field, frame capture and the recorder are debug-only today. Photo mode and replay in
the release build are an intended change to release output and need their own changelog entries.

## 5. Track C: sound

| # | Milestone | Demo | Effort | Needs |
|---|---|---|---|---|
| C1 | Engine and road | the flat-six climbs with the revs; wind and tyre noise rise with speed; rain on the roof | 4-6 days | nothing |
| C2 | Traffic sounds | a whoosh as each car passes; horns from annoyed drivers; a truck sounds like a truck | 2-4 days | A1, horns need A2 |
| C3 | Sirens and radio | you hear the chase before you see it; the pitch drops as a cruiser passes; a radio line before each tactic | 3-5 days | A5 |

About 9 to 15 working days (**estimate**). The first decision is the library; the presentation page recommends
miniaudio.

## 6. Three ways to walk the map

| If you want | Do this order | First visible result |
|---|---|---|
| **The game** | A0, A1, A2, A3, A5, A6, then the rest | traffic after 7-11 days of work |
| **A trailer** | B1, B2, A0, A1, B3, B4, C1, B5 | stills in two days; a silent clip with traffic after 15-25 days |
| **Lowest risk** | B1, A0, A1, R4, A2, B3 | each step is small and testable; nothing depends on the physics hand-off |

Recommended (**Reasoning**): start **B1** and **A0** together. B1 pays back at once, because photo mode is also
a better way to do the visual checks the project already requires. A0 removes the three blockers so A1 is pure
feature work.

## 7. Rules that hold for every milestone

- Tests and runs happen on the Arch box. The owner does the in-app checks; each milestone above lists them.
- Every live number goes in `src/debug/Tunables.def` and `config/*.toml`. The traffic maths runs in SI units and
  converts to world units (1 m = 1000 WU) once, at the pose boundary, through `utils/units/Units.h`.
- Debug-only code stays behind `SWISH_DEBUG_UI`. A milestone that changes release output says so in its
  changelog entry.
- After each realism step, append the knobs, ranges and sources to `docs/traffic/tuning-notes.md`.
- One behaviour at a time, then a ten-minute drive, before the next.
- No ray tracing anywhere: line of sight is a CPU segment test.

## 8. Choices for you

| Choice | Option 1 | Option 2 | Recommendation |
|---|---|---|---|
| **A. Which walk** | the game | a trailer | **Lowest risk**, which starts both. |
| **B. A3 before police?** | yes, physics hand-off first | police first, PIT waits | **Police first (A5, A6).** They need no contact; A3 is the riskiest step and only A7 depends on it. |
| **C. Audio timing** | start C1 now | after A2 | **After A1.** Engine sound is independent, but one new subsystem at a time. |
| **D. Release or debug** | photo mode and replay ship in release | debug only | **Debug first**, promote when stable, as the lighting work did. |

## 9. Sources

This page orders work already described in [tasks/todo.md](../../../../tasks/todo.md),
[brainstorm/](../brainstorm/README.md), [cinematic/](../cinematic/README.md),
[simulators/](../simulators/README.md) section 4 and the idea pages for
[traffic](../../../nice-to-have/npc-traffic-ai/README.md), [police](../../../nice-to-have/police-pursuit/README.md)
and [presentation](../../../nice-to-have/presentation/README.md). The code gaps in A0 were checked against the
source on 2026-11-26. Effort figures are estimates.

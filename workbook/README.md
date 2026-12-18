# Swish workbook: rain and the renderer, built by hand

> **Largely AI-generated (Claude), owner review pending.** The tasks, hints and solutions here were written from
> reading the code on 2026-11-26. **No solution was compiled or run.** Treat every snippet as a strong hint that
> may contain mistakes. Finding those mistakes is part of the work.

This is a to-do list for one person working by hand. There are 29 tasks on one numbered path, plus subtask 01a. Rain leads,
because the project is called Swish for a reason. A renderer fix appears only just before the rain step that
needs it.

> [!important] Start with [00 Prereq](00-prereq/README.md)
> Eight prerequisite pages (P1-P8) that walk the existing renderer before you change it: big picture, Vulkan objects,
> the frame loop, the pass list, the G-buffer, lighting, memory, and a Renderer modularity review. Do them before task 01. Nothing below is urgent.

> [!tip] Side track: [Rain lab](rain-lab/README.md)
> The math of rain from the ground up, in Blender and Desmos: a raindrop as a vector, then forces, collisions,
> windshields, Poisson rain, sliding, SPH, C++ and Vulkan compute. Nine chapters; runs alongside the numbered path.

> [!tip] Side track: [Renderer tour](renderer-tour/README.md)
> A guided, hands-on tour of the renderer after 00 Prereq: one frame end to end, the ownership map, deferred lighting,
> bloom, barriers, descriptors, SSAO/SSR/TAA and ECS vs OOP. Each stop shows the real code, the alternatives in full
> code, and one-line breaks to predict, try in Xcode and revert. Nine stops, with C++ stubs and WebGPU demos.

> [!tip] Side track: [Renderer build](renderer-build/README.md)
> Read how a Vulkan renderer is built (R1-R9, from the Vulkan 3D Graphics Rendering Cookbook and the Vulkan docs),
> then retype a small one in `renderer-build/vk/` (B1-B6: instance, device, first frame, G-buffer, deferred
> lighting, bloom). Full code shown, Mac and Arch notes, a two-level glossary and animated GPU pages.

> [!tip] Side track: [Swish renderer, 10x](swish-renderer/README.md)
> After renderer-build: learn to explore Swish's renderer (method, 12 missions, working with agents), see the
> frame as it is, then 28 scored ideas and five built in full code on the `swish-guide/solutions` branch
> (specular AA, night sky glow, Hillaire sky LUTs, aerial perspective, better TAA), measured on Mac and Arch.

> [!todo] Your first session (45 minutes, tick as you go)
> - [ ] Read "Try it without AI first" below (2 minutes)
> - [ ] Skim [INTERVIEWS.md](INTERVIEWS.md): what this work is for (5 minutes)
> - [ ] Open [task 01](01-gpu-baseline/README.md) and tick its **Start here** box, item by item
> - [ ] Write one line under "My notes" at the bottom of task 01
> - [ ] Tick task 01 in **Progress** below when its done-check passes (another day is fine)
>
> That is all. Every task page starts with the same small box. You never have to plan; just tick the next item.

> [!tip] Weekly rhythm (no excuses version)
> - **Weekdays, 45 minutes:** one item from the current task's Start-here box. One item is a win.
> - **Weekend, 2-3 hours:** finish the task's done-check, then read its Fundamentals links.
> - **Sunday, 10 minutes:** answer one interview nugget out loud, no notes. Can't? That is next week's focus.
> - Missed a day? Do one tick the next day. Never "catch up".

## Progress (tick here)

Click a box when that task's done-check passes. The table under "The path" has the details.

- [ ] 00 [Prereq: understand the renderer first](00-prereq/README.md) (P1-P8)
- [ ] 01 [GPU baseline](01-gpu-baseline/README.md)
  - [ ] 01a [Colored logs (abstract factory + log manager)](01a-patterns-colored-logs/README.md)
- [ ] 02 [Validation build with sync checks](02-validation-build/README.md)
- [ ] 03 [Hot reload for every shader](03-shader-hot-reload/README.md)
- [ ] 04 [One header for C++ and GLSL constants](04-shared-constants/README.md)
- [ ] 05 [Night rain sky, fog tied to rain rate](05-rain-night-sky-and-fog/README.md)
- [ ] 06 [A light list forward passes can read](06-forward-light-list/README.md)
- [ ] 07 [Lit rain streaks](07-rain-lit-streaks/README.md)
- [ ] 08 [Frame loop order and fences](08-frame-loop-and-fences/README.md)
- [ ] 09 [Images shared across frames](09-frame-shared-images/README.md)
- [ ] 10 [Rain glow and headlight cones](10-rain-glow-and-beams/README.md)
- [ ] 11 [One one-time-submit helper](11-one-time-submit/README.md)
- [ ] 12 [One descriptor allocator](12-descriptor-allocator/README.md)
- [ ] 13 [Roof map: rain stops under cover](13-rain-roof-map/README.md)
- [ ] 14 [Height-field puddles](14-rain-height-field-puddles/README.md)
- [ ] 15 [The spray buffer race](15-frame-spray-buffer-race/README.md)
- [ ] 16 [Splashes in release](16-rain-splashes/README.md)
- [ ] 17 [Lit spray](17-rain-lit-spray/README.md)
- [ ] 18 [Depth and layout fixes](18-frame-depth-and-layouts/README.md)
- [ ] 19 [Windshield: gating, blur, wiper film](19-rain-windshield/README.md)
- [ ] 20 [A pipeline builder](20-patterns-pipeline-builder/README.md)
- [ ] 21 [Pass factory and a strategy](21-patterns-pass-factory-and-strategy/README.md)
- [ ] 22 [An entity manager](22-patterns-entity-manager/README.md)
- [ ] 23 [Side glass and water on paint](23-rain-side-glass-and-paint/README.md)
- [ ] 24 [Weather over time](24-rain-weather-over-time/README.md)
- [ ] 25 [Render-target ownership](25-deep-render-target-ownership/README.md)
- [ ] 26 [Automatic barriers](26-deep-automatic-barriers/README.md)
- [ ] 27 [Dynamic rendering](27-deep-dynamic-rendering/README.md)
- [ ] 28 [Rain sound](28-rain-sound/README.md)
- [ ] 29 [Traffic coupling](29-rain-traffic-coupling/README.md)

## Try it without AI first

**The point of this workbook is that you build it.** An AI can write any task here in a minute. You would get the
feature and lose the skill.

So, for every task:

1. Read the task and the done-check. Close the page. Think for ten minutes with the code open.
2. Stuck? Open **Hint 1** in that task's README. Only that one. Try again.
3. Still stuck? **Hint 2**, then **Hint 3** (a code snippet for the hard part).
4. The **Solution** is there too. Opening it is allowed. Read it, close it, then write your own version.
5. The **Resources** links at the bottom of each task are the primary sources. Prefer them to an AI summary.

**If you ask an AI anyway, that is fine. It will not refuse.** In this repository it has been told to remind you
that the hints, solution and links are already here, and to give you the next hint before the full answer. Ask a
second time, or say "just show me", and it will answer in full. The rule is in [CLAUDE.md](../CLAUDE.md).

**Why it matters beyond Swish:** the interview room has no AI in it, and the follow-up questions are what decide
it. See [INTERVIEWS.md](INTERVIEWS.md) for the NYC companies you are aiming at, and [FUNDAMENTALS.md](FUNDAMENTALS.md)
for the reading behind each task. Every task page has 2-3 **interview nuggets** next to the work.

A useful test before asking: *can I say exactly what I do not understand?* If not, the next hint is the right
tool. If yes, writing the question down often answers it.

## How to work a task (the engineering loop)

Every task follows the same loop. It is the habit this workbook is trying to build.

| Step | What you do | Why |
|---|---|---|
| 1. Measure | Capture the "before": a screenshot at rain 0 and 1.0, a GPU time, a validation log | You cannot show an improvement without a baseline |
| 2. Predict | Write one sentence: "After this change I expect X" | A wrong prediction teaches more than a right result |
| 3. Smallest change | Make the smallest edit that could prove or disprove the prediction | Small steps fail in understandable ways |
| 4. Look | Run it. Look at the picture. Compare with step 1 | Building is not the same as working |
| 5. Decide | Keep, change or revert. If the screenshot did not change, **revert** | A fix that changes nothing is a bug waiting to happen |
| 6. Record | Tick the box, add two lines to the task's "My notes", append knobs to the tuning notes | Future you will not remember why |

Standing rules, from the project's own lessons:

- **Suspect structure before constants.** A term that is computed and never used, or a normal that is constant,
  explains more bugs than a wrong number.
- **Test rain at both ends**, 0 and 1.0, by day and at night.
- **One change at a time.** Then look.
- **Never regenerate a golden to make a change pass.** If a shader hash changes on purpose, say so in the changelog.
- New live numbers go in `src/debug/Tunables.def`. Debug-only code stays behind `SWISH_DEBUG_UI`.

## Commands you will use

| Need | Command |
|---|---|
| Build and run with the tuning UI | `make debug` |
| Build and run release | `make run` |
| Unit tests | `make test` (release), `make test-debug` |
| Repo checks | `make check` |
| Format C++ | `make format` |
| Screenshot on the Arch machine | `scripts/arch/snap.sh out.png SWISH_TOD=... SWISH_CAMERA=...` |
| Validation layers | a plain `-DCMAKE_BUILD_TYPE=Debug` build (task 02 sets this up; `make run` and `make debug` have them off) |
| Rain level in the app | `R` cycles 0 / 0.35 / 1.0. `V` cycles wipers. `T` time of day. `C` camera |

Kill the running app before rebuilding; it loads `.spv` files at startup.

## The path

Tick the box in **Progress** above when the done-check passes. Effort is an estimate for hand work and is probably low.

Legend: 🌧 rain · 🔧 tools · 🧱 frame correctness · 🔌 plumbing · 🧩 patterns · 🏗 deep redo

| # | Task | Kind | You will see | Days |
|---|---|---|---|---|
| 01 | [GPU baseline table](01-gpu-baseline/README.md) | 🔧 | a table of milliseconds per pass at rain 0 and rain 1 | 0.5-1 |
| 01a | [Colored logs](01a-patterns-colored-logs/README.md) | 🧩 | camera, GPU and corridor lines in different colors, same colors in a file | 1-2 |
| 02 | [Validation build with sync checks](02-validation-build/README.md) | 🔧 | a build that prints every Vulkan mistake | 0.5 |
| 03 | [Hot reload for every shader](03-shader-hot-reload/README.md) | 🔧 | save a shader, see it change without a restart | 1-2 |
| 04 | [One header for C++ and GLSL constants](04-shared-constants/README.md) | 🔧 | puddle numbers defined once | 0.5-1 |
| 05 | [Night rain sky, fog tied to rain rate](05-rain-night-sky-and-fog/README.md) | 🌧 RN1 | a near-black rainy night where every light stands out | 1-2 |
| 06 | [A light list forward passes can read](06-forward-light-list/README.md) | 🔌 | nothing yet; rain and spray can now see lights | 1-2 |
| 07 | [Lit rain streaks](07-rain-lit-streaks/README.md) | 🌧 RN2 | rain sparkling in your headlight beams | 1-2 |
| 08 | [Frame loop order and fences](08-frame-loop-and-fences/README.md) | 🧱 | no hang when a frame throws or the window resizes | 1 |
| 09 | [Images shared across frames](09-frame-shared-images/README.md) | 🧱 | sync validation goes quiet on the post chain | 1-2 |
| 10 | [Rain glow and headlight cones](10-rain-glow-and-beams/README.md) | 🌧 RN4 | halos on far lamps, visible beams | 1-2 |
| 11 | [One one-time-submit helper](11-one-time-submit/README.md) | 🔌 | eight copies become one | 0.5 |
| 12 | [One descriptor allocator](12-descriptor-allocator/README.md) | 🔌 | eleven pools become one | 1-2 |
| 13 | [Roof map: rain stops under cover](13-rain-roof-map/README.md) | 🌧 RN3 | a dry tunnel (stage 1 needs only task 06; the height texture in stage 2 needs 12) | 2-4 |
| 14 | [Height-field puddles](14-rain-height-field-puddles/README.md) | 🌧 RN5 | water in the wheel ruts; grip follows | 2-3 |
| 15 | [The spray buffer race](15-frame-spray-buffer-race/README.md) | 🧱 | spray that does not flicker under validation | 1 |
| 16 | [Splashes in release](16-rain-splashes/README.md) | 🌧 RN6 | lit crowns on the road; a burst from a puddle | 2-3 |
| 17 | [Lit spray](17-rain-lit-spray/README.md) | 🌧 RN7 | a glowing plume behind each wheel | 1-2 |
| 18 | [Depth and layout fixes](18-frame-depth-and-layouts/README.md) | 🧱 | correct depth on tile-based GPUs; clean validation | 1-2 |
| 19 | [Windshield: gating, blur, wiper film](19-rain-windshield/README.md) | 🌧 RN8 | lamps blooming through wet glass | 3-4 |
| 20 | [A pipeline builder](20-patterns-pipeline-builder/README.md) | 🧩 | a pipeline in ten readable lines | 1-2 |
| 21 | [Pass factory and a strategy](21-patterns-pass-factory-and-strategy/README.md) | 🧩 | swap a rain technique without touching the pass | 1-2 |
| 22 | [An entity manager](22-patterns-entity-manager/README.md) | 🧩 | two cars owned by one manager | 2-3 |
| 23 | [Side glass and water on paint](23-rain-side-glass-and-paint/README.md) | 🌧 RN9 | beads streaking back along the windows | 3-5 |
| 24 | [Weather over time](24-rain-weather-over-time/README.md) | 🌧 RN10 | showers that build and pass | 2-3 |
| 25 | [Render-target ownership](25-deep-render-target-ownership/README.md) | 🏗 | each pass owns what it draws into | 3-5 |
| 26 | [Automatic barriers](26-deep-automatic-barriers/README.md) | 🏗 | no hand-placed barrier in a pass | 3-5 |
| 27 | [Dynamic rendering](27-deep-dynamic-rendering/README.md) | 🏗 | one pass without a `VkRenderPass`, then the rest | 3-5 |
| 28 | [Rain sound](28-rain-sound/README.md) | 🌧 RN11 | the swish | 3-5 |
| 29 | [Traffic coupling](29-rain-traffic-coupling/README.md) | 🌧 RN12 | a plume behind every car | 3-5 |

Tasks 28 and 29 wait for things outside this workbook: an audio library, and NPC traffic.

### Planned: 30-46 (added 2026-11-28, pages not written yet)

Owner hand-work found in the 2026-11-28 triage of `tasks/todo.md`. Until a page exists, the spec is the linked
source. Claude writes a full page from [TEMPLATE.md](TEMPLATE.md) when asked; Claude builds only the plumbing
around these (listed in [tasks/claude-todo.md](../tasks/claude-todo.md)).

Legend adds: 🚗 vehicle dynamics · 🚦 AI math · ⚡ performance

| # | Task | Kind | Spec today |
|---|---|---|---|
| 30 | Rigid-body chassis fixes: slope normal force, double roll, grades and banking, zero mass, handoff spike, aligning-torque sign | 🚗 | audit VP-04, 05, 18, 21, 22, 24 ([vehicle-physics README](../docs/audit/vehicle-physics-and-assets/README.md)) |
| 31 | A real slip ratio per wheel (drives smoke and skid marks) | 🚗 | todo L30, L457; `SlipVisuals.h` is a stated proxy |
| 32 | Road bumps into the suspension | 🚗 | todo B5b |
| 33 | Per-wheel slip angle, load sensitivity, hydroplaning per side | 🚗 | todo "Open items by area" |
| 34 | Kinematic to 6-DOF hand-off state matching; car-vs-barrier and car-vs-car impulses | 🚗 | todo T3, `docs/nice-to-have/README.md` |
| 35 | IDM car-following for NPCs, with tests | 🚦 | todo T1, `docs/research/traffic-ai/` |
| 36 | MOBIL lane change and its safety check | 🚦 | todo T1-T2 |
| 37 | Police pursuit steering and intercept prediction; roadblock placement rule | 🚦 | todo P1-P3, concepts 08, 09, 11 |
| 38 | NPC data layout: per-lane sorted arrays, neighbour lookup cost | ⚡ | todo A0 |
| 39 | Replay pose ring buffer: memory layout and interpolation | ⚡ | todo RP2, concept 10 |
| 40 | GPU work cuts: shadows off with the sun, per-cascade cull, sky-view LUT, half-res SSR, god-rays gate, separable AO blur, drop the SSR/god-rays HDR round trip | ⚡ | todo P4-P9, typed C++ B4 |
| 41 | CPU frame cost: skip redundant descriptor binds, skip ImGui, a real instanced draw path | ⚡ | todo P10, FV-24 |
| 42 | Spot-light shadow atlas, clustered light culling | ⚡ | todo L7.1, C6 (extends 06) |
| 43 | Promote the SSR "replace" to release, with an intended golden update | 🔌 | `shaders/ssr.frag:142`, FV-34 |
| 44 | Temporal upsampling (pairs with the SSAA vs TAA choice) | ⚡ | todo G3, P1 |
| 45 | Frame pacing: fence vs acquire latency (a stage of 08) | 🧱 | todo E2 |
| 46 | Typed renderer: `PushBlock<T, Stages>`, TAA history FSM, IBL `SkySource` | 🧩 | typed C++ Ch19, Ch22 |
| 47 | Comparison samplers on MoltenVK: `vulkaninfo` (MoltenVK 1.3.0 and 1.4.1, M3 Max) reports `mutableComparisonSamplers = true`, but `CLAUDE.md` and `src/utils/vulkan/Samplers.h:11` say none. Test a `sampler2DShadow` + hardware PCF against the manual PCF (added 2026-12-13). The renderer-build b7 found the device must enable the portability feature `mutableComparisonSamplers` to write a compare sampler into a descriptor set; b7 uses an immutable sampler in the set layout instead | ⚡ | found in the renderer-build verify pass |

Budget extensions of task 01 (not separate tasks): a per-effect GPU budget, per-shadow cost, old vs new bloom,
splash GPU time. Typed C++ M3 chapters map onto existing tasks: Ch16/Ch24 = 25, Ch17 = 11, Ch18 = 12 + 20,
Ch20 = 08, Ch21 = 26, Ch23 = 20.

```mermaid
graph LR
    T01[01 baseline] --> T05[05 night sky]
    T02[02 validation] --> T08[08 frame loop]
    T03[03 hot reload] --> T05
    T04[04 shared constants] --> T14[14 puddles]
    T05 --> T07[07 lit streaks]
    T06[06 light list] --> T07
    T07 --> T10[10 glow, beams]
    T08 --> T09[09 shared images]
    T09 --> T10
    T11[11 one-time submit] --> T12[12 descriptor allocator]
    T12 --> T13[13 roof map]
    T13 --> T14
    T14 --> T16[16 splashes]
    T15[15 spray race] --> T17[17 lit spray]
    T16 --> T17
    T06 --> T17
    T18[18 depth, layouts] --> T19[19 windshield]
    T13 --> T19
    T20[20 pipeline builder] --> T21[21 factory, strategy]
    T21 --> T24[24 weather over time]
    T19 --> T23[23 side glass, paint]
    T22[22 entity manager] --> T29[29 traffic coupling]
    T25[25 target ownership] --> T26[26 auto barriers]
    T26 --> T27[27 dynamic rendering]
    T17 --> T29
```

If you only have a weekend: **01, 05, 06, 07**. That gives the baseline, the night look and lit rain.

## Where the answers already are

| You want | Go to |
|---|---|
| Interview targets, and why to build by hand | [INTERVIEWS.md](INTERVIEWS.md) |
| The study list: C++, memory, concurrency, Vulkan, maths, databases, with exact links | [FUNDAMENTALS.md](FUNDAMENTALS.md) |
| Why rain looks the way it does; the maths with derivations | [docs/rain/guide/swish-rain-guide.pdf](../docs/rain/guide/swish-rain-guide.pdf) |
| The plain-words version and the decision table | [docs/rain/guide/README.md](../docs/rain/guide/README.md) |
| Every rain source, with what was checked | [docs/rain/research-notes.md](../docs/rain/research-notes.md) |
| How rain is wired today | [docs/rain/README.md](../docs/rain/README.md), [docs/rain/tuning-notes.md](../docs/rain/tuning-notes.md) |
| The frame, pass by pass | [docs/render-pipeline.md](../docs/render-pipeline.md), [src/renderer/README.md](../src/renderer/README.md) |
| How to add a pass, a tunable, a helper | [docs/RECIPES.md](../docs/RECIPES.md) |
| Patterns used in this codebase | [docs/DESIGN_PATTERNS.md](../docs/DESIGN_PATTERNS.md) |
| Known renderer bugs, by id (VK-xx, SH-xx) | [docs/audit/README.md](../docs/audit/README.md) |
| Typed C++ chapters that overlap tasks 11, 12, 20, 26 | [docs/tutorials/typed-cpp/00-index.md](../docs/tutorials/typed-cpp/00-index.md) |
| Hard-won lessons | [tasks/lessons.md](../tasks/lessons.md) |
| The Vulkan specification and guide | <https://docs.vulkan.org/spec/latest/index.html>, <https://docs.vulkan.org/guide/latest/index.html> |
| Synchronisation examples | <https://github.com/KhronosGroup/Vulkan-Docs/wiki/Synchronization-Examples> |

## What the code said back

The pages were written by reading the code, and the code disagreed with the plan in places. These are worth
knowing before you start. Each is explained on its task page.

| Task | Finding |
|---|---|
| 04 | Two comments about the puddle constants are stale; `puddle.sha.json` is tracked but unused |
| 10 | The wide bloom levels are mixed in the bloom pyramid pass, not in `composite.frag`, so the depth weight goes there. The default headlight is dim (about 382 cd), so your own beams are faint at gain 1 |
| 11 | There are eight one-time-submit copies in seven files, and three ignore every `VkResult` |
| 12 | Nine `make_pool` sites and two raw pools, plus three more raw pools under `src/debug/`. The project's own pattern notes say "object pool: mostly don't", so "leave it" is an honest option |
| 13 | Tunnel roofs already reach `lighting.frag` but only dim the sky and sun. Overpass decks have no roof volume, so stage 1 fixes the tunnel only |
| 18 | All six findings are still open. The audit's suggested fix for VK-27 does not work as written (the TAA history images lack transfer-destination usage). VK-23 cannot be proven on the RTX 3060; it needs a tile-based GPU |
| 19 | The "ping-pong" comment in `WindshieldRainPass.h` is wrong; the code updates then copies. SH-09, SH-19 and SH-26 are still open |
| 23 | `shaders/lighting.frag` near line 476 has a reversed-edge `smoothstep`, the same undefined behaviour as SH-26. Not in the audit |
| 24 | Rain snaps the sun, clarity and exposure in one frame, not only the image-based lighting |
| 26 | 46 hand-placed barrier calls, about 32 per frame. The luminance pyramid uses per-mip layouts that whole-image tracking cannot express |
| 27 | `src/utils/vulkan/Rendering.h` already has `begin_rendering` helpers. 16 render-pass call sites make 21 objects |
| 29 | The player's car uses 7 of the 40 spot-light slots, which limits NPC headlights |

**Names carried between pages.** Later solutions assume earlier ones were built as written: the forward light
block of task 06 (set 0, binding 2), `RenderTargets::tracked()` from task 25, the shared constants header from
task 04. If you solve a task differently, which is the point, expect to adapt the snippets downstream.

## How each task page is laid out

Every task uses the same sections, described in [TEMPLATE.md](TEMPLATE.md): a **Start here** tick box, the goal
in plain words, why it matters, what to measure first, the done-check, four collapsed levels of help, alternatives
with their trade-offs, the design pattern in play, interview nuggets, links (with a **Fundamentals** line first) and
a short, optional "My notes".

## My progress notes

Optional. Dates, surprises, things the workbook got wrong. One line is enough.

-

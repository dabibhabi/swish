## Renderer build from the book (workbook/renderer-build) — 2026-12-13

Decisions (grilled with owner 2026-12-13):
- Spine book: Vulkan 3D Graphics Rendering Cookbook 2e (Kosarevsky), mapped in a Gemini notebook; the other five PDFs in `Resources/` are side references.
- Also follow the official Vulkan tutorials and docs (https://vulkan.org/learn#vulkan-tutorials).
- New track `workbook/renderer-build/`, in the book's chapter order; `workbook/renderer-tour/` stays as a side reference.
- Two sets of pages:
  - Read-only set: triangle to lit model (instance, device, swapchain, frame loop, pipeline, buffers, descriptors, depth, lit mesh). Owner reads, does not implement.
  - Hands-on set: the first three steps in depth (every option, every struct field), then G-buffer, deferred lighting and bloom. Small tasks; full code shown open with line notes; owner retypes it.
- Code home: `workbook/renderer-build/vk/`, own CMake target reusing `src/utils/vulkan` and `shaders/`; `src/renderer` untouched.
- Builds on both Mac (MoltenVK) and Arch (NVIDIA). Subpages explain the GPU differences, where NVIDIA does better, and how to tier quality so Mac looks good and Arch looks better.
- Visuals: Gemini for layman analogy and target-look images only; TikZ/Excalidraw for exact diagrams; motion agents for animated GPU-side pages.
- Glossary: two levels per term (layman, deep dive), same shape as `tasks/renderer-terms-README.md`.
- Kanban: one Kanban-plugin board file (plugin not installed yet; reads as tick boxes without it). Board and `Resources/` are gitignored; track pages stay trackable.
- Gemini upload: spine PDF goes to whichever Google account the Gemini app is signed in to.

- [x] Map the spine book (book-map.md + Gemini notebook)
- [x] Research briefs: Vulkan tutorial/docs, side books
- [x] Read-only set pages
- [x] Hands-on set pages + `vk/` scaffold
- [x] Mac vs Arch subpages + quality tiers
- [x] Two-level glossary
- [x] Diagrams, animated pages, Gemini images
- [x] Kanban board + .gitignore

**Review (2026-12-13):** R1-R9, B1-B6 (34 tasks, 59 code blocks script-checked verbatim against `vk/`), P1-P3, 212-term glossary, 4 web pages (no console errors, canvas renders), `vk/` rebuilt with 0 warnings and all six programs clean under validation. Glossary links qualified as `[[renderer-build/GLOSSARY#...]]` because `docs/GLOSSARY.md` shares the name. MoltenVK deprecation and the `VK_KHR_portability_subset` removal (1.4.370) checked against the MoltenVK README and the Vulkan-Docs ChangeLog. Not checked: b3-b5 window pictures by eye, live resize, anything on Arch, the Break-it outcomes. Comparison-sampler finding filed as workbook task 47. Sync to Arch now sends `vk/`, `web/`, `img/` (done 2026-12-13). Open, ask owner: target-look Gemini image.

## Tiny steps companions — 2026-12-13

Handoff: [handoff-tiny-steps-2026-12-13.md](handoff-tiny-steps-2026-12-13.md). Writer agent `course-step-writer`; checks `tools/docs/check_blocks.py`, `tools/docs/check_coverage.py`.

Decisions (grilled with owner 2026-12-13):
- Step size: the S6 pilot is right as is.
- Voice: warmer and more personal. The professor may say "I" and "we", lightly (about once per task); mostly "you"; no made-up anecdotes. Writers follow the written rule in the handoff, not S6.
- S6 gets its warmer rewrite later (after S7-S10), not before the writers start.
- Order: swish-renderer S7-S10, then renderer-build B1-B9, then rain-lab 01-09. Keep going between tracks; no pause.
- Pipeline: 4 pages in parallel, every gate (writer, specialist + derivation-checker, fixes, verifier, Haiku cold read).
- Builds for `<!-- out -->` on the Mac (`../swish-guide-solutions` worktree for S pages). Never launch Swish.
- One dark PDF per track once its companions pass (reuse `workbook/rain-lab/scripts/build_pdf.py`).

- [x] Pilot `swish-renderer/steps/S6-steps.md`, owner approves step size and voice
- [x] Rewarm S6 pilot in the new voice
- [x] Dark PDF per track (swish-renderer, renderer-build, rain-lab)
- [x] swish-renderer S7-S10 companions, specialist-reviewed
- [x] renderer-build B1-B9 companions, specialist-reviewed
- [x] rain-lab 01-09 companions, maths re-derived
- [x] All 23 pass both checkers, changelog, sync to Arch

## Swish renderer track (workbook/swish-renderer) — 2026-12-13

Decisions (grilled with owner 2026-12-13):
- Own track `workbook/swish-renderer/`, built on renderer-build (shared glossary, web pages); B9 "Next" links it.
- 10x = look, perf and code, each scored; rank by the weighted total (weights stated on the page).
- Full code shown, like B1-B9.
- Codebase exploration: a method page plus live missions in Swish with answers.
- Agents: a workflow page (which agent for which renderer job, how to brief) plus 2-3 recorded real runs on Swish.
- Formats: markdown pages, a dark-mode PDF deep dive and an interactive artifact.
- "Beautiful" is judged against the target image, real LIE/GCP photos and the UE reference look.
- Scores measured on Mac (M3 Max) and Arch (RTX 3060): look 1-5 side by side, GPU ms from Swish's profiler, code = lines/passes/risk.
- Solution code on a side branch `swish-guide/solutions`; master and mac_change untouched.
- Rank about 20 ideas, full code for the top 5. Workbook-covered ideas are solved too; the workbook task links the guide.
- Build all of it now; doc agents in parallel, code agents one at a time.

- [x] Inventory: existing renderer pages, look gaps, books, pass list, agents
- [x] S0 README + BOARD, S1 explore method, S2 missions, S3 agents workflow + runs
- [x] S4 what Swish does now (frame walk), S5 ranked 20 with alternatives
- [x] Top 5 solutions on swish-guide/solutions, measured Mac + Arch, before/after shots
- [x] S6-S10 build pages for the top 5
- [x] PDF deep dive, artifact
- [x] Checks, links, changelog

## Renderer build: shadows (R10, B7-B9) — 2026-12-13

Decisions (grilled with owner 2026-12-13):
- Next build topic after B6 is shadows.
- Three build pages: B7 one directional shadow map + PCF, B8 cascaded shadow maps (atlas, like Swish), B9 PCSS.
- Full code shown, same as B1-B6.
- A read page R10 (shadow maps, bias and acne, PCF, cascade split schemes, PCSS) comes before B7.
- B7 builds manual PCF first, then a `sampler2DShadow` hardware compare, and compares look and cost (feeds workbook task 47).
- B8 explains Swish's near-cascade shadow bug (raising the sun blacks out the near road) with its cause and the fix in full code.
- One animated WebGL2 page: light view, depth map, acne vs bias, PCF kernel, cascade splits, PCSS penumbra.
- Build it now: `vk/` code first and verified on the Mac, then the pages. Arch checks later.

- [x] Diagnose Swish's near-cascade bug (cause + fix) for B8: already fixed. 37d3e79 put the light eye below ground (`center - sunDir`); 8c17065/213e48b flipped it (`GeometryProducer.cpp:179`). B8 tells it as history. Swish has 3 cascades. Confirmed by eye 2026-12-13 on the Mac (debug, GCP, chase camera): at noon (60°) the near road stays lit with clean car, pole and barrier shadows.
- [x] `vk/` b7_shadow, b8_cascades, b9_pcss (solution + start, task markers), verified on the Mac. Arch (RTX 3060) too: 0 warnings, b1-b9 exit 0 with `--frames 3` (no validation layer installed there), fullscreen shots match the Mac
- [x] R10 read page (337 lines, 14 glossary terms, linked from README)
- [x] B7, B8, B9 build pages, verbatim-checked (84 blocks, 0 problems)
- [x] web/shadows.html, tested
- [x] Glossary terms, README/BOARD links, changelog

## Renderer guided tour (workbook/renderer-tour) — 2026-12-12

Decisions (grilled with owner 2026-12-12):
- Home: new side track `workbook/renderer-tour/` (like rain-lab); links into 00-prereq P1-P8, does not repeat them.
- Goal: trace one frame, debug it, then rewrite small pieces by hand; nothing deleted.
- Each stop: real code snippets, 2-3 alternative designs with full code + why Swish chose its one, predict, break it, revert, checkpoint.
- Machine: Mac (MoltenVK); GPU tool = Xcode Metal frame capture.
- Breaking: mostly shader hot reload + ImGui under `make debug`; few C++ breaks; every break is a one-line edit then revert.
- Hand-holding: pages carry everything; owner returns to chat at each checkpoint for quiz/review.
- OOP/ER: ownership map (class + ER diagrams, OOP rules) AND ECS vs OOP stop.
- Overlap with tasks 08-12, 20-22, 25-27: show full alternative code even if it covers those tasks.
- Scope: all stops written in full; owner finishes at own pace.

- [x] T0 Tools: make debug on Mac, Xcode frame capture, hot reload, ImGui, GpuProfiler, validation
- [x] T1 One frame end to end: App loop, drawFrame, PassList.def, present (hand-coded vs ordered list vs render graph)
- [x] T2 Ownership map: App, Renderer, RendererServices, managers, passes, entities (singletons vs service locator vs DI)
- [x] T3 Deferred G-buffer + lighting (forward vs forward+ vs deferred)
- [x] T4 Bloom chain (separable blur vs mip pyramid vs dual Kawase)
- [x] T5 Barriers and sync
- [x] T6 Descriptors and memory
- [x] T7 SSAO / SSR / TAA
- [x] T8 ECS vs OOP
- [x] Track README, link from workbook/README.md, verify every snippet/path/line against code, changelog entry

**Review:** All 9 stops written (about 7,200 lines) with diagrams, a C++ lab (39 cases, solution green, 0 warnings) and 4 WebGPU demos (headless Chrome, no errors; private artifact). Snippets script-checked against the code. Break outcomes are predictions; the owner runs them on the Mac.

## Obsidian wishlist deep dives

- [x] Inspect the vault renderers and current code behind the wishlists.
- [ ] Expand the topic notes with worked examples and implementation experiments.
- [ ] Render diagrams and equations, check navigation, and record results.

## Driving realism research and implementation plan — 2026-12-06

- [x] Agree on scope, priorities, learning approach and success criteria with the owner.
- [x] Research rain, wet driving, highway traffic and police pursuit against primary sources and current Swish code.
- [x] Write phased implementation guidance, math, tests, performance gates and workbook links in the wishlist.
- [x] Verify source and local links; record review and changelog.

**Review:** Checked local links and reviewed representative primary sources; the plan records current center-sampled physics and shader rut mismatch. No runtime, visual or performance measurements were performed.

## Research wishlist — 2026-12-06

- [x] Review workbook, existing wishlist and project priorities.
- [x] Research player feedback and primary technical sources for rain, surfaces, traffic and pursuit.
- [x] Write a scoped wishlist linked to workbook tasks and sources.
- [x] Verify links and document the result in the changelog.

**Review:** Added a sourced wishlist, linked it to existing workbook work, and checked its local links. No implementation or runtime behavior changed. External sources are research references; Reddit opinions are anecdotal.

# Active plan

> Reorganised 2026-09-29. Finished and shipped sections were moved **verbatim** to
> [`archive/2026-06.md`](archive/2026-06.md), [`archive/2026-07.md`](archive/2026-07.md) and
> [`archive/2026-08.md`](archive/2026-08.md) and (2026-11-20 pruning) [`archive/2026-11.md`](archive/2026-11.md);
> open items from them are carried below.
> Checkbox state inside the archive is a **snapshot** and some open boxes there shipped later — the
> "Verify before starting" note at the bottom lists the ones known to be stale. Ground truth for what
> shipped: `git log` and [`CHANGELOG.md`](../CHANGELOG.md). Current user goal:
> [`docs/user-goals/CURRENT.md`](../docs/user-goals/CURRENT.md).

> **Who does what (2026-11-28).** Owner hand-work (GPU/CPU/perf, rigid-body and vehicle dynamics, rain math, the
> math of traffic and police AI) lives in [`workbook/`](../workbook/README.md), tasks 01-29 plus the planned 30-46.
> Everything else is Claude's queue in [`claude-todo.md`](claude-todo.md). This file keeps the detailed plans;
> the two lists say who picks each item up. Stale boxes were ticked on 2026-11-28 with their evidence.

## Visual upgrade toward the meshy-ai-analysis concepts: owner vs AI split (researched 2026-11-28; plan drafted by AI, owner approved saving it)

Source plan: [`docs/concepts/meshy-ai-plan.md`](../docs/concepts/meshy-ai-plan.md) (phases 0-10 + appendix). Concepts: `docs/concepts/meshy-ai-analysis/` (AI edits of saved frames, not specs; keep the mapped scale even where the edit redraws the Unisphere or skyline larger).
Feasible inside the current deferred chain (no new renderer). Plan claims checked in code 2026-11-28: `SWISH_CAMERA`/`SWISH_HELI`/`SWISH_TOD` (`src/core/App/AppInit.cpp:501-511`), F12 capture (`AppInput.cpp:64`), SSR replace debug-only (`shaders/ssr.frag:142`), underbody occlusion (`lighting.frag:191`), god-rays take one `sunUV` (`godrays.frag:30`), `bloom_max`, `emit_tunnel`, `kMaxRoofVolumes = 12`, `m_lens_nits`.
Gaps the plan does not stress: (1) chase concepts need NPC traffic (T1, no code yet) and the police Durango flashing (R10); (2) vehicle-dynamics concept frame was taken at 0 mph, so roll/blur need a moving capture; (3) 174 open audit findings (76 Must Fix), GPU sync ones first; (4) every debug look promoted to release changes release output: intended golden update + changelog.

**Owner (learning goals: GPU/CPU/perf, rain math, rigid-body dynamics).** CLAUDE.md workbook rule applies: AI never implements these.
- [ ] Workbook 01 GPU baseline + 02 validation build, before any visual change (release is near the 60 Hz cap)
- [ ] Frame sync: workbook 08, 09, 15, 18 (audit GPU Must Fix)
- [ ] Workbook 06 light list, 12 descriptor allocator
- [ ] Promote the SSR replace to release (`ssr.frag:142`, plan 1.2) with a golden update
- [ ] Rain chain = plan items: 05 (plan 2.4 rain at night), 07 (4.3 lit streaks), 10 (analytic lamp/headlight cone), 14 (3.1 puddles, height field instead of a mask), 17 (lit spray), 19 (4.1 windshield + airflow wind vector), 23 (4.2 paint beads), 24 (2.3 after-rain)
- [ ] Rigid body from the audit ([`docs/audit/vehicle-physics-and-assets/README.md`](../docs/audit/vehicle-physics-and-assets/README.md)): VP-04 slope normal force + phantom anti-roll lift, VP-05 `RigidBody` double roll, VP-18 grade/banking, VP-22 zero-mass NaN, VP-24 kinematic handoff spike, VP-21 self-aligning torque sign
- [ ] Phase C slip ratio that triggers tyre smoke (AI does the billboard plumbing)
- [ ] Plan phase 10: per-effect GPU budget as AI work lands

**AI (outside the learning goals).**
- [ ] Phase 0 screenshot harness: `SWISH_RAIN`, `SWISH_WEATHER`, `SWISH_SHOT_AT` (capture then quit, reuse F12 path), `config/shots.toml` with the 8 shots, one command on Arch into a dated folder. First, since every later step is judged by it
- [ ] Phase 1 tuning: golden-hour glare split (1.1), bloom threshold + small emissive lamp heads (night and tunnel blobs), clearcoat on paint only (1.3)
- [ ] Assets ahead of each owner task: cloud masks, patch/crack mask, tunnel tiles + grime, concrete stains, window atlas, rain panoramas (2.1); a mask for workbook 14 only if that task asks for one
- [ ] Geometry/shaders: cloud layer gating the sun (2.2), pavement patches + lane wear (3.2-3.4), tunnel fixtures (5), flyover girders + stains (6), facade interior mapping (7), landmark ribs (8), trees + horizon cards (9), Manhattan skyline as a far card
- [ ] Chase shots plumbing: NPC spawn/despawn, pool and draws around the owner's IDM/MOBIL (workbook 35-36), police Durango in the chase (R6 owner check, R10 flashing lenses) driven by the owner's pursuit math (workbook 37), smoke billboard on the spray system fed by the owner's slip number
- [ ] Audit fixes in non-learning areas (world, debug UI, build), docs, changelog

**Order.** 1: AI Phase 0 while owner does 01 + 02. 2: owner sync tasks, AI Phase 1. 3: owner rain chain 05 → 06 → 07 → 10 → 14 with AI assets ahead; AI tunnel/flyover/facades in parallel. 4: owner VP fixes interleaved; AI traffic + police car.

## Car repair: unmarked police Durango SRT Hellcat (proposed 2026-11-27, plan drafted by AI, waiting for the owner's go)

Start point: `assets/durango/durango_hellcat_police-v6.blend` (Meshy body, already rigged: wheels, calipers, steering wheel, needles, wipers, 6 lamps). Work on Arch (Blender 5.3, RTX 3060), outputs in `assets/durango/fable/`, never overwriting v1-v6. Scripts in `tools/car_builder/`.
Measured (`inspect_car.py`, renders in `assets/durango/fable/before/`): body 152,707 triangles with 6,270 open edges and 184 loose fragments (the windshield and front door openings were torn out of the shell); push bar is a melted part of the body; rear windows are painted on; 35 materials (limit 20).
Approach: keep the Meshy shell for the overall shape, replace the broken zones with clean scripted geometry. Honest target: clean and believable at driving distance and from the seat, not a match for a dealer photo.

- [x] R1 Greenhouse (2026-11-27): body rebuilt from the untouched Meshy shell with `tools/car_builder/repair_shell.py`; clean windshield and front door openings, new panes, seal lips, round wheel arches. Output `assets/durango/fable/durango_hellcat_police-v7-fable.blend` and `.glb`, renders in `fable/r1/`. Not yet loaded in Swish. Left over: shell tyre scraps under the sills, mirror bases rough, interior not reviewed.
- [x] R2 Push bar (2026-11-27): no rebuild needed. The blob was damage from the earlier pass; on the untouched shell the bar is a separate, well-shaped piece. `repair_shell.py` now splits it off by connectivity as `PushBar` (one closed shell, 9,386 triangles, satin black, smoothed) and drops loose underbody pieces that reach the ground. Output `fable/durango_hellcat_police-v8-fable.*`, renders `fable/r2/`.
- [x] R3 Wheels and arches (2026-11-27): `tools/car_builder/make_wheels.py` builds tyre (tread, sidewall), twin five-spoke rim, rotor and red caliper per corner; arch lips and new wheel-well tubs; shell wheel-well scraps removed. Output `fable/durango_hellcat_police-v9-fable.*`, renders `fable/r3/`. Not loaded in Swish. Left: thin slivers at the back of the rear arches.
- [x] R4 Police kit (2026-11-27): 22 modules from `fable/police_lights.json` via `tools/car_builder/add_light_modules.py` (visor 8, grille 4, push bar 2, mirrors 2, rear 6), seated by ray cast, named `PoliceLight_*`. Output v12-fable. Unlit: flashing needs engine support. Spotlight kept from v6.
- [ ] R5 Materials: matte white paint as its own material without baked shadows. Merge to 20 done 2026-11-27 (`fable/materials.json`, `merge_materials.py`, output v10-fable, validator passes). Loader fix the same day: untextured materials no longer draw white.
- [x] R5b Interior (2026-11-27): old pillar pieces removed; `make_lining.py` lines the cabin with a copy of the body's own greenhouse faces; seals two-sided and protected. Output v11-fable, built by `fable/build.sh`. Left: small dark slivers at the hood's rear corners (lining under the wing tops), hood facets near the windshield base, gauges hidden behind the wheel from the current eye position. Six failed variants are listed in the changelog.
- [ ] R6 Validator exit 0 (done), load in Swish on Arch (done 2026-11-27: named rig, 49 fps, shots in `fable/swish/`), owner check and a driving test still to do
- [x] R8 Cockpit root cause (2026-11-27): the Meshy shell had a whole interior welded inside `Body`; `strip_interior()` removes 121,941 enclosed faces. Owner's `hellcat-factory-wheel.glb` fitted with `plug_part.py`. Output v15-fable (253,109 triangles, 19 materials). `make_steering_wheel.py` (from scratch) kept as a tool, not used on this car.
- [x] R9 Drives as a Durango (2026-11-27): `car_profiles::durango_hellcat()` (AWD, 8-speed, 710 hp; 0-100 km/h 3.55 s, 289 km/h), dials calibrated (`kGaugeDurango`), owner's new dashboard and enlarged wheel fitted. Output v17-fable. Open: figures marked `[mem]` need a source; needle motion while driving unchecked.
- [x] R12 (2026-11-27) Drive log to SQLite: `[drive]` line once a second (mph, rpm, gear, needle angles, profile) and `scripts/swish_logdb.py`. Steering wheel matched to references: real wheel 381 mm; ours 507 mm, 10 cm nearer the driver, eye 1.38 m, because the generated dashboard's binnacle is about 39 % oversized. Output v18-fable.
- [ ] R10 Sirens (owner asked to look into it 2026-11-27). Found: lamp glow is a 2-bit `lens` id per submesh with one brightness each (`CarEntity::m_lens_nits`), cast light comes from `car_spot_lights`, and Swish has no audio system. Smallest slice: flashing `PoliceLight_*` lenses on a key, no cast light, no sound. Waiting for the owner's go and a choice on sound. Owner 2026-11-28: lenses plus cast light, planned as S2-S3 in [heist-police-chase.md](heist-police-chase.md); sound still waits on an audio system.
- [ ] R11 Console (owner: later).
- [x] R7 `car-repair` skill written 2026-11-27 (`.claude/skills/vehicle/car-repair/SKILL.md`, local): nine steps with a done-test each, a table of what Swish does with a car, a table of mesh-work failures. Listed on three car agents. Still constants in the scripts, not per-car files: window zones (`repair_shell.py`), wheel sizes (`make_wheels.py`), lining limits (`make_lining.py`).

## Car build: Civic Type R EK9, first run of the car agents (decided 2026-11-27, grilling session; plan drafted by AI)

Decisions:
- First car: the existing `assets/cars/2000_honda_civic_type_r_ek9.glb` (54,622 triangles, 27 materials, 854 nodes, no pivots or lamps). It is re-rigged, not built from the blockout.
- Scope: drivable + look pass (paint as its own material, glass, glowing lamp lenses, wheels, trim) + working cockpit.
- Cockpit: steering wheel turns (mesh exists); **new** needle meshes on the painted dials; **new** wiper arms and blades fitted to the glass.
- Physics: real EK9 figures (front-wheel drive, B16B, 5-speed, about 1,050 kg), each number with a cited source.
- Who builds: the car agents, by script files run headless in Blender; no inline Blender code.
- Team: keep the four car agents and add two specialists: a cockpit and instruments agent, and a paint and materials agent. New skills and one new script for re-rigging a downloaded model and merging materials to 20 or fewer.
- Pacing: run without pausing to the first drivable car (rig, materials, export, validator pass), then stop for the owner to load it. Look pass and cockpit come after that check.
- Asset: source is Sketchfab (owner will send the link; the site was down). File names suggest a game-extracted model, unconfirmed. Personal use only: the model and everything built from it stay in git-ignored `assets/cars/`, nothing pushed or published, `assets/CREDITS.md` records "source unconfirmed" until the link arrives.
- Deferred: custom styling after a designer (DDiaz Designs), until the owner sends a link or images.
- Machine: Blender 5.1.2 on the Mac; the owner tests in the app.

- [ ] Two new agents (cockpit, paint and materials) and the new skills. Deferred 2026-11-27 (owner had no preference): not needed for the first drivable car; decide again before the look pass.
- [x] `tools/car_builder/rig_existing.py`: orient, ground, pivots, calipers, lamps, windshield name, material merge
- [x] EK9: brief with sourced figures; re-rig; validator exit 0 (`assets/cars/ek9/`: `ek9.glb`, `rig.json`, `brief.md`, `BUILD.md`, `preview.png`). Open: torque, rev limit and tyre size still need a source before stage 6.
- [x] STOP (passed 2026-11-27: named rig, cabin solid, right-hand seat, steering wheel turns, EK9 profile drives right): owner loads it in Swish and reports the log: `SWISH_CAR=$PWD/assets/cars/ek9/ek9.glb make debug`. Check: `named rig`, four `wheel` lines, no `WHEEL RECOVERY FAILED`, wheels spin and steer, lamps light, the car is right-hand drive.
- [ ] Look pass (exterior)
- [ ] Cockpit: steering wheel (done 2026-11-27, owner checked), needles, wipers
- [x] EK9 `CarProfile` + tests (`car_profiles::civic_ek9()`, front-wheel drive; brought forward at the owner's request). Open: rpm and engine braking still follow the rear axle.
- [ ] CREDITS.md updated when the link arrives

## Project ambition: games research, PDFs, artifact, audit round 5 (decided 2026-11-27, grilling session; plan drafted by AI)

Decisions:
- Pages live in a new `docs/project-ambition/` (index README + one README per topic). The wishlist `docs/nice-to-have/README.md` gets new rows linking there. Existing research (`docs/research/traffic-ai/`, `docs/rain/`, nice-to-have pages, artifacts) is linked and built on, not repeated.
- Six pages: (1) GTA 5/6 traffic, (2) GTA 6 police and chase, (3) Need for Speed Hot Pursuit cinematic chases, (4) Project Cars rain, (5) how GTA 6 holds 30 fps, (6) reviews and Reddit: what players praise and criticise, and what that means for Swish.
- Each page: what the game does (sourced), an educated guess at the maths and code (marked as a guess), then the Swish build path (budget, files, a 1-2 day first slice). No code written; nothing added to the active plan.
- PDFs: one "Project Ambition" deep-dive PDF (LaTeX, chapter per topic) + one dark-mode diagram PDF per topic (5; the reviews page gets none).
- Artifact: one new "Project Ambition" hub, six sections with a small live demo each, built through the motion-pm agent team; links the existing traffic artifacts.
- Ponytail: full code audit as **round 5, new code only** (changes since `94b9a8b`), findings added to `docs/audit/` with new ids.
- Sources: web search plus the owner's Chrome (allowed 2026-11-27) for Reddit and pages that block bots.
- Run mode: one at a time, no parallel burst. Order: traffic, police, chases, rain, 30 fps, reviews; each = research, page, dark PDF. Then deep-dive PDF, artifact, audit.

- [x] 1 Traffic: research, page, dark PDF (also: papers library, Reddit to-do)
- [x] 2 Police: research, page, dark PDF
- [x] 3 Cinematic chases: research, page, dark PDF
- [x] 4 Project Cars rain: research, page, dark PDF (also: context-todo.md for the owner)
- [x] 5 GTA 6 at 30 fps: research, page, dark PDF
- [x] 6 Reviews page
- [x] Index README + wishlist rows + docs index
- [x] Deep-dive PDF (27 pages, docs/project-ambition/deep-dive/)
- [x] Artifact hub (motion-pm): https://claude.ai/artifact/GnNxvwztSNoZCr948tDAeK (private)
- [x] Audit round 5 (6 findings: VR-15, VR-16, BP-21, WC-27, DT-22, DT-23)
- [x] Changelog, sync to Arch (2026-11-27: docs, PDFs, papers, the two fixes; Arch's own code work in progress left on Arch)

## Workbook: interview nuggets, fundamentals, readability, Arch sync (decided 2026-11-27, grilling session; plan drafted by AI)

Decisions:
- Audit: one "Interview nuggets" callout at the end of each of the 12 `docs/audit/<topic>/README.md` (outside the generated nav).
- Nuggets name companies with an NYC base that hire for low-level work: HFT (Jane Street, HRT, Citadel Securities, Jump, Tower, Optiver, DRW), GPU (NVIDIA, AMD), low-level DB/storage (Bloomberg, KX, Cockroach Labs, Materialize, MongoDB, Datadog), plus Anthropic and Google. No game companies. Company facts only with a source; otherwise phrased as "the kind of question a <team> would probe".
- Per task: 2-3 one-line `[!question]` nuggets scattered (Think about it first; end of Hint 3 / Solution; Pitfalls).
- Readability: `[!todo] Start here` box at the top of each task; README gets a first-session walkthrough and a weekly rhythm.
- Links: `workbook/FUNDAMENTALS.md` (study list, exact URLs, DevDocs) and a "Fundamentals" line per task's Resources. Every link checked (browser for bot-blocked sites).
- `workbook/INTERVIEWS.md`: sourced company facts (AI policies, interview emphasis) and why over-reliance on AI fails these interviews.
- AI rule: first-reply nudge on a workbook task adds a one-line interview nugget (CLAUDE.md + memory).
- Arch sync: `scripts/arch/sync_workbook.sh push|pull [-n]`, rsync `--update` (newer wins), `workbook/` + the 12 audit topic READMEs into `arch@archnyc:~/Current_Projects/swish`; run push once.

- [x] INTERVIEWS.md + FUNDAMENTALS.md
- [x] 29 task pages: Start here box, 2-3 nuggets, Fundamentals links
- [x] README first-session + rhythm; TEMPLATE updated
- [x] 12 audit topic nuggets
- [x] CLAUDE.md + memory rule
- [x] sync script + first push
- [x] links verified, changelog

## NPC traffic AI (planned 2026-11-26, grilling session; plan drafted by AI)

Idea doc: [docs/nice-to-have/npc-traffic-ai/README.md](../docs/nice-to-have/npc-traffic-ai/README.md). Showcase (sketch of the behaviour): https://claude.ai/artifact/D4rBLmmjaSbjbQVrknWVEE (private).
Decisions:
- Build order: NPC traffic first, then NFS-realistic police (heat, radar + line of sight, box-in, rolling roadblock, PIT, spikes, helicopter, no rubber-banding), then open world. Exception (owner, 2026-11-28): the police chase runs on an empty road first, S2-S9 of [heist-police-chase.md](heist-police-chase.md); only its finale waits for traffic.
- Physics: hybrid. Kinematic on lane splines far away; switch to full 6-DOF within ~60 m of the player or on contact.
- Personalities: realistic NYC mix (mostly calm; some aggressive: tailgate, weave, brake-check; slow trucks; distracted). Reactions to the player: yield / move right, flash, honk.
- Models: owner sources Sketchfab models; every model gets a credit (author, licence, URL) in a CREDITS file next to the asset; check each licence allows use (CC-BY needs attribution; no NC models if the project is ever shared commercially).
- Density follows time of day (rush hour heavy, midnight sparse) with a slider; tied to the T key.

- [ ] **T1** First slice: 20-40 kinematic cars on the LIE mainline, IDM following + MOBIL lane change, Porsche as placeholder model; spawn/despawn around the player on the treadmill; tests for IDM and lane-change safety.
- [ ] **T2** Personalities + reactions to the player.
- [ ] **T3** Hybrid physics hand-off near the player / on contact.
- [ ] **T4** Sketchfab car models + credits pipeline (owner picks the models).
- [ ] **T5** Density by time of day + slider.

Research (docs/research/traffic-ai/, started 2026-11-26):
- [ ] **R1** Read the games survey (GTA IV/V/VI, NFS, CARLA-style lessons): pick what to copy for spawning, driving styles and wanted/heat.
- [ ] **R2** Read the foundations (IDM, MOBIL, bicycle model, pure pursuit / Stanley, proportional navigation, pursuit-evasion, behaviour trees): settle the equations and parameter ranges for T1-T2.
- [ ] **R3** Read the simulators survey (CARLA Traffic Manager, SUMO, highway-env, datasets): decide reimplement vs embed, and which dataset calibrates the personalities.
- [ ] **R4** Calibrate IDM/MOBIL parameter distributions per personality from highD / NGSIM.

Police pursuit (after traffic):
- [ ] **P1** Heat meter (leaky integrator) + one cruiser with interception steering.
- [ ] **P2** Line of sight / radar detection, search area and cooldown.
- [ ] **P3** Tactics: box-in, rolling roadblock, PIT, spike strips, helicopter.

Open world (after police):
- [ ] **W1** Local street grid from OSM around LIE exits, streamed with the treadmill.
- [ ] **W2** Districts by day and night, pedestrians (light), missions / free roam.

### Traffic research round 2 + docs (decisions from the 2026-11-26 grilling session; plan drafted by AI)

Decisions:
- Scope: run the `HANDOFF_FABLE.md` research and also write the richer READMEs, roadmap and cinematic guide.
- Cinematic covers four parts: traffic as choreography, cameras and replay, look and lens, sound and pacing.
- Artifact: extend the existing Swish Traffic Brain page (same URL), with two new live demos: blind spots with reaction delay, and player-path prediction for interception. Other new sections are text, diagrams and tables.
- Layout: everything under `docs/research/traffic-ai/`. New folders `community/`, `autonomy/`, `brainstorm/`, `roadmap/`, `cinematic/`. The index README is rewritten; `games/`, `foundations/` and `simulators/` get a plain-words opener only.
- Roadmap: ordered milestones that each end in an on-screen demo, with effort in days. New items land here as unchecked proposals.
- Rules kept from the handoff: verify every link, label fact / community observation / reasoning, no engine code, no commits.

- [x] **D1** `community/README.md`: GTA VI and GTA V player evidence and mods.
- [x] **D2** `autonomy/README.md`: Tesla and Waymo detection and prediction, and what transfers to a game.
- [x] **D3** `brainstorm/README.md`: ranked ideas with deep dives, cost, risks and a 1-2 day first step.
- [x] **D4** `roadmap/README.md`: milestones with demos; proposals added to this file.
- [x] **D5** `cinematic/README.md`: the four-part cinematic guide.
- [x] **D6** Index README rewrite + plain-words openers on the three existing surveys.
- [x] **D7** Extend the Swish Traffic Brain artifact (new sections + two demos).
- [x] **D8** Changelog entry + index refresh.

Review (2026-11-26): D1-D7 done; the artifact was republished at the same URL (version 2). Limits: Reddit and
GTAForums could not be read, so the GTA VI traffic evidence is one forum plus reviews; Tesla talk videos were read
only through write-ups; the two new demos were checked in a browser once at one width; nothing was run in Swish.
Open conflict for the owner: [community/](../docs/research/traffic-ai/community/README.md) recommends knowledge
icons where [games/](../docs/research/traffic-ai/games/README.md) recommends vision cones.

Proposals from the roadmap ([docs/research/traffic-ai/roadmap/README.md](../docs/research/traffic-ai/roadmap/README.md));
not approved, effort is an estimate:
- [ ] **A0** Groundwork before T1 (2-3 days): lane index and lateral offset on `CorridorNetwork::place()`, per-lane sorted NPC arrays, many draw entries from the one Porsche mesh, a traffic update that runs with no renderer.
- [ ] **A1+** Inside T1: brake lamps from IDM acceleration; a stuck-car watchdog; a headless 10-minute run with hard gates (no collisions, no negative speed).
- [ ] **A2+** Inside T2, in this order: turn signals (new light fields) with signal-wait-recheck; the player forecast drawn as a ghost; view cones and the delayed-state buffer; anger number in the debug view. Brake checks stay off.
- [ ] **A8** Drama director: log the tension value first, decide after seeing the plot.
- [ ] **B1** Photo mode (1-2 days): pause, free camera around the car, PNG capture. Needs no traffic.
- [ ] **B2** Film look (2-4 days): motion-blur preset, vignette, grain, letterbox, spring-follow chase camera.
- [ ] **B3** Pose replay (3-5 days; NPC part needs T1). **B4** Offline render to frames (2-3 days). **B5** Camera director (3-5 days).
- [ ] **C1** Audio library choice + engine and road sound (4-6 days). **C2** Pass-bys and horns (needs T1/T2). **C3** Sirens and radio (needs P1).
- [ ] **R5** Realism score histograms against NGSIM, then highD, once R4 has reference data.

## Workbook: rain + renderer redo, by hand (decided 2026-11-26, grilling session; plan drafted by AI)

**The checklist lives in [workbook/README.md](../workbook/README.md).** Tick boxes there, not here.

Decisions:
- Scope: rain steps RN1-RN12 plus a renderer foundations redo (tools, frame correctness, resource plumbing, patterns and managers, deep redo). 29 tasks.
- The owner implements every task by hand. READMEs only: no stubs, no hidden tests.
- Location: `workbook/` at the repo root (allowlisted in `scripts/check_root.sh`), one folder and README per task.
- Each task: goal, why, measure first, done-check, four collapsed help levels (where to look, approach, snippet, full solution), alternatives with trade-offs, the pattern in play, links. Solutions are written from reading the code and are not compiled.
- AI rule (in `CLAUDE.md`): never refuse; first remind that hints, solution and links exist and give the next hint; full answer on a second ask.
- Code goes into the real renderer, one piece at a time, on a branch. Order: one interleaved path, rain leads.
- Design patterns are a thread through the tasks: builder (20), factory and strategy (21), entity manager (22), plus RAII, single source of truth and state machines where they apply.

Review (2026-11-27): all 29 task pages are written and pass a structure check (template sections in order, four help levels, labels, no dead links). No solution was compiled or run. The writers found places where the code disagrees with the plan and with the audit; they are listed in the workbook index under "What the code said back". New unlisted bug: reversed-edge `smoothstep` near `shaders/lighting.frag:476` (page 23).

## Rain next: RN1-RN12 (proposed 2026-11-26; plan drafted by AI, not approved)

Owner priority: "it's called Swish for a reason". Guide: [docs/rain/guide/README.md](../docs/rain/guide/README.md)
and the 36-page PDF beside it. Effort is an estimate. Check every step at rain 0 and 1.0, day and night, on Arch.
Stale note: the "Rain round 3 ... not started" heading further down is out of date; P1-P4 shipped.

- [ ] **RN0** Fill the per-pass GPU table at rain 0 and rain 1 (the baseline for everything below).
- [ ] **RN1** Night rain sky (scale the overcast HDRI by time of day); fog tied to rain rate, not road wetness. 1-2 days.
- [ ] **RN2** Lit streaks: ambient cube + 4-8 nearest lights per vertex with a forward-scattering phase function. 1-2 days.
- [ ] **RN3** Roof map (bake from the corridor first): no rain, wetness, ripples or windshield drops under decks and in the tunnel. 2-4 days.
- [ ] **RN4** Depth-aware rain glow in the bloom combine; headlight cone meshes. 1-2 days.
- [ ] **RN5** Height-field puddles (crown, ruts, patches) feeding the shared mask for shading, SSR and `WetGrip.h`. 2-3 days.
- [ ] **RN6** Splashes in release: true road height, lit, roof-gated; wheel-in-puddle burst. 2-3 days.
- [ ] **RN7** Lit soft spray; four wheel emitters in release. 1-2 days.
- [ ] **RN8** Windshield: skip when dry, true ping-pong, mip blur behind water, wiper film and streaks. 3-4 days.
- [ ] **RN9** Side glass; moving beads and runs on paint. 3-5 days.
- [ ] **RN10** Varying rain rate; cross-fade the IBL with the sky; lightning. 2-3 days.
- [ ] **RN11** Rain sound (needs C1 audio). 3-5 days.
- [ ] **RN12** Traffic coupling: NPC plumes, spray on the player's glass, headlights in rain (needs T1). 3-5 days.
- [ ] **RN-docs** Bring `docs/rain/README.md`, `Tunables.def` comments and the `SpraySystem.cpp` comment in line with the code (list in the guide README, section 2).

Replay and drone camera (proposed 2026-11-26; refines B3-B5; [docs/research/traffic-ai/replay/README.md](../docs/research/traffic-ai/replay/README.md)):
- [ ] **RP1** Camera rig model (target, place, aim, lens as data); spring follow on Chase. 2-3 days.
- [ ] **RP2** Pose ring at 30 Hz (5 min, about 19 MB) and instant replay with scrub. 3-4 days.
- [ ] **RP3** Trackside cameras auto-placed on gantries, overpasses and lamps. 3-4 days.
- [ ] **RP4** Drone: assisted follow / orbit / flyby, manual flight in replay, leash, push-out. 3-4 days.
- [ ] **RP5** NPCs and police in the recording; target cycling (needs T1; police part needs P1). 3-5 days.
- [ ] **RP6** Timeline with markers and a sidecar edit file. 4-6 days.
- [ ] **RP7** Frame export for ffmpeg. 2-3 days.
- [ ] **RP8** Follow-me director (safe shot set while driving, full set in replay). 4-6 days.

## Realism pass (planned 2026-11-26, grilling session after the Linux visual pass; plan drafted by AI)

Findings: [docs/audit/visual-realism/README.md](../docs/audit/visual-realism/README.md) (`VR-01`-`VR-12`). Linux debug build: 565/565 tests pass.
Decisions: promote proven debug features to release (each one an intended golden update + changelog); quality over fps; release starts on the procedural sky at golden hour. Order: artifacts first, then world content, then the car look, then image quality (except mips + aniso, which go into batch 1).

- [x] **Batch 1 (artifacts)** — done 2026-11-26, Arch 565/539 green, write-up [docs/audit/fixes/README.md](../docs/audit/fixes/README.md). VR-03/VR-05 real cause = composite contrast crush; VR-07 = ozone spectrum (MS term dropped). Mac goldens still to refresh (intended).
  Original scope: B1-B3 items above; `VR-01` lamps emissive; `VR-02` bloom extract cap; `VR-03` normal-offset bias per cascade; `VR-04` linear-space mips in all builds + 16x anisotropic; `VR-05` ground bounce + ground albedo for the lower sky (no floor); `VR-06` 4000 K LED lamps; `VR-07` twilight multiple scattering; `VR-08` SSR gated to road/wet in all builds (car uses IBL).
- [x] **Batch 2 (world)** — done 2026-11-26 (Arch 570/544 green; fixes 12-15 in docs/audit/fixes/README.md; debug-gated, release promotion in batch 4): `QN-05` LIC viaduct + cut; `VR-10` procedural city blocks by district; `VR-11` low-poly tree meshes + card far LOD; `VR-12` shader window grid for glass + CC0 facade textures for brick/concrete.
- [x] **Batch 3 (car)** — done 2026-11-26 (fixes 16-18: metallic paint + full clearcoat, smooth shadow edge + analytic contact AO, sky multi-scatter lift x2 + S-curve contrast, 15 deg brake cone; mostly debug-gated): glossy showroom: clearcoat + IBL, flakes on, lit red tails/brake, soft contact shadow under the car.
- [x] **Batch 4 (release promotion / image quality, `VR-09`):** done 2026-11-26 (fixes 19-20; Arch 571/545 green): procedural sky + TOD (golden hour) in release, SSAO, PCSS + cascade blend, TAA (on in both builds), wet-road sheen, lamps, wide bloom, the full world (LIE bake, Queens network, city, trees, facades, street lamps). Open: re-test SSAA scale with TAA on (`FV` row), SSR swap (`FV-34`).
- [x] Gates per item: Linux `snap.sh` before/after shots at the same spawn/TOD, `make test-debug`, changelog, finding marked fixed + `make audit-nav`. *(shipped, checked 2026-11-28: batches 1-4 done, changelog 2026-11-26 4A/4B)*

## Owner visual bugs B1-B3 (planned 2026-11-26, grilling session; plan drafted by AI)

Source: [docs/audit/Add more to Audit.md](../docs/audit/Add%20more%20to%20Audit.md). Order: cheap first. Code agents one at a time; owner does the in-app checks after each.

- [x] **CL-04** choppy turning: drop the 60 Hz `sleep_until` in [App.cpp](../src/core/App/App.cpp) under FIFO; vsync paces the loop (owner display 144 Hz: today frames alternate 13.9 / 20.8 ms). Owner then A/Bs `carKeyAssist = 0`; move the assist into physics substeps only if turns still judder.
- [x] **VP-07** lamps detached: all of it. Glass, windshield, spot-light beams, wiper rain frame and steering gizmo use the body matrix (`get_model_matrix() * m_body_attitude`).
- [x] **VP-25** lamp smear (screenshot was `make debug`): after VP-07, owner re-checks with TAA + motion blur on; if the smear remains, draw lens glass into the velocity pass and set `emissiveNits` on glass draw calls.
- [x] **QN-04** tunnel grass: lift the ground over the tube (pavement band ~1.5 m above the ceiling) instead of skipping tube stations in [CorridorGround.cpp:74](../src/scene/Corridor/CorridorGround.cpp).
- [x] **QN-05** LIE profile (done 2026-11-26: profile rows + re-bake; walls/piers deferred as FV-12/FV-13): LIC viaduct 21st St to Van Dam St (c 1.09-1.53 mi) at ~9 m deck (toml value, measure later); hold the cut level from Greenpoint Ave to the BQE (c 1.55-1.80 mi) with retaining walls like ref E2; LIE stays under the BQE. Re-bake LIE + network; intended golden update + changelog.
- [x] Gates per item: `make test-debug`, release goldens untouched unless intended (QN-05), changelog entry, mark the finding fixed in its audit README, `make audit-nav`. *(shipped, checked 2026-11-28: CL-04, VP-07, VP-25, QN-04, QN-05 all ticked)*

## Audit round 4: deep bug hunt (planned 2026-11-25, grilling session; plan drafted by AI)

Decisions:
- Scope: 5 new areas (core loop/input/timing, Queens network 94b9a8b, car assist + pedal ramps 99d5fc7,
  renderer tools: FrameCapture/GpuProfiler/ShaderHotReload/LightingLab/TextureManager, `src/utils` math)
  + re-dig the 6 audited areas for missed bugs. Skip anything already in the 153 findings.
- Types: correctness (crash, UB, race, NaN/Inf, wrong formula/unit/sign, off-by-one) + perf bugs caused by
  a coding mistake. No dead-code, file-split or hygiene items.
- Proof: exact quoted lines + math checked by a scratchpad script or standalone C++ repro. Nothing added to
  the repo; agents never launch the app.
- Layout: one new `docs/audit/<area>/README.md` per new area (new ID prefixes); re-dig finds appended to the
  matching old README with the next ID (e.g. `VK-32`). Same format as rounds 1-3, neon TikZ palette.
- Audit only: fix snippets in the README, no `src/` / `shaders/` edits.
- Agents: 8 read-only research agents in parallel (5 new areas + 3 re-dig), then main session verifies.
- Index: add 5 rows, update counts and overview diagram, re-rank Top 20 across old + new.

- [x] Run 8 research agents
- [x] Verify Must Fix findings against code (RT-01, VK-32, SH-38, QN-02/03 read in source; QN-01 rests on the agent's asset repro)
- [x] Write/append READMEs, compile every TikZ block (28/28 compile, neon palette only)
- [x] Update `docs/audit/README.md` index + Top 20

Review (2026-11-25): 24 new findings (5 Must, 12 Should, 7 Nice), total 177. New: CL-01/03, QN-01..03,
CA-01..03, RT-01..03, UM-01, VK-32..34, SH-38..41, VP-24, WC-26, DT-20/21, BP-19. CL-02 withdrawn
(duplicate of BP-06). Repro programs live only in the session scratchpad. Not seen in the running app;
owner checks pending, especially WC-26 (fix is medium confidence).
Linux check (2026-11-25, Arch x86_64): all repros reproduce (`scratch/audit-round4-repro/run_repros.sh`); suite is
558/560 (GCC debug), 533/535 (clang Release), 558/560 (clang debug), failing only the arm64-bound goldens -> filed
BP-20 (also: CI dies at the LunarG step on ubuntu-26.04 and never runs ctest). Linux `build/` cache points at
`/home/arch/home/swish`, so `make test` there needs `rm -rf build` first.
- [x] BP-20 fixed (2026-11-25, uncommitted): arm64-only float goldens, ctest SKIP_RETURN_CODE 4, CI Vulkan jobs on
  ubuntu-24.04. Green on Mac (535/560, goldens compared) and Arch (560/535/560, goldens skipped). CI unverified until pushed.

## Perf: cut invisible GPU/CPU work (planned 2026-11-21, grilling session; plan drafted by AI)

Full write-up with code, math and alternatives: [`perf-todo.md`](perf-todo.md). Trigger: the fan runs loud under `make debug`. Two static audits were done; nothing was built or profiled.
**Step 0 (owner, in the app):** record `GpuProfiler` per-pass ms, plus the swapchain extent and refresh rate from the
startup log, before any change. Repeat after each item.

Decisions (owner, 2026-11-21):

- Build focus: `make debug` first; release is also checked.
- Frame cap: 60 fps with vsync.
- Quality bar: no visible change. Every cut gets an A/B toggle. Release stays byte-identical unless signed off.
- SSAA: keep 2.0 as the default and add a live 1.0/1.25/1.5/2.0 A/B. The owner picks the new default by eye.
- Sky: bake a sky-view LUT when time of day or weather changes (sun disc and stars stay per pixel); toggle back to the raymarch for A/B.
- SSR: half render resolution and skip when dry, with a full-res toggle.
- God-rays: gate on `sunLux == 0` (bug fix: rain means no god-ray source).

Items, ranked by expected saving:

- [ ] **P1** SSAA A/B: `kRenderScale = 2.0` ([PostProcessManager.h:229](../src/renderer/PostProcessManager/PostProcessManager.h)) shades 4x the Retina panel pixels (~24 MP maximized). Already wired: F3 cycles 1.0/1.5/2.0, plus the panel slider. Owner A/B, then pick the default.
- [x] **P2** 60 fps limiter in `App::run` ([App.cpp:93](../src/core/App/App.cpp)), because FIFO = 120 on ProMotion ([Swapchain.cpp:123](../src/renderer/Swapchain/Swapchain.cpp)). Sleep while iconified or invisible (`glfwWaitEventsTimeout(0.1)`, reset `last_frame_time`).
- [ ] **P3** Windshield at rain 0: skip `record_wetness_update` + `record_scene_snapshot` ([WindshieldRainPass.cpp:140](../src/renderer/WindshieldRainPass/WindshieldRainPass.cpp)) once rain = 0 and the lens is dry. Ping-pong the wetness images instead of `vkCmdCopyImage`. ~185-570 MB/frame of copies.
- [ ] **P4** Sun off: skip `record_shadow` when `sunLux == 0` ([GeometryProducer.cpp:101](../src/renderer/GeometryProducer/GeometryProducer.cpp)); in `lighting.frag:556-626` wrap the shadow block in `if (sunScale > 0.0)` (uniform branch). Debug defaults to rain 1.0, so this applies at startup.
- [ ] **P5** Per-cascade shadow cull: test each caster's sphere against the 4 side planes of `m_cascadeVP[k]` (`extract_frustum_planes`, skip the near plane). Today every caster within 600 m goes into all 3 cascades.
- [ ] **P6** Sky-view LUT ([atmosphere.glsl:22](../shaders/common/atmosphere.glsl), [lighting.frag:377](../shaders/lighting.frag)): 20x6 steps per sky pixel per frame, doubled with the moon. Bake on the same dirty flag as `maybe_rebake_ibl`. Toggle back to the raymarch.
- [ ] **P7** SSR: half render resolution + CPU skip when `wetness < 0.02` ([SsrPass.cpp:32](../src/renderer/Passes/SsrPass.cpp), [ssr.frag:101](../shaders/ssr.frag)); also apply the wet-only gate in debug. Full-res toggle.
- [ ] **P8** God-rays: skip when `sunLux == 0` ([GodRaysPass.cpp:57](../src/renderer/Passes/GodRaysPass.cpp)). 48 taps at half res.
- [ ] **P9** SSAO blur: separable H+V (10 taps) instead of 5x5 (25 taps with `exp`) ([ao_blur.frag:22](../shaders/ao_blur.frag)).
- [ ] **P10** CPU: skip `vkCmdBindDescriptorSets` when the material is unchanged ([SceneGeometry.cpp:128](../src/renderer/SceneGeometry/SceneGeometry.cpp)); skip ImGui `begin_frame` while the panel is hidden ([Renderer_Frame.cpp:128](../src/renderer/Renderer/Renderer_Frame.cpp)).
- [ ] Gates after each item: `make test-debug`, release goldens untouched, changelog entry, owner A/B in the app.

Not a problem (checked): corridor is uploaded once, no per-frame `vkQueueWaitIdle`, 2 frames in flight with a blocking fence, profiler readback without waits, physics 1 step (release) / 240 Hz (debug), rain/spray simulated on the GPU and gated at 0, IBL rebakes only on change, bloom 1/4 res, DoF/TAA/velocity off.

## Queens network: BQE + GCP + Van Wyck / Clearview / Cross Island (planned 2026-11-21, grilling session; plan drafted by AI)

Extends the shipped LIE corridor (`8c17065`) into a small Queens road network. Plan confirmed by the owner on 2026-11-21; nothing built yet. Next step: N0. The LIE locked decisions above still hold (debug-first, release byte-identical until sign-off, traffic out, one code agent at a time, owner tests in the app), except where a decision below overrides them.

Code facts this plan builds on (checked 2026-11-21):

- The corridor is one road. `CorridorAlignment` is one station table with an `(s, t)` frame ([CorridorAlignment.h:74](../src/scene/Corridor/CorridorAlignment.h)). Every `CorridorPath` is a band whose lateral offset is a function of the LIE's `s` ([CorridorRamps.h:14](../src/scene/Corridor/CorridorRamps.h)). `CorridorDriver` tracks a single `m_station` ([CorridorDriver.h:98](../src/scene/Corridor/CorridorDriver.h)). There is no graph and no junction concept.
- The asset blocks are EXIT, DIST, SRVR, SURF and XING ([CorridorAsset.h:196](../src/scene/Corridor/CorridorAsset.h)). The debug build loads `lie_corridor_full.bin` and release loads `lie_corridor.bin` ([AppInit.cpp:150](../src/core/App/AppInit.cpp)).
- No OSM mainline data exists yet for the GCP, BQE, Van Wyck, Clearview or Cross Island. The LIE extract has them only as ramp `destination` tags.
- The HUD feed is one route polyline ([HudFeed.h:23](../src/debug/HudFeed.h)).
- Reusable props: `nj_profile()` ([CorridorEdges.h:25](../src/scene/Corridor/CorridorEdges.h)), the attenuator colour, the end boards and the W1-8 chevron (`tools/sign_corridor.py`). There are no cones, drums or ROAD CLOSED signs yet.

Decisions (owner, 2026-11-21):

1. **Network: the Queens loop plus a ladder.**
   - The BQE runs from exit 17 north to the GCP in Astoria.
   - The GCP runs from Astoria past LaGuardia, crosses the LIE at exit 22, and continues parallel to the LIE to the Nassau line.
   - Rungs between the LIE and the GCP: Van Wyck (22 to Kew Gardens), Clearview (27) and Cross Island (31).
   - Every outer end is a work zone: BQE south of 17, GCP west at the RFK approach, GCP east at the Nassau line, Van Wyck south of Kew Gardens, Clearview north (Throgs Neck) and south (Hillside), and Cross Island north and south.
2. **Dead ends use a work-zone taper.** The sequence is ROAD WORK AHEAD and LANE CLOSED signs at 1500 ft and 500 ft, a cone taper that merges the lanes, then a full-width jersey-barrier wall with ROAD CLOSED boards and a flashing arrow board. A U-turn gap in the median lets the car drive back.
3. **The Van Wyck is a road of its own.** It is a second rung from exit 22 to Kew Gardens, with real junctions at both ends.
4. **One alignment per road.** Each road (GCP, BQE, Van Wyck, Clearview, Cross Island) is baked as its own `CorridorAlignment` by the same tool and asset format. A junction table links `(road, s)` pairs. The driver tracks road id plus `s` and hands off at connector ramps. Lane counts, widths and ramp shapes are measured from Google Maps aerials and Street View (Chrome) for the compact version.
5. **Per-link compression fit.** Each road is split at its junctions. Junction points are placed through the LIE `(s, lateral)` warp. Each link's real OSM shape is fitted between its two junctions with a rotate plus scale of about 1.7:1. The 500 m curvature floor applies.
6. **Every junction has its real layout:** flyovers, loops, the stacked ramps at exit 22 and the Kew Gardens interchange. These replace the LIE diamonds at exits 17, 22, 27 and 31. This overrides "ramps lead only to service roads" for freeway-to-freeway movements.
7. **Ramp shapes come from OSM, checked against photos.** The tool fetches the `motorway_link` ways at each junction and warps them with the per-link fit. Ramp ends snap to the two roads, and levels come from the OSM `layer` and `bridge` tags. Each ramp is checked and hand-fixed against Google Maps. This needs a new free-path type: a world-space spline with height that joins two alignments.
8. **Local exits on the new roads are signed but closed.** They get real gores and exit signs. Each ramp ends in a short work zone after the gore, with an EXIT CLOSED board.
9. **Look: reuse the kits and add landmarks.**
   - The same builders run per alignment. A per-road table sets lanes (from OSM), median type, lamp kit, bridge style and parkway or Interstate signs, measured from Street View. Scenery uses the Queens district kit. Bridges and elevation come from OSM and USGS, as on the LIE.
   - Landmarks: the GCP gas station by the 188th St exit, the bridge over the Cross Island Pkwy, the Astoria and Jamaica underpasses, the LaGuardia edge, Citi Field, the Kew Gardens interchange and the Throgs Neck view. Each one is verified in N0.
10. **HUD and minimap draw all roads, with the current road lit.** The minimap draws every alignment and junction ramp, with the current road brighter. The HUD adds the road name (LIE / GCP / BQE / I-678 / I-295 / CIP) and the next exit or junction on that road. A debug panel adds a "jump to road" teleport.
11. **Thin slice first.** The build order is below. Each phase ends drivable in `make debug`.
12. **Road to the horizon past each wall.** Past every work-zone wall, an undrivable road mesh continues to the far plane with district scenery beside it, so the world never looks cut off.

Agent defaults (not owner calls; change if wrong):

- Assets: one `.bin` per road in the existing format, debug-only (`<road>_full.bin`), plus a `JNCT` block or a small network file for the junction table. Release loads nothing new.
- Surface choice where roads overlap in plan view at different heights: stay on the current road's piece, and switch only through a ramp handoff (a height-continuity rule, not nearest-`xz`).
- Data: back up `data/osm/` before every fetch, and never overwrite `lie_i495.osm.xml`.

Order (one code agent at a time; gates after each item: `make test-debug`, `make check`, changelog in `docs/changelog/2026-11.md`, tuning notes in `docs/corridor/tuning-notes.md`, architecture in `docs/endless-road.md`, owner check in the app):

- [x] **N0** Reference sheet `docs/queens-network-reference/`: per road, the lanes, median, barrier, lamps, bridge styles and sign type. Per junction, an aerial layout sketch. Per landmark (decision 9), a note. Uses the Chrome connector, Google Maps aerials and Street View. Saved photos must be CC-licensed; otherwise save links and measurements only. *(shipped, checked 2026-11-28: docs/queens-network-reference/ roads/landmarks/workzone + photos exist)*
- [x] **N1** Multi-road bake in `tools/lie_corridor.py`: done 2026-11-21 as `tools/queens_network.py` (imports lie_corridor). 5 road assets + `queens_network_full.bin` (9 junctions, 9 walls, 293 ramps). Warp never folds (det = f >= 0.18). Worst junction miss 0.018 m. LIE assets byte-identical. See [tuning notes](../docs/corridor/tuning-notes.md#n1-queens-network-bake).
  - Per-road `[roads.<id>]` config (ref regex, bbox, ends).
  - Fetch the mainline and `motorway_link` ways.
  - Place the junctions through the LIE warp.
  - Per-link rotate-and-scale fit with the curvature floor.
  - Elevation from USGS plus OSM `layer` and `bridge` tags.
  - Write `<road>_full.bin` and the junction table.
  - Checks: link endpoints meet their junctions within 0.5 m; minimum radius at least 500 m except real tight curves; the LIE asset is unchanged byte for byte.
- [x] **N2a** Network runtime: done 2026-11-21. `CorridorNetwork` (6 alignments + 293 free-path ramps), roads built per alignment, driver tracks road id + `s` with the height-continuity handoff, "jump to road" teleport, unit tests (handoff continuity, overpass, never held). See [tuning notes](../docs/corridor/tuning-notes.md#n2a-queens-network-runtime).
- [x] **N2b** Work-zone kit: cones, drums, signs, arrow board, barrier wall, U-turn gap, and the horizon tail (roads are built to their data ends for now; the car stops at each wall).
  Done 2026-11-22 (debug): MUTCD freeway closure at all 9 walls (signs 1,000 / 2,500 / 5,140 ft, $L = WS$ per closed lane, Type C boards flashing, drivable median U-turn gap, R11-2 barricades, sand barrels, 32 in TCB wall), unpainted tail + extrusion, `exit_closure` for N6, `SWISH_SPAWN` / `SWISH_CAMERA`; 370 draws; Van Wyck north and Clearview north transitions squeezed (k 0.21 / 0.50). See [tuning notes](../docs/corridor/tuning-notes.md#n2b-work-zones).
- [x] **N3** First drivable slice: the BQE from exit 17 to a temporary work zone short of Astoria. The real LIE x BQE junction replaces the exit 17 diamond. A work zone south of 17. Drive the loop between the LIE and the BQE in both directions.
  Done 2026-11-22 (debug), scope widened by the coordinator to the Astoria Y (the GCP west wall already let the car reach it): BQE viaduct / LIRR trench / viaduct from roads.md (structures, NJ median, concrete deck, 23 OSM overpasses), real LIE x BQE ramps (whole OSM chains, 16 ft clearance, one-way and fork handoffs; diamonds 16 / 17 gone), the east Y leg, BQE guide signs and gores, LIE exit 17 signs, sliders `net_pier_m` / `net_wall_above_m` / `net_signs`. Missing: BQE SB to LIE EB (no OSM chain). See [endless-road.md](../docs/endless-road.md#bqe-and-its-junctions-n3-2026-11-22) and the [tuning notes](../docs/corridor/tuning-notes.md#n3-bqe-and-its-junctions).
- [x] **N4** GCP: from the RFK work zone to the Nassau-line work zone. Junctions with the BQE (which replaces the N3 temporary end) and with the LIE at exit 22 (which replaces the diamond). The loop closes.
  Done 2026-11-22 (debug): exit 22 cloverleaf from OSM (junction-wide link fetch, the Horace Harding service-road C/D folded into the LIE, slip ramps dropped, T-merges split, LIE frame kept at real scale near the crossing; diamond 22 gone; 21 ramps, 7 of 8 movements), the GCP and its C/D in a trench under a new LIE girder bridge (`kNetUnder`, GCP drops 5.08 m), parkway profile (lon rows: Briarwood trench; NJ median, 2 / 8 ft shoulders, 39 overpasses, Jewel Ave / 69th Rd stone arches), ramp clearance one side per crossing + verge lift, parkway signs (GCP trailblazer, EXIT 10 / EXIT 4, LIE exit 22 panels), loop test both ways, slider `net_under_blend_m`. The Astoria Y had no temporary end to remove. Missing: BQE SB to LIE EB and LIE EB to GCP EB (no OSM chain). See [endless-road.md](../docs/endless-road.md#gcp-and-its-junctions-n4-2026-11-22) and the [tuning notes](../docs/corridor/tuning-notes.md#n4-gcp-and-its-junctions).
- [x] **N5** Rungs: Van Wyck (exit 22 to Kew Gardens, plus the Kew Gardens junction and its south work zone), Clearview (exit 27 x GCP, work zones north and south) and Cross Island (exit 31 x GCP, work zones north and south). This replaces the diamonds at 27 and 31.
  Done 2026-11-22 (debug): the rungs' LIE junctions from OSM (junction-wide link fetch at `lie_vw` / `lie_clearview` / `lie_cip`, the Van Wyck's Horace Harding C/D folded into the LIE, signed secondary connectors as links; diamonds 26-28 and 31 gone; LIE x VW 3, LIE x Clearview 8 (full cloverleaf), LIE x CIP 4 movements), Kew Gardens (GCP EB to VW SB, VW NB to GCP WB: all OSM has), the Clearview stack (6), GCP x CIP (10, GCP WB to CIP fixed by pins past half way and hand-off by end); the Van Wyck viaduct over the LIE (D4 crossing owned), the Clearview and CIP under new LIE girder bridges (a rung under the trench floor rises to it); rung GRND (viaducts, NJ median), structures spanning any road below, 56 rung overpasses; 12 boards + 9 gores (Interstate VW / Clearview, parkway CIP, GCP 13 / 21 / 23, LIE 27 / 31); N4 leftovers: shoulder sinks 62 to 0 (shoulder lift, slider `net_hug_ease_m`), clearance 0 short at every junction (8 rounds with headroom and re-welds), LIE EB to GCP EB pinned, BQE SB to LIE EB still no OSM chain; handoff test LIE - rung - GCP and back for all three (the Van Wyck via its south work-zone gap). Open: ramp grades next to pins and welds (54-93 % over 12 m, N7). See [endless-road.md](../docs/endless-road.md#the-rungs-van-wyck-clearview-cross-island-n5-2026-11-22) and the [tuning notes](../docs/corridor/tuning-notes.md#n5-the-rungs-van-wyck-clearview-cross-island).
- [x] **N6** Closed local exits on the new roads (gore, exit sign, EXIT CLOSED work zone), plus guide signs and gantries per road from the N0 table (parkway or Interstate).
  Done 2026-11-22 (debug): step 0, the N5 ramp grades: a grade-limited profile solve (difference constraints on the weld graph: pins, welds, 16 ft clearance and shoulders kept), 233 ramps, 210 at or under 8 %, 22 at 8.2-10.6 % (tight compact junctions), one LIE x CIP pair 19.9 % (was 51.7 %, open); 34 baked stubs for local exits (BQE 8, GCP 21, VW 1, Clearview 1, CIP 3) plus junction dead ends closed at runtime (48 off the roads, 15 fork branches), N2b `exit_closure` kit, car held 9 m before the barricades with no hand-off past them; every exit on the five roads signed (`kNetExits`: advance boards by the D3 collapse rule with the D3 distance strip, exit-direction sign with arrow strip, gore sign, EXIT CLOSED plaque), BQE / Van Wyck / Clearview on trusses, GCP / CIP on roadside posts; 37 boards + 27 gores (kit atlas 2048 x 7104, old cells pixel-identical); sliders `net_max_grade`, `wz_exit_gore_m`; network 4,329 draws, 60 fps on Arch. Open: the LIE x CIP pair grade, ramp pin stretches ~10 cm under the grass verge (a seam from above, N7), entrances from local streets not closed. See [endless-road.md](../docs/endless-road.md#ramp-grades-closed-local-exits-and-guide-signs-per-road-n6-2026-11-22) and the [tuning notes](../docs/corridor/tuning-notes.md#n6-ramp-grades-closed-local-exits-guide-signs-per-road).
- [x] **N7** Look per road: surfaces, medians, edges, lamps, bridges and the Queens kit from the per-road table.
  Done 2026-11-22 (debug): per-road `look` rows in the toml (real lat / lon ranges: LIE D5 kit by exit number, lamp, edge, pavement) baked into a `LOOK` block (BQE trench and GCP west concrete); `CorridorNetwork::dress` puts the D5 kits (Maspeth, Calvary headstones over New Calvary, Queens walk-ups, Flushing Meadows, Alley Pond woods, Nassau), lamps (median twins BQE / GCP / CIP, roadside singles VW / Clearview), W-beam (parks, woods) and GCP sound walls on all five roads and their horizon tails; one network ground (`CorridorGround`: DEM blend held between 1V:2H cut and fill slopes of every at-grade pavement, 16 m near the network, 96 m to the far plane) replaces the void, the floating verges and the junction slabs; verges cut where a ramp rides over them (no N6 seam); trees 12 m off other pavement (the LIE's too); viaduct and ramp soffits faced down (`emit_strip` had them up: shaded from the sky only), lit by the D4 ground bounce, no shader change; LIE x CIP pair 19.9 % to 10.8 % with parkway headroom (12.5 ft), 17 ramps over 8 %; slider `net_dress`; network 5,630 draws, 55-60 fps on Arch. Open: pavement under wide decks stays in the LIE's sky-only shadow (near-black on dark asphalt; a deck-occlusion term is an owner call), no water at the bays, entrances from local streets not closed. See [endless-road.md](../docs/endless-road.md#look-per-road-network-ground-and-soffits-n7-2026-11-22) and the [tuning notes](../docs/corridor/tuning-notes.md#n7-look-per-road-network-ground-soffits-lie-x-cip-grade).
- [x] **N8** Landmarks from decision 9.
  Done 2026-11-22 (debug): `landmarks` rows in the toml (kind, road, real lat / lon) baked into a network `LMRK` block (compact s + real lateral, road assets byte-identical); `CorridorNetLandmarks.cpp`: Cunningham Park gas station left of the GCP eastbound lanes (canopy, pumps, stone kiosk, generic brand, self-lit LED price sign, two canopy spots), D4 stone arches on the GCP's faces over the CIP, Astoria Blvd elevated station over the 31st St bridge at the GCP west wall, Jamaica Yard plate-girder bridge on granite piers (replaces the yard-lead decks), LaGuardia wall and chain-link, both runways with lights, Terminal B, the tower and jets, Citi Field and Arthur Ashe bowls with light towers, light-blue girders under the Kew Gardens ramps, the Throgs Neck as a far segment (skyline rule, 1 km, 3x legibility scale); buildings slide clear of compaction-moved ramps (Citi Field 120 m); tree keep-out, sightline fans, airfield; sliders `net_landmarks`, `lm_sign_nits`, `lm_far_scale` (live); network 5,675 draws, 47-52 fps on Arch. Open: the Throgs Neck enlargement (owner call), no Flushing Bay water, Terminal B is a plain box, the gas station is not in the median (the compact GCP has none). See [endless-road.md](../docs/endless-road.md#landmarks-on-the-network-n8-2026-11-22) and the [tuning notes](../docs/corridor/tuning-notes.md#n8-landmarks-decision-9).
- [x] **N9** HUD and minimap for all roads (decision 10).
  Done 2026-11-22 (debug): off the LIE the strip shows the road (I-278 / I-678 / I-295 shield tab, name, signed direction from the toml bearing: BQE E, GCP E, rungs S), the next exit ahead inside the walls (green, or orange EXIT n CLOSED by the N6 rule, `net_exit_site`), real miles, ROAD ENDS within `hud_road_ends_mi` of a wall, on a ramp TO + landing road and direction or EXIT CLOSED, district from the road asset (Queens); LIE strip unchanged; minimap draws all six roads and every ramp, the current piece lit, network framing (QUEENS) off the LIE so the GCP stays readable, car arrow at its true position; "Jump to road" buttons in the Corridor panel (no jump key existed); `SWISH_SPAWN=ramp<k>,u`; `remote_shot.sh` parks the cursor off the shot (`hl.dsp.cursor.move`); 6 unit tests ([test_net_hud.cpp](../tests/test_net_hud.cpp)); `make test-debug` 560 / `make test` 535; 41-56 fps on Arch. Open: a ramp fork names its first live branch, minimap lines not rebuilt after a network rebuild. See [endless-road.md](../docs/endless-road.md#hud-and-minimap-on-every-road-n9-2026-11-22) and the [tuning notes](../docs/corridor/tuning-notes.md#n9-hud-and-minimap-on-every-road).

Risks:

1. Overlapping roads at different heights break the single-surface assumption in `CorridorBounds`. N2 must test handoffs at every junction.
2. Real-layout junctions on warped OSM links can kink at the fit seams. N1 checks the radius per ramp, and Google Maps is the tie-break.
3. Draw calls: five more roads plus horizon tails may push past the 30 fps floor at dense Queens spots. Record `GpuProfiler` numbers per phase.
4. The shared branch has many uncommitted files from other tasks (perf, `App.cpp`).

## LIE full route + 6-DOF physics + real road (planned 2026-11-20, grilling session; plan drafted by AI)

Reference sheet: [`docs/lie-reference/README.md`](../docs/lie-reference/README.md). Status: **phase A done; B1-B5a and B5c built (6-DOF still off by default). Open in B: B5b, B5d, B6, B7. Then C.** Tuning notes: [`docs/corridor/tuning-notes.md`](../docs/corridor/tuning-notes.md).

Decisions (owner, 2026-11-20):

- Route: Queens-Midtown Tunnel to Riverhead (exit 73), about 30 scene miles. Real OSM centreline and lane counts.
- Compression: tunnel to exit 49 stays as built (31.2 real mi -> 18 mi). Exits 49-73 (about 40 real mi) get about 12 mi (3.3:1); length is cut from straights first so curves keep a highway radius.
- Elevation: real USGS 3DEP terrain along the centreline, smoothed, plus bridge/tunnel heights from OSM tags.
- Exits: every exit is drivable. Ramps lead only to the parallel service roads and back. East of exit 64, where no real service road exists, a fictional tree-lined one is invented.
- Ends: drive the tunnel interior, emerge at the plaza; Riverhead ends at the CR-58 merge with a turnaround.
- Physics: finish the 6-DOF rigid chassis with per-wheel tyres. Feel: sim-cade, keyboard first, ABS and traction control on by default.
- Surface: real LIE variety per stretch (concrete slabs, fresh/patched asphalt), wheel paths, sealant, worn paint, rumble strips, reflectors.
- Scenery: three procedural kits (Queens urban, Nassau suburban, Suffolk pine), skyline billboard. No OSM building footprints.
- Detail: 12 hand-checked landmarks; the other exits get generated signs and a standard interchange.
- References: Street View links and notes only; saved photos must be CC-licensed.
- Gating: everything debug-first (`make debug`); release stays byte-identical until the owner signs off each phase.
- Out: traffic, manual shifting, scripted time/weather (conditions stay player-set).

Decisions, round 2 (owner, 2026-11-20):

- Who builds: agents, **one code item at a time, in order, no parallel code agents** (parallel is for research only). Run until done or the limit is hit. Work is organised by track (A-D).
- Every item ships: debug sliders in `Tunables.def`, tuning notes, and an architecture write-up with university slide references (`docs/<topic>/`).
- Research on the real LIE uses the Chrome connector and other machine tools.
- HOV lane (about exits 32-64): diamond symbols, double-white buffer, gap openings from OSM; freely drivable.
- Service roads: two-lane one-way each side; cross streets are dead-end stubs with cycling traffic lights as props; crossing only at each exit's overpass or underpass.
- Collision: slide along barriers and walls with friction and speed loss; no damage; grass drivable but slow and bumpy.
- Performance floor: 30 fps at the densest Queens spot; record `GpuProfiler` numbers per phase.
- HUD: speed, gear, next exit number/name/distance, town, plus a small route minimap that does not distract (edge-anchored, low contrast, no animation).
- Physics extras in: aero downforce with active rear spoiler, road bumps fed to the suspension, skid marks and tyre smoke.
- Branch: stay on `bug/fix-camera-ownership`, uncommitted, no commits unless asked.
- Verification: for this plan agents may launch `make debug` and take window-only screenshots. Simple unit tests only; complex tests go to the queue in [`upcoming-tests.md`](upcoming-tests.md) for the owner.

Order (each phase ends drivable; owner checks in the app, agents run unit tests only):

**A. Route data**
- [x] **A1** (done 2026-11-20: 70.41 real mi chain, ramps in the extract, frame pinned) Widen the bbox to Riverhead in `config/lie_corridor.toml`, `fetch --force` + `net --force` in `tools/lie_corridor.py`. Check: exit 73 junction present.
- [x] **A2** (done 2026-11-20: two-zone solve, 29.999 mi, tightest curve still the real 99 m; west differs from the August bake by up to 6.6 m because the old OSM cache was overwritten) Piecewise compression: keep the west anchors, add east anchors (53, 62, 64, 68, 73). Check: west stations unchanged to 1 mm (`tests/test_corridor.cpp`), total length 30 mi +/- 0.5; minimum curve radius test for 70 mph.
- [x] **A3** (done 2026-11-20: USGS cache, profile 5.00 % / 0.59 m/s², asset v2 as debug-only `lie_corridor_full.bin`; release asset restored) Elevation bake: sample 3DEP per station, low-pass, clamp grade to 6%, vertical-curve fit; add `y` and bank to the station record; bump the asset version in `CorridorAsset.h` and the packer together. Check: max grade and max vertical acceleration at 70 mph in a test.
- [x] **A4** (done 2026-11-20: 108 exits with sign text, 3 districts, trailing blocks, `next_exit` / `district_at`, debug log readout) Exit table block in the asset: number, name, destinations, side, district tag per station. Names come from the OSM `motorway_link` `destination` tags, with a hand table for gaps.
- [x] **A5** (done 2026-11-20: mesh, lamps and car height follow grade and bank in debug; car does not pitch or roll until B4) `CorridorScene` sweeps with grade and bank; the bicycle car follows road height (stop-gap until B).

**B. Physics (debug toggle, bicycle stays the default)**
- [x] **B1** (done 2026-11-20: equal slices of at most 1/240 s instead of an accumulator, debug slider `carSubstepHz`) Fixed 1/240 s substep with accumulator for both models. Check: same result at 30 and 144 fps.
- [x] **B2** (done 2026-11-20) Wheel-spin state per wheel, slip ratio, brake and drive torque at the wheel.
- [x] **B3** (done 2026-11-20: similarity-method magic formula, load-sensitive) Combined-slip tyre (Pacejka magic formula, load-sensitive peak), replacing the linear clamp. Check: peak then fall-off, friction-ellipse test.
- [x] **B4** (done 2026-11-20: anti-roll bars, sloped ground plane per wheel; static split test) Suspension forces feed tyre load (spring, damper, anti-roll bars); raycast per wheel against the corridor surface. Check: static corner weights match the 911 39/61 split.
- [x] **B5** (done 2026-11-20: ABS, traction control, engine braking; engine inertia not modelled) Real ABS and traction control acting on wheel torque; engine braking and inertia.
- [x] **B5a** (done 2026-11-20: axle loads at 150 mph not tested) Aero: speed-squared downforce front/rear, active spoiler above a set speed. Check: axle loads at 150 mph.
- [ ] **B5b** Road bumps: slab joints, rumble strips and patches as a height signal under each wheel (from the D1 material id; stub profile until D1).
- [x] **B5c** (done 2026-11-20 for walls; grass drag not done) Wall contact: push-out plus friction impulse; grass rolling resistance and bump noise.
- [ ] **B5d** Skid marks and tyre smoke from per-wheel slip.
- [ ] **B6** Keyboard feel pass: speed-sensitive steer filter, counter-steer assist, throttle ramp. Check: lift-off oversteer is catchable on arrow keys.
  - 2026-11-21 (debug-only, AI): counter-steer assist + pedal ramps built ([realism-ideas.md](realism-ideas.md) A1/A2); 6-DOF path ungated and always substeps at 240 Hz (A0). Release unchanged. Owner check in the app pending.
- [ ] **B7** Owner A/B against the bicycle, then flip the default. Tuning notes in `docs/wheels/tuning-notes.md`.

**C. Exits and service roads**
- [x] **C1** Port ramp and service-road generators from the retired `RoadScene`/treadmill to corridor frames; delete the unused originals once ported.
  Grilled 2026-11-20: (1) copy `generate_exit_ramp` / `generate_service_roads` / `generate_crossover` into Corridor; keep `RoadScene` (golden mesh test + lighting lab use it), delete in a later item. (2) Furniture stays with D2-D4. (3) Procedural ramps sized from `RoadParams`; no asset format change. (4) Output = free sweep functions over an s-range + lateral offset, unit tests on frame/height, one debug-only demo placement at a slider-chosen s. (5) Service road y = `surface_y(s)` + tunable dy (default 0), smoothstep blend along the ramp, bank 0. (6) Emit into the segment's MeshBuilder; split ramps at segment edges. Not drivable until C3. Release byte-identical.
  Done 2026-11-20: `src/scene/Corridor/CorridorRamps.{h,cpp}` (one smoothstep path type for ramp, service road, crossover), debug demo in the "Corridor" panel, 4 unit tests; originals kept (deletion deferred as grilled).
- [x] **C2** Standard diamond from the exit table: off-ramp, service road segment, on-ramp, overpass for the crossroad. Fictional service road east of exit 64.
  Grilled 2026-11-20: (1) every exit record gets the same diamond template (off-ramp at its station, crossroad, on-ramp after). (2) Crossroad = plain box deck + road strip, piers at median and edges; D4 restyles. (3) Service roads are real continuous marginal roads, not per-exit stubs: extents from a new Overpass fetch of the service-road ways (back up `data/osm/` first, separate file) baked into a new optional asset block; exit-number rule fills gaps and the fictional stretch east of 64. Direction, lanes and grade per research (pending).
  C2a done 2026-11-20: `fetch_srvr` -> `data/osm/lie_service_roads.json` (512 ways; backup in `data/osm_backup_2026-11-20/`), bake merges per side (gap < 150 m), lanes = median OSM 1..3, rule fill Queens + east to exit 68; `SRVR` block in `lie_corridor_full.bin`, `CorridorAlignment::service_roads()`. EB 6 osm + 2 rule, WB 5 osm + 2 rule. Nothing drawn yet. Next: C2b geometry.
  C2b done 2026-11-21: `CorridorDiamonds.{h,cpp}` + `corridor_crossroads` / `corridor_diamond_paths`; 30 crossroads (58 exit numbers, 900 m spacing), mainline dip `CorridorAlignment::dip` (6.5 m, 350 m half), service roads with curbs and MUTCD paint, 4 ramps each with gore chevrons, crossroad deck/parapets/piers/crosswalks; demo sliders retired. Found: `lighting.frag` treats depth < 1e-4 as sky = nothing drawn past ~100 m (not fixed, owner call).
- [x] **C3** Drivable surface query covers ramps and service roads; barriers elsewhere.
  Done 2026-11-21: `CorridorSurface.h` (`drive_surface` / `drive_spans` over mainline, ramps, service roads, crossroad run) drives the clamp and height for both car models; dead-end hold; slider `corridorDriveOff`; driven lane-ramp-SR-cross-ramp-lane (bicycle + 6-DOF); 13 cm seam step at ramp starts on 5-6 % banks (C2b mesh trait).
- [x] **C3a** Service-road cross-street stubs with prop traffic lights; HOV buffer, diamonds and gaps.
  Done 2026-11-21: 90 m stubs past each service road (crest hides the end, walks, apron, stop bars), Long Island span-wire signals with a fixed two-phase lens cycle, HOV exits 32-64 with double-white buffer, broken access zones and 1,000 ft diamonds; +679 draws (+2.7 %); stubs not drivable.
- [x] **C3b** HUD strip and route minimap (2D, debug build first). Done 2026-11-21: second ImGui context drawn after Composite; speed/district/piece/next exit + route or 2 km minimap; H key; viewed in app.
- [x] **C4** Tunnel interior and plaza; Riverhead turnaround.
  Done 2026-11-21: drive starts 1.08 km inside the Queens-Midtown tube (white tile with blue and gold stripes, own lights, roof sky occlusion, tube EV floor), portal with cover, widened plaza with gantry and U-turn opening; Riverhead lane drop, splitter and fictional roundabout to WB; both drivable; ring not driven in the app.

**D. Looks**
- [x] **D0** Fill the 12 landmark notes and save CC photos with credits (reference sheet template). Done 2026-11-21: 12 notes (5 partial), corridor-wide kit, 15 CC photos; Street View unvisited.
- [x] **D1** Surface: per-stretch material id in the asset; concrete slab joints, wheel-path polish (promote the debug ruts shader), sealant, worn paint, rumble strips, reflectors. Wire the unused `Asphalt012`/`Concrete012` sets.
  Done 2026-11-21 (debug): `[surface]` toml -> `SURF` block -> `CorridorAlignment::surface_at`; concrete east of exit 64, asphalt grades guessed; `shaders/common/pavement.glsl`; six `surface_*` sliders; [docs/surface/](../docs/surface/README.md). B5b can read `surface_at` now.
- [x] **D2** Edges: sloped Jersey barrier profile, guardrail, sound walls, embankments in place of the flat grass plane.
  Done 2026-11-21 (debug): 32 in NJ median with toe clamp; wide grass median + cable east of exit 64 (carriageways part); W-beam pier shields; Nassau brick sound walls (9, 13.2 km); ditch + rounded cut; debug mip chain; [CorridorEdges.h](../src/scene/Corridor/CorridorEdges.h).
- [x] **D3** Signs: `tools/sign_generator.py` reads the exit table; overhead gantries at 1 mile, 1/2 mile and the gore; mile markers. Unblocks L8.3 retroreflective signs.
  Done 2026-11-21 (debug): `tools/sign_corridor.py` atlases (Overpass OFL) + `CorridorSigns.{h,cpp}`; 119 gantries (real-mile distances, collapse rule), 60 gore signs, 493 mile markers, exit 73 boards filled; +186 draws; westbound faces and night retro not viewed.
- [x] **D4** Overpasses at every crossing from OSM bridge tags; three girder styles. Done 2026-11-21: 145 OSM crossings (XING block), 38 bridges kept after the crossroad merge (steel, concrete, Sagtikos stone arch, LIRR through-girder, 15 LIE-over), 30 crossroad decks restyled; debug CSM light-side fix + ground bounce; 512 / 487 tests.
- [x] **D5** District kits and skyline billboard; lamps per district. Done 2026-11-21: 13 kits by exit number (lamps, trees, buildings), Queens median twins + outer, Nassau/west Suffolk shoulder shoebox/cobra, none east of 64; far ground; Midtown card scaled about the camera; draws 23,840 → 8,674 (lamps batched); 515 / 490 tests.
- [x] **D6** Hand-detail the 12 landmarks from the notes. Done 2026-11-21: Unisphere + NYS Pavilion (sightline wedge), QMT vent tower, Queens gantry removed, Calvary headstones, stone exit 31 deck, 5 boards (county line, HOV, Great Neck, 62N), Melville street trees, pine-oak kit; landmark exits 17 / 39 / 44 keep their diamonds; draws 8,674 → 8,710; 516 / 491 tests.

Gates after each item: `make test-debug`, `make check`, changelog in `docs/changelog/2026-11.md`, tuning notes for B and D1.

Risks: (1) Work shares a branch with about 40 uncommitted files from other tasks; a bad item cannot be reverted cleanly. (2) About 70 drivable interchanges is the largest item; C2 must be one generator, not hand work. (3) Asset format change must keep the Python packer and `CorridorAsset.h` byte-identical.

## Renderer roadmap: R7-R10 + E1-E5 (planned 2026-11-01, branch `bug/fix-camera-ownership`)

Source: [`renderer-next-steps-README.md`](renderer-next-steps-README.md) plus the grilling session on 2026-11-01. The owner writes the code. Manual checks: [`upcoming-tests.md`](upcoming-tests.md). The visual guide is a private artifact with the same checklist.

Decisions:

- Scope: E1-E5 plus four small Renderer-class fixes. FrameInputs struct, geometry passthrough removal, header diet and the minimize `waitEvents` loop are out.
- No new unit tests now; candidates are listed in `upcoming-tests.md`.
- E3 acquire timeout: log once, then skip. E4: title bar, both builds (intended release change). E5: `.tmp` + `rename`.

Order:

- [x] **R7** Assert `m_window` at the top of `recreateSwapchain()`; keep the pointer (no `Window&` member). (done)
- [x] **R8** `cleanup()`: device block under `if (m_device && m_device->getDevice())`, `m_device.reset()`, then `m_context->cleanup()` guarded on `getInstance()` and `m_context.reset()`. `~Renderer` calls `cleanup()`. (fixed 2026-11-20: the committed half-step reset m_device before using it; teardown now device-users -> device -> instance; clean exit code 0 in both builds)
- [x] **R9** `cleanup()` and `recreateSwapchain()` call `wait_for_idle()` instead of `vkDeviceWaitIdle`. (done)
- [x] **R10** Split `init_passes(bool)` into `init_passes()` / `resize_passes()` with `pass_init_ctx(const RendererServices&)`. The ctx holds a reference, so keep `svc` local in the caller. (done 2026-11-20: callers switched, old overload removed)
- [x] **E1 measure** Time load / idle-wait / bake in `IBLManager::set_hdri` (:368) and `bakeFromHdri` (:426). (done 2026-11-20: load ~20 ms, idle wait ~0.05 ms, bake ~120-140 ms -> the bake dominates; [IBL] log line now prints all three)
- [x] **E5** Atomic pipeline cache write in `Device::savePipelineCache` (:196). (done 2026-11-20: .tmp + std::filesystem::rename)
- [x] **E3** Fence: 5 s, throw. Acquire: 5 s, log once and skip, checked before the `is_presentable` throw. (done 2026-11-20)
- [x] **E4** fps in the title bar from `glfwGetTime()` in `App::run`; `frame_delta` untouched. (done 2026-11-20: title "swish  |  N fps", 0.5 s window)
- [x] **E1 fix** Option A pre-staged (roughness-0 early return in `ibl_prefilter.frag`; regenerate the `.spv` golden on purpose). B/C/D if the load dominates. (option A done 2026-11-20: roughness-0 early return, bake 140 -> 132 ms, ~6 %; the hitch needs B/C/D = async or frame-split bake, see L2.4)
- [ ] **E2** Measure fence vs acquire, then pick A/B/C/D; feel test.
- [ ] Gates after each item; changelog in `docs/changelog/2026-11.md` (R1-R6, R7-R10, one per E item).

## Rain impact splashes, burn-style phases (planned 2026-11-20, debug-only)

Source: the technique behind the "burn to Gaussians" effect in `willeastcott/splat-walk` (studied, not copied: the repo has no licence). That effect evaluates a stateless per-instance phase function (rest data + stable hash + time since event) each frame, packs the phase weights into one `uint` and lets the fragment shader choose between gaussian, outline ring and dot. Here, the same idea draws rain impact splashes on the road. This closes todo A2 (see "Open items by area").

Decisions (grilling 2026-11-20):

- First slice: rain impact splashes. Tire-spray droplets, puddle bow wave, dust and smoke come later.
- No 3D Gaussian splat renderer: Swish scenes are meshes.
- Impact point: an analytic road plane. No depth-buffer hits, so no splashes on the hood or roof yet.
- Run it in the vertex shader inside `RainSystem`: a second instanced draw. No compute pass, no new buffers, no new pass in `PassList.def`.
- Phases: an expanding crown ring outline on the road, then 2-4 hashed droplet dots on short ballistic arcs. No impact flash.
- Debug-only: the draw and its tunables live under `#ifdef SWISH_DEBUG_UI`. Release output stays byte-identical. Promote to release after the owner's app check.
- Blend: additive like the rain streaks. Brightness scales with sun and ambient from the camera UBO.
- Event slots (burn's origin + time uniforms): not now. They arrive with the puddle-hit slice.

Design note found while planning: `rain.vert` wraps drops in a box centred on the camera, so a drop never "lands". A splash derived from a drop would slide with the car. Splashes therefore come from their own field. It is a grid snapped to world coordinates around the camera. Each cell fires at hashed times with period $P$ and offset $h_0 P$, so splashes stay fixed in the world. Visual sync with the individual streaks is not needed: nobody can follow one drop.

$$t_{\text{local}} = \operatorname{fract}\!\left(\frac{t}{P} + h_0\right) P, \qquad \text{ring radius } r(t_{\text{local}}) = r_{\max}\left(1 - e^{-t_{\text{local}}/\tau}\right)$$

Steps:

- [x] **S1** Check that `tests/golden/release_spv.sha256` (34 pinned files) ignores unlisted `.spv` files. Result (2026-11-20): the check is `shasum -a 256 -c` over the listed files only (no ctest). A probe `.spv` added to `build/shaders/` still exits 0, so the new `rain_splash.*.spv` needs no glob filter. The release build will compile and package two unused `.spv` files, and the executable stays the same.
- [x] **S2** Road height near the camera. Done without plumbing: `FrameUpdate::carPosition.y` plus the `road_offset` tunable (spray treats carPosition as ground level too). Values go in a 64 B push block, not a UBO. shortcut: plane is flat around the car, so ramps and interchanges will be slightly off; upgrade to depth-buffer hits later.
- [x] **S3** Tunables in `src/debug/Tunables.def` (one group): cell size, density scale (× rain intensity), period, ring max radius, ring τ, ring band width, droplet count, droplet speed, droplet size, brightness. Defaults must give zero splashes at intensity 0.
- [x] **S4** `shaders/rain_splash.vert`: `gl_InstanceIndex` maps to a cell and a sub-instance (0 = ring quad lying flat on the road, 1-4 = droplet billboards). Hash the cell's world coordinate for spawn chance, phase offset and droplet directions. Compute the phase weights and pack ring, dot, fade and spare as 4 bytes into one `flat uint`. Drop dead instances to a degenerate position (as `spray.vert` does).
- [x] **S5** `shaders/rain_splash.frag`: unpack the weights. The ring is a thin band at the expanding radius, anti-aliased with `fwidth`. A dot is a hard disc with a soft edge. Output is additive and scaled by sun and ambient.
- [x] **S6** `RainSystem`: add a second pipeline (same blend and depth state as the rain streaks) and `vkCmdDraw(6, cells × 5)` with no vertex buffer, all under `#ifdef SWISH_DEBUG_UI`. Use `vkx` builders and keep push constants 16-byte aligned.
- [ ] **S7** (owner, in the app) Measure GPU time with the existing `GpuProfiler` (`Rain` pass), with splashes on and off. Agents do not launch the app.
- [x] **S8** Gates: `make test`, `make test-debug`, `make format-check`, `make check`. Release `.spv` goldens unchanged.
- [x] **S9** Changelog entry in `docs/changelog/2026-11.md`, then `python3 scripts/changelog_index.py`.
- [ ] **Owner check in the app** (`make debug`): at rain 0 there are no splashes. At rain 1.0 the ring and droplets show on the road. Splashes stay put while the car drives. They are dim at night. Window resize still works.

### Rain round 3: wet road + rain sky (grilling 2026-11-20, not started)

Decisions:

- Priority: the wet road comes first. Traffic tail lights and cabin exposure come later.
- Scope: debug-only (`SWISH_DEBUG_UI`), so the release output stays byte-identical. Promote after the owner's sign-off.
- Road features, all four:
  1. Procedural rain ripples (Lagarde-style ring normals in puddles and the water film, scaled by rain intensity, no texture).
  2. Wheel-track ruts (darker, glossier water bands where tyres run in each lane).
  3. Reflection tuning (SSR plus wet Fresnel, so lane lines and the sky reflect).
  4. Lekner–Dorf wet darkening $A_w = 1 - \frac{(1-R_1)(1-A)}{1-pA}$, with $R_1 \approx 0.02$ and $p \approx 0.475$.
- Rain sky: use the HDRI path with rain coupling. That means fog, clarity 0, EV shift and sun off, the same as the procedural path. Fix the weather preset overriding the chosen HDRI (rain loaded Quarry Cloudy).
- Rain HDRI: Misty Morning (`kloofendal_misty_morning_puresky_2k`) by default. It is selectable live in the debug HDRI combo.
- Light rain (0.35): any rain switches to the overcast HDRI. Fog, gloss and ripples scale with wetness.
- References: the owner's 5 photos plus Google Images captures in `scratch/rain-refs/` (gitignored, never committed). From them:
  - head- and tail-light reflections stretch into long vertical streaks;
  - the road reads mid-to-light grey because it reflects the sky;
  - bright impact sparkle covers the whole surface;
  - concrete jersey barriers line the road.
- Verification: the agent runs the debug build and takes window-only screenshots (the owner allowed Mac control, 2026-11-20). Rain is checked at 0, 0.35 and 1.0.
- **After EVERY phase** (owner, 2026-11-20): append a section to [`docs/rain/tuning-notes.md`](../docs/rain/tuning-notes.md). Each section covers:
  - every knob the phase added or changed, with its default, its safe range, and what moving it does;
  - the formula behind it, in LaTeX;
  - the university slides, course notes or papers it rests on, with links and an opened/unverified mark;
  - the screenshots taken.
  The goal is that the owner can fine-tune with precision without re-reading the code. A phase is not done until its notes are in.

Phases (each ends with its tuning-notes section):

- [x] **P1** (2026-11-20) Rain-coupled HDRI sky: Misty Morning on any rain; fog / clarity / EV / sun-off on the HDRI path; fix the preset overriding the chosen HDRI.
- [x] **P1b** (2026-11-20) Tweaks: wetness latch (fixes dark noon after rain), 20 s sky fade-in, Kloofendal Overcast + Storm Sky added, HDRI comparison.
- [x] **UI1** (owner, 2026-11-20; done same day: Roboto 17 px HiDPI, high-contrast linear style, full-window panel) Debug ImGui panel ("Swish Lighting Controls" window) is thin and hard to read: bigger font / HiDPI scale, higher-contrast style, wider window. Same for the debug viewer.
- [x] **P2** (2026-11-20; root cause of the black road was an SSAO normal-sign bug) Lekner–Dorf wet darkening plus reflection tuning (SSR, wet Fresnel).
- [x] **P2b** (2026-11-20) SSR first step 8 m -> 0.4 m (debug) + normal fix, SSAO radius 1000, splash brightness 0.35.
- [x] **P2c** (2026-11-20) Analytic car-underbody sky visibility (8 cosine rays + mirror ray vs car box).
- [x] **P2d** (2026-11-20) SSR swaps the env reflection via HDR alpha; car-occluded reflections mirror the body (k_car 0.45).
- [x] **P3** (2026-11-20) Wheel-track ruts (corridor lanes 1-3; subtle under uniform overcast, strongest against lights/structure).
- [x] **P4** (2026-11-20) Procedural rain ripples on puddles + rut water (analytic wave packets, no texture).

Later slices (not planned yet): tire-spray droplets with the same shape switch (CURRENT.md issue 2), puddle hits / bow wave with event slots, dust and smoke (needs sort or OIT plus lighting).

## Lighting: time-of-day presets on physical units (planned 2026-11-14)

Source: codebase survey plus the grilling session on 2026-11-14. Goal: a realistic 18-mile compact LIE with the
1995 911 Carrera RS (993), lit by PBR at any time of day. Golden hour is the first preset to sign off.
This section replaces the scattered lighting items further down (car lights S5, "Rendering / lighting" list, feature
table rows 6 and 7); those stay in place for history.

Decisions:

- **Presets:** dawn, morning, noon, golden hour, evening, midnight. Chosen in `config/*.toml` for release; switchable live in the debug UI.
- **Sky:** procedural, with an IBL rebake on preset switch. The HDRI path stays as a debug-UI option only.
- **Units:** physical. Sun in lux, local lights in lumens, exposure in EV100 with auto-exposure.
- **Night lights:** headlights, tail and brake lights, expressway street lamps, retroreflective signs and lane markings.
- **Local shadows:** both headlights plus the nearest 2 to 4 street lamps.
- **Wet road:** dry first; every preset is re-verified at rain 0 and 1.0 in the last phase.
- **Release:** features leave the `SWISH_DEBUG_UI` gate phase by phase. Each promotion regenerates the `.spv` golden on purpose and gets its own changelog entry.
- **Corridor:** stays 18 miles (`config/lie_corridor.toml:63`). **Car:** already the 993 (`config/car.toml:17`).

Scaffold (2026-11-14, second grilling round): the owner implements; Claude scaffolded stubs, hidden tests and one
short chapter per phase. Start at [`docs/tutorials/lighting/00-index.md`](../docs/tutorials/lighting/00-index.md)
and open only the chapter for the phase you are on.

- **Stubs** (bodies are `TODO(learning Lx)`, nothing in the app includes them yet):
[`Photometry.h`](../src/utils/light/Photometry.h) (L1, L5, L6), [`ShadowFit.h`](../src/utils/light/ShadowFit.h) (L3, L7),
[`TimeOfDay.h`](../src/scene/TimeOfDay/TimeOfDay.h) (L0.7, L2), [`CorridorLamps.h`](../src/scene/Corridor/CorridorLamps.h) (L6),
[`config/time_of_day.toml`](../config/time_of_day.toml) (L2.3, not loaded yet).
- **Hidden tests** (`[.learning][lighting]`, skipped by `make test`): `build/tests/utils/swish_utils_tests "[learning][lighting]"`
and `build/tests/swish_tests "[learning][lighting]"`. Drop `.learning` from a phase's tags when it passes.
- **GLSL** snippets are in the chapters only; no shader file was touched.
- **Sky model (L2.1): decided**, Hillaire LUT sky. **Emissive (L5.1): decided**, one scalar in a free G-buffer alpha
(`gbuffer.frag:110-111`), glow colour = albedo; check the target format first.

Gate after every phase: `make test` + `make test-debug` green, 0 warnings, `make check`, changelog in
`docs/changelog/2026-11.md`, and an owner check in the app (agents run unit tests only and hand over a checklist).

### L0: fix structural bugs before tuning anything

- [x] **L0.1** Sun colour is added to the unshadowed ambient term (`lighting.frag:445`), so shadows cannot go dark. Remove it from ambient.
- [x] **L0.2** Ambient diffuse ignores `kD` and uses `(1 - metallic*0.5)` (`lighting.frag:448`), so metals get diffuse light. Use `kD`.
- [x] **L0.3** Clearcoat IBL uses the analytic `envBRDFApprox` while the base layer uses the BRDF LUT (`lighting.frag:482` vs `:461`). Use the LUT for both. Done: coat uses `texture(brdfLUT, …)`, `envBRDFApprox` deleted.
- [x] **L0.4** Clearcoat takes no energy from the base layer (`lighting.frag:469`). Attenuate the base by `1 - F_coat`. Done: `coatKeep = 1 - strength·(0.04 + 0.96(1-N·V)^5)` scales the base lobes (ambient, sun, base IBL, point/spot BRDF, wet sheen, flake).
- [x] **L0.5** The wetness dim is applied to the environment reflection as well (`lighting.frag:460`). Confirm intent, then remove or keep. Done: kept. The sky background is dimmed by the same term (sky shader), so reflections must match it. Comment records this.
- [x] **L0.6** `sunDir.w` (sun intensity) is uploaded and never read by the shader. Wire it; L1 needs it. Done: `sun_radiance = sunColor.rgb * sunDir.w` in `lighting.frag`. C++ still sends 1.0, so output is unchanged until L1 sets a real value.
- [x] **L0.7** Sun azimuth and elevation sliders are never read (`WeatherController.cpp:127`); only the gizmo moves the sun. Wire them; L2 and L3 need them. Done (debug build): with no gizmo, `apply_debug` sets `m_sunDir` from the sliders via `sun_dir_from_az_el` (now implemented, test un-hidden). Slider defaults are the angles of the shipped sun. The gizmo still wins while shown.
- [x] **L0.8** Release composite multiplies by `aoTex` (`composite.frag:99-103`) but no SSAO pass runs in release. Find what the texture is bound to. Found: `PostProcessManager::primeAOTexture` clears the AO blur image (R8) to white once at start-up, so `hdr *= ao` multiplies by 1.0 and costs one wasted texture fetch. No code change; L4.5 decides remove vs promote.
- [x] **L0.9** The GLB metallic channel is ignored; metalness is 1 only for `MAT_METAL` (`SceneGeometry.cpp:138`), so chrome and wheels shade as plastic. Read metallic from the asset. Done: scalar glTF `metallicFactor` rides on `Submesh::metalness` to `DrawCall::metalness` to the push constant. The B channel of the metallicRoughness texture is not read. Owner: check the Porsche cabin (see changelog).
- [x] **L0.10** Delete or reuse the dead `compute_sky_color` / `skyIrradiance` (`lighting.frag:178-201`); decide once the L2 sky model is chosen. Done: deleted (both were unreferenced; git history keeps them). The `SP_SKY_`* / `SP_SUN_DISC_*` macros stay for the L2 sky decision.
- [x] **L0.11** Re-measure the composite `Params` push-constant block (measured 52 bytes, not a 16-byte multiple) and pad it. Done: re-measured 52 B with `spirv-dis`; added `_pad3`..`_pad5` to `composite.frag` (now 64 B, last offset 60) and `offsetof` asserts on `PostProcessParams`.

#### L0.2 tutor walkthrough: ambient diffuse and `kD`

**Step 1. Know what is wrong.** Current code (`lighting.frag:447-448`, line numbers drift):

```cpp
vec3 lit_color = AO_DIFFUSE(albedo * ambient * ambientIrr * (1.0 - metallic * 0.5))
               + sun_term * sunShadow;
```

- `(1.0 - metallic * 0.5)` is a magic number. At `metallic = 1` it keeps **half** the diffuse. A metal has no diffuse, so it should keep **zero**.
- The sun term two lines below already does it right: `kD = (1 - F) * (1 - metallic)`. The ambient term ignores that work.

**Step 2. Learn the energy rule.** A surface splits incoming light in two. Fraction `F` is reflected as specular. The rest, `1 - F`, enters the surface and comes back out as diffuse. Metals (`metallic = 1`) have no diffuse at all, so the diffuse share is multiplied by `(1 - metallic)`. In short:

$$
k_D = (1 - F)\,(1 - \text{metallic})
$$

**Step 3. Do not just reuse** `kD`**.** Line 427 defines `kD` with `F_sun`, which is Fresnel evaluated at the sun half-vector `H` (`HdotV`). The sun is one direction. Ambient light arrives from the whole sky hemisphere, so there is no single `H`. If you reuse `kD`, the ambient diffuse depends on where the sun is. That breaks as soon as L0.7 wires the sun sliders, so the wrong answer will show up later.

For ambient, evaluate Fresnel from the view angle `N·V` instead, with roughness awareness (Lagarde / Filament style). This is one line:

$$
F_{\text{env}} = F_0 + \bigl(\max(1 - \rho,\ F_0) - F_0\bigr)\,(1 - N\!\cdot\!V)^5
$$

where $\rho$ is `roughness`. Then:

$$
k_{D,\text{amb}} = (1 - F_{\text{env}})\,(1 - \text{metallic})
$$

**Step 4. Check the numbers by hand before you touch GLSL.**

| Case | `N·V` | `metallic` | `F_env` | `k_D,amb` |
|------|-------|------------|---------|-----------|
| Dielectric, face-on (`F0 = 0.04`) | 1.0 | 0 | 0.04 | 0.96 |
| Dielectric, grazing | 0.05 | 0 | ~0.9 | ~0.1 |
| Metal (any angle) | any | 1 | any | 0 |

The metal row must be exactly zero. If it is not, the fix is wrong.

**Step 5. Write the fix.** Use the same `F0` the shader already has (line 402, a `vec3`). Shape of the change:

```glsl
// Ambient Fresnel from the view angle, not the sun half-vector (L0.2).
vec3 F_env  = F0 + (max(vec3(1.0 - roughness), F0) - F0) * pow(1.0 - NdotV, 5.0);
vec3 kD_amb = (vec3(1.0) - F_env) * (1.0 - metallic);
vec3 lit_color = AO_DIFFUSE(albedo * ambient * ambientIrr * kD_amb)
               + sun_term * sunShadow;
```

**Step 6. Fix the broken line above it first.** The working tree has an L0.1 leftover. `ambientIrr` was deleted from line 445 but is still used on line 447, so the shader will not compile. L0.1 says to drop the sun colour from ambient, so the intended definition is `vec3 ambientIrr = skyIrr * SP_IBL_DIFFUSE;`. Confirm that, then do L0.2.

**Step 7. Know what this changes.**

- Release output changes on purpose. Under CLAUDE.md, that needs a changelog entry and an intended golden update (`SWISH_UPDATE_GOLDENS=1`). Never regenerate a golden just to make a refactor pass. `release_spv.sha256` is bound to the SDK glslc.
- Possible follow-up, after L0.3 lands: the exact split-sum reflectance is `F0 * envBRDF.x + envBRDF.y` (`envBRDF` comes from the LUT). It is more accurate than `F_env`, but it needs `envBRDF` moved above line 447. Keep `F_env` for L0.2 so the change stays small.

**Step 8. Verify by looking (owner runs the app).**

- Temporarily force `metallic = 1` on the body paint. Take a window-only screenshot (`screencapture -R`). The shadowed side should be dark, with no grey matte lift.
- Restore `metallic`. Check that the dielectric body still reads with its diffuse.
- Remove the temporary force before you commit.

**Try it yourself:** why does `F_env` use `N·V` and not `H·V`? Answer in one sentence before you change the code.

**Solution (to apply):** lines 445-448 of `shaders/lighting.frag` become:

```cpp
    vec3  sun_radiance = camera.sunColor.rgb;
    vec3  skyIrr       = texture(irradianceMap, N).rgb;   // baked-sky diffuse irradiance (set 3)
    vec3  ambientIrr   = skyIrr * SP_IBL_DIFFUSE;         // L0.1: no sun colour in ambient
    // Sun (direct) term is shadowed; ambient/sky fill is not (see sunShadow above).
    vec3  sun_term  = (kD * albedo / PI + specular_sun) * NdotL * sun_radiance;

    // Ambient Fresnel from the view angle, roughness-aware (L0.2). Not F_sun: ambient has no single H.
    vec3  F_env   = F0 + (max(vec3(1.0 - roughness), F0) - F0) * pow(1.0 - NdotV, 5.0);
    vec3  kD_amb  = (vec3(1.0) - F_env) * (1.0 - metallic);
    vec3  lit_color = AO_DIFFUSE(albedo * ambient * ambientIrr * kD_amb)
                   + sun_term * sunShadow;
```

Only the `ambientIrr` definition and the `kD_amb` term change. `sun_term`, `kD` and `specular_sun` stay as they are.

**How it works (reference):**

- **Energy split.** Each light sample is split: `F_env` goes to specular (the IBL specular term further down already adds it), the rest `1 - F_env` is diffuse. Diffuse is then scaled by `(1 - metallic)` because metals have no diffuse.
- **Why** `N·V`**.** Ambient light comes from the whole hemisphere, so there is no single half-vector. The view angle is the only angle that is fixed per pixel. Using `H·V` (sun) ties ambient to sun position.
- **Why** `max(1 - ρ, F0)`**.** Rough surfaces have a flatter, weaker Fresnel peak. Clamping the grazing value to `1 - ρ` keeps rough dielectrics from going fully specular at the rim. With `ρ = 0` it reduces to plain Schlick.
- **Metals.** `F0 = albedo` for metal (line 402), so `kD_amb` is zero whatever `F_env` is. Result: no diffuse on metal, by construction, not by a magic number.
- **Reference values:** `F0 = 0.04` dielectric, face-on `kD_amb ≈ 0.96`; grazing `N·V → 0` gives `kD_amb → 0`.

**Checks before commit:**

1. `glslc` compiles `lighting.frag` with 0 errors.
2. Table in Step 4 holds (metal row exactly 0).
3. Release output changes on purpose. Add changelog entry in `docs/changelog/2026-11.md`. Update the golden only with `SWISH_UPDATE_GOLDENS=1` and a changelog line. Never regenerate a golden to make an unrelated refactor pass.
4. Owner app check: Step 8 screenshots (metal dark in shadow, dielectric paint still diffuse). Remove temporary `metallic` force before commit.

**Upgrade path (after L0.3):** replace `F_env` with the split-sum reflectance `F0 * envBRDF.x + envBRDF.y`. That needs `envBRDF` moved above the ambient line.

#### L0.11 tutor walkthrough: the composite push-constant block

**Step 1. Know the rule.** A push-constant block is a small struct sent with `vkCmdPushConstants`. Swish's MoltenVK rule: the block must be a multiple of 16 bytes (`vec4`-aligned), or MoltenVK can silently misbehave. `vkx::push_range<T>` (`utils/vulkan/PushConstants.h`) enforces this on the C++ struct with a `static_assert`.

**Step 2. Re-measure, do not trust the todo.** The shader block is in `shaders/composite.frag:14-28`. Count it by hand, in bytes (a `float` is 4, a `vec2` is 8 and must start on an 8-byte boundary):

| Member | Offset | Size |
|--------|--------|------|
| `threshold`, `bloom_intensity`, `exposure`, `rain_intensity` | 0, 4, 8, 12 | 16 |
| `texelSize` (`vec2`) | 16 | 8 |
| `fog_density` | 24 | 4 |
| `_pad1` | 28 | 4 |
| `brightness`, `contrast`, `saturation`, `temperature`, `tint` | 32 to 48 | 20 |
| **End** | **52** | not a multiple of 16 |

Check your count against the compiler, not your head. After a build:

```sh
~/VulkanSDK/1.4.321.0/macOS/bin/spirv-dis build/shaders/composite.frag.spv | grep "MemberDecorate %Params"
```

The last line should read `Offset 48` for `tint`, which ends at 52. I ran this and it matches the table.

**Step 3. Find what is already fixed.** The host struct `PostProcessParams` (`PostProcessManager.h:30-51`) is already padded to 64 B with three trailing floats, and line 53 `static_assert`s `sizeof == 64`. The pipeline layout pushes that whole 64 B range (`PostProcessManager_Descriptors.cpp:37`). So the pushed range is safe. What is left is the **shader side**: its block still ends at 52, and nothing checks that the host and shader layouts agree.

**Step 4. Pad the shader block to match.** Add three floats after `tint` in `composite.frag`:

```glsl
    float tint;
    // Tail padding: 52 B -> 64 B, matching PostProcessParams (host). Never read.
    float _pad3;
    float _pad4;
    float _pad5;
} params;
```

Then update the comment above the host struct (`PostProcessManager.h:27-29`). It says the shader block is 52 B and the trailing 12 B are never read; it should now say the two blocks are the same size.

**Step 5. Guard the layout so it cannot drift.** A size check does not catch a reordered member. Add `offsetof` checks next to the existing `static_assert` in `PostProcessManager.h`, using the offsets from the table (and include `<cstddef>`):

```cpp
static_assert(offsetof(PostProcessParams, texel_x) == 16 && offsetof(PostProcessParams, fog_density) == 24 &&
                  offsetof(PostProcessParams, brightness) == 32 && offsetof(PostProcessParams, tint) == 48,
              "PostProcessParams must match the push_constant block in composite.frag");
```

**Step 6. Know what you are not changing.** `bloom_extract.frag` (12 B block) and `bloom_blur.frag` (32 B block) share the same host struct and the same 64 B range. They are not 16-byte multiples either (12 is not, 32 is). That is harmless today because the pushed range is 64 B, which is larger than their block. They are out of scope for L0.11; pad them only if you want all three to match.

**Step 7. Gates.**

1. `make test` and `make test-debug` green (the `static_assert`s run at compile time).
2. Re-run the `spirv-dis` command: the last offset must be `Offset 60` (the final pad float), and the block ends at 64.
3. This edits a shader, so `composite.frag.spv` changes. Re-record only that line of `tests/golden/release_spv.sha256`, deliberately, with a changelog entry.
4. Output must be pixel-identical: padding adds no reads. Owner check in the app: the frame looks the same, including with the debug grade sliders at identity.

**Try it yourself:** `texelSize` is a `vec2` at offset 16. What would happen to every member after it if you moved it to offset 12? Answer before you edit the shader.

### L1: physical units and exposure

- [x] **L1.1** One exposure model: $\text{exposure} = \dfrac{1}{1.2 \cdot 2^{EV_{100}}}$. Replace the fixed 1.55 in `CompositePass.cpp:42`.
- [x] **L1.2** Promote auto-exposure to release (`HdrFinalizePass.cpp:31-44`), with per-preset EV100 min/max clamps. Done: auto-exposure runs in both builds (default on), compensation is subtracted from the metered EV, and the clamps come from the weather preset through `FrameState`. See [`docs/lighting-l1.md`](../docs/lighting-l1.md).
- [x] **L1.3** Sun in lux, sky in cd/m². Replace sun ≈ 1.0 and ambient 0.42 (`WeatherController.cpp:29`). Done with a fixed pre-exposure: sun 100,000 lux in `sunDir.w`, sky scale 100,000 in `weather.y`, `kPreExposure` 1e-5 in `weather.z`, so the frame is unchanged. The ambient gain (0.42) is kept on purpose: it also scales diffuse sky only, and removing it would change the look. Per-preset physical values and the night-time pre-exposure belong to L2.
- [x] **L1.4** Local lights in lumens, converted to candela: point $I = \Phi / 4\pi$, spot $I = \Phi / \pi$. Replace lamp 5.0 (`RoadScene_Furniture.cpp:586`) and headlight 30 (`CarLights.h:49`). Done: lamps are 16,000 lm (1,273 cd) and the car lights are lumens through `spot_candela_from_lumens`; the debug keys are now `head_lumens`, `tail_lumens`, `brake_lumens`.
- [x] **L1.5** Inverse-square falloff must run in metres, not world units (1 m = 1000 WU, use `Units.h`). Add a unit test for the conversion. Done: point and spot falloff is `I / d_m^2` with metres from `camera.weather.w`; the wet halo keeps its old shape through `kHaloPerCd`. The road golden's `generate.light_hash` was re-recorded on purpose.
- [x] **L1.6** Re-tune bloom threshold and intensity (0.45) for the new range. Done: bloom multiplies by the shared `frame_exposure` before the threshold, which is now 2.74 in exposed space (1.77 x 1.55); the intensity needed no retune.

#### L1.1 tutor walkthrough: one exposure model

**Step 1. Know what exposure is.** The HDR frame holds scene luminance, which can be any positive number. The screen can only show 0 to 1. **Exposure** is the single multiplier applied before tone mapping that decides which part of that range lands on screen. Today it is a magic number, `pp.exposure = 1.55f` (`CompositePass.cpp:42`). L1.1 replaces it with a physical model, so later phases (sun in lux, auto-exposure) can drive it from one place.

**Step 2. Learn the model.** Photographers measure the scene with **EV100**, the exposure value at ISO 100. Each +1 EV is one stop, which halves the amount of light let in. For a saturation-based sensor, the brightest luminance that does not clip is

$$
L_{\max} = 1.2 \cdot 2^{EV_{100}}
$$

and the multiplier that maps $L_{\max}$ to 1.0 is its inverse:

$$
\text{exposure} = \frac{1}{1.2 \cdot 2^{EV_{100}}}
$$

Anchor values to remember:

| Scene | $EV_{100}$ | exposure |
|-------|-----------|----------|
| Sunny noon | 15 | $\approx 2.5 \times 10^{-5}$ |
| Overcast day | 12 | $\approx 2.0 \times 10^{-4}$ |
| Dusk | 8 | $\approx 3.3 \times 10^{-3}$ |
| EV 0 | 0 | $1/1.2 \approx 0.83$ |

Check the halving rule yourself: going from EV 3 to EV 4 must exactly halve the exposure.

**Step 3. Implement the formula (your learning stub).** In `src/utils/light/Photometry.h`, replace the body of `exposure_from_ev100`:

```cpp
[[nodiscard]] inline float exposure_from_ev100(float ev100) {
    return 1.0f / (1.2f * std::exp2(ev100));
}
```

Add `#include <cmath>` at the top if it is missing, and drop the `[[maybe_unused]]` on the parameter. Then in `tests/utils/test_light_Photometry.cpp` remove `.learning` from the tags of `"L1: exposure halves for every EV100 stop"` so `ctest` guards it. Run it first on its own: `build/tests/utils/swish_utils_tests "[photometry][L1]"`.

**Step 4. Do not plug in a real EV100 yet. This is the trap.** Your scene is not in physical units: the sun is about 1.0, not about 100000 lux (that is L1.3). With a noon value of 15 the exposure is $\approx 2.5 \times 10^{-5}$, and the frame goes black. So L1.1 must keep today's look. Solve for the EV100 that reproduces 1.55:

$$
EV_{100} = -\log_2(1.2 \cdot 1.55) = -\log_2(1.86) \approx -0.8953
$$

Check the round trip before you trust it:

$$
\frac{1}{1.2 \cdot 2^{-0.8953}} = \frac{1}{1.2 \cdot 0.5376} \approx 1.5500
$$

A negative EV100 looks odd for a sunny scene. That is the point: it is a placeholder for "the old magic number, expressed in the new model". L1.3 will make it a real value.

**Step 5. Make the edit in `CompositePass.cpp`.** Add the include with the others, then replace line 42:

```cpp
#include "utils/light/Photometry.h"
```

```cpp
// Shipped EV100. -0.8953 reproduces the old fixed 1.55 exactly; raise it (about 14 for noon)
// once L1.3 moves the lights to lux and nits.
constexpr float kShippedEv100 = -0.8953f;
```

Put the constant in the anonymous namespace above `CompositePass`. Then in `describe()`:

```cpp
pp.exposure = util::light::exposure_from_ev100(kShippedEv100);  // was 1.55f
```

The shader's `params.exposure` just receives a different float. There is **no shader edit and no `.spv` hash change**. The result is 1.549997 against 1.55, a difference of about $3 \times 10^{-6}$ that you cannot see.

**Step 6. Leave the debug path alone, for now.** Lines 46 to 55 (`#ifdef SWISH_DEBUG_UI`) still use `c.tune.exposure`, a linear slider, and `c.state.exposure` from auto-exposure. That is a second exposure model. Convert the slider to EV100 in **L1.2**, which already reworks auto-exposure and its `aeMin` / `aeMax` clamps. Doing it now would mix two phases.

**Step 7. Gates.**

1. The `[photometry][L1]` test passes, then `make test` and `make test-debug` stay green with 0 warnings.
2. A changelog entry in `docs/changelog/2026-11.md` (use the LaTeX from Step 2 and Step 4).
3. Owner check in the app: the frame looks the same as before.
4. Tick L1.1 above and note the placeholder EV100 so L1.3 knows to replace it.

**Try it yourself:** if you set `kShippedEv100 = 15.0f` and ran the app, what would you see, and which later phase fixes it? Answer before you edit.

#### L1 tutor guide: the whole chapter

**Start here.** The interactive lesson for this chapter is the artifact [The L1 Light Lab](https://claude.ai/artifact/SuJigQuwpRJwmhwnnpF2Fq). It has a live WebGPU scene (falls back to a 2D canvas), one animated lesson per item, the code to write, and the alternatives with their trade-offs. This section is the same plan in the repo, so you can work offline. L1.1 is already walked through above.

*Generated with Claude Code from the Swish source. Review it before relying on it. Photometric figures (lamp lumens, lux tables) are typical values for sanity checks; confirm them against a datasheet before shipping.*

**The idea in one paragraph.** Swish stores light in made-up numbers: a sun of about 1.0, a lamp of 5.0, an exposure of 1.55. L1 replaces each with a physical unit (lux, candela, EV100) so one exposure can span noon and midnight. Most of the work is small. Three traps are not, and they are marked below.

```mermaid
graph LR
    A[L1.1 exposure from EV100] --> B[L1.2 auto-exposure in release]
    A --> C[L1.3 sun in lux, sky in nits]
    C --> F[half-float ceiling]
    D[L1.4 lumens to candela] --> E[L1.5 inverse square in metres]
    E --> G[L1.6 bloom after exposure]
    B --> G
    C --> G
```

| Item | Main files | What changes | Depends on |
|------|-----------|--------------|------------|
| L1.1 | `Photometry.h`, `CompositePass.cpp` | One exposure formula, placeholder EV | L0.6 done |
| L1.2 | `Photometry.h`, `HdrFinalizePass.cpp` | EV-based auto-exposure, in release | L1.1 |
| L1.3 | `WeatherController.cpp`, `lighting.frag` | Sun in lux, sky in cd/m², half-float guard | L1.1, L0.6 |
| L1.4 | `Photometry.h`, `RoadScene_Furniture.cpp`, `CarLights.h` | Lamps in lumens, converted to candela | none |
| L1.5 | `Photometry.h`, `lighting.frag` | Inverse square in metres | L1.4 |
| L1.6 | `bloom_extract.frag`, `BloomPasses.cpp`, `CompositePass.cpp` | Threshold after exposure | L1.1 to L1.3 |

Do them in table order, but do L1.4 and L1.5 as one change: candela means nothing until the shader treats it as candela.

##### L1.2 walkthrough: auto-exposure in release

**Know the law.** A light meter reads EV100 from average scene luminance $L$ (calibration constant $K = 12.5$, ISO 100):

$$
EV_{100} = \log_2\!\left(\frac{L \cdot 100}{12.5}\right) = \log_2(8L)
$$

Feed that into the L1.1 formula and a lovely thing happens:

$$
\text{exposure} \cdot L = \frac{L}{1.2 \cdot 2^{\log_2(8L)}} = \frac{L}{9.6\,L} = \frac{1}{9.6} \approx 0.104
$$

So the current rule `exposure = aeKey / luminance` is the **same law** with a key of 0.104. Today's default `aeKey = 0.30` is brighter by $\log_2(0.30/0.104) \approx 1.53$ stops. Keep that as an exposure compensation if you want the old look. **Sign:** a positive compensation brightens, so it is *subtracted* from the metered EV (an earlier version of this guide added it, which darkens).

**Implement the stub** in `Photometry.h`:

```cpp
[[nodiscard]] inline float ev100_from_luminance(float avgLuminance) {
    const float L = std::max(avgLuminance, 1e-4f);   // a black frame must not give -inf
    return std::log2(L * 100.0f / 12.5f);
}
```

**Use it** in `HdrFinalizePass::beginFrame`. Keep the readback and the exponential chase exactly as they are (`m_adaptedLum += (lum - m_adaptedLum) * rate`), and replace the last line:

```cpp
// compensation brightens when positive, so it is SUBTRACTED from the metered EV
const float ev = glm::clamp(ul::ev100_from_luminance(m_adaptedLum / ul::kPreExposure) - u.tune.evCompensation,
                            u.state.evMin, u.state.evMax);
u.state.exposure = ul::exposure_from_ev100(ev);   // was: clamp(aeKey / m_adaptedLum, aeMin, aeMax)
```

**Promote it to release.** Today `beginFrame`, `record_luminance_pyramid` and the luminance readback sit under `#ifdef SWISH_DEBUG_UI`. The move is: build the 1x1 readback resources in release, drop the `#ifdef`, and take `evMin` / `evMax` from the active preset (`TimeOfDayPreset` already has `ev100Min` / `ev100Max`). Read `HdrFinalizePass.cpp` and `PostProcessManager` before you start; the names above are what I found, not an API I added.

**Alternatives.**

| Metering | Cost | Note |
|----------|------|------|
| Arithmetic mean (today) | none | The sun disc and lamp heads drag the frame dark |
| Log-average (geometric mean) | two small shader edits | Recommended. Store `log2(lum)` in the first downsample, `exp2` after the readback |
| Histogram, 10 to 90 percent clip | a compute pass | Most robust, overkill for L1 |
| Centre-weighted | a weight mask | Cheap, odd when the car turns |

**Check.** In a steady scene, `exposure * luminance` settles at 0.104 for any luminance. Leaving a tunnel gives a short flash, then it settles. With `evMax` too low, a sunlit scene stays blown out, which is why the clamps belong to the preset.

##### L1.3 walkthrough: sun in lux, sky in cd/m²

**The numbers.** A clear noon sun gives about $E = 100\,000$ lux on a surface facing it. A full moon gives about 0.3 lux. A Lambertian surface of albedo $\rho$ turns illuminance into luminance:

$$
L = \frac{\rho\,E}{\pi}
$$

Sunlit asphalt ($\rho = 0.1$) is about 3,183 nits. The EV that exposes it well is $\log_2(8L) \approx 14.6$, which is the old "sunny 16" rule showing up on its own. A lamp pool of 15 lux needs about EV 1.9, and moonlight about EV $-3.7$.

**Wire it (as built).** L0.6 made `lighting.frag` read `sunColor.rgb * sunDir.w`, so the sun amount rides in `sunDir.w` and the colour is only a tint. `Look` in `WeatherController.cpp` gained `sunLux` and `skyNits`, and `set_weather` passes both plus a fixed pre-exposure:

```cpp
// every preset keeps its old look, so all carry one old scene unit = 100,000 lux until L2 calibrates them
constexpr float kSunLux  = util::light::kLegacyUnitLux;
constexpr float kSkyNits = util::light::kLegacyUnitLux;

m_cameraUniforms->set_weather(Vec4(m_sunDir, m_sunLux), Vec4(m_sunColor, look.ambient), m_clarity, m_skyNits,
                              util::light::kPreExposure);
```

```glsl
// lighting.frag: each light is multiplied by its pre-exposed amount where it is defined
float sunScale = camera.sunDir.w * camera.weather.z;    // lux  * pre-exposure
float skyScale = camera.weather.y * camera.weather.z;   // nits * pre-exposure
vec3  sun_radiance = camera.sunColor.rgb * sunScale;
vec3  skyIrr       = texture(irradianceMap, N).rgb * skyScale;   // likewise envColor, ccEnv, the haze and the sky pixels
```

The sky cubes are **not** rescaled in the bake (that would overflow half-float cubes). The scale is applied when they are sampled, so changing `skyNits` needs no rebake. The ambient gain 0.42 stays: it scales diffuse sky only, and removing it would change the look.

**Trap 1: the half-float ceiling (solved with the fixed pre-exposure above).** The HDR target is `R16G16B16A16_SFLOAT` (see the comment in `PostProcessManager.h`), whose largest finite value is 65,504. A white diffuse card in full sun is $\rho E/\pi = 31\,831$, so one stop of headroom. A GGX sun glint or the sun disc (about $1.6 \times 10^9$) overflows to infinity, and infinity poisons bloom and TAA. Choose one:

| Option | Cost | Verdict |
|--------|------|---------|
| Clamp the final lit colour at about 60,000 | one line, `min(lit_color, vec3(60000.0))` | Quick start. Highlights lose energy |
| **Pre-exposure** | multiply light by last frame's exposure in `lighting.frag`, divide it back out in the composite | **Recommended.** Values stay near 1 at noon and at midnight. One frame of lag |
| Divide all lights by a constant | none | Fails at night: the dark road becomes denormal and bands |
| Float32 target | doubles post-pass bandwidth | Debugging only |

**Check.** Noon asphalt at EV 14.6 exposes to about 0.1. Look for black blotches in the bloom, which are the sign of an `inf`. With sun lux 0 (overcast), shadows must vanish.

##### L1.4 walkthrough: lumens to candela

**The idea.** A datasheet gives flux $\Phi$ in lumens, the total light out. The shader needs intensity $I$ in candela, the light per steradian. A bare bulb spreads over the whole sphere ($4\pi$ sr):

$$
I_{\text{point}} = \frac{\Phi}{4\pi}
$$

A spot needs a rule. Frostbite uses $I = \Phi / \pi$ whatever the cone angle, so a tighter beam does not look brighter. The physical rule divides by the cone's solid angle:

$$
I_{\text{cone}} = \frac{\Phi}{2\pi\,(1 - \cos\theta)}
$$

They agree at exactly $\theta = 60^\circ$, because then $2\pi(1 - \cos\theta) = \pi$. For a 1,200 lm headlight the Frostbite rule gives 382 cd, the cone rule gives 1,631 cd at Swish's 28 degree outer angle, and about 25,600 cd for a tight 7 degree hot spot, close to a real low beam. **For headlights the cone rule is the more honest one.** The scaffold's `spot_candela_from_lumens` header documents the Frostbite rule, so implement that, and add a cone variant only if you want the other.

**Implement the stubs** (`Photometry.h`):

```cpp
[[nodiscard]] inline float point_candela_from_lumens(float lumens) { return lumens / (4.0f * units::kPi); }
[[nodiscard]] inline float spot_candela_from_lumens(float lumens)  { return lumens / units::kPi; }
```

**Replace the magic numbers.**

```cpp
// RoadScene_Furniture.cpp: was 5.0f. A 150 W high-pressure sodium lamp is about 16,000 lm (typical).
constexpr float kLampLumens = 16000.0f;
lights.push_back({pos, Vec3(1.0f, 0.9f, 0.7f), util::light::point_candela_from_lumens(kLampLumens), 50000.0f});  // about 1,273 cd

// CarLights.h: was headIntensity = 30.0f. One low beam is about 1,000 to 1,500 lm (typical).
float headLumens = 1200.0f;
```

Two things to know. The car's spot lights exist **only in debug builds** (`SpotLightData` is under `#ifdef SWISH_DEBUG_UI` in `SceneTypes.h`), so the headlight change is not visible in release. And the debug slider in `Tunables.def` (group `car_lights`) changes meaning from a multiplier to lumens, so rename it.

**Check.** 1,000 lm gives 79.58 cd as a point and 318.3 cd as a Frostbite spot. Zero lumens gives zero, never NaN.

##### L1.5 walkthrough: inverse square in metres

**The law, and the trap.** Illuminance at a surface from a point source is

$$
E = \frac{I \cos\theta_s}{d^2}, \qquad d_m = \frac{d_{\mathrm{WU}}}{1000}
$$

**Trap 2: units.** Swish measures distance in world units, where 1 m is 1000 WU. Divide candela by $d_{\mathrm{WU}}^2$ and the lamp is $10^6$ times too dim, so the frame goes black. Today's falloff, `att = win * dRef² / (dRef² + dist²)`, is dimensionless, so it never mentioned metres. That was safe, and it has to change.

**A satisfying check before you write any GLSL.** A 16,000 lm lamp is 1,273 cd. On a 9 m pole the ground directly below gets $1273 / 81 = 15.7$ lux. Real roads sit around 10 to 30 lux. If your numbers land there, the units are right.

**Implement the stub:**

```cpp
[[nodiscard]] inline float inverse_square_m(float distanceWu) {
    const float d = units::to_m(distanceWu);       // never re-type 1000
    return 1.0f / std::max(d * d, 1e-4f);          // 1 cm floor, 0.01^2
}
```

**Change the shader** (the point-light loop in `lighting.frag`):

```glsl
float d_m = dist * camera.weather.w;                   // metres per WU, from Units.h through the camera UBO
float inv = 1.0 / max(d_m * d_m, 1e-4);
float win = clamp(1.0 - pow(dist / lRad, 4.0), 0.0, 1.0);   // Karis window keeps the lamp local
win *= win;
vec3 radiance = lCol * lInt * inv * win;               // lux at the surface, lInt is candela
```

Careful with what else reads `att`: the `if (att < 0.001) continue;` early-out and the wet halo (`att * att`) both assume a value in [0, 1]. As built, the halo keeps its old bounded shape in its own `haloAtt` and its own reach, and the direct light is skipped when its pre-exposed illuminance falls under `kMinLocalHdr`. The metres-per-WU factor travels in `camera.weather.w`, taken from `util::units::to_m(1.0f)`, so the number 1000 is never typed in GLSL.

**Alternative worth knowing.** Derive each lamp's radius from its own brightness, $r_{\text{cut}} = \sqrt{I / E_{\min}}$. With a floor of 0.5 lux, 1,273 cd gives 50.5 m, which is the hand-set 50 m radius used today. Also: the old curve is not far from the physical one in shape (about twice as bright at 20 m once scaled to the same peak). What changes most is the peak and the units.

**Check.** Doubling the distance quarters the illuminance. Passing WU instead of metres gives a result $10^6$ too small, which the unit test above catches.

##### L1.6 walkthrough: bloom for the new range

**Trap 3: bloom thresholds the raw image.** `bloom_extract.frag` compares raw HDR luminance with `params.threshold` (1.77) and ignores exposure; `BloomExtractPass` even sets `pp.exposure = 1.0f`. With the sun at 100,000 lux, every pixel is far above 1.77 and the whole frame glows. The composite adds bloom first and multiplies by exposure after, so the **intensity** (0.45) needs no retune. Only the threshold moves.

$$
x = \max(Y\,e - \tau,\ 0), \qquad c = \frac{x}{x + 1}
$$

**Edit the shader.** Threshold in exposed space, keep the output in raw units:

```glsl
float brightness = dot(color, LUMA_709) * params.exposure;
float contribution = max(brightness - params.threshold, 0.0);
contribution = contribution / (contribution + 1.0);
outColor = vec4(color * contribution, 1.0);
```

**One source of truth for exposure.** Both passes must use the same number. Add a small helper and call it from `BloomExtractPass::describe` and `CompositePass::describe`:

```cpp
// renderer/Passes/Exposure.h (as built); BloomExtractPass and CompositePass both call it
inline float frame_exposure(const FrameCtx& c) {
    if (c.tune.autoExposure) return c.state.exposure;
#ifdef SWISH_DEBUG_UI
    return c.tune.exposure;
#else
    return util::light::hdr_exposure_from_ev100(kShippedEv100);
#endif
}
```

**Keep today's look.** Raw 1.77 at composite exposure 1.55 is $\tau' = 1.77 \times 1.55 \approx 2.74$ in exposed space, so set `pp.threshold = 2.74f` in `BloomPasses.cpp` first, then retune by eye. Around 1.0 means "brighter than display white".

**Alternatives.** A soft-knee prefilter (smooth onset, no popping), a threshold-less bloom that scatters about 4 percent of the whole image through a mip chain (physically closer, replaces the extract pass, a later phase), and a Karis average on the first downsample (stops lamp-head sparkle).

**Check.** At EV 15 a lamp head of 960,000 nits exposes to about 24 and sunlit asphalt to about 0.08, so only the lamp should glow. The glow must follow auto-exposure.

##### L1 gates

1. `make test` and `make test-debug` green with 0 warnings after each item.
2. Un-hide each `[.learning]` test as you implement its function (L1.1, L1.2, L1.4, L1.5 in `tests/utils/test_light_Photometry.cpp`).
3. A changelog entry per item in `docs/changelog/2026-11.md`, with the LaTeX above.
4. Shader edits change `.spv` hashes. Re-record only the touched lines of `tests/golden/release_spv.sha256`, on purpose, from a release build (it is a manual `shasum -c`, not part of `ctest`).
5. Owner check in the app after L1.1 (looks the same), L1.3 (noon, dusk, night), L1.5 (lamp pools on the road), L1.6 (glow on lamps only).

### Lighting lab (built 2026-11-15; decisions from the owner interview)

Why: the LIE corridor has no tunnel, no overpass and no lamps, so L1 (auto-exposure, clamps, lumens, bloom) could not be seen working. Reference: [`docs/lighting-lab.md`](../docs/lighting-lab.md). Launch: `SWISH_LAB=1 make debug`.

- [x] **Purpose:** a debug-only lab (`SWISH_DEBUG_UI` builds). The normal launch is unchanged.
- [x] **Layout:** one lab world chosen at launch. A walled, paved box 3.2 km (about 2 miles) on a side; the car is clamped 3 m inside the wall.
- [x] **Stations:** two parallel 400 m tunnels (unlit; lit with a 12,000 lm luminaire every 12.5 m), four overpasses 10/20/40/80 m wide and 150 m apart, a 600 m lamp stretch (16,000 lm every 40 m), a calibration lot (white, 18% grey and black cards, a matte and a metal ball, one lamp), and the open pavement.
- [x] **Sky under a roof:** roof volumes (up to 8 boxes in the debug scene-params UBO); sky ambient and reflections fade inside them, for the car too.
- [x] **Night:** log sun-lux and sky-scale sliders with Day / Dusk / Night buttons, and a pre-exposure that follows the exposure (`adaptivePreExposure`, on in the lab).
- [x] **Read-outs:** exposure meter with EV history, false-colour view, bloom mask view, light probe under the car.
- [x] **Teleport** buttons, one per station.
- [x] Unit tests for the pure parts; `docs/lighting-lab.md`; changelog entry.
- [x] **Owner check in the app** (nothing here has been looked at): the list is in `docs/changelog/2026-11.md`, entry "Lighting lab". *(shipped, checked 2026-11-28: L1173 says run in the app, looks right)*

Changed from the plan: the lit tunnel's lamps went from one every 25 m to one every 12.5 m at 12,000 lm, because a test showed only about 2 lux between lamps at the wider spacing.

Known limits (details in the doc): TAA lags in brightness while the exposure moves; windshield rain, wet halos and rain-fog colour ignore dusk and night; the probe's sun figure is unshadowed; roofs are hand-placed boxes.

### Car showcase: places, looks and lighting detail (decisions from the 2026-11-15 interview; built the same day, debug only; reference [`docs/car-showcase.md`](../docs/car-showcase.md))

- [x] Four places, rectangle area lights, grounding shadow, paint looks, material fixes, forced car lights, turntable, wet car surface, bloom pyramid, tests, doc, changelog.
- [ ] Owner check in the app (list in [`tasks/upcoming-tests.md`](upcoming-tests.md), "Car showcase"). Nothing has been looked at.
- Deviations: the third surface state is "Dusty" (rougher, dull clear coat, dust tint), not a textured dirt layer. The defaults below were confirmed.

Why: judge the car's lighting properly. The lab has roads and lamps but no place built to look at a car, and soft light sources do not exist in the engine.

Decided by the owner:

- **Scope:** both showcase places and car look presets, so any look can be judged in any place.
- **Places** (new lab stations): a studio with a turntable, a parking garage, a gas station canopy at night, a wet night street.
- **Soft lights:** a new rectangle area light (lights softly, appears in glossy paint as a rectangle highlight).
- **Car looks:** paint finishes (solid gloss, metallic, pearl, satin, matte), paint colours (black, white, silver, red, deep blue, yellow), lights state (off, parking, low beam, brake held), clean / wet / dirty.
- **Details:** a grounding shadow under the car for area lights, corrected car materials (rubber, glass, chrome, plastic, leather by name), the bloom pyramid, a rain-wet car surface with drops.
- The pending app checks and later unit tests live in [`tasks/upcoming-tests.md`](upcoming-tests.md).

Defaults (confirmed):

- Debug first again (`SWISH_LAB=1 make debug`); `make run` unchanged.
- Up to 16 rectangle lights, nearest first, in the debug light UBO. Diffuse plus a representative-point specular. They cast no shadows except the car's grounding shadow (the car body as a box occluder).
- The turntable orbits the camera around the parked car (a panel toggle); the car does not spin.
- Teleporting to a place applies the time of day it is built for: Midnight for the canopy and the street; the studio and garage are enclosed, so the sky does not reach them at any time. Rain stays on the R key.
- Lamp colour temperatures: 5,600 K studio panels, 4,000 K garage tubes, 6,500 K canopy LEDs, 2,100 K sodium street lamps, warm 3,000 K shop windows.
- Looks are a finish and a colour applied to the body-paint slots through the existing material overrides; material corrections are a name table, debug only.
- Unit tests for the pure parts, a reference doc, a changelog entry, and the app checks appended to `tasks/upcoming-tests.md`.

### L2 to L10: decisions from the 2026-11-15 interview (built the same day, debug first; reference [`docs/lighting-l2-l10.md`](../docs/lighting-l2-l10.md))

Decided by the owner:

- **Lab and L1 status:** run in the app, looks right.
- **Delivery:** everything in one run, one check list at the end.
- **Sky model (L2.1):** raymarched atmosphere (Rayleigh, Mie, ozone) in the bake shader and for visible sky pixels. No lookup tables.
- **Where it lands:** debug first, promote later. `make run` keeps today's HDRI look.
- **Presets:** time of day drives the sky (sun position, lux, EV clamps, lamps); the weather preset drives haze / cloud cover and rain. Any time with any weather.
- **Debug start:** noon.
- **Emissive (L5.1):** strength in the normal buffer's alpha (16-bit float); emissive colour is albedo times strength.
- **Corridor lamps (L6.1):** on the median, an arm over each carriageway, every 60 m.
- **Left out of this run:** L7 (lamp and headlight shadows), L8.3 (signs), L9.4 (mesopic look), L10.2 (lens rain and the layered wet BRDF).

Proposed defaults, to confirm:

- A key cycles time of day (T if free), plus a panel selector. The lab gets the same control.
- Weather becomes cloud cover on the procedural sky: PartlyCloudy 0.3, Cloudy 0.6, VeryCloudy 0.9. The GoldenHour weather becomes "clear"; the hour comes from the time of day. The HDRI selector stays as a debug override (L2.8).
- A preset switch does one synchronous sky rebake, so a short hitch. The bake is made cheaper (fewer irradiance taps). No continuous time slider.
- Corridor lamps are downward spot lights at about 2,100 K; the spot limit grows from 8 to 40 with nearest-first selection. Lamps and headlights switch on per preset.
- Because of "debug first", these stay open after the run: L2.2 (procedural sky as the release default), L3.4 (PCSS in release), L4.5 (SSAO in release, or remove the release multiply), L6.3 (car spot lights in release), and L4.6 (owner sign-off).
- Unit tests for the pure parts, a reference doc, changelog entries. Release shader hashes are re-recorded only if a release shader changes.

Changed from the defaults above: the bake was **not** made cheaper (the irradiance convolution is shared with release, so it was left alone); the L4.4 mip pyramid was not built, only the Karis extract; headlights use the cone rule with a tighter 8 to 16 degree beam. Nothing was run in the app: the check list is at the end of the reference doc.

### L2: procedural sky and time-of-day presets

- [x] **L2.1** Pick the sky model. Recommended: a Hillaire-style transmittance + sky-view LUT, because it stays correct with the sun at and below the horizon. This is the old "analytic sky (D3)" item. Done (debug): raymarched Rayleigh + Mie + ozone, no LUTs (`atmosphere.glsl`, `Atmosphere.h`).
- [x] **L2.2** Make the procedural bake the default path; today it only runs when the HDRI file is missing (`WeatherController.cpp:61-66`) and the rebake is skipped when an HDRI is loaded (`:90-93`). Open by decision (debug first): the procedural sky is the debug default; release still loads the HDRI. *(shipped, checked 2026-11-28: batch 4A: procedural sky in release)*
- [x] **L2.3** Presets as data: one TOML table per time of day (sun elevation and azimuth, lux, turbidity, EV100 clamps, lamps on/off). This also closes "weather presets as data files" (`WeatherPreset.h` enum). Done (debug): six presets loaded from `config/time_of_day.toml`; T key and panel.
- [x] **L2.4** Rebake IBL on preset switch without a hitch. (done 2026-11-20: filtered importance sampling + env mips, bake 130 -> ~5-10 ms; rain HDRI decoded + uploaded in the background while dry; mid-run rain swap ~165 -> ~22 ms. Next, optional: fence-based async submit to drop the ~12 ms queue-idle wait.)
- [x] **L2.5** Draw the visible sky from the sky model instead of prefiltered mip 0, which is only 256² (`lighting.frag:261`). Done (debug): sky pixels evaluate the model, plus the sun or moon disc and stars.
- [x] **L2.6** One sun disc for exterior and cockpit: `glass.frag` needs the set-4 branch (`GlassPass.cpp`), which also fixes the cockpit sky mismatch in `docs/user-goals/CURRENT.md:50-53`. Done (debug): `glass.frag` reflects the same physical disc. It needs no set 4; the inputs ride in the camera UBO.
- [x] **L2.7** Moon as the directional light for midnight (about 0.2 lux), plus a star/night-sky term. Done (debug): moon as the directional light when the sun is down, airglow, stars.
- [x] **L2.8** Keep the HDRI selector as a debug-only override. Done: "Procedural sky" off returns to the HDRI weather presets.

### L3: sun shadows that hold at every elevation

- [x] **L3.1** CSM blackout when the sun rises: `lookAt` with up = (0,1,0) degenerates near zenith (`GeometryProducer.cpp:175`), and one bias is shared by all cascades (`lighting.frag:342`). Fix both. The repro in `tasks/today.md:39` used the unwired slider, so redo it after L0.7. Done (debug): stable up vector (`stable_light_up`) and a slope-scaled bias. The bias is in normalised cascade depth, so it already grows with the cascade's texel size.
- [x] **L3.2** Texel snapping of the cascade origin (stops shadow shimmer while driving). Done (debug): cascade centre snapped to whole texels in light space.
- [x] **L3.3** Cascade blend band. Done (debug): `cascadeBlend` band, blended with a 3x3 PCF of the next cascade.
- [x] **L3.4** Promote PCSS to release with a real sun angular size (`SP_SHADOW_LIGHT_SIZE` is 0 today), using manual PCF. Half done: the PCSS penumbra now uses the sun's real angular radius (debug). Release promotion is open by decision. *(shipped, checked 2026-11-28: batch 4A: PCSS with cascade blend in release)*
- [x] **L3.5** Review the shadow floor 0.25 once L0.1 lands; it may no longer be needed. Done (debug): floor 0, since the sky fills shadows. Release keeps 0.25.

### L4: golden hour sign-off (first target)

- [x] **L4.1** Multiscatter GGX energy compensation (old E1). Done (debug): Kulla-Conty style compensation from the split-sum LUT.
- [x] **L4.2** Reflection / ambient energy rebalance and Fresnel-bounded sheen (old feature row 6); cures the over-exposed far road. Done (debug): the wet sheen adds only the reflection the base lobe did not take, of the mirror environment. The ambient gain is 1.0 with the procedural sky. Needs tuning by eye.
- [x] **L4.3** Turn metallic flakes on: flake density defaults to 0 (`SceneTypes.h:89`). Done (debug): `paintFlakeDensity` 0.3 on body paint, found by material name.
- [ ] **L4.4** Bloom pyramid with Karis firefly suppression (old C2). Half done: Karis-weighted 4-tap extract (debug). The mip pyramid is not built; bloom is still one quarter-res level.
  Research 2026-11-21 (AI): the debug `BloomPyramidPass` (1/8-1/32) has two faults. (a) Each level shrinks the one above with one bilinear tap per Gaussian tap, so small lights shimmer. (b) The 1/32 level is enlarged 8x in one bilinear step onto the 1/4 image, so wide halos look blocky. Fix: the down/upsample chain from Jimenez 2014, "Next Generation Post Processing in Call of Duty: Advanced Warfare" (SIGGRAPH), also used by Bevy, Unity URP and LearnOpenGL "Physically Based Bloom". Cost is about 4/3 of one pass at the start size, about the same as today.
  - [ ] **L4.4a** `shaders/bloom_down.frag`: 13-tap downsample made of 5 overlapping 2x2 boxes, centre box 0.5 and the four corner boxes 0.125 each. The Karis average applies only on the first step, which stays in `BloomExtract`.
  - [ ] **L4.4b** `shaders/bloom_up.frag`: 3x3 tent upsample with a radius in texels, additive blend (ONE, ONE) into the next larger level, 1/128 to 1/4.
  - [ ] **L4.4c** Rebuild the inside of `src/renderer/Passes/BloomPyramidPass.cpp` (its level images, framebuffers and sets are the scaffold): 5 levels from the extract image, one draw per level each way. Change the combine from alpha to additive. In debug, `BloomBlurH/V` skip recording while the chain is on. Release stays byte-identical (`PASS_DEBUG`).
  - [ ] **L4.4d** Sliders in `src/debug/Tunables.def`: `bloom_up_radius`, `bloom_levels`, optional `bloom_no_threshold` (the CoD-style energy-conserving mix `lerp(hdr, bloom, k)`, k about 0.04). Bump the counts in `tests/test_debug_params_io.cpp`. Keep the extract threshold as the default, so the lighting lab presets need no retune.
  - [ ] **L4.4e** Look at it: night D5 sodium lamps, headlights on a wet road (rain 0 and 1.0), C3a signal lenses, sun glint on the clearcoat. Check that distant lamp heads do not flicker while driving. Watch the D5 twin-pole lens discs (20,000 cd/m²): the real fix there is lens luminance, not the filter. Changelog, tuning notes and owner checks go in `tasks/upcoming-tests.md`.
  - [ ] **L4.4f** (owner) GPU time with the existing `GpuProfiler`: old pyramid vs the new chain.
- [x] **L4.5** Promote SSAO to release, or remove the release `aoTex` multiply (follows L0.8). Open by decision (debug first). *(shipped, checked 2026-11-28: batch 4B: SSAO in release)*
- [ ] **L4.6** Owner sign-off in the app on a dry road: chase, hood and cockpit views. Open: the owner's.

### L5: emissive surfaces

- [x] **L5.1** Add an emissive channel. The G-buffer has none; decide between a new attachment and a spare channel. Done (debug): emissive strength in the normal buffer's alpha (16-bit float), carried by `PushConstantData::extra`.
- [x] **L5.2** Car lens glow from the GLB `emissiveFactor` and the `*_Lens` / `_Emitter` submeshes (old car-lights S5). Done (debug): `*_Lens` / `*_Emitter` nodes glow while their lamp is on. The GLB has no `emissiveFactor`, so the luminances are `lensNits*` in the panel.
- [x] **L5.3** Emissive street-lamp heads; emissive values in cd/m² so bloom responds correctly. Done (debug): lamp heads on the corridor and in the lab, 20,000 cd/m².

### L6: local lights on the driven corridor

- [x] **L6.1** Street lamps on the corridor. Lamp placement exists only in the retired road (`RoadScene_Furniture.cpp:535-589`), and `set_scene_lights` is called only from `Treadmill.cpp:42`. Port placement into `CorridorScene` and feed the renderer. Done (debug): poles on the median every 60 m, one spot per pole, from `build_corridor_segments(al, withLamps)`.
- [x] **L6.2** 1990s high-pressure sodium colour (about 2100 K) and a downward cone, so lamps should be spots, not points. Done: `kelvin_to_rgb(2100)`, downward cones (55 to 75 degrees).
- [x] **L6.3** Promote car spot lights to release (`lighting.frag:552`, `App.cpp:354`); the 8-spot limit must grow to hold 7 car lights plus shadowed lamps. Half done: the limit is 40 and world lamps are chosen nearest first. Release promotion is open by decision. *(shipped, checked 2026-11-28: batch 4A: car spot lights in release)*
- [x] **L6.4** Headlight low-beam pattern with a horizontal cutoff; brake lamps keep following `m_brake`. Done (debug): cutoff above the beam axis; headlights use the cone rule with an 8 to 16 degree beam.
- [x] **L6.5** Keep nearest-N light selection (`CameraUniforms.cpp:54-60`); measure the count visible inside the far plane before considering clustered culling. Done: nearest-first kept; the panel shows spots uploaded against the total.
- [x] **L6.6** Lamps and headlights switch on per preset (L2.3). Done (debug): `lamps_on` in the preset drives the corridor lamps, the car's lights and the lens glow.

### L7: local-light shadows

- [ ] **L7.1** Spot shadow atlas: 2 headlights plus the nearest 2 to 4 lamps, manual PCF. Left out of this run by decision.
- [ ] **L7.2** Pick lamp shadow casters by distance with hysteresis, so shadows do not pop as lamps pass. Left out of this run by decision (`pick_shadow_casters` stays a stub).
- [ ] **L7.3** GPU cost budget per shadowed light; fps check with all on. Left out of this run by decision.

### L8: retroreflection

- [x] **L8.1** A retroreflective material tag. Lane markings use the default material today (`CorridorScene.cpp:167-180`). Done: lane and edge markings carry `DrawCall::retro`, written to the albedo buffer's alpha (debug).
- [x] **L8.2** Retro lobe in the spot-light loop: brightness peaks when the view direction is close to the light direction. Done (debug): `pow(dot(V, L), 64)` lobe in the spot loop, `retroGain`.
- [ ] **L8.3** Signs: the corridor has none. Depends on Layer 5 / Phase 3c exit signage. Left out of this run by decision (no signs exist). D3 (2026-11-21) built the signs: faces carry `retro = 1` and `sign_sheen`; L8.3 can give sheeting its own lobe.

### L9: remaining presets

- [x] **L9.1** Noon and morning (need L3). **L9.2** Evening and dawn (need L6). **L9.3** Midnight (needs L5 to L8). Wired (debug): all six presets are selectable; tuning each by eye is the owner's.
- [ ] **L9.4** Optional mesopic night look (old C8). Left out of this run by decision.

### L10: wet pass

- [ ] **L10.1** Every preset at rain 0 and 1.0; whole car is tagged `dry` today (`CarEntity.cpp:707`). Half done: rain fog takes the sky's colour, and "Rain wets the car's exterior" is a panel option. Checking every preset at rain 0 and 1 is the owner's.
- [x] **L10.2** Wet halo and puddle reflections of lamps and headlights; layered wet BRDF (old E3); lens rain (old car-lights S6). Left out of this run by decision (wet halos and puddles are unchanged). (done 2026-11-20: anisotropic wet streak lobe for lamps + car lights; layered wet BRDF = rain P2 Lekner-Dorf + water F0; lens rain = rain wets/beads the car exterior incl. lenses. Gap found: rain is always the daytime Misty HDRI, so no rain-at-night yet.)

Not surveyed yet, check before the phase that touches them: `ssr.frag`, `godrays.frag`, `glass.frag` lighting, the IBL bake shaders, road roughness textures.

## Rigged Porsche: first-class car (started 2026-10-12, source `goals.md`)

Owner decisions, grill round 1 (2026-10-12):

- **"Precise" means all three:** (a) it looks the same as `assets/Porsche/porsche.glb` (paint and materials, nothing missing),
(b) it's dimensionally accurate to the real 911 variant, and (c) pivots sit at the real hinge points.
Mesh vs physics: the mesh wheelbase is 2.259 m against `kWheelbase` 2.45 m, and the tyre radius is 0.320 m against 0.363 m. Round 2 decides which one moves.
- **Default car:** build and verify behind `SWISH_CAR`. Once verified, it **becomes the new default**, as a separate labelled change.
- **Steering wheel:** realistic ratio, driven by the same smoothed steer angle as the front wheels.
- **Wheels: all four behaviours.** Spin at wheel speed; front steer with Ackermann; suspension travel (Phase B);
calipers steer and bounce but don't spin.
- **Wipers:** one key cycles Off → Intermittent → Low → High. The 3D blades are synced with the windshield-rain wipe.
- **Dials:** animate only the two needles, calibrated to the painted dial face. Units and range get confirmed from the face.
- **Explanation:** both an animated artifact (LaTeX, SVG diagrams, motion design: the math and how it looks in-game) and
`docs/car-rig.md`.
- **Agents:** the shared named-rig loader lands first. Then three specialists run in parallel: wheels + steering, wipers,
needles. Verification and docs run in sequence after that.

Owner decisions, grill round 2 (2026-10-12):

- **Wheel spin:** per-wheel kinematic speeds ($v_i = v + \dot\psi \times r_i$), plus a `wheel_omega[4]` hook for Phase C slip and lockup.
- **Ackermann:** tunable 0–100%, default 100%. It changes only how the front wheels are drawn; the physics is untouched.
- **Wiper key:** V cycles Off → Intermittent (~4 s pause) → Low (~45/min) → High (~65/min) → Off.
- **Wiper motion:** real park-and-sweep with eased ends. One angle drives both the 3D blades and the rain-clearing shader.
This is an intended release visual change and gets a changelog entry.
- **Needles:** critically-damped spring (~80 ms) plus a startup sweep to full scale and back.
- **Old heuristic loader** (`Combined3DWheel`*, `Steering_Wheel`): **delete it once the rigged car is the default.**
- **Tunables:** defaults in `config/*.toml`, live via `Tunables.def` in debug builds; release reads only the TOML.

Facts (Blender, 2026-10-12): the model is a **1995 911 Carrera RS (993)** by ddiaz-design, licence CC BY-NC-SA 4.0, at true 1:1 scale
(wheelbase 2.259 m vs a real 2.272 m; tyre radius 0.32 m).

- Tach: θ = −145° + 36°/1000 rpm, red zone 6800–7600.
- Speedo: km/h 0–300, non-linear.
- Needle sweep axis: pivot glTF −Z.
- Wiper spindle: glTF Y; parked at 0°; on-glass up to about 123°.
- Wheel axle: local X at the hub.

Owner decisions, grill round 3 (2026-10-12):

- **Physics:** a full **993 RS car profile**. Geometry (wheelbase, track, tyre radius) is measured from the GLB; the powertrain uses 993 RS specs, with the redline matched to the dial.
- **Speedo:** a lookup table from the measured dial marks (piecewise linear), stored in TOML.
- **Wiper axis:** fix it in Blender. Re-align the `Wiper_`* spindles to the glass normal, working on a **fresh headless copy** of the committed
`.blend`. Leave the open, unsaved Blender session untouched.
- **Licence:** add `assets/CREDITS.md` (author, source, CC BY-NC-SA 4.0, the non-commercial limit) and link it from the car docs.
- **Gearbox:** `GearboxParams` gets a `gearCount` (6 for the 993, 7 for the 992). The ratios array keeps 7 slots, and the Ch01 validators and
`gear_for_speed` / `gearbox_shift_step` loop to `gearCount`. The 992 path stays bit-identical; add a note in the Ch01 tutorial.
- **Workflow:** branch `feature/rigged-porsche` (from `debug-ui`). Agents make **local commits** on worktree branches, and I merge them
into it. **No push;** `debug-ui` **stays untouched until the owner says so.**

### Stages

- [x] S0a Blender: re-align the `Wiper_*` spindles to the glass normal (headless copy), re-export the GLB
- [x] S0b `assets/CREDITS.md`
- [x] S0c Named-rig loader branch in `ModelManager::load_car` (`Wheel_*`, `Caliper_*`, `SteeringWheel`, `Needle_*`, `Wiper_*`)
- [x] S0d 993 RS `CarProfile` + `gearCount` (992 Turbo S stays the bit-identical profile for tests)
- [x] S1a Wheels: per-wheel ω + `wheel_omega[4]` hook, Ackermann, travel, calipers; steering wheel at the real ratio
- [x] S1b Wipers: V cycles 4 modes; park-and-sweep; blades + rain shader share one angle
- [x] S1c Needles: tach fit, speedo lookup table, damped spring, startup sweep
- [ ] S2 Owner verifies in the app ([checklist](rigged-porsche-app-checks.md); unit tests green 352/377) → make rigged the default → delete the heuristic loader
- [x] S3 Changelog + [`docs/car-rig.md`](../docs/car-rig.md) + animated explainer artifact (https://claude.ai/artifact/55BYHrUrXZQZLmLBeQCKh3)

## Car lights: headlights, tail/brake lights, rain on the lenses (started 2026-10-10)

Branch `feature/car-lights` (worktree `.worktrees/car-lights`, off `debug-ui`). Asset: `assets/blend/porsche_rigged.blend`
→ `porsche_rigged.glb` (Blender rig with named nodes; real scale, wheelbase 2.259 m). Test with
`SWISH_CAR=<abs path>/assets/blend/porsche_rigged.glb make debug`.

### Feature: car lights

- **Player sees:** at night or in rain the Porsche's headlights throw two warm beams down the road; red tail
lights glow at the back and brighten when braking; in rain the beams show a wet halo and the lenses bead with water.
- **Done when:** debug build shows headlight pools on the asphalt and red brake glow behind the car (window-only
screenshots, rain 0 and 1.0, day and night); toggles off = today's image exactly; release 33/33 `.spv` hashes and
goldens unchanged; fps within 2% of before with lights on.
- **Builds:** debug-only first (`#ifdef SWISH_DEBUG_UI`); release enable is a separate, later step.
- **Default:** `car_lights.enabled = false` → identical output to today.
- **Cost:** ≤ 8 extra spot lights in the existing set-0 lights UBO (debug layout only); one extra loop in `lighting.frag`.
- **Touches:** car asset (`ModelManager` loader), `scene/Entity/CarLights.h` (new), `CarEntity`, `SceneTypes.h`
(`LightsUBO`), `shaders/common/lights.glsl`, `shaders/lighting.frag`, `CameraUniforms`, `Renderer`, `App`,
`debug/Tunables.def` + one `draw_tunable_group` line.
- **Owner:** `car-asset-engineer` (loader) → `lighting-materials-engineer` (spots) → `rain-weather-engineer` (lenses).
- **Out of scope (v1):** headlight shadows, volumetric beams, turn signals / fog lamps (still in the bumper mesh),
per-light emissive materials (the 20-slot car material table has 1 free slot), the original `porsche.glb`
(no light nodes; gets no car lights).
- **Math:** spot cone $c = \mathrm{smoothstep}(\cos\theta_o, \cos\theta_i, -\hat L\cdot\hat d)$; distance falloff = the point
lights' windowed bounded inverse-square, $att = \mathrm{win}(d/R)\frac{d_{ref}^2}{d_{ref}^2+d^2}$, $d_{ref}=0.15R$;
radiance $= CIattc$; wet halo $= CIatt^2cwk_{halo}$ (same $k_{halo}$ as street lamps).

- [x] S0 Asset: named light nodes (`Headlight_L/R`, `TailLight_L/R`, `BrakeLight_L/R`, `RearLightBar` + `_Lens`,
  `_Housing`, `_Emitter`, `_Lamp` children), root scale fixed to real size (2026-10-10, Blender)
- [x] S1 (2026-10-10) Loader + CPU logic: `ModelManager::load_car` reads light anchors by exact node name into car space;
  `CarLights.h` turns anchors + car model matrix + state into world spot lights; Catch2 test (GPU-free)
- [x] S2 (2026-10-10) GPU: `SpotLightData` array in `LightsUBO` + `lights.glsl`, spot loop in `lighting.frag`, all `#ifdef SWISH_DEBUG_UI`
- [x] S3 (2026-10-10) Wiring + tunables: `car_lights` group in `Tunables.def`; brake lamps follow `m_brake`; App pushes spots each frame
- [x] S4 Verify (night chase screenshots, tests, 33/33 .spv done 2026-10-10; rain 0/1.0 pair + fps numbers open): debug + release builds, `make test` / `make test-debug`, 33/33 `.spv`, screenshots night/day × rain 0/1.0 *(obsolete 2026-11-28: replaced by batch 4A release lights + L10.1)*
- [x] S5 Lens glow: headlight / tail / brake lens submeshes tagged by node name and lit emissive when on (done as lighting L5.2 emissive lens glow)
- [x] S7 Changelog + `docs/car_system.md` + `docs/car-asset-pipeline.md` (light node convention) (done 2026-11-20)
- [x] Review: what shipped, what did not, lessons (folded into S7)

## Typed C++ system refactor + tutorial (started 2026-10-01)

Mirrors the approved plan (`~/.claude/plans/im-figuring-out-with-sunny-unicorn.md`). Each tutorial chapter
(`docs/tutorials/typed-cpp/NN-*.md`) is the spec for one phase. Owner implements chapters; Claude scaffolds
(chapter + skeleton + failing tests), reviews and verifies; renderer = owner pilot, Claude rollout. One branch
per phase (`refactor/NN-topic` off `debug-ui`); refactor phases are behaviour-preserving, **B-phases** carry
intended changes. Gate per phase: `make test` + `make test-debug` green, 0 warnings, Arch GCC builds + unit
tests, 33 `.spv` + goldens + pass-order/bindings tests, `make check` + `make format-check`, screenshots for
anything visible, changelog. Commit/merge only when the owner asks. **Arch GCC gate deferred** (owner, 2026-10-01): macOS AppleClang + CI clang gate each phase; Arch is reconciled later in one pass.

### M0 — baseline and hygiene (Claude)

- [x] P0.0 Baseline: release 218/218, debug-UI 241/241, 33/33 `.spv`, `make check` OK — committed `aab1c9c` (2026-10-01)
- [x] P0.1 (B) Quick fixes (2026-10-01, branch `refactor/00-quick-fixes`; tests green, manual key/resize check still open): cursor/edit-mode desync; weather preset desync; resize flag cleared before renderer reads it; fog "km" label; duplicated shadow dump line; double `glfwTerminate`; `EnumCycle` `Count == 0`; dead Treadmill gantry message + stale comments; stale `Window.h` TODOs
- [x] P0.2 (2026-10-01, Apple+debug green; Arch GCC gate deferred by owner until the Arch reconciliation) C++23 bump alone (`CMakeLists.txt:4`, `toml_baker`); all hashes/goldens unchanged, 0 warnings on 3 compilers
- [x] P0.3 Build: `swish_scene_core` static lib, `swish_utils` INTERFACE, warnings on tests/`toml_baker`, CI builds both test targets (clang Release) + `make check` + format-check, compiler guard on golden mesh test — done 2026-10-11 (uncommitted; format-check is report-only in CI)
- [x] P0.4 Test seam: replace `#define private public` in `test_golden_car.cpp` (done 2026-10-11: `friend struct CarEntityTestAccess`, defined only in the test; goldens untouched)
- [x] P0.5 Doc drift fixes (Units.h test path, golden README contradiction, CODING_RULES rule 9, `rel`/`NOREL`, DESIGN_PATTERNS line ref, restore `docs/utils-component-design.md`) — done 2026-10-11, docs only
- [x] P0.6 (2026-10-01, branch `docs/typed-cpp-tutorial`; chapters 01-12 written, owner review pending (one precedence bug in `upshift_lands_above_downshift` fixed at merge, `68140d8`)) Tutorial scaffold: `docs/tutorials/typed-cpp/00-index.md` + `docs/README.md` row

### M1 — foundations, core, car (owner implements)

- [~] Ch01 `static_assert` / constexpr validators (GearboxParams, MAX_FRAMES_IN_FLIGHT) — work-in-progress committed `d5d3b78` on request (2026-10-11), owner review pending

- [x] Ch02 type_traits / `if constexpr` / concepts (`utils/meta/Concepts.h`) *(shipped, checked 2026-11-28: utils/meta/Concepts.h, changelog 2026-10-17)*
- [ ] Ch03 Strong types: `Quantity<Tag>`, `Gear`, `Corner` + `PerCorner<T>`, `Direction` (car golden bit-identical)
- [x] Ch04 `swish::fsm` engine (`src/utils/fsm/Fsm.h`), test-first, constexpr table validation *(shipped, checked 2026-11-28: utils/fsm/Fsm.h + test_fsm_Fsm.cpp)*
- [ ] Ch05 Gearbox on the FSM (equivalence sweep vs `gearbox_shift_step`)
- [ ] Ch06 `std::variant` event queue (`src/core/Events/`)
- [ ] Ch07 `Commands.def` + `InputSampler`/`InputFrame`; remove 5 GLFW polling sites
- [ ] Ch08 `InputMode` FSM, actions-as-data; ImGui pushes `SetEditMode`
- [ ] Ch09 `WeatherState` reducer, `RainLevel`
- [ ] Ch10 `CameraController` variant-of-states
- [ ] Ch11 RAII/ownership: `GlfwContext`, `unique_ptr<Camera>`, `RoadSurface`, `CorridorDriver` value result
- [ ] Ch12 Pure step split of `CarEntity::update`; `utils/math/Angle.h`

### M2 — debug, config, data

- [ ] Ch13 Tunables: `TUNE_V`; owner converts sky, Claude the other 9 groups; split `DebugUI.cpp`
- [ ] B2 Persist the 14 unsaved sliders
- [ ] Ch14 `RoadSchema.def` + `std::expected` validation (`road.bin` byte-identical)
- [ ] B3 Fix road-config narrowing + fallbacks
- [ ] Ch15 `std::expected` across loaders
- [ ] Cleanup: `io/Paths.h`, `FrameClock`, `puddle_hash` move, split `test_car_physics.cpp`, format 20 files, missing utils tests

### M3 — renderer (owner pilot, Claude rollout)

- [ ] Ch16 RAII handles (stable `services()` first; pilot IBLManager)
- [ ] Ch17 `OneTimeSubmit`, `RenderScope` rollout, `record_car_draws()`
- [ ] Ch18 `enum class Set`, typed binding builder
- [ ] Ch19 `PushBlock<T, Stages>` + `PushConstantBlock` concept
- [ ] Ch20 Swapchain/frame FSM, `RendererCommand` queue
- [ ] Ch21 `TrackedImage` + declarative pass reads/writes
- [ ] B4 Drop redundant SSR/GodRays HDR round trip
- [ ] Ch22 TAA history FSM, IBL `SkySource`
- [ ] Ch23 `BlendMode` + depth bias in `PipelineConfig`
- [ ] Ch24 PostProcessManager façade breakup + small ownership fixes

### M4 — wrap-up

- [ ] Ch25 Patterns recap, ADRs, doc sync, CLAUDE.md conventions, archive finished items

## Cleanup program (started 2026-09-29)

Mirrors the approved plan (`~/.claude/plans/i-just-answered-my-typed-shore.md`). The main session ticks
boxes when work is verified. **Order is fixed: 0 → 1 → 2 → 3;** a divergent hash or screenshot means stop
and re-plan. Release build (`SWISH_DEBUG_UI=OFF`) stays byte-identical unless deliberately changed.

### Phase 0 — safety net (must be green before any refactor)

- [x] 1. Flip project to C++20 (++`CMakeLists.txt:4` ++and++ `:198`++,++ `.clang-format:9`++); both configs build, 137/137 tests, 33++ `.spv` ++hashes identical to the C++17 baseline (2026-09-29)

- [x] 2. Baselines: 33 release `.spv` hashes saved in `tests/golden/release_spv.sha256` (Vulkan SDK glslc 1.4.321.0, macOS) — DONE; window-only release screenshots at rain 0 and 1.0 — STILL OPEN (needs a human-visible run) *(obsolete 2026-11-28: release output changed on purpose in batch 4)*

- [x] 3. Golden tests in `tests/golden/`: trajectories against the real `CarEntity::update`; meshes for `generate()`, `generate_chunk()`, `generate_interchange_scene()` (done 2026-09-29: release 141 / debug-UI 149 tests pass; see `tests/golden/README.md`)
- [x] 4. `DebugParamsIO` round-trip / unknown-key / range tests; `static_assert`s on `SsrParams`, `GodRaysParams`, `SsaoParams`
- [x] 5. Investigated (report only, nothing changed): **C2 is a real mismatch** — `Renderer.cpp` forces SSR `puddleCoverage` to 0 in release (its comment says release is puddle-free) but `lighting.frag` `SP_PUDDLE_COVERAGE` is 0.501 in release, so the lit pass draws puddles that SSR never reflects in; **needs an owner decision**. R8: `LUMA_601` (0.299/0.587/0.114) is only the wet-albedo desaturation in `lighting.frag:322`, present since the first commit; keep as a separate named constant
- [x] 6. MoltenVK on Apple M3 Max reports `maxPushConstantsSize = 4096` (device API 1.3.313); the 224 B SSR block is far below it. Still to copy into the docs

### Phase 1 — hygiene and docs

- [x] `.gitignore` rewritten (large asset dirs, `data/osm`, `review_*/`, `build-debug/`, presets outside `build/`); corridor `.bin`/`.toml` left unignored (still untracked — `git add` them when committing)
- [x] `git rm --cached References/` (3 PDFs) — done in the owner-approved follow-ups (index deletions staged); files now in `archive/local/References/`

- [~] Docs: CLAUDE.md slim + AGENTS.md stub, REPO_MAP, RECIPES, stale-fact fixes, `.cursorrules`/`.cursor/` removed (backup in scratchpad), monthly CHANGELOG split + generated index (`scripts/changelog_index.py`, all 103 entries verified preserved) — done 2026-09-29; still open: freshness front-matter on the remaining core docs

- [x] Agent merge 20 -> 12 (local `.claude/`, `traffic-engineer` kept; backup in scratchpad), dispatch depth <= 1 rule in `.claude/README.md`
- [x] Prune `.claude/worktrees/thirsty-darwin` — done in the owner-approved follow-ups (backup in scratchpad)
- [x] CI (unproven on Linux — not runnable here): Linux job building `swish` + debug-UI config; `make help`; `make run` builds first; `build-debug/` + `CMakePresets.json`; drop Windows backend

### Deep clean (owner request 2026-09-29, running while owner is away)

- [x] Wave A (parallel, split by directory; verified: release 149/149, debug-UI 168/168, 33/33 `.spv`, 0 warnings with `-Werror`, runtime first frame pixel-identical to the pre-refactor binary, 0 validation messages): A1 scene (RoadScene.cpp split, delete dead `generate_trees`, element registry, CarPhysics.h topic headers); A2 renderer (Renderer.cpp split, migrate the 6 identical-mask barrier pairs to `vkx`, shader-module dedupe; 2 differing pairs held for sync validation); A3 core/debug (App::run split + CameraController, presets out of `build/`, more registry groups); A4 hygiene (root clutter -> `archive/docs/notes/` or backup, script portability, `make check` + size guard + pre-commit sample)
- [x] Wave B (serial, touches includes everywhere; verified: release 181/181, debug-UI 203/203, 33/33 `.spv`, 0 warnings, smoke test identical): `src/utils/<topic>/` layout + `swish::util` namespaces + include-path cleanup
- [x] Wave C: docs — cleanup report (what was cleaned / reorganized), "keeping it clean" guide, directory README + Excalidraw of the new tree, REPO_MAP/RECIPES/CLAUDE.md refresh, changelog entries

- Follow-up found by verification: golden mesh intro hashes are bit-exact to Release/Clang codegen and fail at `-O0`, with `-ffp-contract=off`, and under GCC — make them tolerance-based outside optimized Clang before Arch/GCC CI can be green
- Held for the owner: C2 puddle mismatch, `References/` untrack, `.claude/worktrees/thirsty-darwin`, the 2 differing barrier pairs, V5 dynamic rendering, pass registry, Arch reconciliation (plans in `archive/local/review_2026-09-29/docs/arch-plan-*.md`), any commit/push

### Phase 2 — single sources of truth

- [x] 1. `src/utils/units/Units.h` replacing the 4-6 duplicated unit constants; `toml_baker` includes shared `RoadConfig.h` (done, verified 2026-11-20)
- [x] 2. `src/utils/<topic>/` layout per `docs/utils-component-design.md` (done, verified 2026-11-20)
- [x] 3. Tunable registry (`src/debug/Tunables.def`), start with the `ssr` group (done, verified 2026-11-20)
- [x] 4. `shaders/common/*.glsl` in verified batches (`.spv` hashes must match) (done, verified 2026-11-20)
- [x] 5. `utils/vulkan/` (`vkx`), starting with `Barrier.h` (done, verified 2026-11-20)

### Phase 3 — structural (only after 0-2 are green)

- [x] V5 gate: Vulkan 1.3 dynamic rendering + sync2, TAA first (done: cleanup R2)
- [x] Pass architecture (`IRenderPass`, `FrameCtx`, `PassRegistry`, `enum class Img`, ...) (done: cleanup R3)
- [x] Pure file splits: `RoadScene.cpp`, `Renderer.cpp`, `CarPhysics.h`; delete dead `generate_trees` (done: wave A)
- [x] Build/module split; split `App::run()` (~515 lines today; see `archive/src/core/App/REFACTOR.md`) (done: wave A, App::run ~25 lines)

### Owner-approved follow-ups (2026-09-29, in progress)

- [x] Delete stale `.claude/worktrees/thirsty-darwin` (backup `scratchpad/deepclean-backup/thirsty-darwin-worktree.tgz`); branch `claude/thirsty-darwin` left for the owner
- [x] Untrack `.obsidian/` and `References/` (index-only, 12 deletions STAGED; files still on disk; gitignored)
- [x] C2 puddle fix: SSR uses the same puddle coverage as the lit pass (0.501) from one registry entry; test pins `lighting.frag`'s literal. Verified: dry and fully-wet frames pixel-identical, 0 validation messages
- [x] C2 visual proof (2026-09-29): at forced wetness 0.3, old (SSR coverage 0) vs new (0.501) differ in ~300 px/frame by ≤6/255 in cockpit/chase/hood views — correct but subtle: puddles become more reflective (~0.11 -> ~0.33) yet SSR can only reflect on-screen geometry and road reflections from these cameras mostly hit the off-screen sky (IBL fallback, unchanged). Would show more with a low camera across puddles toward objects
- [x] DRY: puddle coverage single C++ source `swish::road::kPuddleCoverage` (`src/scene/RoadScene/RoadParams.h`); physics aliases it; tests pin registry default == scene constant and `lighting.frag` literal == registry
- [x] R1: PostProcessManager split (1063 -> 5 files, pure move; runtime check pixel-identical)
- [x] R2: dynamic rendering + sync2 (TAA first) + all legacy barrier helpers removed; fixed 14 pre-existing barrier/blit sync hazards (luminance chain) that the original code produced with TAA+auto-exposure on
- [x] R2 follow-up: 0 validation messages in all 4 configs (debug-UI TAA off / TAA+AE dynamic / TAA+AE classic / release-look). Fixes: ImGui render pass external dependency now includes COLOR_ATTACHMENT_READ (pre-existing), VelocityPass colour subpass dependency + vertex input trimmed to location 0 (new), per-frame bloom-extract descriptor sets (pre-existing cross-frame race: odd frames sampled frame 0's HDR). Release first frame pixel-identical inside the window
- [x] R3: pass registry (`src/renderer/Passes/`: IRenderPass, PassRegistry, PassList.def, FullscreenPass; GeometryProducer, WeatherController; vkx builders). Add a pass = 2 files. Verified: 218/241 tests, 33/33 .spv, release first frame pixel-identical, 0 validation messages in 4 configs
- [x] Tag dispatch for tunable value kinds (`utils/meta/Tags.h`, `tunables::visit`) + MeshBuilder `push_quad`/`add_quad` (mesh dump byte-identical at -O3 and -O0)
- [x] class/struct audit applied (ResourceManager -> `swish::resource`, Pipeline -> `swish::pipeline` with Device-owned cache, CorridorScene/Scene/MeshData fixed); PostProcessParams padded to 64 B; every push range uses `vkx::push_range<T>`

- [x] GCC 16 sweep clean for Arch (DebugUI sign-compare, VmaUsage pragmas, test unused fn); GCC runs all tests except the known Clang-bound golden-mesh hash
- [x] Warnings: `-Wall -Wextra -Wpedantic` now also applies on AppleClang (was GNU/Clang only — earlier macOS "0 warnings" claims lacked these flags); VMA + `include/` marked SYSTEM; 4 real warnings fixed; 0 first-party warnings with `-Werror`
- [x] Final docs pass: changelog entry, CLEANUP "Later updates", DIRECTORY.md + Excalidraw for `Passes/`, stale refs fixed across docs
- [ ] Owner decisions left: delete branch `claude/thirsty-darwin`?; commit plan (see `archive/local/review_2026-09-29/docs/arch-plan-git-reconciliation.md`; corridor `.bin`/`.toml` need `git add`; moved notes need `git add -A`); Arch reconciliation incl. swapchain fix `6d9d920` (must be platform-gated); golden-mesh portability for GCC/Arch
- [ ] Still over the size limit / not clang-formatted: see `make check` (report-only)

### Archive reorganisation (owner request 2026-09-29)

Owner chose: every local-only folder into `archive/local/` (gitignored); archive the 19 stale docs + 3 borderline
(wheels research 01, both research surveys, metal_debugging) + 6 stale diagrams into `archive/` with their folder
structure; fix every inbound link. Nothing deleted.

- [x] Baselines: 25 pre-existing broken links, 33/33 `.spv` OK
- [x] Carry `archive/src/core/App/REFACTOR.md` "What remains" into Open items (below) before archiving it
- [x] Move local-only dirs: examples, blender_builder, zip_files, new_assets, durango, References, review_2026-09-29, car_internals, build-xcode, .conductor, .dist, imgui.ini
- [x] `git mv` / `mv` the stale docs and diagrams into `archive/`, `archive/README.md` index
- [x] Repoint inbound links (docs, code comments, shader comment) + the moved files' own outbound links
- [x] `.gitignore` (`archive/local/`), `scripts/check_root.sh` (`archive`), notes rule -> `scratch/`, docs index / REPO_MAP / DIRECTORY / CODING_RULES
- [x] Verify: broken links <= baseline, 33/33 `.spv`, `make test`, `make check`; changelog entry

- **Review:** 29 docs/diagrams to `archive/`, 12 local folders to `archive/local/`, links 25 -> 13 broken (13 = placeholders + changelog history), 218/218 + 241/241 tests, 33/33 `.spv`, `make check` OK. Adapted to the owner's own moves (`docs/user-goals/`, `assets/cars/` now gitignored, `AGENTS.md` removed). Lesson: a plain-text path rewrite must skip text inside links it just rewrote, and must not touch paths that name git-index or other-worktree state.

### CI fixes (deferred by owner 2026-09-29 — do later)

**Why it's needed:** today's refactor changed the test layout, but `.github/workflows/ci.yml` was not updated
(an agent's edit was blocked by permissions and the owner chose to defer). As written, CI will most likely fail:

- **Job 1 builds only** `swish_tests` (`cmake --build build --target swish_tests`) but then runs `ctest` over the
whole build dir — the new `swish_utils_tests` target is never built, so ctest reports it as `NOT_BUILT` → failure.
- **Job 1 uses Ubuntu's default GCC.** The golden-mesh intro hashes (`generate.vertex_hash`,
`generate.drawcall_hash` in `tests/test_golden_mesh.cpp`) are bit-exact to optimized Apple-Clang codegen; they were
proven to fail at `-O0`, with `-ffp-contract=off`, and under GCC 16. Linux Clang on x86_64 is also unverified.
- **No repo-hygiene gate:** `make check` / `scripts/check_repo.sh` exist but CI never runs them, so clutter,
stale changelog index or ignored-but-tracked files can slip in.
- **Stale header comment** in `ci.yml` still mentions `FileIO` (removed in the refactor).
- **Nothing has run on Actions yet** — the Linux matrix job (release + debug-ui, clang, `-DSWISH_WERROR=ON`) added
today is unproven.

**Checklist:**

- [x] Job 1: build all test targets (`cmake --build build` or `--target swish_tests swish_utils_tests`), or scope (done: ci.yml builds both test targets)
  ```
  ctest to built targets
  ```
- [x] Make the golden-mesh hash checks portable: assert exact hashes only in optimized Clang builds; elsewhere check (done: test_golden_mesh.cpp kHashesComparable)
  ```
  counts/bounds/tolerances (keep `make test` on macOS strict)
  ```
- [x] Add a `bash scripts/check_repo.sh --quick` step (hard checks only) (done: ci.yml make check)
- [x] Fix the stale `FileIO` comment in `ci.yml` (done: no FileIO comment left)
- [ ] Decide the `.spv` hash policy for CI (the golden file is tied to macOS Vulkan SDK glslc 1.4.321.0; Linux glslc
  ```
  differs — per-platform baseline or skip in CI; see `archive/local/review_2026-09-29/docs/arch-plan-toolchain-build-assets.md`)
  ```
- [ ] Push to a branch and confirm both CI jobs go green (release + debug-ui matrix, `-Werror` on first-party code)
- [ ] Optional: add `make check --strict` once the tree is clang-formatted and no file exceeds the size limits

## Open feature work (roughly by ROI; verify each against `git log` before starting)

| # | Item | Notes |
|---|------|-------|
| 1 | Endless-road **Layer 5 polish** | exit signage, network lights, junction UX, haze/far-plane tuning |
| 2 | Wheel **Phase C** | SHIPPED 2026-11-20: visual wheel slip from axle friction use (spin at the drive cap, ABS or lockup at the brake cap); wet mu coupled; owner check in the app at rain 0 and 1.0 pending |
| 3 | Phase 3 corridor **3b / 3c** | 3b: real interchange ramps + service-road connections, then delete unwired `generate_interchange` / `generate_service_roads` / `generate_chunk`; 3c: exit-number signage + HOV markings from OSM tags |
| 4 | **Per-wheel spray emitters** | debug stub merged 2026-10-11 (`WheelSpray.h`, round-robin on the single sim); real version needs a `CarEntity` wheel-matrix accessor, `App.cpp` wiring, `Renderer` setter, 4 spawn points in `SpraySimUBO` |
| 5 | **TAA as release default** vs SSAA | user decision pending; TAA and `VelocityPass` are debug-gated today |
| 6 | Reflection / ambient energy rebalance; ~~Fresnel-bounded sheen (E2)~~ (sheen done: L4.2, rain P2/P2d) | stops bright panels stacking past AgX's shoulder; also cures over-exposed far road |
| 7 | Height fog (D1) + sun-tinted airlight (D2); froxel volumetrics (C4) | C4 wants clustered light culling (C6) first |

## Open items by area (carried verbatim in meaning from the archives)

**Vehicle**

- [x] Squat / dive / roll load transfer (Phase B2), 2026-11-20: second spring set from dFz/k, body-only attitude (`WheelKinematics.h` `corner_load_transfer_n`, `body_attitude_from_travel`)
- [ ] Phase C follow-ups: per-wheel slip angle (load + Ackermann), skid marks, tyre load sensitivity (lateral transfer cuts axle grip)
- [ ] Wheel Phase B spec section 11 debug sliders (`debug-ui-engineer`)
- [x] Hydroplane cheapest step: first-order lag on `filmOverTread` (2026-11-20, `WetGrip.h film_lag`, tau 0.12 s)
- [ ] Hydroplane: violent spin needs per-side water sampling or combined-slip tire; dry-road spin stays gated (decision 2)
- [x] `puddleAmount` exists in three hand-synced copies (`lighting.frag`, `ssr.frag`, `CarPhysics.h`); the planned shared GLSL include (Phase 2 step 4) removes this (done: shaders/common/puddle.glsl shared)
- [ ] Promote the debug Telemetry speed readout to an always-compiled release overlay (user chose debug-gated first)

**Core / App** (from the archived `REFACTOR.md`, 2026-09-29)

- [ ] Input injection: `Camera::process_keyboard` and `CarEntity::handle_input` still read GLFW directly; gather input into a plain struct in `core/`
- [ ] No automated test drives `App` (needs a window); verify with a scripted screenshot run

**Rendering / lighting** (lighting items are now planned in the "Lighting" section near the top, 2026-11-14)

- [x] `glass.frag` sun disc has no `#ifdef SWISH_DEBUG_UI` set-4 branch, so debug sun-disc sliders do not move the windshield sky (bind set 4 in `GlassPass.cpp`) (done: lighting L2.6)
- [x] Composite `Params` push-constant block was measured at 52 bytes (not a 16-byte multiple); re-measure and pad if still true (done: L0.11)
- [x] Shadow polish: PCSS soft shadows, tighter frustum fit, bias auto-tune (done: L3.1-3.3; release PCSS is the L3.4 owner decision)
- [x] SSAA render scale on a key: F3 cycles 1.0/1.5/2.0 (debug, 2026-11-20)
- [ ] SSAA polish: better downsample kernel above 1.5x
- [x] Bloom pyramid with Karis firefly suppression (C2) + vignette + film grain (F2) (bloom pyramid done 2026-11-15; vignette/grain still an owner look call)
- [x] Analytic sky (D3); multiscatter GGX (E1); layered wet BRDF (E3); puddle ripple normals (E4) *(shipped, checked 2026-11-28: shipped as L2.1, L4.1, rain P2/L10.2, rain P4)*
- [ ] Blue-noise dithering (G1); Halton sequences (G2); Halton temporal upsampling (G3)
- [ ] GI approximation (H1); environment density + decals (B3); clustered light culling (C6); mesopic night look (C8)
- [ ] Night-scene lamp tuning; light-coupled rain streaks (A1); windshield lens optics (R-P1-3)
- [x] `VK_CHECK_LOG` on teardown paths (2026-11-20)
- [ ] Software robustness: exception-safe subsystem destructors (S-P0-2) (`scripts/glslc_test` already gone)

**Rain (from the 2026-06-30 roadmap)**

- [ ] ~~A2 impact splashes~~ (done 2026-11-20, rain_splash.*); A3 lens raindrops overlay; A4 validate windshield drops vs Heartfelt; A5 wetness-map mip blur

**Road / LIE (from the 2026-06-30 roadmap)**

- [ ] B2 distance LOD + billboard impostors; B4 network-first refactor; B5 further extension after B2

**Car and environment assets (planned, nothing built;** `docs/car-asset-pipeline.md`**,** `docs/environment-asset-pipeline.md`**)**

- [x] A/B Tripo3D vs Hunyuan3D on an exterior shell; budget real Blender retopo *(obsolete 2026-11-28: replaced by the car build kit (Meshy + Sketchfab, 2026-11-27))*
- [x] Interior shapes (steering wheel + dashboard) to the naming convention in `docs/car-asset-pipeline.md` section 2 (done: rigged loader S0c)
- [x] GLB export from Blender, name-based loader path with heuristic fallback (additive) (done: rigged loader S0c)
- [x] Hand-model wiper blade (two materials, WORLD_SCALE standoff gap) (done: Wiper_* nodes)
- [x] Leaf-card texture atlases (species-referenced) before any tree LOD; B2 = nearer mesh LOD geomorphing into the billboard *(shipped, checked 2026-11-28: D5 4-species atlas + VR-11 mesh LOD)*

## Verify before starting (archive checkboxes known to be stale)

These read as open in the archives but shipped later (evidence in `CHANGELOG.md` / code): real HDRI IBL,
SSR, SSAO, CSM, auto-exposure, DoF (`src/renderer/DofPass/`), god-rays, puddles + spray, TAA + motion blur
(debug-gated), FOV kick + shake (F1), `Smoothing.h` (F3), wet-asphalt BRDF (C1), clearcoat + flake,
per-object velocity buffer, Wheel Phase B, ADR `docs/adr/0001-*` (the "ADR candidate" box). The C++ standard
is now 23 (`CMakeLists.txt:4`). Re-check any other older box before treating it as open.

## Rain lab: rain as vectors in Blender (grilled 2026-12-12)

Model: DownPour_Solution_Manual.pdf (~/Downloads). Owner reads in Obsidian; also a PDF.

- [x] Location: new track `workbook/rain-lab/`, one file per chapter + index, linked from `workbook/README.md`.
- [x] Blender: bpy script AND Geometry Nodes (Simulation Zone) side by side in each chapter.
- [x] Form: tutorial (idea, diagram, Desmos block, exercises); hints + solutions in collapsed Obsidian callouts.
- [x] First batch: index with all 9 chapter outlines; chapter 1 (a drop is a vector) written in full. Arc: 1 vector, 2 gravity/wind/terminal speed, 3 ground hit, 4 windshield + relative velocity, 5 Poisson spawning, 6 sliding on glass, 7 SPH intro, 8 C++ port, 9 Vulkan compute.
- [x] Desmos: multi-line blocks pasted at once; 2D calculator first, 3D from the windshield chapter. Each block test-pasted in Chrome.
- [x] Units/axes: Swish throughout (WU, +X forward, +Y up, +Z right, g = 9810 WU/s^2); Blender scene unit scale 0.001 (1 BU = 1 WU), Y/Z swapped by hand in scripts.
- [x] Screenshots: run every bpy script / node setup in Blender and every Desmos block in Chrome; save shots to `workbook/rain-lab/img/`.
- [x] PDF: dark whiteboard style (dark-diagram-pdf), built from the same chapter content.
- [x] Each chapter ends with an interview nugget (workbook rule).

- [x] Chapter 2 (gravity, drag, terminal speed) written and checked (2026-12-12); PDF now 23 pages.
- [x] Chapter 3 (hitting the ground) written and checked (2026-12-12); PDF now 31 pages. Owner said keep writing without waiting for review.
- [x] Chapter 4 (a moving windshield) written and checked (2026-12-12); PDF now 40 pages.
- [x] Chapter 5 (Poisson rain) written and checked (2026-12-12); PDF now 50 pages. Found: Distribute Points on Faces count is not Poisson (variance 0.5).
- [x] Chapter 6 (sliding on glass) written and checked (2026-12-12); PDF now 59 pages.
- [x] Chapter 7 (SPH dam break, 2026-12-12): page, bpy start/solution, GN nearest-neighbour shortcut, Desmos kernels, PDF pages 59-67.
- [x] Chapter 8 (C++ port, 2026-12-12): page, cpp/ CMake project (start/solution headers, Catch2 5 tests, fixed_step.h, bench), fixture exporter start/solution, GN Import CSV read-back, Desmos float spacing, PDF pages 68-76 (77 pages).
- [x] Chapter 9 (Vulkan compute, 2026-12-12): page, vk/ raw-Vulkan project (1M drops 0.36 ms on M3 Max, 5 tests), Blender gpu-module compute + GN respawn, Desmos budget, PDF pages 78-86.
- [ ] Owner review of all chapters (Obsidian + PDF).

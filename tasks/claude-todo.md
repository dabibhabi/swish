# Claude to-do

Claude's work queue. Owner hand-work (GPU/CPU/perf, rigid-body and vehicle dynamics, rain math, the math of
traffic and police AI) is in [`workbook/`](../workbook/README.md), never here. Detailed plans for most items stay
in [`todo.md`](todo.md); the `L` numbers below point at its sections as of 2026-11-28 (triage that day).

Rules: take items top to bottom unless the owner picks one. Commit and push only when asked. Each item still
needs its changelog entry, and anything a human sees needs the owner's check in the app (agents do not launch
Swish unless asked). When an item needs owner math (marked **needs wbNN**), build the plumbing behind a clear
interface and leave the math for the workbook task.

## 1. Visual upgrade toward the grokbot concepts ([`docs/concepts/meshy-ai-plan.md`](../docs/concepts/meshy-ai-plan.md), `docs/concepts/meshy-ai-analysis/grokbot-concepts/`)

The current `grokbot-concepts/` set is the target; `old-polished/` is the too-perfect reference.

- [ ] Phase 0 screenshot harness: `SWISH_RAIN`, `SWISH_WEATHER`, `SWISH_SHOT_AT` (capture then quit, reuse F12),
      `config/shots.toml` with the concept shots, one command on Arch into a dated folder
- [ ] Phase 1 look: golden-hour glare split (FV-35), bloom threshold + small emissive lamp heads (night, tunnel),
      clearcoat on paint only (FV-29), FV-02
- [ ] Cockpit readable, not black (concept 05): `car_material_fix()` default on for all cars, match the unmatched
      `material` slot, generate tangents for every car, sRGB view for G-buffer albedo (see `review_notes.md`)
- [ ] Road weathering fbm stops leaking onto the car (`gbuffer.frag:100-106`, gate by roadTag)
- [ ] Lit tower windows at night (concept 02, FV-17), sky glow (FV-01)
- [ ] Cloud layer gating the sun (plan 2.2, concept 04), rain panoramas (2.1)
- [ ] Assets: cloud masks, patch/crack mask, tunnel tiles + grime, concrete stains, window atlas
- [ ] Pavement patches + lane wear (3.2-3.4), tunnel fixtures (5), flyover girders + stains (6), facade interior
      mapping (7), landmark ribs (8), trees + horizon cards (9), skyline card, sign faces on overpasses (concept 07)
- [ ] Other FV items: 03, 04, 05, 06, 07, 09, 10, 11, 14, 15, 16, 18, 20, 21, 22, 23, 25, 26, 27, 28, 30, 32, 33;
      FV-37 glass sun disc, SSR rut water, SSR stride; tick FV-12 and FV-13 (shipped 2026-11-26)
- [ ] L4.4a-e bloom down/up chain (L1225-1229; the "PASS_DEBUG" note there is outdated), L7.2 caster hysteresis,
      L8.3 sign sheeting lobe, L9.4 mesopic night look
- [ ] P1 SSAA vs TAA A/B, owner picks the default (FV-36); SSAA downsample kernel
- [ ] G1 blue noise; H1 GI, B3 decals; distance LOD/impostors for non-tree assets

## 2. Cars

- [ ] Durango R5 matte white paint material; R10 flashing `PoliceLight_*` lenses (owner go + sound choice);
      R11 console (later)
- [ ] EK9 exterior look pass, needles, wipers; CREDITS.md when the link arrives; two new car agents (before the look pass)
- [ ] After the owner's S2 check: delete the heuristic wheel loader (`Combined3DWheel`, `ModelManager.cpp:94`)
- [ ] Phase B spec section 11 sliders (ride frequency, damping ratio)

## 3. Traffic, police, replay: plumbing only (the math is workbook 35-39)

- [ ] T1 plumbing: NPC pool, spawn/despawn around the player on the treadmill, `place()` lane index, multi-car draw
      submission, brake lamps, watchdog, headless run (**needs wb35, wb36** for IDM/MOBIL, **wb38** for the data layout)
- [ ] T2 personalities as parameter sets, signals, ghost, view cones (needs wb35-36); T5 density by time of day
- [ ] T3 hybrid hand-off switching code (state matching is **wb34**)
- [ ] T4 Sketchfab models + credits (owner picks); R1-R3 survey summaries for the owner's decision; R4 calibrate
      from highD/NGSIM; R5 realism histograms
- [ ] Police P1-P3 plumbing: Durango as an NPC, roadblock props (cones, spike strip, concept 11), siren key
      (**needs wb37** for pursuit and intercept)
- [ ] Open world W1-W2 (after police); A8 drama director log
- [ ] Cameras: pursuit cam (concept 09), heli chase cam (concept 08), replay camera path and REPLAY label
      (concept 10; the pose ring buffer is **wb39**), RP1-RP8 rest, B1 photo mode, B2 film look, B3-B5 offline render
- [ ] Title screen (concept 12)
- [ ] Skid mark decals and smoke billboards on the spray system (slip number is **wb31**)
- [ ] Audio C1-C3 (no audio system yet; wb28 rain sound waits on it)
- [ ] Release speed overlay (HUD is debug-gated)

## 4. Typed C++ (2026-10-01 plan said the owner implements these; confirm before starting)

- [ ] Ch03 Gear/Corner/PerCorner/Direction, Ch05 gearbox on FSM, Ch06 variant event queue, Ch07 Commands.def +
      InputSampler (also covers input injection), Ch08-Ch11, Ch12 pure step split, Ch13 TUNE_V + split
      `DebugUI.cpp`, Ch14 RoadSchema + expected, Ch15 expected across loaders, Ch25 wrap-up docs
- [ ] Unsure, ask the owner: Ch01 review (`d5d3b78`), B2 persist 14 sliders, B3 road-config narrowing (BP-09 may
      cover it), cleanup grab-bag (`puddle_hash` still in `WetGrip.h`)

## 5. Repo, docs, CI

- [ ] Audit fixes outside the learning areas: world-and-corridor, debug-ui-and-tests, build-packaging-and-ops,
      queens-network, car-controls-and-assist, renderer-tools-and-lab
- [ ] Docs drift: "Rain round 3 … not started" heading, "Open feature work" rows 2-5 (TAA default since 4B, spray
      v2 on four wheels, 3b/3c done as C2/D3), `docs/user-goals/CURRENT.md` (last updated 2026-09-29),
      freshness front-matter on core docs, RN docs sync
- [ ] `make check` still fails on the stray root entry `.smart-env` (Obsidian plugin data?): ask the owner to gitignore or allowlist it
- [ ] `.spv` hash policy for CI; size and format debt (`make check`); optional `make check --strict`
- [ ] Push and confirm CI green (last 3 runs failed 2026-11-22; BP-20 fix not pushed) when the owner asks;
      owner decides on deleting `claude/thirsty-darwin`
- [ ] Write full workbook pages (TEMPLATE.md) for planned tasks 30-46 when the owner asks
- [ ] Renderer-tour findings (2026-12-12, code-read, not run): call `ScopedLabel` (`DebugLabel.h`) per pass so Xcode
      captures show pass names; hot-reload hooks exist only for Composite; `[drive]`/`[ShaderHotReload]`/validation
      lines reach the terminal but not `swish.log`; `bloom_blur.frag` comment says bilinear taps but samples whole
      texels at 0, ±2, ±4, ±6; PCSS "Light size" 0 turns sun shadows off (`lighting.frag:530`), not hard; stale
      comments `PushConstants.h` (limit is 4096) and `DebugParams.h:153` (longest SSAO tap 0.51, not 0.43);
      P5 C9 bandwidth ignores the x2 SSAA

## 6. Found while building workbook/swish-renderer (2026-12-13)

- [ ] `.claude/hooks/subagent-handoff.sh` exempts only Explore, general-purpose, Plan, claude-code-guide and code-explorer; every other agent (haiku-scout, haiku-reader, verifier, deep-reasoner, the engineers) gets the build/test/changelog checklist at stop and small models return it instead of the answer. Add read-only agents to the exempt line, or tell agents to write the report first.
- [ ] `.clangd` points at the stale release `build/` compile database (2026-11-27); `build-debug/compile_commands.json` is current and shows the debug-only code.
- [ ] "Wet porosity" slider reaches `SP_WET_POROSITY` (`shaders/lighting.frag:104`) but no shader line reads it.
- [ ] `src/renderer/GpuProfiler/GpuProfiler.cpp:105` comment says no `VK_QUERY_RESULT_WAIT_BIT`, line 109 passes it (the `VK_NOT_READY` path is dead). Sync work: workbook 01 may own it.
- [ ] `NUM_CASCADES` lives in both `src/scene/SceneTypes.h:78` and `shaders/lighting.frag:14`.
- [ ] Stale docs: REPO_MAP (set 4 is 53 rows, release binds set 4, TAA runs in release); `DebugParams.h:22` says no release overrides (ssrStride has one); golden docs say 33 `.spv` hashes, there are 34.
- [ ] Arch checkout has no `assets/Sky` HDRIs (the IBL logs "Failed to load HDRI"); copy them or document it.
- [ ] Decide whether to merge any `swish-guide/solutions` commit (C13, C07, C03, C04, C23, the SWISH_GPU_CAPTURE / SWISH_RAIN helpers) into `mac_change`; owner call.

## Comment style pass (only when asked)

The user is trimming redundant and overly detailed comments so the code is less overwhelming. Do not undo that.
Do not re-add the long comments that were removed (for example in `src/utils/io/AppPaths.h`).

Later, when asked, add comments in this style:

- One short line, placed on top of the thing it describes (above a property, function or block).
- Say what it does and why it is useful. Do not restate the code.
- Descriptive snake_case names carry most of the meaning, so skip a comment if the name already says it.
- Prefer a comment above each property or field over a trailing comment.

Scope when asked: the files the user names, or the ones they have already trimmed (`git diff` shows them). Not the whole repo.

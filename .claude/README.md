# Swish agents & skills

Project-scoped Claude Code [subagents](https://code.claude.com/docs/en/sub-agents) and
[skills](https://code.claude.com/docs/en/skills) for the Swish Vulkan driving simulator.

- **Agents** (`.claude/agents/<name>.md`, flat) = *who does the work* — isolated context,
  tool allowlist, system prompt. Claude auto-delegates from the `description` field. Identity is
  the frontmatter `name`. There are **16 agents** (12 merged from 20 on 2026-09-29, plus 4 car-build agents added 2026-11-27) and **37 skills**.
  Claude scans `agents/` recursively, so retired agent files must not stay under it (old copies live
  outside the repo tree in the local scratchpad backup).
- **Skills** (`.claude/skills/<domain>/<name>/SKILL.md`) = *reusable know-how* — procedures and
  domain math loaded on demand, or **preloaded** into an agent via its `skills:` frontmatter.
- **Orchestration** — large features use `product-orchestrator` + the `feature-pipeline` skill
  (planner → implementer → debug-UI → verifier → docs).
- **Local-only:** `.claude/` is ignored by `.gitignore` (`*.claude`) on purpose (the Arch and Mac copies
  differ). `.agents/skills` is a relative symlink to `../.claude/skills` (single source). `.mcp.json` is
  machine-local and ignored; copy `.mcp.json.example` and fill in the `<PATH_...>` placeholders. `.codex/config.toml`
  is the Codex equivalent and is also machine-specific.

> New top-level `agents/` or `skills/` directories need a Claude Code **restart** if they did not
> exist when the session started. Edits to existing files are picked up live.
> Project hooks live in [`.claude/settings.json`](settings.json) + [`hooks/`](hooks/) — verify with `/hooks`.

## Hooks (deterministic policy)

| Event | Script | Effect |
|-------|--------|--------|
| `SessionStart` | `hooks/session-context.sh` | Branch, units, open `tasks/todo.md` snapshot |
| `PreToolUse` Bash | `kill-before-rebuild.sh` | Kills running `build/swish` before `make build/run/debug/test` |
| `PreToolUse` Bash | `block-git-unless-asked.sh` | **Denies** `git push` / force-push / hard-reset / `--no-verify`; reminds on commit |
| `PreToolUse` Edit\|Write | `block-build-artifacts.sh` | **Denies** edits under `build/` / `build-xcode/` |
| `PreToolUse` Edit\|Write | `moltenvk-shader-guard.sh` | **Denies** `sampler2DShadow` in shaders |
| `PostToolUse` Edit\|Write | `post-edit-reminders.sh` | Path reminders (debug gating, shaders, UBO, physics, rain) |
| `SubagentStop` | `subagent-handoff.sh` | Per-`agent_type` handoff checklist |
| `Stop` | `stop-handoff-reminder.sh` | Soft checklist when src/shaders/tests/docs dirty |
| `Notification` | `notify-attention.sh` | macOS desktop ping |

## Layout

```text
docs/user-goals/                 ← product intent (CURRENT.md)
.claude/
  agents/
    <name>.md × 12          flat, one file per agent (see roster below)
  skills/
    global/                 document-changes · cpp-vulkan-baseline · explain-three-levels
    physics/ | vehicle/ | … domain packs
```

**Global skills** (preloaded on **every** agent): `document-changes`, `cpp-vulkan-baseline`,
`explain-three-levels`.

---

## Car build team (added 2026-11-27)

| Agent | Owns |
|-------|------|
| [`car-shop-foreman`](agents/car-shop-foreman.md) | the six-stage car build, gates, `BUILD.md`; no modelling |
| [`car-designer`](agents/car-designer.md) | stage 1: references to `spec.json` and a design brief |
| [`car-modeler`](agents/car-modeler.md) | stages 3-4: Blender surfacing and materials |
| [`car-rig-technician`](agents/car-rig-technician.md) | stages 2 and 5: blockout, pivots, lamps, export, `tools/car_builder` |

Skills (`skills/vehicle/`): `car-build-workflow`, `car-build-spec`, `car-design-reference`, `car-surfacing`, `car-rig-export`, `car-drivable-profile`, `car-repair` (fixing a broken or generated model, added 2026-11-27). Stage 6 goes to `vehicle-dynamics-engineer`.

## Agents (12)

| Agent | Owns | Merged from (retired) |
|-------|------|-----------------------|
| [`product-orchestrator`](agents/product-orchestrator.md) | `docs/user-goals/CURRENT.md`, prioritising, multi-agent sequencing; no engine code | `product-manager`, `feature-orchestrator` |
| [`gpu-pipeline-engineer`](agents/gpu-pipeline-engineer.md) | Vulkan infra, passes, descriptors, VMA, swapchain, and all GLSL/SPIR-V | `renderer-engineer`, `shader-author` |
| [`lighting-materials-engineer`](agents/lighting-materials-engineer.md) | IBL/HDRI, `lighting.frag` lobes, clearcoat/flake, wet BRDF, material packing | `lighting-ibl-engineer`, `materials-brdf-engineer` |
| [`screen-space-post-engineer`](agents/screen-space-post-engineer.md) | SSAO, CSM, SSR, god-rays, DoF, TAA/MB, velocity, bloom, AgX, exposure | `realism-features-engineer`, `post-cinema-engineer` |
| [`rain-weather-engineer`](agents/rain-weather-engineer.md) | Rain, windshield, wetness, puddles, spray | unchanged |
| [`vehicle-dynamics-engineer`](agents/vehicle-dynamics-engineer.md) | Car physics, tires, wheels A-C, suspension (spec then implement) | `vehicle-physics-engineer`, `suspension-planner`, `suspension-implementer` |
| [`car-asset-engineer`](agents/car-asset-engineer.md) | GLB load, wheel grouping, `cars/`, material slots | unchanged |
| [`world-engineer`](agents/world-engineer.md) | Scene graph, treadmill/rebase, corridor, ribbons, Glen Cove props | `scene-road-engineer`, `roadside-props-engineer` |
| [`traffic-engineer`](agents/traffic-engineer.md) | NPC spawn/rebase/lanes/IDM-MOBIL/multi-draw (kept separate: large future feature) | unchanged |
| [`debug-ui-engineer`](agents/debug-ui-engineer.md) | ImGui, DebugParams, set-4 gating, presets | unchanged |
| [`build-verify-engineer`](agents/build-verify-engineer.md) | CMake, ctest, tools, end-of-feature verification | `build-test-engineer`, `visual-verifier` |
| [`docs-scribe`](agents/docs-scribe.md) | CHANGELOG + docs/ | unchanged |

Merged agents keep the full text of their predecessors under "Inherited from ..." sections. Some inherited
roadmap notes (clearcoat, velocity buffer, Wheel Phase B) may be stale; verify against `tasks/todo.md` and `git log`.

## Routing rules (for the main assistant)

1. **Path wins over topic.** Route by the first file you will edit, not by the noun in the request.

| First path touched | Agent |
|--------------------|-------|
| unclear intent / multi-domain | `product-orchestrator` |
| `src/debug/`, `DebugParams`, presets | `debug-ui-engineer` |
| `lighting.frag` lobes, IBL, `MaterialId` | `lighting-materials-engineer` |
| `PostProcessManager`, `DofPass`, `TaaPass`, SSAO/SSR/CSM | `screen-space-post-engineer` |
| rain, windshield, spray, weather presets | `rain-weather-engineer` |
| `src/scene/Entity/`, `WheelKinematics.h` | `vehicle-dynamics-engineer` |
| `ModelManager`, `tools/car_analyzer`, `cars/` | `car-asset-engineer` |
| `RoadScene`, `Treadmill`, corridor, `config/*.toml` | `world-engineer` |
| NPC cars, lanes, IDM/MOBIL | `traffic-engineer` |
| other `src/renderer/`, any `shaders/*` | `gpu-pipeline-engineer` |
| `CMakeLists.txt`, `tests/`, CI, `tools/*.cpp` | `build-verify-engineer` |
| `docs/`, `CHANGELOG.md`, `tasks/` | `docs-scribe` |

2. A live tunable always adds `debug-ui-engineer` after the domain owner.
3. Every non-trivial change ends with `build-verify-engineer`, then `docs-scribe`.
4. **Dispatch depth <= 1, no recursion.** The main session may spawn any agent; a spawned subagent must not
   spawn further agents (`product-orchestrator` inside a subagent returns a dispatch brief instead).
5. Read-only questions ("where is X"): no specialist; grep / `git log -S`. Doc status claims are hints, never proof.
6. Never route to a retired name.

---

## Skills by domain

### Global (every agent)
| Skill | When |
|-------|------|
| [`document-changes`](skills/global/document-changes/SKILL.md) | When/how to CHANGELOG + update docs |
| [`cpp-vulkan-baseline`](skills/global/cpp-vulkan-baseline/SKILL.md) | C++20 + MoltenVK rules every specialist must respect |
| [`explain-three-levels`](skills/global/explain-three-levels/SKILL.md) | Layman / technical / rigor + reading kit |

### Physics
| Skill | When |
|-------|------|
| [`car-physics`](skills/physics/car-physics/SKILL.md) | Handling, bicycle model, μ circle, WU↔SI |
| [`world-units-and-rebase`](skills/physics/world-units-and-rebase/SKILL.md) | Units + treadmill origin rebase |
| [`chrono-map`](skills/physics/chrono-map/SKILL.md) | `docs/lessons-from-chrono/` index |
| [`wheel-phase-b-spec`](skills/physics/wheel-phase-b-spec/SKILL.md) | Suspension invariants + tests |
| [`dt-and-substep`](skills/physics/dt-and-substep/SKILL.md) | dt cap + fixed substeps |

### Vehicle / traffic / environment
| Skill | When |
|-------|------|
| [`glb-car-pipeline`](skills/vehicle/glb-car-pipeline/SKILL.md) | GLB / wheel loader |
| [`draw-call-matrix-contract`](skills/vehicle/draw-call-matrix-contract/SKILL.md) | Draw matrices vs entity pose |
| [`traffic-system`](skills/traffic/traffic-system/SKILL.md) | Multi-car traffic |
| [`endless-corridor`](skills/environment/endless-corridor/SKILL.md) | Treadmill / ribbon / chunks |
| [`glen-cove-props`](skills/environment/glen-cove-props/SKILL.md) | Roadside props pipeline |
| [`toml-scene-config`](skills/environment/toml-scene-config/SKILL.md) | config/ TOML + baker |

### Realism / rain
| Skill | When |
|-------|------|
| [`realism-pass-order`](skills/realism/realism-pass-order/SKILL.md) | Frame-graph order |
| [`clearcoat-flake`](skills/realism/clearcoat-flake/SKILL.md) | Clearcoat roadmap |
| [`ibl-hdri-workflow`](skills/realism/ibl-hdri-workflow/SKILL.md) | IBL / HDRI |
| [`night-scene`](skills/realism/night-scene/SKILL.md) | Night look research |
| [`rain-extremes`](skills/rain/rain-extremes/SKILL.md) | Always test rain 0 and 1.0 |

### GPU / platform / process
| Skill | When |
|-------|------|
| [`vulkan-gpu`](skills/gpu/vulkan-gpu/SKILL.md) | Deep Vulkan/MoltenVK |
| [`moltenvk-gotchas`](skills/gpu/moltenvk-gotchas/SKILL.md) | Hard platform constraints |
| [`add-shader`](skills/gpu/add-shader/SKILL.md) / [`add-render-pass`](skills/gpu/add-render-pass/SKILL.md) | New shader/pass wiring |
| [`build-and-test`](skills/platform/build-and-test/SKILL.md) | make build/debug/test |
| [`swish-debug-ui-gating`](skills/platform/swish-debug-ui-gating/SKILL.md) | Release byte-identity |
| [`std140-data-types`](skills/platform/std140-data-types/SKILL.md) | UBO ↔ GLSL ↔ docs |
| [`changelog-entry`](skills/process/changelog-entry/SKILL.md) | Mandated CHANGELOG |
| [`visual-verification`](skills/process/visual-verification/SKILL.md) | Look-at-the-output loop |
| [`handoff-checklist`](skills/process/handoff-checklist/SKILL.md) | Done definition |
| [`feature-pipeline`](skills/process/feature-pipeline/SKILL.md) | Multi-agent sequence |

---

## Example pipelines

**New / unclear intent**
`product-orchestrator` (update `docs/user-goals/CURRENT.md`, return dispatch brief) → specialists run from the main session

**Wheel Phase B**
`product-orchestrator` → `vehicle-dynamics-engineer` (spec, then implement) → `debug-ui-engineer` → `build-verify-engineer` → `docs-scribe`

**Traffic v1**
`traffic-engineer` → `build-verify-engineer` → `docs-scribe`

**Clearcoat**
`lighting-materials-engineer` (+ `gpu-pipeline-engineer` if pure GLSL) → `build-verify-engineer`

---

## Conventions every agent inherits (from `CLAUDE.md`)

- CHANGELOG per non-trivial change; commit/push **only when asked**.
- Release build (`SWISH_DEBUG_UI=OFF`) must stay byte-identical unless intentionally changed.
- Keep diffs focused; no drive-by refactors.
- Units: 1 m = 1000 WU = `util::units::kWuPerMetre` (`src/utils/units/Units.h`). Includes are rooted at `src/`, never `../`.
- Golden tests are the refactor safety net: never regenerate a golden to pass a refactor. Run `make check` before hand-off.
- Reflections are IBL + SSR only (no RT on MoltenVK).

## What else to enable

See [`EXTENSIONS.md`](EXTENSIONS.md) for `/verify`, path rules, permissions.deny, agent teams, plugins, MCP, and statusline — prioritized for this repo.
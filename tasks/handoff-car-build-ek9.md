# Handoff: build the Civic Type R EK9 with the car agents

> Written 2026-11-27 by Claude for a fresh session. Paste the block under "Prompt to paste" into a new chat.

## Prompt to paste

```
Continue the EK9 car build for Swish. Read these first, then act:
1. tasks/handoff-car-build-ek9.md (this handoff)
2. tasks/todo.md, section "Car build: Civic Type R EK9" (the decisions and checklist)
3. .claude/skills/vehicle/car-build-workflow/SKILL.md and car-build-spec/SKILL.md

Before building, ask me what I wanted to change: I pressed "Change something" on the plan and did not say what.
Then do the checklist in order and stop at the STOP line for me to load the car in Swish.
```

## What exists

- **Scripts** in `tools/car_builder/`: `build_car.py` (Blender, headless: spec to a rig-correct blockout GLB),
  `validate_glb.py` (standard-library check of a car GLB against Swish's loader rules; passes the shipped Porsche).
- **Skills** in `.claude/skills/vehicle/`: `car-build-workflow`, `car-build-spec`, `car-design-reference`,
  `car-surfacing`, `car-rig-export`, `car-drivable-profile`.
- **Agents** in `.claude/agents/`: `car-shop-foreman`, `car-designer`, `car-modeler`, `car-rig-technician`
  (stage 6 physics goes to `vehicle-dynamics-engineer`).
- **Blender** 5.1.2 at `/Applications/Blender.app/Contents/MacOS/Blender` (not on PATH).
- `.claude/` is git-ignored and exists on this Mac only.

## The plan (already decided; details in tasks/todo.md)

Car: `assets/cars/2000_honda_civic_type_r_ek9.glb` (54,622 triangles, 27 materials, 854 nodes). Re-rig it; do
not use the blockout. Drivable + exterior look pass + working cockpit (steering wheel turns, new needles, new
wiper blades). Real EK9 physics with cited figures. Agents work by script files, run headless. Personal use
only: everything stays in git-ignored `assets/cars/`, nothing pushed.

## Still to build

- [ ] Two new agents: cockpit and instruments; paint and materials. Plus skills for them.
- [ ] `tools/car_builder/rig_existing.py`: orient and ground the model, add `Wheel_*` and `Caliper_*` pivots,
      lamps (`Headlight_L_Lamp` etc.), name the windshield `GLASS_FRONT`, merge materials to 20 or fewer.
- [ ] EK9: `assets/cars/ek9/brief.md` with sourced figures; re-rig; `validate_glb.py` exit 0.
- [ ] **STOP:** the owner runs `SWISH_CAR=<absolute path> make debug` and reports the load log.
- [ ] Look pass, then cockpit (steering wheel, needles, wipers), then the EK9 `CarProfile` with tests.

## Facts about the EK9 file

- Root node `Sketchfab_model`. Wheels are separate per corner (`3DWheel Front L` and so on). One caliper node
  (`Combined_CaliperBodies`). A separate steering wheel mesh. Paint is its own material (`hM_CarPaint_Max1`).
  Front glass uses `hM_Glass_WindowFront_Low1`. Head and tail lamp meshes exist.
- No wiper blades and no separate dial needles (dials are in the interior texture). No skins, no animations.

## Open items for the owner

- Say what to change in the plan.
- Send the Sketchfab link for the EK9 (the names look like a game-extracted model; unconfirmed). Then
  `assets/CREDITS.md` gets the author and licence.
- Send a link or images for DDiaz Designs if custom styling is wanted later.

## State of the repo

Nothing from today is committed, on the Mac or on Arch. Both checkouts are at `e0e7c0d` with the same
uncommitted changes, except `tools/car_builder/`, this handoff and `tasks/todo.md`'s car section, which are on the
Mac only. The blockout from `build_car.py` has not been loaded in Swish.

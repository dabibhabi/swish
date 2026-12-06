---
name: car-build-workflow
description: Stage-by-stage plan for building a drivable car for Swish from scratch, with a gate and a script per stage and rules that keep token use low. Use when starting a new car, deciding what to do next on one, or coordinating the car agents.
---

# Car build workflow

Six stages. Do not start a stage until the gate before it passes. Record progress in `assets/cars/<name>/BUILD.md`
(one line per stage: date, result, file).

| # | Stage | Who | Output | Gate |
|---|---|---|---|---|
| 1 | Brief | `car-designer` | `assets/cars/<name>/spec.json` + `assets/cars/<name>/brief.md` | every number in the spec has a source |
| 2 | Blockout | `car-rig-technician` | `.blend` + `.glb` from `build_car.py` | `validate_glb.py` exit 0 |
| 3 | Surfacing | `car-modeler` | modelled body, glass, lamps, wheels over the blockout | silhouette matches the brief in 3 views; under the triangle budget |
| 4 | Materials | `car-modeler` | up to 20 materials, paint as its own material | no baked shadows in any albedo |
| 5 | Rig and export | `car-rig-technician` | final `.glb` | `validate_glb.py` exit 0, and the owner sees `named rig` in the load log |
| 6 | Make it drive | `vehicle-dynamics-engineer` | a `CarProfile` | profile validator passes; owner drives it |

**Starting from a broken or downloaded model, not from nothing?** Use `car-repair`: it replaces stages 2 to 5.

## Commands
```sh
B=/Applications/Blender.app/Contents/MacOS/Blender
$B -b --python tools/car_builder/build_car.py -- assets/cars/<name>/spec.json assets/cars/<name>/<name>.blend assets/cars/<name>/<name>.glb
python3 tools/car_builder/validate_glb.py assets/cars/<name>/<name>.glb
SWISH_CAR=$PWD/assets/cars/<name>/<name>.glb make debug        # the owner runs this, not an agent
```

## Token rules (follow all of them)
1. **Run a script file, never paste Blender Python inline.** Edit `tools/car_builder/*.py` or add a script next
   to it, then run it headless. A script costs its length once; inline code costs it every call.
2. **Change the spec, not the code,** for size, stance and colour. `spec.json` is about 10 lines.
3. **One preview per stage, at 960 px wide.** Render headless to a PNG and look once. No screenshot loops.
4. **Read `car-build-spec`, not the docs.** It replaces about 1,100 lines of `docs/car-*.md`.
5. **Ask the validator, not your eyes,** for names, axes and limits. It prints one line.
6. **Report in five lines:** stage, result, file, numbers that changed, what is left.
7. Never dump a scene: ask for one object's summary, or `validate_glb.py --json`.

## What is realistic
The script gives correct size, stance, names and lights in seconds. It does **not** give a finished body. A
believable exterior is stage 3 work: hours of modelling, or an AI-generated shell that is then re-topologised
(see `car-surfacing`). Say this plainly when asked how long a car takes.

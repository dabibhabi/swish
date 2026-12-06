# car_builder: a rig-correct car blockout and a GLB validator

> Largely AI-generated (Claude), 2026-11-27. Used by the car agents and the `car-*` skills in `.claude/`.

| Script | Does | Needs |
|---|---|---|
| [build_car.py](build_car.py) | Builds a car blockout in Blender from a spec file: lofted body, four wheels, calipers, glass, lamps, steering wheel, and every pivot and lamp with the names Swish's loader reads. Saves a `.blend` and exports a `.glb` | Blender 5.x, run headless |
| [rig_existing.py](rig_existing.py) | Re-rigs a downloaded car GLB from a small `rig.json`: flattens the hierarchy, scales to metres, grounds it at mid-wheelbase, adds the wheel and caliper pivots and the lamps, names the windshield `GLASS_FRONT`, merges materials, then runs the validator on the export. The JSON fields are in the script's header | Blender 5.x, run headless |
| [inspect_car.py](inspect_car.py) | Mesh health report for a car `.blend` (triangles, open edges, non-manifold edges, loose shells per object) and fixed review renders (front, rear, greenhouse close-up, side, top, optional cockpit). Changes nothing | Blender 5.x, run headless |
| [repair_shell.py](repair_shell.py) | Rebuilds a torn AI-generated body from its untouched source shell: fits the shell to the rigged car by shared UVs, finds each window from the dark texture, cuts it on a smoothed outline, adds a clean pane and seal lip, cuts round wheel arches, decimates, swaps it in as `Body`. Window zones and sizes are constants at the top of the script | Blender 5.x with SciPy (Arch's system Blender has it) |
| [make_wheels.py](make_wheels.py) | Replaces a rigged car's wheels: lathed tyre with tread grooves, rim with five twin spokes, hub, lug nuts, rotor, caliper; turns each round arch edge into a lip and adds a wheel-well tub. Sizes are constants at the top | Blender 5.x, run headless |
| [render_view.py](render_view.py) | One review render of a car `.blend` from a given camera position and target | Blender 5.x, run headless |
| [merge_materials.py](merge_materials.py) | Merges a car `.blend`'s materials down to Swish's 20 slots from a JSON `merge` map (and `opaque` list), exports a GLB and validates it | Blender 5.x, run headless |
| [make_lining.py](make_lining.py) | Lines a single-skin body from inside: a copy of the body's faces above the belt line, turned inward, with the headliner material; removes old interior pillar pieces | Blender 5.x, run headless |
| [add_light_modules.py](add_light_modules.py) | Adds emergency-light modules (black housing, coloured lens) from a JSON list; a module can be seated on a named object by ray cast so it neither floats nor sinks | Blender 5.x, run headless |
| [plug_part.py](plug_part.py) | Fits a ready-made GLB part onto a pivot of a rigged car (optional yaw, material rename, non-metal fix) and can clear other objects' faces out of the part's space | Blender 5.x, run headless |
| [make_steering_wheel.py](make_steering_wheel.py) | Builds a three-spoke Dodge-pattern steering wheel from nothing under the `SteeringWheel` pivot, with a generated carbon-twill texture | Blender 5.x, run headless |
| [validate_glb.py](validate_glb.py) | Checks any car GLB against the named-rig contract (names, quadrants, hub ranges, axle direction, lamp names and beam direction, skins, material and triangle counts). Exit 0 = pass | Python 3, standard library |
| [specs/coupe.json](specs/coupe.json) | Example spec, sized like the 993 | |

```sh
B=/Applications/Blender.app/Contents/MacOS/Blender
$B -b --python tools/car_builder/build_car.py -- tools/car_builder/specs/coupe.json out/coupe.blend out/coupe.glb
python3 tools/car_builder/validate_glb.py out/coupe.glb
python3 tools/car_builder/validate_glb.py assets/blend/porsche_rigged.glb     # the shipped car passes
```

**What the blockout is.** Correct size, stance, names, axes and lights, in a few seconds. It is not a finished
body: the shape is a smooth loft through about ten cross-sections, the wheels are cylinders and the glass is two
flat panes. Model over it; the pivots and names stay valid.

**Spec fields** (metres): `wheelbase`, `track_front`, `track_rear`, `wheel_radius`, `tyre_width`, `length`,
`width`, `height`, `front_overhang`, `ground_clearance`, `paint` (RGB 0-1), and optional `sections`: rows of
`[station 0..1 nose to tail, half-width fraction, belt-height fraction, roof-height fraction (0 = no cabin)]`.

**Checked on 2026-11-27.** The example builds and validates (wheelbase 2.272 m, 6 lamps, 8 materials, about
5,100 triangles). The validator passes `porsche_rigged.glb` and fails an un-rigged Sketchfab car as expected.
**Not checked:** loading the blockout in Swish itself. The validator mirrors the loader's rules
([CarRig.h](../../src/scene/Entity/CarRig.h), [CarLights.h](../../src/scene/Entity/CarLights.h)); if they ever
disagree, the loader is right.

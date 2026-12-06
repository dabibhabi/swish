---
name: car-rig-export
description: Place and name the pivots and lamps on a car model in Blender, export the GLB with the right settings, validate it, and read Swish's load log. Use for stage 2 and stage 5 of a car build, or when Swish prints WHEEL RECOVERY FAILED, shows rigid wheels, or a car has no lights.
---

# Car rig and export

Names, axes and limits are in `car-build-spec`. This is the procedure.

## New car: let the script make the rig
```sh
B=/Applications/Blender.app/Contents/MacOS/Blender
$B -b --python tools/car_builder/build_car.py -- assets/cars/<name>/spec.json assets/cars/<name>/<name>.blend assets/cars/<name>/<name>.glb
python3 tools/car_builder/validate_glb.py assets/cars/<name>/<name>.glb
```
It creates all pivots, calipers, lamps, glass panes and a steering wheel with correct names and axes.

## Existing model: add the rig by hand (or by a script next to build_car.py)
1. Rotate the model so the nose is on -Y and the left side on +X. Scale to metres. Apply transforms on meshes.
2. Move the model so the origin is on the ground, midway between the axles.
3. For each wheel: add an Empty at the hub centre with **no rotation**, name it `Wheel_FL` etc., and parent the
   tyre, rim and rotor meshes to it with Keep Transform. Add `Caliper_*` Empties at the same point.
4. Lamps: one Empty per lamp (`Headlight_L` ...), meshes under it, and a spot light named `<Anchor>_Lamp`.
   A Blender spot shines along its local -Z: rotate X by -90 degrees to aim at the nose, +90 for the tail.
5. Name the windshield so it contains `GLASS_FRONT`.
6. No Armature anywhere. Pivot scale (1,1,1).

## Export settings
GLB, Y up, apply modifiers, lights **on**, animations **off**, cameras off. Export only the collection that
holds the car. Headless:
```python
bpy.ops.export_scene.gltf(filepath=out, export_format="GLB", export_yup=True, export_apply=True,
                          export_animations=False, export_lights=True, export_cameras=False)
```

## Validate, then the load log
- `validate_glb.py` must exit 0. Fix the first error it prints; they are in dependency order.
- The owner then runs `SWISH_CAR=<absolute path> make debug`. A good log has `named rig, wheelbase ... track ...`,
  one `wheel FL/FR/BL/BR ... radius ... spin sign ...` line per corner, and `N car light anchors`. It must not
  print `WHEEL RECOVERY FAILED`.

## Common failures
| Symptom | Cause | Fix |
|---|---|---|
| wrong quadrant | car faces +Y in Blender | rotate 180 degrees about Z, apply on meshes |
| axle not lateral | wheel Empty was rotated | clear its rotation; rotate the meshes, not the pivot |
| hub height out of range | origin not on the ground | move everything so the tyres touch z = 0 |
| lamp missing or wrong way | name not exact, or no light object | rename; add a spot and aim it |
| skins found | model came with an armature | remove it; parent to Empties |

---
name: car-build-spec
description: The one-page contract a car GLB must meet to load and drive in Swish (frames, exact node names, wheel limits, lamps, budgets). Use before modelling, rigging or exporting any car, and instead of re-reading docs/car-rig.md and docs/car-asset-pipeline.md.
---

# Car build spec (Swish contract)

Source of truth: `src/scene/Entity/CarRig.h`, `CarLights.h`, `docs/car-rig.md`. This card replaces reading them.
Check any GLB in one command: `python3 tools/car_builder/validate_glb.py <car.glb>` (exit 0 = passes).

## Frames and units
- Metres, real size. Origin on the ground at mid-wheelbase.
- Blender: nose **-Y**, left **+X**, up +Z. Exports to glTF: nose **+Z**, left **+X**, Y up. No `RootNode`.
- Swish scales by 1000 itself (1 m = 1000 world units). Never scale the asset.

## Exact node names (a misspelt name is silently ignored)
| Node | What | Local axis in Blender |
|---|---|---|
| `Wheel_FL` `Wheel_FR` `Wheel_RL` `Wheel_RR` | Empty at the hub; tyre, rim, rotor meshes under it | axle = +X |
| `Caliper_FL` ... `Caliper_RR` | Empty at the same hub point; steers, never spins | none |
| `SteeringWheel` | Empty on the column at the rim centre | column = -Y |
| `Needle_RPM` `Needle_Speed` | Empty at the dial pin (optional) | sweep = +Y |
| `Wiper_Driver` `Wiper_Passenger` | Empty on the spindle, normal to the glass (optional) | spindle = +Z |
| name contains `GLASS_FRONT` | the windshield pane | none |
| `Headlight_L/R`, `TailLight_L/R`, `BrakeLight_L/R`, `RearLightBar` | anchor Empty holding `_Lens`, `_Housing`, `_Emitter` meshes and a `_Lamp` light | lamp shines along its -Z |

All four `Wheel_*` must exist or the loader falls back to guessing. Pivots are siblings under the scene root.

## Hard limits the loader checks (authored glTF frame)
| Check | Limit |
|---|---|
| hub in its corner's quadrant | FL: x>0, z>0. FR: x<0, z>0. RL: x>0, z<0. RR: x<0, z<0 |
| half track | 0.4 <= abs(x) <= 1.2 m |
| axle to origin | 0.8 <= abs(z) <= 1.8 m |
| hub height = rolling radius | 0.25-0.45 m |
| axle direction | within about 26 degrees of lateral |
| meshes under each wheel pivot | at least 1 |
| wheelbase for the car profile | 1.8-3.2 m |

## Rules that prevent known bugs
- Pivots are plain Empties. **Never an Armature or bones.** No skins, no animations in the export.
- Pivot scale stays (1,1,1). Mirror left/right by rotation, never negative scale.
- Apply transforms on meshes, never on pivot Empties. Parent meshes with Keep Transform.
- Lamp nodes are named `<Anchor>_Lamp` exactly and must be real lights (export with lights on).
- At most **20 materials** (`MAT_CAR_0..19`). The shipped 993 uses 19.
- Triangles: the shipped 993 is about 40,000. Aim for 50,000-150,000; over 300,000 needs a reason.
- Glass is a separate material with alpha blend. Leave a few millimetres between a wiper blade and the glass.

## Reference car
`assets/blend/porsche_rigged.glb`: wheelbase 2.259 m, track 1.404 m, radius 0.335 m, 7 lamps, 19 materials.

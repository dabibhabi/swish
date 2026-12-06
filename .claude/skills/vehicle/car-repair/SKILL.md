---
name: car-repair
description: Repair a broken or AI-generated car model (Meshy and similar) into a drivable Swish car - torn windows, melted parts, placeholder wheels, see-through or white materials, a cabin that shows the back of the paint. Use when a car GLB loads badly or looks butchered, or when a downloaded model needs re-rigging rather than building from the blockout.
---

# Car repair

Every tool is in `tools/car_builder/`; each script's header says how to run it and what it needs. Names, axes and
limits are in `car-build-spec`. Work on Arch (`arch@archnyc`, Blender with SciPy, RTX 3060); write outputs to a new
folder beside the model and leave the files you were given alone.

**Measure first, at every step.** A repair is judged by `inspect_car.py` numbers and a render, then by Swish.
A validator pass is a contract check; it says nothing about how the car looks.

## Steps

1. **Measure the damage.** Run `inspect_car.py` on the `.blend` and look at `front34`, `close` and `side`.
   Done when you can name each defect with a number or a place: open edges and loose shells per object, which
   openings are torn, which parts are placeholders, the material count against 20.
2. **Find the source shell.** A generated car usually has an untouched original beside it (the 100 MB GLB with the
   glass painted on). Damage from an earlier edit is cheaper to redo from that shell than to patch. Run
   `inspect_car.py` on it too. Done when you know whether a clean source exists and which parts on it are
   already good (on the Durango the "melted" push bar was a clean separate piece in the shell).
3. **Rebuild the body** with `repair_shell.py` (windows, seals, round arches, push bar split off). Set the
   window zones and sizes at the top of the script for this car. Set `REPAIR_DEBUG=<folder>` and read the mask
   images. Done when each opening's printed size matches the real window, the masks show one filled blob per
   window with mirrors and wipers left out, and the `close` render has smooth edges.
4. **Wheels** with `make_wheels.py`. Set the tyre and rim sizes for the real car; keep the rig's rolling radius.
   Done when the printed tyre outer face is inside the wing and both a front and a rear wheel render clean.
5. **Cabin** with `make_lining.py`. Done when the seat view in Swish shows solid pillars and roof.
6. **Owner-supplied parts** (a steering wheel, a seat) with `plug_part.py`: it fits a ready GLB onto a pivot. Done when
   the part renders alone correctly and nothing else occupies its space.
7. **Add-ons** (emergency lights and the like) with `add_light_modules.py` and a JSON list; seat them with
   `seat_on`. Done when every module prints a position and the renders show none floating or sunk.
8. **Materials** with `merge_materials.py` and a JSON merge map. Merge only untextured near-equal materials.
   Done when `validate_glb.py` exits 0.
9. **Load it in Swish on Arch**: `scripts/arch/snap.sh out.png WS=1 SWISH_CAR=<path under ~/swish-agent> SWISH_SPAWN=lie,3000,1,1.5 SWISH_TOD=2 SWISH_CAMERA=chase|side`
   (no `SWISH_CAMERA` gives the seat). Done when the log has `named rig` and four `wheel` lines, and chase,
   side and seat shots have each been looked at.
10. **Chain it.** Put the steps in one script beside the model (see `assets/durango/fable/build.sh`) so a
   change to any step rebuilds the car in a minute. Record what was tried and dropped in the changelog entry.

A downloaded model that is intact but un-rigged skips steps 2 to 7: use `rig_existing.py` with a `rig.json`.

## What Swish does with a car (the traps)

| Swish behaviour | Consequence for the model |
|---|---|
| Every `alphaMode: BLEND` material draws as glass | Game-extracted interiors are often BLEND: list them in `opaque` |
| Opaque geometry is drawn with back faces culled | A single strip (window seal, lip) shows from one side: add its reversed copy. A single-skin body shows nothing from inside: it needs a lining |
| The shadow pass draws back faces | A lining set 3 to 15 mm inside the skin stripes the paint with shadow or folds the pillars. Keep it on the skin and inside the cabin only |
| 20 material slots; later ones fall back to the default | Merge before judging any shot |
| Only the scalar `metallicFactor` is read, never the metal map | A generated material with factor 1 and a map draws as dark solid metal and hides its colour texture: list it in `nonmetal` |
| The seat camera is set per file name in `AppInit.cpp` | A new car, or a right-hand-drive one, sits in the wrong seat until it gets a line there |
| Only `_Lens` / `_Emitter` parts under the six lamp anchors glow | Extra lights are unlit geometry until the engine learns them |

## What goes wrong in the mesh work

| Symptom | Cause | Do this |
|---|---|---|
| Fit of shell to car is centimetres off, scale uneven | Closest-point fitting fell into a wrong minimum | Pair points by shared UV and solve the affine map (`repair_shell.py` does) |
| Window mask is only the frame | Triangle centres were rasterised; flat glass is a few large triangles | Rasterise whole triangles; weight the surface fit by area |
| Ragged cut edge | Large triangles cross the outline | Split long edges near the outline before cutting; protect that band from decimation |
| Dark patches spread over a panel | A material assigned to faces, then decimated | Make it a separate object instead |
| Interior parts look like lumps; a second steering wheel sits in front of the real one | The generated shell has a whole cabin welded inside it | Render `Body` alone from inside (`render_view.py ... Body`); `repair_shell.py` strips it (`CABIN_BOX`) |
| A plane cut took part of the bumper | The part overlaps the body in depth | Split by connectivity: a loose piece is exact |
| Skin vanished near the rear arches | "Inboard of the skin" used as the test; tails taper | Test which way the face points |
| Blender render shows the lining through the roof | The viewport draws both sides | `render_view.py` culls like Swish; trust that |
| Swish crashes on Arch after a sync, far from your change | `rsync -a` kept old file times, so the build is stale | `cmake --build build-debug --clean-first` in `~/swish-agent`, then retry |

## Limits to state plainly

The scripts cut, rebuild and replace parts; they do not sculpt. The result is clean and believable at driving
distance and from the seat, with the generated shell's proportions. When the same fix has failed twice, stop
and change the approach: the cabin lining took six attempts because the first two failures were not read.

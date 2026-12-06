"""Re-rig a downloaded car GLB so Swish's named-rig loader accepts it, driven by a small JSON file.

    /Applications/Blender.app/Contents/MacOS/Blender -b --python tools/car_builder/rig_existing.py -- \
        in.glb rig.json out.blend out.glb

It flattens the source hierarchy (bakes every node transform into its mesh), scales to metres, puts the origin on
the ground at mid-wheelbase, then adds the Wheel_* / Caliper_* pivots, the lamp anchors with their *_Lamp spots,
names the windshield GLASS_FRONT and merges materials. Finishes by running validate_glb.py on the export.

rig.json (every "match" is a substring of a source node name, tested on the mesh node and all its ancestors):
    scale        number   source units to metres (100 for a centimetre model)
    yaw_deg      number   turn about up so the nose is on Blender -Y and the left on +X (default 0)
    wheels       [match]  everything that spins; split per corner by which quadrant it sits in
    calipers     [match]  everything that steers but does not spin; split the same way
    glass_front  match    the windshield pane
    lamps        {anchor: match}  for Headlight_L/R, TailLight_L/R, BrakeLight_L/R (two anchors may share meshes)
    merge        {material: material}  replace the first with the second
    steering_wheel  match  (optional) the steering wheel; its column axis is fitted to the rim plane
    opaque       [material]  drop the alpha (Swish draws every BLEND material as glass)
    nonmetal     {material: roughness or null}  metallic 0 (Swish reads only the metallic factor); a number also
                 replaces the roughness map, null keeps it
"""
import json
import math
import os
import sys

import bpy
import numpy as np
from mathutils import Matrix, Vector

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from validate_glb import validate  # noqa: E402


def bbox(objs):
    pts = [v.co for o in objs for v in o.data.vertices]  # meshes are flattened, so local = world
    lo = Vector([min(p[i] for p in pts) for i in range(3)])
    hi = Vector([max(p[i] for p in pts) for i in range(3)])
    return lo, hi


def centre(objs):
    lo, hi = bbox(objs)
    return (lo + hi) / 2


def empty(name, loc, children=()):
    e = bpy.data.objects.new(name, None)
    e.empty_display_size = 0.15
    e.location = loc
    bpy.context.scene.collection.objects.link(e)
    bpy.context.view_layer.update()
    for c in children:
        c.parent = e
        c.matrix_parent_inverse = e.matrix_world.inverted()  # "keep transform"
    return e


def flatten(spec):
    """Bake world transform + scale + yaw into each mesh, drop the source hierarchy. Returns {mesh object: name path}."""
    fix = Matrix.Rotation(math.radians(spec.get("yaw_deg", 0)), 4, "Z") @ Matrix.Scale(spec["scale"], 4)
    path = {}
    for o in [o for o in bpy.data.objects if o.type == "MESH"]:
        names, p = [], o
        while p:
            names.append(p.name)
            p = p.parent
        path[o] = "/".join(names)
        m = fix @ o.matrix_world
        if o.data.users > 1:
            o.data = o.data.copy()
        o.parent = None
        o.data.transform(m)
        if m.determinant() < 0:  # a mirrored source node would leave the faces inside out
            o.data.flip_normals()
        o.matrix_world = Matrix.Identity(4)
    for o in [o for o in bpy.data.objects if o.type != "MESH"]:
        bpy.data.objects.remove(o)
    return path


def pick(path, matches):
    found = [o for o, p in path.items() if any(m in p for m in matches)]
    if not found:
        raise SystemExit(f"rig.json: nothing matches {matches}")
    return found


def fix_materials(spec):
    """Apply the spec's "opaque" list, "nonmetal" map and "merge" map to the open file's materials."""
    for name in spec.get("opaque", []):
        alpha = bpy.data.materials[name].node_tree.nodes["Principled BSDF"].inputs["Alpha"]
        for link in list(alpha.links):
            bpy.data.materials[name].node_tree.links.remove(link)
        alpha.default_value = 1.0  # unlinked and 1 exports as alphaMode OPAQUE

    for name, rough in spec.get("nonmetal", {}).items():
        # Swish reads the scalar metallicFactor only, never the metal map: a generated material with factor 1 and a
        # map draws as solid metal and its colour texture disappears.
        tree = bpy.data.materials[name].node_tree
        for socket, value in (("Metallic", 0.0), ("Roughness", rough)):
            if value is None:  # null roughness: keep the material's own roughness map (Swish reads it)
                continue
            inp = tree.nodes["Principled BSDF"].inputs[socket]
            for link in list(inp.links):
                tree.links.remove(link)
            inp.default_value = value

    for old, new in spec.get("merge", {}).items():
        if old not in bpy.data.materials or new not in bpy.data.materials:
            raise SystemExit(f"rig.json merge: no material named {old if old not in bpy.data.materials else new}")
        bpy.data.materials[old].user_remap(bpy.data.materials[new])
        bpy.data.materials.remove(bpy.data.materials[old])


def rig(spec):
    path = flatten(spec)
    wheels, calipers = pick(path, spec["wheels"]), pick(path, spec["calipers"])

    # Corner = quadrant of the piece's centre. Blender frame: left +X, nose -Y.
    def corner(objs, left, front):
        return [o for o in objs if (centre([o]).x > 0) == left and (centre([o]).y < 0) == front]

    corners = {"FL": (True, True), "FR": (False, True), "RL": (True, False), "RR": (False, False)}
    # Origin: ground under the tyres, mid-wheelbase, on the centre line.
    hubs = [centre(corner(wheels, *q)) for q in corners.values()]
    shift = Vector((-sum(h.x for h in hubs) / 4, -sum(h.y for h in hubs) / 4, -bbox(wheels)[0].z))
    for o in path:
        o.data.transform(Matrix.Translation(shift))

    for tag, q in corners.items():
        spin = corner(wheels, *q)
        hub = centre(spin)  # no rotation on the Empty: local X = world X = the axle
        empty(f"Wheel_{tag}", hub, spin)
        empty(f"Caliper_{tag}", hub, corner(calipers, *q))

    for o in pick(path, [spec["glass_front"]]):
        o.name = "GLASS_FRONT"

    for anchor, match in spec["lamps"].items():
        meshes = pick(path, [match])
        a = empty(anchor, centre(meshes), [o for o in meshes if o.parent is None])
        lamp = bpy.data.objects.new(f"{anchor}_Lamp", bpy.data.lights.new(f"{anchor}_Lamp", "SPOT"))
        bpy.context.scene.collection.objects.link(lamp)
        lamp.parent = a
        # A Blender spot shines along local -Z: -90 deg about X aims it at the nose (-Y), +90 at the tail.
        lamp.rotation_euler = (math.radians(-90 if anchor.startswith("Headlight") else 90), 0, 0)

    if "steering_wheel" in spec:
        meshes = pick(path, [spec["steering_wheel"]])
        pts = np.array([v.co for o in meshes for v in o.data.vertices])
        # The rim is a flat ring: the direction of least spread is the column.
        axis = Vector(np.linalg.eigh(np.cov((pts - pts.mean(axis=0)).T))[1][:, 0])
        sw = empty("SteeringWheel", centre(meshes))
        sw.rotation_mode = "QUATERNION"
        sw.rotation_quaternion = Vector((0, -1, 0)).rotation_difference(axis if axis.y < 0 else -axis)  # local -Y = column
        bpy.context.view_layer.update()
        for o in meshes:
            o.parent = sw
            o.matrix_parent_inverse = sw.matrix_world.inverted()

    fix_materials(spec)


if __name__ == "__main__":
    src, spec_path, blend, glb = sys.argv[sys.argv.index("--") + 1:]
    with open(spec_path) as f:
        spec = json.load(f)
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.import_scene.gltf(filepath=src)
    bpy.context.view_layer.update()
    rig(spec)
    bpy.ops.wm.save_as_mainfile(filepath=os.path.abspath(blend))
    bpy.ops.export_scene.gltf(filepath=glb, export_format="GLB", export_yup=True, export_apply=True,
                              export_animations=False, export_lights=True, export_cameras=False)
    errors, warnings, info = validate(glb)
    print(f"rigged {glb}: {'PASS' if not errors else 'FAIL'} {info}")
    for e in errors + warnings:
        print("  ", e)
    sys.exit(1 if errors else 0)

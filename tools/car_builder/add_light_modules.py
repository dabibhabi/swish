"""Add emergency-light modules (a black housing with a coloured lens) to a car .blend from a JSON list.

    blender -b car.blend --python tools/car_builder/add_light_modules.py -- lights.json out.blend out.glb

lights.json: {"remove": [name prefixes of old light objects], "colours": {"Blue": [r, g, b], ...},
              "modules": [{"name", "colour", "at": [x, y, z], "facing": [x, y, z], "size": [width, height],
                           "seat_on": "Body"}]}
`facing` is the way the lens points. With `seat_on`, a ray is cast from `at` against `facing` onto that object and
the module is seated on the surface it hits, so it never floats or sinks; without it the module is placed at `at`.
Each module becomes "PoliceLight_<name>" with materials Trim_SatinBlack and PoliceLED_<colour>. The lenses are
unlit: Swish has no flashing-light support yet, the names are there for it.
Frame: Blender metres, nose -Y, left +X.
"""
import json
import sys

import bmesh
import bpy
from mathutils import Matrix, Vector
from mathutils.bvhtree import BVHTree

DEPTH, RIM, PROUD = 0.022, 0.006, 0.003  # housing depth, housing rim around the lens, lens standing proud


def box(bm, lo, hi, mat):
    verts = [bm.verts.new((x, y, z)) for x in (lo[0], hi[0]) for y in (lo[1], hi[1]) for z in (lo[2], hi[2])]
    faces = [bm.faces.new([verts[i] for i in f]) for f in
             ((0, 1, 3, 2), (4, 6, 7, 5), (0, 4, 5, 1), (2, 3, 7, 6), (0, 2, 6, 4), (1, 5, 7, 3))]
    for f in faces:
        f.material_index = mat
    bmesh.ops.recalc_face_normals(bm, faces=faces)


def main(spec_path, out_blend, out_glb):
    with open(spec_path) as f:
        spec = json.load(f)
    for o in [o for o in bpy.data.objects if o.name.startswith(tuple(spec.get("remove", [])))]:
        bpy.data.objects.remove(o)
    for colour, rgb in spec["colours"].items():  # a lens that reads as a lens when unlit
        bsdf = bpy.data.materials[f"PoliceLED_{colour}"].node_tree.nodes["Principled BSDF"]
        bsdf.inputs["Base Color"].default_value = (*rgb, 1.0)
        bsdf.inputs["Roughness"].default_value = 0.15
    deps = bpy.context.evaluated_depsgraph_get()
    trees = {}
    for m in spec["modules"]:
        at, facing = Vector(m["at"]), Vector(m["facing"]).normalized()
        w, h = m["size"]
        parent = bpy.data.objects[m.get("seat_on") or "Body"]
        if m.get("seat_on"):
            if parent.name not in trees:
                trees[parent.name] = BVHTree.FromObject(parent, deps)
            hit = trees[parent.name].ray_cast(parent.matrix_world.inverted() @ at, -facing)[0]
            if hit is None:
                raise SystemExit(f"lights.json: module {m['name']} sees no surface on {parent.name}")
            at = parent.matrix_world @ hit
        # Local frame: +Y out of the lens, +Z up. Back of the housing 4 mm into the surface.
        bm = bmesh.new()
        box(bm, (-w / 2 - RIM, -0.004, -h / 2 - RIM), (w / 2 + RIM, DEPTH - 0.004, h / 2 + RIM), 0)
        box(bm, (-w / 2, DEPTH - 0.004, -h / 2), (w / 2, DEPTH - 0.004 + PROUD, h / 2), 1)
        side = Vector((0, 0, 1)).cross(facing).normalized()
        frame = Matrix((side, facing, facing.cross(side))).transposed().to_4x4()
        frame.translation = at
        bm.transform(frame)
        me = bpy.data.meshes.new(f"PoliceLight_{m['name']}")
        bm.to_mesh(me)
        bm.free()
        me.materials.append(bpy.data.materials["Trim_SatinBlack"])
        me.materials.append(bpy.data.materials[f"PoliceLED_{m['colour']}"])
        o = bpy.data.objects.new(me.name, me)
        bpy.context.scene.collection.objects.link(o)
        o.parent = parent
        o.matrix_parent_inverse = parent.matrix_world.inverted()
        print(f"LIGHT {m['name']:22} {m['colour']:5} at ({at.x:+.3f}, {at.y:+.3f}, {at.z:+.3f})")
    bpy.ops.wm.save_as_mainfile(filepath=out_blend)
    bpy.ops.export_scene.gltf(filepath=out_glb, export_format="GLB", export_yup=True, export_apply=True,
                              export_animations=False, export_lights=True, export_cameras=False)


if __name__ == "__main__":
    main(*sys.argv[sys.argv.index("--") + 1:])

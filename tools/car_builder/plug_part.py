"""Fit a ready-made part (GLB) onto a pivot of a rigged car, replacing whatever meshes hang there now.

    blender -b car.blend --python tools/car_builder/plug_part.py -- part.glb Pivot out.blend out.glb [options]

Options, as key=value:
    yaw=180          turn the part about the pivot's local Z before placing it (a wheel whose face is on -Y)
    name=Wheel_Skin  rename the part's material (generated parts all arrive as "Material_0")
    scale=1.1        enlarge or shrink the part about its origin
    push=0.10        move the part this far along the pivot's local +Y (a steering wheel toward the driver; that is
                     its turning axis, so the pivot itself can stay)
    nonmetal=1       metallic 0, keeping the part's roughness and normal maps (Swish reads only the metallic factor)
    rough=0.6        non-metal with this flat roughness instead of the roughness map
    clear=Body,Interior_Dashboard   delete these objects' faces that sit in the part's space (prefix match)
    as=Interior_Dashboard_Hellcat   name for the new object (default <Pivot>_Part)
    replace=Interior_Dashboard      remove these objects (prefix match) instead of the pivot's own meshes
    fit_to=Interior_Dashboard_Hellcat   size and place the part by this object's box (read before it is removed):
                     same width, centred across the car, same top and same driver-side face. For a part that
                     arrives in its generator's own frame and scale.
The part must already be the right size, in metres, modelled about its own origin in the pivot's frame
(SteeringWheel: face toward +Y, +Z up the wheel). clear_space() is shared with make_steering_wheel.py.
"""
import math
import sys

import bmesh
import bpy
from mathutils import Matrix


def clear_space(pivot, radius, y_lo, y_hi, prefixes):
    """Delete faces of the named objects inside the cylinder about the pivot's local Y. A generated body or
    dashboard often has a part of its own modelled where the real one goes (a second steering wheel)."""
    to_local = pivot.matrix_world.inverted()
    for o in [o for o in bpy.data.objects if o.type == "MESH" and o.name.startswith(tuple(prefixes))]:
        bm = bmesh.new()
        bm.from_mesh(o.data)
        gone = []
        for f in bm.faces:
            c = to_local @ (o.matrix_world @ f.calc_center_median())
            if math.hypot(c.x, c.z) < radius and y_lo < c.y < y_hi:
                gone.append(f)
        bmesh.ops.delete(bm, geom=gone, context="FACES")
        bm.to_mesh(o.data)
        bm.free()
        print(f"CLEARED {len(gone)} faces of {o.name} from the part's space")


def main(part_path, pivot_name, out_blend, out_glb, *options):
    opt = dict(o.split("=", 1) for o in options)
    pivot = bpy.data.objects[pivot_name]
    box = None
    if "fit_to" in opt:
        target = bpy.data.objects[opt["fit_to"]]
        pts = [target.matrix_world @ v.co for v in target.data.vertices]
        box = ([min(p[i] for p in pts) for i in range(3)], [max(p[i] for p in pts) for i in range(3)])
    old = [o for o in bpy.data.objects if o.type == "MESH" and
           (o.name.startswith(tuple(opt["replace"].split(","))) if "replace" in opt else o.parent == pivot)]
    for o in old:
        bpy.data.objects.remove(o)
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=part_path)
    new = set(bpy.data.objects) - before
    meshes = [o for o in new if o.type == "MESH"]
    bpy.context.view_layer.update()
    lo, hi, radius = 1e9, -1e9, 0.0
    for o in meshes:
        o.data.transform(Matrix.Translation((0, float(opt.get("push", 0)), 0)) @ Matrix.Scale(float(opt.get("scale", 1)), 4) @
                         Matrix.Rotation(math.radians(float(opt.get("yaw", 0))), 4, "Z") @ o.matrix_world)
        if box:  # width, centre line, top and driver-side (+Y) face from the object being replaced
            co = [v.co.copy() for v in o.data.vertices]
            lo3 = [min(c[i] for c in co) for i in range(3)]
            hi3 = [max(c[i] for c in co) for i in range(3)]
            k = (box[1][0] - box[0][0]) / (hi3[0] - lo3[0])
            o.data.transform(Matrix.Translation(((box[0][0] + box[1][0]) / 2 - k * (lo3[0] + hi3[0]) / 2,
                                                 box[1][1] - k * hi3[1], box[1][2] - k * hi3[2])) @ Matrix.Scale(k, 4))
            print(f"FIT scale {k:.3f}")
        for v in o.data.vertices:  # extent in the pivot's frame, for clear_space
            lo, hi, radius = min(lo, v.co.y), max(hi, v.co.y), max(radius, math.hypot(v.co.x, v.co.z))
        o.data.transform(pivot.matrix_world)
        o.parent = None
        o.matrix_world = Matrix.Identity(4)
        o.parent = pivot
        o.matrix_parent_inverse = pivot.matrix_world.inverted()
        o.name = opt.get("as", f"{pivot_name}_Part")
        for m in o.data.materials:
            if "name" in opt:
                m.name = opt["name"]
            if "nonmetal" in opt or "rough" in opt:
                for socket, value in (("Metallic", 0.0), ("Roughness", float(opt["rough"]) if "rough" in opt else None)):
                    if value is None:
                        continue
                    inp = m.node_tree.nodes["Principled BSDF"].inputs[socket]
                    for link in list(inp.links):
                        m.node_tree.links.remove(link)
                    inp.default_value = value
    for o in new - set(meshes):
        bpy.data.objects.remove(o)
    print(f"PLUGGED {part_path.split('/')[-1]} on {pivot_name}: radius {radius:.3f} m, depth {lo:+.3f} to {hi:+.3f} m, "
          f"{sum(len(o.data.polygons) for o in meshes)} faces")
    if "clear" in opt:
        clear_space(pivot, radius + 0.04, lo - 0.10, hi + 0.12, opt["clear"].split(","))
    bpy.ops.wm.save_as_mainfile(filepath=out_blend)
    bpy.ops.export_scene.gltf(filepath=out_glb, export_format="GLB", export_yup=True, export_apply=True,
                              export_animations=False, export_lights=True, export_cameras=False)


if __name__ == "__main__":
    main(*sys.argv[sys.argv.index("--") + 1:])

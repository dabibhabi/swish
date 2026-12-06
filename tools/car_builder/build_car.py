"""Build a rig-correct car blockout in Blender from a small spec file, and export a GLB Swish can drive.

    /Applications/Blender.app/Contents/MacOS/Blender -b --python tools/car_builder/build_car.py -- \
        tools/car_builder/specs/coupe.json out/car.blend out/car.glb

What it makes: a lofted body from cross-sections, four wheels with tyre + rim, calipers, glass panes, lamps, a steering
wheel, and every pivot Empty and lamp with the exact names Swish's loader reads (docs/car-rig.md). The body is a
BLOCKOUT: correct size, stance and rig, not a finished surface. Model over it; the pivots and names stay valid.

Frames: Blender nose -Y, left +X, up +Z, origin on the ground at mid-wheelbase (exports to glTF nose +Z, left +X, Y up).
Units: metres. Run validate_glb.py on the result.
"""
import json
import math
import sys

import bmesh
import bpy
from mathutils import Matrix


def load_spec(path):
    with open(path) as f:
        s = json.load(f)
    d = {"name": "Car", "wheelbase": 2.45, "track_front": 1.58, "track_rear": 1.60, "wheel_radius": 0.34,
         "tyre_width": 0.26, "length": 4.50, "width": 1.85, "height": 1.30, "front_overhang": 1.00,
         "ground_clearance": 0.12, "paint": [0.55, 0.02, 0.03], "lamp_watts": 60.0, "sections": None}
    d.update(s)
    return d


# One body cross-section: (station 0..1 nose->tail, half-width frac of width/2, belt height frac, roof height frac).
# Roof frac 0 = no cabin at that station. Edit this table (or "sections" in the spec) to change the silhouette.
DEFAULT_SECTIONS = [
    (0.00, 0.62, 0.40, 0.00), (0.06, 0.88, 0.48, 0.00), (0.20, 0.98, 0.56, 0.00), (0.34, 1.00, 0.62, 0.00),
    (0.42, 1.00, 0.64, 0.86), (0.52, 0.98, 0.64, 1.00), (0.66, 0.98, 0.64, 0.96), (0.80, 1.00, 0.66, 0.74),
    (0.90, 0.98, 0.64, 0.00), (0.97, 0.90, 0.58, 0.00), (1.00, 0.70, 0.46, 0.00),
]


def mat(name, color, metallic=0.0, rough=0.5, emission=None, alpha=1.0):
    m = bpy.data.materials.new(name)
    m.use_nodes = True
    m.diffuse_color = (*color, 1.0)  # viewport colour, so previews are not all grey
    b = m.node_tree.nodes["Principled BSDF"]
    b.inputs["Base Color"].default_value = (*color, 1.0)
    b.inputs["Metallic"].default_value = metallic
    b.inputs["Roughness"].default_value = rough
    if emission:
        b.inputs["Emission Color"].default_value = (*emission, 1.0)
        b.inputs["Emission Strength"].default_value = 1.0
    if alpha < 1.0:
        b.inputs["Alpha"].default_value = alpha
        m.surface_render_method = "BLENDED"  # exports as alphaMode BLEND (glass)
    return m


def obj_from_bmesh(name, bm, material, parent=None, smooth=True):
    me = bpy.data.meshes.new(name)
    bm.normal_update()
    bm.to_mesh(me)
    bm.free()
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    me.materials.append(material)
    if smooth:
        for p in me.polygons:
            p.use_smooth = True
    if parent:
        o.parent = parent
        o.matrix_parent_inverse = parent.matrix_world.inverted()  # "keep transform"
    return o


def empty(name, loc, rot=(0, 0, 0), parent=None):
    e = bpy.data.objects.new(name, None)
    e.empty_display_size = 0.15
    e.location, e.rotation_euler = loc, rot
    bpy.context.scene.collection.objects.link(e)
    if parent:
        e.parent = parent
    bpy.context.view_layer.update()
    return e


def ring(bm, y, half_w, z_lo, z_belt, z_top):
    """One closed cross-section loop (in the X-Z plane at depth y), 10 verts, counter-clockwise seen from the nose."""
    hw_top = half_w * (0.72 if z_top > z_belt else 0.94)
    pts = [(-half_w * 0.86, z_lo), (half_w * 0.86, z_lo), (half_w, z_lo + 0.10), (half_w, z_belt - 0.06),
           (half_w * 0.97, z_belt), (hw_top, z_top), (hw_top * 0.55, z_top + (0.02 if z_top > z_belt else 0.0)),
           (-hw_top * 0.55, z_top + (0.02 if z_top > z_belt else 0.0)), (-hw_top, z_top), (-half_w * 0.97, z_belt)]
    pts.insert(10, (-half_w, z_belt - 0.06))
    pts.insert(11, (-half_w, z_lo + 0.10))
    return [bm.verts.new((x, y, z)) for x, z in pts]


def build_body(s, paint):
    bm = bmesh.new()
    L, W, H, gc = s["length"], s["width"], s["height"], s["ground_clearance"]
    y_nose = -(s["wheelbase"] / 2 + s["front_overhang"])
    rings = []
    for st, wf, bf, rf in (s["sections"] or DEFAULT_SECTIONS):
        z_belt = gc + (H - gc) * bf
        z_top = gc + (H - gc) * rf if rf > 0 else z_belt
        rings.append(ring(bm, y_nose + st * L, W / 2 * wf, gc, z_belt, max(z_top, z_belt)))
    for a, b in zip(rings, rings[1:]):
        n = len(a)
        for i in range(n):
            bm.faces.new((a[i], a[(i + 1) % n], b[(i + 1) % n], b[i]))
    bm.faces.new(list(reversed(rings[0])))
    bm.faces.new(rings[-1])
    o = obj_from_bmesh("Body", bm, paint)
    sub = o.modifiers.new("Subdivision", "SUBSURF")
    sub.levels = sub.render_levels = 2
    return o


def build_wheel(name, loc, s, mats):
    piv = empty(name, loc)  # local X = axle = world X: what the loader needs
    r, w = s["wheel_radius"], s["tyre_width"]
    for part, radius, depth, m in (("Tyre", r, w, mats["rubber"]), ("Rim", r * 0.68, w * 1.02, mats["rim"])):
        bm = bmesh.new()
        bmesh.ops.create_cone(bm, cap_ends=True, segments=32, radius1=radius, radius2=radius, depth=depth)
        bmesh.ops.rotate(bm, verts=bm.verts, cent=(0, 0, 0), matrix=Matrix.Rotation(math.pi / 2, 3, "Y"))
        bmesh.ops.translate(bm, verts=bm.verts, vec=loc)
        obj_from_bmesh(f"{name}_{part}", bm, m, parent=piv)
    cal = empty(name.replace("Wheel", "Caliper"), loc)  # same hub point; steers, never spins
    bm = bmesh.new()
    bmesh.ops.create_cube(bm, size=1.0)
    bmesh.ops.scale(bm, verts=bm.verts, vec=(w * 0.5, 0.10, 0.16))
    side = 1 if loc[0] > 0 else -1
    bmesh.ops.translate(bm, verts=bm.verts, vec=(loc[0] - side * w * 0.2, loc[1] + r * 0.42, loc[2] + r * 0.15))
    obj_from_bmesh(f"{cal.name}_Body", bm, mats["caliper"], parent=cal, smooth=False)


def quad(name, corners, material, parent=None):
    bm = bmesh.new()
    bm.faces.new([bm.verts.new(c) for c in corners])
    return obj_from_bmesh(name, bm, material, parent=parent, smooth=False)


def build_lamp(anchor, loc, facing, s, mats, kind):
    """anchor Empty + _Lens quad + _Lamp spot. facing = -1 nose (-Y), +1 tail (+Y)."""
    a = empty(anchor, loc)
    x, y, z = loc
    hw, hh = 0.11, 0.05
    yy = y + facing * 0.005
    lens_mat = mats["lens_white"] if kind == "head" else mats["lens_red"]
    quad(f"{anchor}_Lens", [(x - hw, yy, z - hh), (x + hw, yy, z - hh), (x + hw, yy, z + hh), (x - hw, yy, z + hh)][::facing],
         lens_mat, parent=a)
    ld = bpy.data.lights.new(f"{anchor}_Lamp", "SPOT")
    ld.energy = s["lamp_watts"] * (10.0 if kind == "head" else 1.0)
    ld.spot_size = math.radians(70 if kind == "head" else 120)
    ld.color = (1.0, 0.96, 0.9) if kind == "head" else (1.0, 0.05, 0.03)
    lo = bpy.data.objects.new(f"{anchor}_Lamp", ld)
    bpy.context.scene.collection.objects.link(lo)
    lo.parent = a
    lo.rotation_euler = (math.radians(90) * facing, 0, 0)  # a Blender spot shines along local -Z; aim it at -Y (nose) or +Y
    return a


def build(s):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    mats = {"paint": mat("Paint", s["paint"], metallic=0.7, rough=0.28), "rubber": mat("Rubber", (0.02, 0.02, 0.02), rough=0.85),
            "rim": mat("Rim", (0.62, 0.63, 0.65), metallic=1.0, rough=0.32), "caliper": mat("Caliper", (0.75, 0.05, 0.05), rough=0.4),
            "glass": mat("Glass", (0.05, 0.07, 0.08), rough=0.05, alpha=0.35), "trim": mat("Trim", (0.03, 0.03, 0.03), rough=0.5),
            "lens_white": mat("LensWhite", (0.9, 0.9, 0.9), rough=0.1, emission=(1.0, 0.96, 0.9)),
            "lens_red": mat("LensRed", (0.5, 0.02, 0.02), rough=0.15, emission=(1.0, 0.05, 0.03))}
    build_body(s, mats["paint"])
    wb, r = s["wheelbase"], s["wheel_radius"]
    for name, x, y in (("Wheel_FL", s["track_front"] / 2, -wb / 2), ("Wheel_FR", -s["track_front"] / 2, -wb / 2),
                       ("Wheel_RL", s["track_rear"] / 2, wb / 2), ("Wheel_RR", -s["track_rear"] / 2, wb / 2)):
        build_wheel(name, (x, y, r), s, mats)
    L, W, H, gc = s["length"], s["width"], s["height"], s["ground_clearance"]
    y_nose, y_tail = -(wb / 2 + s["front_overhang"]), -(wb / 2 + s["front_overhang"]) + L
    belt, roof = gc + (H - gc) * 0.64, gc + (H - gc) * 0.98
    # Windshield and rear glass as flat panes just proud of the blockout; the name must contain GLASS_FRONT.
    yw0, yw1, hw = y_nose + 0.36 * L, y_nose + 0.50 * L, W / 2 * 0.70
    quad("GLASS_FRONT", [(-hw, yw0, belt + 0.02), (hw, yw0, belt + 0.02), (hw * 0.86, yw1, roof + 0.02), (-hw * 0.86, yw1, roof + 0.02)], mats["glass"])
    yr0, yr1 = y_nose + 0.70 * L, y_nose + 0.86 * L
    quad("GLASS_REAR", [(-hw * 0.86, yr0, roof + 0.02), (hw * 0.86, yr0, roof + 0.02), (hw, yr1, belt + 0.04), (-hw, yr1, belt + 0.04)], mats["glass"])
    lz, lx = gc + (H - gc) * 0.42, W / 2 * 0.62
    build_lamp("Headlight_L", (lx, y_nose + 0.02, lz), -1, s, mats, "head")
    build_lamp("Headlight_R", (-lx, y_nose + 0.02, lz), -1, s, mats, "head")
    build_lamp("TailLight_L", (lx, y_tail - 0.02, lz + 0.08), +1, s, mats, "tail")
    build_lamp("TailLight_R", (-lx, y_tail - 0.02, lz + 0.08), +1, s, mats, "tail")
    build_lamp("BrakeLight_L", (lx * 0.6, y_tail - 0.02, lz + 0.08), +1, s, mats, "tail")
    build_lamp("BrakeLight_R", (-lx * 0.6, y_tail - 0.02, lz + 0.08), +1, s, mats, "tail")
    # Steering wheel: pivot on the column; Blender local -Y is the column axis (exports to glTF +Z).
    sw_loc = (W * 0.19, y_nose + 0.50 * L, belt - 0.05)
    sw = empty("SteeringWheel", sw_loc, rot=(math.radians(-25), 0, 0))
    bm = bmesh.new()
    bmesh.ops.create_circle(bm, segments=24, radius=0.18)
    inner = bmesh.ops.extrude_edge_only(bm, edges=bm.edges[:])["geom"]
    bmesh.ops.scale(bm, verts=[v for v in inner if isinstance(v, bmesh.types.BMVert)], vec=(0.86, 0.86, 1.0))
    bmesh.ops.rotate(bm, verts=bm.verts, cent=(0, 0, 0), matrix=Matrix.Rotation(math.pi / 2, 3, "X"))  # face the driver
    o = obj_from_bmesh("SteeringWheel_Rim", bm, mats["trim"], smooth=False)
    o.parent = sw
    bpy.context.view_layer.update()


def export(blend_path, glb_path):
    bpy.ops.wm.save_as_mainfile(filepath=blend_path)
    bpy.ops.export_scene.gltf(filepath=glb_path, export_format="GLB", export_yup=True, export_apply=True,
                              export_animations=False, export_lights=True, export_cameras=False)


if __name__ == "__main__":
    args = sys.argv[sys.argv.index("--") + 1:]
    spec = load_spec(args[0])
    build(spec)
    export(args[1], args[2])
    print(f"built {spec['name']}: {args[2]}")

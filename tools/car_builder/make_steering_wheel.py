"""Replace a rigged car's steering wheel with a modelled three-spoke sport wheel (Dodge / SRT pattern).

    blender -b car.blend --python tools/car_builder/make_steering_wheel.py -- out.blend out.glb

Needs the "SteeringWheel" pivot (its local +Y toward the driver, +Z up the wheel face) and the materials named in
MATS. Builds, in the pivot's frame: a rim with thumb grips, a slightly flat bottom, carbon top and bottom arcs and
a red centre mark; a cushion-shaped airbag pad with a chrome ring and badge; two side spokes with button pods; a
twin-leg lower spoke with a crossbar; shift paddles; a column shroud. Makes a small carbon-twill texture for the
"Carbon_Twill" material. Everything is one object under the pivot, so it turns with the pivot. Metres.
"""
import math
import os
import sys

import bmesh
import bpy
import numpy as np
from mathutils import Vector

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from plug_part import clear_space  # noqa: E402

RIM_R, RIM_A, RIM_B = 0.172, 0.0185, 0.0165   # centre-line radius; tube half-size across the rim / along the column
FLAT = 0.38                                   # rad either side of six o'clock that is flattened
PAD_FRONT = 0.056                             # airbag pad front, toward the driver from the rim plane
MATS = ["Interior_Plastic", "Carbon_Twill", "SRT_Wheel_Satin_Edge", "Rim_GlossBlack", "Caliper_Red"]
LEATHER, CARBON, CHROME, GLOSS, RED = range(5)
CLEAR_FROM = ("Body", "Interior_Dashboard")   # a generated shell or dashboard may carry a wheel of its own
UV_TILE = 0.016                               # m of surface per repeat of the carbon texture


def carbon_material():
    """2x2 twill: tows 8 px wide, alternate ones lit across or along, stepping one tow per row."""
    if "Carbon_Twill" in bpy.data.materials:
        return
    n, tow = 64, 8
    y, x = np.mgrid[0:n, 0:n]
    cx, cy = x // tow, y // tow
    warp = (cx + cy) % 4 < 2
    along = np.where(warp, x % tow, y % tow) / (tow - 1)
    shade = np.where(warp, 0.085, 0.035) * (0.55 + 0.9 * np.sin(along * math.pi))
    img = bpy.data.images.new("carbon_twill", n, n)
    img.pixels.foreach_set(np.dstack([shade, shade, shade * 1.05, np.ones_like(shade)]).astype(np.float32).ravel())
    img.pack()
    m = bpy.data.materials.new("Carbon_Twill")
    m.use_nodes = True
    bsdf = m.node_tree.nodes["Principled BSDF"]
    tex = m.node_tree.nodes.new("ShaderNodeTexImage")
    tex.image = img
    m.node_tree.links.new(tex.outputs["Color"], bsdf.inputs["Base Color"])
    bsdf.inputs["Metallic"].default_value, bsdf.inputs["Roughness"].default_value = 0.0, 0.14


def piece(bm, verts, faces, mat):
    """A closed piece from points; faces turned outward. Returns its faces."""
    vs = [bm.verts.new(p) for p in verts]
    fs = [bm.faces.new([vs[i] for i in f]) for f in faces]
    for f in fs:
        f.material_index = mat
    bmesh.ops.recalc_face_normals(bm, faces=fs)
    return fs


def loft(bm, sections, mat):
    """Closed tube through a list of equal-length point loops, capped at both ends."""
    n = len(sections[0])
    verts = [p for s in sections for p in s]
    faces = [tuple(range(n)), tuple(range(len(verts) - n, len(verts)))]
    for s in range(len(sections) - 1):
        a, b = s * n, (s + 1) * n
        faces += [(a + k, a + (k + 1) % n, b + (k + 1) % n, b + k) for k in range(n)]
    return piece(bm, verts, faces, mat)


def rr(w, h, r=0.3, n=4):
    """2D loop of a rounded rectangle about the origin; r is the corner radius as a share of the short side."""
    rad = r * min(w, h)
    return [(sx * (w / 2 - rad) + rad * math.cos(math.radians(a0 + 90 * k / n)),
             sz * (h / 2 - rad) + rad * math.sin(math.radians(a0 + 90 * k / n)))
            for sx, sz, a0 in ((1, 1, 0), (-1, 1, 90), (-1, -1, 180), (1, -1, 270)) for k in range(n + 1)]


def rounded_rect(cx, cz, w, h, y, r=0.3):
    """The loop lying in the wheel face at depth y."""
    return [(cx + u, y, cz + v) for u, v in rr(w, h, r)]


def across(x, cz, h, y0, y1, r=0.4):
    """A spoke's cross-section at station x: height h up the face, from depth y0 to y1."""
    return [(x, (y0 + y1) / 2 + u, cz + v) for u, v in rr(y1 - y0, h, r)]


def level(cx, z, w, y0, y1, r=0.4):
    """A leg's cross-section at height z: width w, from depth y0 to y1."""
    return [(cx + u, (y0 + y1) / 2 + v, z) for u, v in rr(w, y1 - y0, r)]


def box(bm, cx, cz, w, h, y0, y1, mat, r=0.3):
    return loft(bm, [rounded_rect(cx, cz, w, h, y0, r), rounded_rect(cx, cz, w, h, y1, r)], mat)


def cushion(a, b, y, scale=1.0, power=3.4, n=48):
    """Loop of a superellipse (the soft square of the airbag pad)."""
    pts = []
    for k in range(n):
        t = 2 * math.pi * k / n
        c, s = math.cos(t), math.sin(t)
        pts.append((scale * a * math.copysign(abs(c) ** (2 / power), c), y,
                    scale * b * math.copysign(abs(s) ** (2 / power), s)))
    return pts


def rim_radius(theta):
    d = abs(theta - math.pi)
    return RIM_R * (math.cos(FLAT) / math.cos(d) if d < FLAT else 1.0)


def build_rim(bm, uv):
    seg, sec = 120, 14
    rings = []
    for i in range(seg):
        th = 2 * math.pi * i / seg                         # 0 at twelve o'clock, clockwise for the driver
        grip = 1 + 0.16 * sum(math.exp(-((th - c) / 0.20) ** 2) for c in (math.radians(62), math.radians(298)))
        r, er = rim_radius(th), Vector((math.sin(th), 0, math.cos(th)))
        rings.append([bm.verts.new(er * (r + RIM_A * grip * math.cos(ph)) + Vector((0, RIM_B * grip * math.sin(ph), 0)))
                      for ph in (2 * math.pi * j / sec for j in range(sec))])
    for i in range(seg):
        mid = 2 * math.pi * (i + 0.5) / seg
        from_top = min(mid, 2 * math.pi - mid)
        mat = RED if from_top < 0.035 else CARBON if from_top < math.radians(48) or from_top > math.radians(128) else LEATHER
        for j in range(sec):
            f = bm.faces.new((rings[i][j], rings[(i + 1) % seg][j], rings[(i + 1) % seg][(j + 1) % sec], rings[i][(j + 1) % sec]))
            f.material_index = mat
            for loop, (di, dj) in zip(f.loops, ((0, 0), (1, 0), (1, 1), (0, 1))):  # along the rim, around the tube
                loop[uv].uv = ((i + di) / seg * 2 * math.pi * RIM_R / UV_TILE, (j + dj) / sec * 0.11 / UV_TILE)
    bmesh.ops.recalc_face_normals(bm, faces=list({f for ring in rings for v in ring for f in v.link_faces}))


def build(bm, uv):
    def add(faces):  # flat mapping across the wheel face, for the carbon on spokes
        for f in faces:
            for loop in f.loops:
                loop[uv].uv = (loop.vert.co.x / UV_TILE, loop.vert.co.z / UV_TILE)

    build_rim(bm, uv)
    # Airbag pad: a soft square, domed toward the driver, sitting a little below centre.
    a, b, cz = 0.083, 0.074, -0.012
    pad = [[(x, y, z + cz) for x, y, z in cushion(a, b, y, s)]
           for y, s in ((0.005, 0.96), (0.036, 1.0), (0.048, 0.95), (0.054, 0.80), (PAD_FRONT, 0.45), (PAD_FRONT + 0.001, 0.05))]
    add(loft(bm, pad, LEATHER))
    # Chrome ring on the pad face (a thin band between two soft squares), and the badge bar with its two red slashes.
    ring_o, ring_i = cushion(a, b, 0.0545, 0.70), cushion(a, b, 0.0545, 0.64)
    ring = [[(x, y + dy, z + cz) for x, y, z in loop] for loop, dy in
            ((ring_o, 0), (ring_o, 0.0035), (ring_i, 0.0035), (ring_i, 0))]
    n = len(ring_o)
    verts = [p for loop in ring for p in loop]
    add(piece(bm, verts, [(s * n + k, s * n + (k + 1) % n, ((s + 1) % 4) * n + (k + 1) % n, ((s + 1) % 4) * n + k)
                          for s in range(4) for k in range(n)], CHROME))
    # The pivot's +X is the car's left, which is the driver's left: the slashes go on the driver's right, at -X.
    add(box(bm, 0.006, cz + 0.004, 0.058, 0.013, PAD_FRONT - 0.004, PAD_FRONT + 0.0035, GLOSS, 0.35))
    for k in range(2):
        x0 = -0.045 + k * 0.008
        slash = [(x0, 0, cz - 0.0025), (x0 + 0.005, 0, cz - 0.0025), (x0 + 0.009, 0, cz + 0.0105), (x0 + 0.004, 0, cz + 0.0105)]
        add(loft(bm, [[(x, PAD_FRONT - 0.004, z) for x, _, z in slash], [(x, PAD_FRONT + 0.0035, z) for x, _, z in slash]], RED))
    for side in (-1, 1):
        # Side spoke: wide at the pad, narrowing to the rim, with its face a little behind the pad's.
        spoke = [across(side * x, cz + 0.004 + 0.012 * t, h, -0.004 - 0.006 * t, 0.030 - 0.010 * t)
                 for x, h, t in ((0.070, 0.092, 0.0), (0.100, 0.086, 0.35), (0.135, 0.066, 0.75), (RIM_R - 0.006, 0.050, 1.0))]
        add(loft(bm, spoke, LEATHER))
        # Button pod: a gloss plate carrying a four-way pad and a row of three keys.
        px = side * 0.112
        add(box(bm, px, cz + 0.006, 0.062, 0.070, 0.030, 0.0375, GLOSS, 0.22))
        for dx, dz, w, h in ((0, 0.030, 0.026, 0.011), (0, 0.006, 0.026, 0.011), (-0.019, 0.018, 0.011, 0.024),
                             (0.019, 0.018, 0.011, 0.024), (0, 0.018, 0.013, 0.011),
                             (-0.019, -0.016, 0.016, 0.014), (0, -0.016, 0.016, 0.014), (0.019, -0.016, 0.016, 0.014)):
            add(box(bm, px + dx, cz + dz, w, h, 0.0375, 0.0400, LEATHER, 0.3))
        # Lower spoke leg, pad corner down to the rim.
        leg = [level(side * x, z, 0.024, -0.006, 0.016) for x, z in
               ((0.046, cz - 0.060), (0.052, -0.105), (0.060, -0.140), (0.064, -rim_radius(math.pi) + 0.004))]
        add(loft(bm, leg, CARBON))
        # Shift paddle behind the spoke, upper outer corner.
        add(box(bm, side * 0.130, cz + 0.052, 0.030, 0.054, -0.030, -0.025, CHROME, 0.4))
    add(box(bm, 0, -0.128, 0.112, 0.026, -0.006, 0.016, CARBON, 0.4))       # crossbar of the lower spoke
    shroud = [[(rad * math.cos(t), y, rad * math.sin(t) + cz) for t in np.linspace(0, 2 * math.pi, 24, endpoint=False)]
              for y, rad in ((-0.085, 0.045), (0.006, 0.060))]
    add(loft(bm, shroud, LEATHER))                                           # column shroud


def main(out_blend, out_glb):
    pivot = bpy.data.objects["SteeringWheel"]
    for o in [o for o in pivot.children if o.type == "MESH"]:
        bpy.data.objects.remove(o)
    clear_space(pivot, RIM_R + 0.06, -0.14, 0.18, CLEAR_FROM)
    carbon_material()
    bm = bmesh.new()
    uv = bm.loops.layers.uv.new("UVMap")
    build(bm, uv)
    bm.transform(pivot.matrix_world)
    me = bpy.data.meshes.new("SteeringWheel_Mesh")
    bm.to_mesh(me)
    bm.free()
    for m in MATS:
        me.materials.append(bpy.data.materials[m])
    for p in me.polygons:
        p.use_smooth = True
    me.set_sharp_from_angle(angle=math.radians(38))
    o = bpy.data.objects.new("SteeringWheel_Mesh", me)
    bpy.context.scene.collection.objects.link(o)
    o.parent = pivot
    o.matrix_parent_inverse = pivot.matrix_world.inverted()
    print(f"STEERING WHEEL {len(me.polygons)} faces, {sum(len(p.vertices) - 2 for p in me.polygons)} triangles")
    bpy.ops.wm.save_as_mainfile(filepath=out_blend)
    bpy.ops.export_scene.gltf(filepath=out_glb, export_format="GLB", export_yup=True, export_apply=True,
                              export_animations=False, export_lights=True, export_cameras=False)


if __name__ == "__main__":
    main(*sys.argv[sys.argv.index("--") + 1:])

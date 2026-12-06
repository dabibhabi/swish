"""Replace a rigged car's wheels with modelled ones and give the wheel arches a clean lip.

    blender -b car.blend --python tools/car_builder/make_wheels.py -- out.blend out.glb

Needs the Wheel_* and Caliper_* pivots, a "Body" whose arches are circles of ARCH_RADIUS about the pivots
(repair_shell.py leaves them so) and the materials named in MATS. Each wheel is a tyre (lathed profile with
sidewall, shoulder and tread grooves), a rim (barrel, lip, five twin spokes, hub, cap, lug nuts) and a brake rotor
under Wheel_XX, and a caliper under Caliper_XX; each arch gets a wheel-well tub on the Body. Local frame: axle +X pointing out of the car, metres.
The right side is the left turned half a turn about the vertical, never mirrored (docs/car-rig.md).
"""
import math
import sys

import bmesh
import bpy
import numpy as np
from mathutils import Matrix, Vector

# 295/45 R20 on a 20 x 10 rim (Durango SRT). TYRE_R is the rig's rolling radius, so the car stays on the ground.
TYRE_R, TYRE_HALF_W, RIM_R = 0.400, 0.1475, 0.262
ARCH_RADIUS, ARCH_LIP = 0.47, 0.06
SPOKE_PAIRS, SEGMENTS = 5, 72
MATS = {"tyre": "Tyre_Rubber", "rim": "Rim_GlossBlack", "rotor": "Rotor_Steel", "caliper": "Caliper_Red",
        "liner": "WheelWell_Liner"}

# Profiles are (x along the axle, radius). Order matters: the surface faces to the left of travel, so going up a
# sidewall on the outer side then across the tread toward the car gives outward faces.
h, r = TYRE_HALF_W, TYRE_R
TREAD = [(h - 0.035, r)]
for g in (0.070, 0.024, -0.024, -0.070):  # circumferential grooves
    TREAD += [(g + 0.008, r), (g + 0.006, r - 0.008), (g - 0.006, r - 0.008), (g - 0.008, r)]
TREAD += [(-h + 0.035, r)]
TYRE = ([(h - 0.020, RIM_R + 0.004), (h - 0.006, RIM_R + 0.022), (h, RIM_R + 0.055), (h - 0.001, r - 0.045),
         (h - 0.008, r - 0.020), (h - 0.020, r - 0.006)] + TREAD +
        [(-h + 0.020, r - 0.006), (-h + 0.008, r - 0.020), (-h + 0.001, r - 0.045), (-h, RIM_R + 0.055),
         (-h + 0.006, RIM_R + 0.022), (-h + 0.020, RIM_R + 0.004)])
RIM = [(-0.128, RIM_R + 0.012), (-0.120, RIM_R - 0.020), (0.095, RIM_R - 0.020), (0.118, RIM_R - 0.014),
       (0.128, RIM_R), (0.129, RIM_R + 0.012), (0.116, RIM_R + 0.006)]


def lathe(bm, profile, mat):
    rings = [[bm.verts.new((x, rad * math.cos(a), rad * math.sin(a)))
              for a in np.linspace(0, 2 * math.pi, SEGMENTS, endpoint=False)] for x, rad in profile]
    for a, b in zip(rings, rings[1:]):
        for k in range(SEGMENTS):
            bm.faces.new((a[k], b[k], b[(k + 1) % SEGMENTS], a[(k + 1) % SEGMENTS])).material_index = mat


def solid(bm, verts, faces, mat):
    """A closed piece from corner points; its faces are turned outward afterwards."""
    vs = [bm.verts.new(p) for p in verts]
    fs = [bm.faces.new([vs[i] for i in f]) for f in faces]
    for f in fs:
        f.material_index = mat
    bmesh.ops.recalc_face_normals(bm, faces=fs)


def cylinder(bm, x0, x1, radius, mat, centre=(0.0, 0.0), n=24):
    ring = [(centre[0] + radius * math.cos(a), centre[1] + radius * math.sin(a))
            for a in np.linspace(0, 2 * math.pi, n, endpoint=False)]
    verts = [(x0, y, z) for y, z in ring] + [(x1, y, z) for y, z in ring]
    faces = [(k, (k + 1) % n, n + (k + 1) % n, n + k) for k in range(n)] + [tuple(range(n)), tuple(range(n, 2 * n))]
    solid(bm, verts, faces, mat)


def spoke(bm, angle, offset, mat):
    """One spoke as a closed beam: narrow at the hub, dished (set back at the hub, forward at the rim)."""
    ca, sa = math.cos(angle), math.sin(angle)
    verts = []
    stations = np.linspace(0.060, RIM_R - 0.016, 7)
    for rad in stations:
        t = (rad - stations[0]) / (stations[-1] - stations[0])
        face = 0.062 + 0.050 * t ** 1.6          # dish
        half, depth = 0.011 + 0.004 * t, 0.034 - 0.010 * t
        off = offset * (0.55 + 0.45 * t)          # the pair spreads toward the rim
        for dx, dw in ((face, -half), (face, half), (face - depth, half * 0.7), (face - depth, -half * 0.7)):
            w = off + dw
            verts.append((dx, rad * ca - w * sa, rad * sa + w * ca))
    faces = [(0, 1, 2, 3), tuple(range(len(verts) - 4, len(verts)))]
    for s in range(len(stations) - 1):
        a, b = s * 4, s * 4 + 4
        faces += [(a + k, a + (k + 1) % 4, b + (k + 1) % 4, b + k) for k in range(4)]
    solid(bm, verts, faces, mat)


def build_wheel():
    """Tyre, rim and rotor in the local frame. Material slots: 0 tyre, 1 rim, 2 rotor."""
    bm = bmesh.new()
    lathe(bm, TYRE, 0)
    lathe(bm, RIM, 1)
    for k in range(SPOKE_PAIRS):
        for off in (-0.026, 0.026):
            spoke(bm, 2 * math.pi * k / SPOKE_PAIRS + math.pi / 2, off, 1)
    cylinder(bm, 0.020, 0.068, 0.078, 1, n=40)           # hub
    cylinder(bm, 0.068, 0.082, 0.034, 1)                 # centre cap
    for k in range(5):
        a = 2 * math.pi * (k + 0.5) / 5 + math.pi / 2
        cylinder(bm, 0.068, 0.080, 0.011, 1, (0.055 * math.cos(a), 0.055 * math.sin(a)), n=6)  # lug nut
    cylinder(bm, -0.004, 0.030, 0.200, 2, n=SEGMENTS)    # rotor disc
    cylinder(bm, 0.030, 0.050, 0.095, 2, n=40)           # rotor hat
    return bm


def build_caliper(angle):
    """A six-piston style caliper: a closed arc block straddling the rotor, centred on `angle` in the wheel plane."""
    bm = bmesh.new()
    n, span = 12, math.radians(72)
    verts = []
    for a in np.linspace(angle - span / 2, angle + span / 2, n):
        taper = 1.0 - 0.25 * abs((a - angle) / (span / 2)) ** 3   # rounded ends
        for x, rad in ((-0.030, 0.150), (0.066 * taper, 0.150), (0.066 * taper, 0.228), (-0.030, 0.228)):
            verts.append((x, rad * math.cos(a), rad * math.sin(a)))
    faces = [(0, 1, 2, 3), tuple(range(len(verts) - 4, len(verts)))]
    for s in range(n - 1):
        a, b = s * 4, s * 4 + 4
        faces += [(a + k, a + (k + 1) % 4, b + (k + 1) % 4, b + k) for k in range(4)]
    solid(bm, verts, faces, 0)
    return bm


def build_liner():
    """Wheel-well tub: an arc of cylinder just outside the arch radius with a back wall, faces toward the wheel.
    Open below the sill line."""
    bm = bmesh.new()
    rad, x_out, x_in = ARCH_RADIUS + 0.012, 0.13, -0.33
    angles = np.linspace(math.radians(-27), math.radians(207), 40)
    outer = [bm.verts.new((x_out, rad * math.cos(a), rad * math.sin(a))) for a in angles]
    inner = [bm.verts.new((x_in, rad * math.cos(a), rad * math.sin(a))) for a in angles]
    hub = bm.verts.new((x_in, 0, 0))
    faces = [bm.faces.new((outer[k], inner[k], inner[k + 1], outer[k + 1])) for k in range(len(angles) - 1)]
    faces += [bm.faces.new((hub, inner[k], inner[k + 1])) for k in range(len(angles) - 1)]
    bm.normal_update()
    for f in faces:  # open surface, so set the facing by hand: wall toward the axle, back wall toward the wheel
        c = f.calc_center_median()
        want = Vector((1, 0, 0)) if abs(c.x - x_in) < 1e-6 else Vector((0, -c.y, -c.z))
        if f.normal.dot(want) < 0:
            f.normal_flip()
    return bm


def place(name, bm, materials, pivot, turn, at=None):
    """bmesh (local frame) -> object under `pivot`, baked into world position (at the pivot unless `at` is given)
    with the pivot left unrotated."""
    world = Matrix.Translation(at or pivot.matrix_world.translation) @ Matrix.Rotation(turn, 4, "Z")
    bm.transform(world)
    me = bpy.data.meshes.new(name)
    bm.to_mesh(me)
    for m in materials:
        me.materials.append(bpy.data.materials[m])
    for p in me.polygons:
        p.use_smooth = True
    me.set_sharp_from_angle(angle=math.radians(35))
    o = bpy.data.objects.new(name, me)
    bpy.context.scene.collection.objects.link(o)
    o.parent = pivot
    o.matrix_parent_inverse = pivot.matrix_world.inverted()
    return o


def arch_lips(body, hubs):
    """Turn each round arch edge 6 cm into the car so the wing has thickness; drop tyre scraps left under the sills."""
    bm = bmesh.new()
    bm.from_mesh(body.data)
    bm.normal_update()
    junk = [f for f in bm.faces if min(v.co.z for v in f.verts) < 0.19 and
            any(abs(f.calc_center_median().y - hub.y) < 0.85 for hub in hubs)]
    for hub in hubs:
        # The shell's own wheel-well surfaces, in shreds since its wheels were cut out: near the arch, the outer
        # skin faces out of the car and the well does not. (A test on distance inboard ate real skin: tails taper.)
        side = 1 if hub.x > 0 else -1
        for f in bm.faces:
            c = f.calc_center_median()
            if c.x * side > 0.45 and math.hypot(c.y - hub.y, c.z - hub.z) < ARCH_RADIUS + 0.08 and \
                    f.normal.x * side < 0.2:
                junk.append(f)
    junk = list(set(junk))
    bmesh.ops.delete(bm, geom=junk, context="FACES")
    for hub in hubs:
        side = 1 if hub.x > 0 else -1
        on_arch = {v for v in bm.verts if v.co.x * side > 0.45 and
                   abs(math.hypot(v.co.y - hub.y, v.co.z - hub.z) - ARCH_RADIUS) < 0.004}
        edges = [e for e in bm.edges if e.is_boundary and e.verts[0] in on_arch and e.verts[1] in on_arch]
        new = bmesh.ops.extrude_edge_only(bm, edges=edges)["geom"]
        bmesh.ops.translate(bm, verts=[x for x in new if isinstance(x, bmesh.types.BMVert)],
                            vec=(-side * ARCH_LIP, 0, 0))
    bm.to_mesh(body.data)
    bm.free()
    return len(junk)


def main(out_blend, out_glb):
    body = bpy.data.objects["Body"]
    pivots = {o.name[-2:]: o for o in bpy.data.objects if o.type == "EMPTY" and o.name.startswith("Wheel_")}
    for o in [o for o in bpy.data.objects if o.type == "MESH" and
              (o.name.startswith(("ArchMolding", "WheelWell")) or (o.parent and o.parent.name.startswith(("Wheel_", "Caliper_"))))]:
        bpy.data.objects.remove(o)
    hubs = [p.matrix_world.translation.copy() for p in pivots.values()]
    print(f"ARCH scraps removed: {arch_lips(body, hubs)} faces")
    xs = np.array([v.co for v in body.data.vertices])
    for tag, pivot in pivots.items():
        hub = pivot.matrix_world.translation
        left = hub.x > 0
        turn = 0.0 if left else math.pi
        near = (np.abs(xs[:, 1] - hub.y) < 0.2) & (xs[:, 2] > hub.z + ARCH_RADIUS) & (xs[:, 2] < hub.z + ARCH_RADIUS + 0.1)
        wing = np.abs(xs[near & ((xs[:, 0] > 0) == left), 0]).max()
        print(f"WHEEL {tag}: tyre outer face {abs(hub.x) + TYRE_HALF_W:.3f} m, wing {wing:.3f} m")
        place(f"Wheel_{tag}_Wheel", build_wheel(), [MATS["tyre"], MATS["rim"], MATS["rotor"]], pivot, turn)
        place(f"WheelWell_{tag}", build_liner(), [MATS["liner"]], body, turn, at=hub)
        # Front calipers sit behind the axle, rear ones ahead of it, both above centre. The angle is measured in
        # the world from +Y (tail) toward up; the half turn of a right-hand wheel maps a local angle a to pi - a.
        world_angle = math.radians(25) if tag[0] == "F" else math.radians(155)
        caliper = bpy.data.objects[f"Caliper_{tag}"]
        place(f"Caliper_{tag}_Body", build_caliper(world_angle if left else math.pi - world_angle),
              [MATS["caliper"]], caliper, turn)
    bpy.ops.wm.save_as_mainfile(filepath=out_blend)
    bpy.ops.export_scene.gltf(filepath=out_glb, export_format="GLB", export_yup=True, export_apply=True,
                              export_animations=False, export_lights=True, export_cameras=False)


if __name__ == "__main__":
    main(*sys.argv[sys.argv.index("--") + 1:])

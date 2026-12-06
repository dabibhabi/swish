"""Report a car .blend's mesh health and render fixed review views. Changes nothing in the file.

    blender -b car.blend --python tools/car_builder/inspect_car.py -- out_dir [eye_x eye_y eye_z]

Prints one line per mesh object: triangles, open (boundary) edges, non-manifold edges, loose shells, materials.
Writes front34.png, rear34.png, close.png (greenhouse), side.png, top.png and, when an eye position is given (Blender metres), cockpit.png.
"""
import math
import os
import sys

import bmesh
import bpy
from mathutils import Vector

args = sys.argv[sys.argv.index("--") + 1:]
out = args[0]
os.makedirs(out, exist_ok=True)

for o in sorted((o for o in bpy.data.objects if o.type == "MESH"), key=lambda o: -len(o.data.polygons)):
    bm = bmesh.new()
    bm.from_mesh(o.data)
    seen, shells = set(), 0
    for v in bm.verts:  # count connected pieces
        if v.index in seen:
            continue
        shells += 1
        stack = [v]
        while stack:
            w = stack.pop()
            if w.index in seen:
                continue
            seen.add(w.index)
            stack.extend(e.other_vert(w) for e in w.link_edges)
    tris = sum(len(f.verts) - 2 for f in bm.faces)
    print(f"MESH {o.name:38} parent={o.parent.name if o.parent else '-':16} tris={tris:7} "
          f"open={sum(e.is_boundary for e in bm.edges):6} nonmanifold={sum(not e.is_manifold and not e.is_boundary for e in bm.edges):5} "
          f"shells={shells:5} mats={[m.name for m in o.data.materials if m]}")
    bm.free()

for m in bpy.data.materials:  # see through glass in the review renders (nothing is saved)
    if m.surface_render_method == "BLENDED" or "glass" in m.name.lower():
        m.diffuse_color = (0.05, 0.08, 0.1, 0.3)
sc = bpy.context.scene
cam = bpy.data.objects.new("review_cam", bpy.data.cameras.new("review_cam"))
sc.collection.objects.link(cam)
sc.camera = cam
sc.render.engine = "BLENDER_WORKBENCH"
sh = sc.display.shading
sh.light, sh.color_type, sh.show_cavity, sh.show_backface_culling = "STUDIO", "TEXTURE", True, False
sc.render.resolution_x, sc.render.resolution_y = 1280, 720
views = {"front34": ((4.6, -6.2, 2.2), (0, 0, 0.8)), "rear34": ((-4.6, 6.2, 2.2), (0, 0, 0.8)),
         "close": ((2.7, -3.7, 2.3), (0.2, -0.6, 1.3)), "side": ((9.0, 0, 1.0), (0, 0, 0.9)), "top": ((0, 0.01, 11.0), (0, 0, 0))}
if len(args) >= 4:
    eye = tuple(float(a) for a in args[1:4])
    views["cockpit"] = (eye, (eye[0] * 0.6, eye[1] - 3.0, eye[2] - 0.25))
for name, (pos, target) in views.items():
    cam.location = pos
    cam.rotation_euler = (Vector(target) - Vector(pos)).to_track_quat("-Z", "Y").to_euler()
    cam.data.lens = 22 if name == "cockpit" else 50
    cam.data.clip_start = 0.02
    sc.render.filepath = os.path.join(out, name + ".png")
    bpy.ops.render.render(write_still=True)

"""Render one review view of a car .blend (flat studio shading, textures on, glass see-through). Saves nothing else.

    blender -b car.blend --python tools/car_builder/render_view.py -- out.png  cam_x cam_y cam_z  look_x look_y look_z  [lens_mm [only_name_prefix]]
"""
import sys

import bpy
from mathutils import Vector

a = sys.argv[sys.argv.index("--") + 1:]
pos, target, lens = Vector(map(float, a[1:4])), Vector(map(float, a[4:7])), float(a[7]) if len(a) > 7 else 50
for m in bpy.data.materials:
    if m.surface_render_method == "BLENDED" or "glass" in m.name.lower():
        m.diffuse_color = (0.05, 0.08, 0.1, 0.3)
    elif m.use_nodes and "Principled BSDF" in m.node_tree.nodes:  # show each material's own colour, not default grey
        m.diffuse_color = m.node_tree.nodes["Principled BSDF"].inputs["Base Color"].default_value
if len(a) > 8:  # show only objects whose name starts with this
    for o in bpy.data.objects:
        o.hide_render = not o.name.startswith(a[8])
sc = bpy.context.scene
cam = bpy.data.objects.new("review_cam", bpy.data.cameras.new("review_cam"))
sc.collection.objects.link(cam)
sc.camera, cam.location, cam.data.lens, cam.data.clip_start = cam, pos, lens, 0.02
cam.rotation_euler = (target - pos).to_track_quat("-Z", "Y").to_euler()
sc.render.engine = "BLENDER_WORKBENCH"
sh = sc.display.shading
sh.light, sh.color_type, sh.show_cavity, sh.show_backface_culling = "STUDIO", "TEXTURE", True, True  # cull as Swish does
sc.render.resolution_x, sc.render.resolution_y, sc.render.filepath = 1100, 700, a[0]
bpy.ops.render.render(write_still=True)

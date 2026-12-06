"""Line a single-skin car body from the inside, so the cabin does not show the back of the paint.

    blender -b car.blend --python tools/car_builder/make_lining.py -- out.blend out.glb

Copies the Body's faces above the belt line and behind the windshield base, turns them to face inward and gives
them the headliner material. The copy sits on the skin: the engine culls back faces, so from outside only the paint
draws and from the seat only the lining. It follows the pillars and window openings because it is the body's own
surface. Setting it inside the skin (3 to 15 mm, tried four ways) folds the thin pillars over themselves.
Old interior pieces named in REMOVE (made for an earlier body) are deleted.
"""
import sys

import bmesh
import bpy

BELT_Z, CABIN_FRONT_Y, TRIANGLES = 1.12, -1.20, 40000
MATERIAL = "Interior_Headliner"
REMOVE = ("Interior_APillar", "Interior_Headliner")


def main(out_blend, out_glb):
    body = bpy.data.objects["Body"]
    for o in [o for o in bpy.data.objects if o.type == "MESH" and o.name.startswith(REMOVE)]:
        bpy.data.objects.remove(o)
    bm = bmesh.new()
    bm.from_mesh(body.data)
    def outside_cabin(f):
        c = f.calc_center_median()
        return f.material_index != 0 or c.z <= BELT_Z or c.y < CABIN_FRONT_Y

    bmesh.ops.delete(bm, geom=[f for f in bm.faces if outside_cabin(f)], context="FACES")
    bmesh.ops.reverse_faces(bm, faces=bm.faces)
    me = bpy.data.meshes.new("Interior_Lining")
    bm.to_mesh(me)
    bm.free()
    me.materials.append(bpy.data.materials[MATERIAL])
    lining = bpy.data.objects.new("Interior_Lining", me)
    bpy.context.scene.collection.objects.link(lining)
    lining.parent = body
    lining.matrix_parent_inverse = body.matrix_world.inverted()
    bpy.context.view_layer.objects.active = lining
    dec = lining.modifiers.new("Decimate", "DECIMATE")
    dec.ratio = min(1.0, TRIANGLES / max(1, len(me.polygons)))
    bpy.ops.object.modifier_apply(modifier=dec.name)
    for p in lining.data.polygons:
        p.use_smooth = True
    print(f"LINING {len(lining.data.polygons)} triangles")
    bpy.ops.wm.save_as_mainfile(filepath=out_blend)
    bpy.ops.export_scene.gltf(filepath=out_glb, export_format="GLB", export_yup=True, export_apply=True,
                              export_animations=False, export_lights=True, export_cameras=False)


if __name__ == "__main__":
    main(*sys.argv[sys.argv.index("--") + 1:])

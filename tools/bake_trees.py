# VR-11: Quaternius Stylized Nature MegaKit (CC0) -> assets/trees/trees.glb, one mesh per species.
# Run on the Arch box: blender -b --factory-startup --python tools/bake_trees.py -- <megakit glTF dir> <out.glb>
import bpy, bmesh, random, mathutils, sys
SRC, OUT = sys.argv[sys.argv.index('--') + 1:][:2]
SPECIES = [('oak', 'CommonTree_1'), ('maple', 'CommonTree_2'), ('pine', 'Pine_5'), ('scrub', 'CommonTree_5')]
BARK_TRIS, LEAF_TRIS = 1200, 900
bpy.ops.wm.read_factory_settings(use_empty=True)
out = []
def only(o):
    bpy.ops.object.select_all(action='DESELECT'); o.select_set(True); bpy.context.view_layer.objects.active = o
for name, src in SPECIES:
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=f'{SRC}/{src}.gltf')
    o = [x for x in bpy.data.objects if x not in before and x.type == 'MESH'][0]
    only(o); bpy.ops.object.transform_apply(location=True, rotation=True, scale=True)
    leafmat = [i for i, m in enumerate(o.data.materials) if 'Lea' in m.name][0]
    bm = bmesh.new(); bm.from_mesh(o.data)
    leaf = [f for f in bm.faces if f.material_index == leafmat]
    # leaves: drop random cards (islands), grow the rest so the crown keeps its cover
    keep = min(1.0, LEAF_TRIS / len(leaf)); grow = (1.0 / keep) ** 0.5
    random.seed(7); seen = set(); dead = []
    for f in leaf:
        if f in seen: continue
        isl, stack = [], [f]
        while stack:
            g = stack.pop()
            if g in seen: continue
            seen.add(g); isl.append(g)
            for e in g.edges: stack.extend(x for x in e.link_faces if x not in seen and x.material_index == leafmat)
        if random.random() > keep: dead += isl; continue
        vs = {v for g in isl for v in g.verts}
        c = sum((v.co for v in vs), mathutils.Vector()) / len(vs)
        for v in vs: v.co = c + (v.co - c) * grow
    bmesh.ops.delete(bm, geom=dead, context='FACES')
    bm.to_mesh(o.data); bm.free()
    # bark: its own object, collapse-decimated whole (a vertex-group limited collapse shredded the trunks), rejoined
    only(o); bpy.ops.object.mode_set(mode='EDIT'); bpy.ops.mesh.select_all(action='DESELECT')
    o.active_material_index = leafmat; bpy.ops.object.material_slot_select(); bpy.ops.mesh.separate(type='SELECTED')
    bpy.ops.object.mode_set(mode='OBJECT')
    lo = [x for x in bpy.context.selected_objects if x != o][0]
    nb = sum(len(p.vertices) - 2 for p in o.data.polygons)
    md = o.modifiers.new('dec', 'DECIMATE'); md.ratio = min(1.0, BARK_TRIS / nb)
    only(o); bpy.ops.object.modifier_apply(modifier='dec')
    only(o); lo.select_set(True); bpy.ops.object.join()
    o.name = name; o.data.name = name
    o.data.calc_loop_triangles(); cnt = {}
    for t in o.data.loop_triangles:
        k = o.data.materials[t.material_index].name; cnt[k] = cnt.get(k, 0) + 1
    print('TREE', name, src, cnt, [round(x, 2) for x in o.dimensions])
    out.append(o)
bpy.ops.object.select_all(action='DESELECT')
for o in out: o.select_set(True)
bpy.ops.export_scene.gltf(filepath=OUT, export_format='GLB', use_selection=True, export_image_format='NONE',
                          export_vertex_color='NONE', export_yup=True, export_apply=True)

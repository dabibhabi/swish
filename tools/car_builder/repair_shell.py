"""Rebuild a torn AI-generated car body from its untouched source shell, with clean window and wheel openings.

    blender -b rigged_car.blend --python tools/car_builder/repair_shell.py -- source_shell.glb out.blend out.glb [triangles]

The rigged car must have a "Body" mesh cut from the source shell (same UVs), Wheel_* pivots and the materials
Trim_GlossBlack, Trim_SatinBlack, Glass_Windshield, Glass_DarkTint. Steps: fit the shell to the Body (affine fit over points that
share a UV) and weld it; find each window from the dark texture inside its zone and smooth its outline; move the
mesh edge onto that outline, lift the pane out as a glass object, add a seal lip; cut round wheel arches; split the
push bar off as its own part; decimate; swap the shell in as "Body"; strip the shell's own built-in cabin.
Frame: Blender metres, nose -Y, left +X, up +Z.
"""
import os
import sys

import bmesh
import bpy
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree
from scipy import ndimage
from scipy.sparse import coo_matrix
from scipy.sparse.csgraph import connected_components
from scipy.spatial import cKDTree

# Glass zones in the rigged car's frame: (id, min xyz, max xyz, outward direction the faces must face).
ZONES = [(1, (-0.95, -1.35, 1.15), (0.95, -0.10, 1.85), (0.0, -0.6, 0.8)),
         (2, (0.50, -0.95, 1.15), (1.15, 0.20, 1.85), (1.0, 0.0, 0.0)),
         (3, (-1.15, -0.95, 1.15), (-0.50, 0.20, 1.85), (-1.0, 0.0, 0.0))]
ARCH_RADIUS = 0.47    # m, wheel-arch opening around each Wheel_* pivot
WHEEL_INNER_X = 0.45  # m, the shell's wheels and wells lie outside this half-width
SEAL_DEPTH = 0.03     # m
GLASS_RECESS = 0.006  # m
PUSH_BAR = True       # loose shell pieces ahead of the bumper become the PushBar part
CABIN_BOX = ((-0.84, -1.25, 0.30), (0.84, 2.45, 1.72))  # m, the volume the shell's own interior may occupy
FLUSH_BAND = 0.06     # m, width around each window that is blended flush with the glass
DEBUG_DIR = os.environ.get("REPAIR_DEBUG")  # folder for mask images
DARK = 0.16  # texture luminance below this is glass or black trim


def mesh_arrays(me):
    v = np.empty(len(me.vertices) * 3)
    me.vertices.foreach_get("co", v)
    t = np.empty(len(me.polygons) * 3, dtype=np.int64)
    me.polygons.foreach_get("vertices", t)  # the shell is all triangles
    return v.reshape(-1, 3), t.reshape(-1, 3)


def vertex_uv(me):
    """One UV per vertex (the first loop that uses it)."""
    uv = np.empty(len(me.loops) * 2)
    me.uv_layers[0].data.foreach_get("uv", uv)
    lv = np.empty(len(me.loops), dtype=np.int64)
    me.loops.foreach_get("vertex_index", lv)
    out = np.zeros((len(me.vertices), 2))
    out[lv[::-1]] = uv.reshape(-1, 2)[::-1]
    return out


def fit(src, src_uv, dst, dst_uv):
    """Affine map (3x4) taking the source shell onto the car body. Pairs are points with the same UV: the body
    was cut from this shell, so its UVs still point at the place each vertex came from."""
    rng = np.random.default_rng(0)
    pick = rng.choice(len(dst), min(len(dst), 60000), replace=False)
    d, i = cKDTree(src_uv).query(dst_uv[pick])
    ok = d < 5e-4
    a, b = np.c_[src[i[ok]], np.ones(ok.sum())], dst[pick][ok]
    for _ in range(6):  # drop pairs that moved (edited parts), refit
        m = np.linalg.lstsq(a, b, rcond=None)[0]
        r = np.linalg.norm(a @ m - b, axis=1)
        keep = r < max(3 * np.median(r), 1e-4)
        a, b = a[keep], b[keep]
    return m, float(np.median(r)), int(keep.sum())


def load_shell(shell_path):
    body = bpy.data.objects["Body"]
    bv, _ = mesh_arrays(body.data)
    before = set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=shell_path)
    shell = next(o for o in set(bpy.data.objects) - before if o.type == "MESH")
    shell.name = "Shell"
    me = shell.data
    v, _ = mesh_arrays(me)
    m, err, n = fit(v, vertex_uv(me), bv, vertex_uv(body.data))
    print(f"FIT from {n} pairs, median error {err * 1000:.2f} mm, matrix rows:\n{m.T.round(4)}")
    me.vertices.foreach_set("co", (np.c_[v, np.ones(len(v))] @ m).ravel())
    shell.matrix_world.identity()
    shell.parent = None

    bpy.context.view_layer.objects.active = shell
    bpy.ops.object.select_all(action="DESELECT")
    shell.select_set(True)
    bpy.ops.object.mode_set(mode="EDIT")
    bpy.ops.mesh.select_all(action="SELECT")
    bpy.ops.mesh.remove_doubles(threshold=1e-5)
    bpy.ops.object.mode_set(mode="OBJECT")

    decimate(shell, 900000)  # enough for every detail; keeps the edge-refinement passes quick
    return shell


def decimate(obj, target_tris, protect=None):
    """Collapse to about target_tris, leaving the vertices in `protect` (indices) alone so cut edges stay clean."""
    bpy.context.view_layer.objects.active = obj
    dec = obj.modifiers.new("Decimate", "DECIMATE")
    dec.ratio = min(1.0, target_tris / max(1, len(obj.data.polygons)))
    if protect is not None:
        obj.vertex_groups.new(name="cut_edges").add([int(i) for i in protect], 1.0, "REPLACE")
        dec.vertex_group, dec.invert_vertex_group = "cut_edges", True
    bpy.ops.object.modifier_apply(modifier=dec.name)


def near_outline(op, p, band):
    """Which points lie within `band` of the opening's outline (and near its pane)."""
    U, W = p @ op["u"], p @ op["w"]
    on_pane = np.abs(p @ op["d"] - quad_terms(U, W) @ op["q"]) < 0.06
    return on_pane & (np.abs(np.hypot(U - op["c"][0], W - op["c"][1]) - outline_radius(op, U, W)) < band)


def refine(me, ops, max_len=0.007, passes=5):
    """Split long edges near the outlines, so that moving the mesh edge onto an outline moves vertices by millimetres."""
    for _ in range(passes):
        v, _ = mesh_arrays(me)
        e = np.empty(len(me.edges) * 2, dtype=np.int64)
        me.edges.foreach_get("vertices", e)
        e = e.reshape(-1, 2)
        mid = v[e].mean(1)
        long = np.linalg.norm(v[e[:, 0]] - v[e[:, 1]], axis=1) > max_len
        pick = np.flatnonzero(long & np.any([near_outline(op, mid, 0.03) for op in ops], axis=0))
        if not len(pick):
            break
        bm = bmesh.new()
        bm.from_mesh(me)
        bm.edges.ensure_lookup_table()
        bmesh.ops.subdivide_edges(bm, edges=[bm.edges[i] for i in pick], cuts=1)
        bmesh.ops.triangulate(bm, faces=[f for f in bm.faces if len(f.verts) > 3])
        bm.to_mesh(me)
        bm.free()


def face_data(me):
    """Per-face centre, unit normal and texture luminance of an all-triangle mesh."""
    v, tri = mesh_arrays(me)
    uv = np.empty(len(me.loops) * 2)
    me.uv_layers[0].data.foreach_get("uv", uv)
    uv = uv.reshape(-1, 3, 2).mean(1)
    img = next(n.image for n in me.materials[0].node_tree.nodes if n.type == "TEX_IMAGE" and
               n.outputs["Color"].links and n.outputs["Color"].links[0].to_socket.name == "Base Color")
    w, h = img.size
    px = np.empty(w * h * 4, dtype=np.float32)
    img.pixels.foreach_get(px)
    px = px.reshape(h, w, 4)
    lum = px[(uv[:, 1] % 1 * h).astype(int) % h, (uv[:, 0] % 1 * w).astype(int) % w, :3] @ [0.2126, 0.7152, 0.0722]
    nrm = np.cross(v[tri[:, 1]] - v[tri[:, 0]], v[tri[:, 2]] - v[tri[:, 0]])
    nrm /= np.linalg.norm(nrm, axis=1, keepdims=True) + 1e-20
    return v, tri, v[tri].mean(1), nrm, lum


def quad_terms(u, w):
    return np.c_[np.ones(len(u)), u, w, u * u, u * w, w * w]


def find_opening(corners, cen, nrm, lum, zone):
    """One window: its frame (u, w across the pane, d outward), the pane surface d = q(u, w), and a smooth
    outline r(angle) about a centre, from the dark faces in the zone. The outline is star-shaped by construction."""
    _, lo, hi, out = zone
    d = np.array(out) / np.linalg.norm(out)
    u = np.cross([0.0, 0.0, 1.0], d)
    u /= np.linalg.norm(u)
    w = np.cross(d, u)
    cand = (lum < DARK) & np.all(cen > lo, 1) & np.all(cen < hi, 1) & (nrm @ d > 0.35)
    U, W, D = cen @ u, cen @ w, cen @ d
    keep = cand.copy()
    # Area-weighted trimmed fit: the middle of a pane is a few large triangles, its edge thousands of small ones.
    # Mirrors and wipers stand more than 4 cm off the pane and drop out.
    sa = np.sqrt(0.5 * np.linalg.norm(np.cross(corners[:, 1] - corners[:, 0], corners[:, 2] - corners[:, 0]), axis=1))
    for tol in (0.15, 0.10, 0.07, 0.05, 0.04, 0.04):
        q = np.linalg.lstsq(quad_terms(U[keep], W[keep]) * sa[keep, None], D[keep] * sa[keep], rcond=None)[0]
        res = D - quad_terms(U, W) @ q
        keep = cand & (np.abs(res) < tol)
    print(f"  zone {zone[0]}: {cand.sum()} dark faces, {keep.sum()} on the pane")
    # Rasterise the kept triangles (flat glass is a few large ones, so centres alone leave the middle empty).
    cell = 0.008
    t = corners[keep]
    n = np.ceil(0.5 * np.linalg.norm(np.cross(t[:, 1] - t[:, 0], t[:, 2] - t[:, 0]), axis=1) / cell**2 * 4).astype(int)
    idx = np.repeat(np.arange(len(t)), n + 1)
    b1, b2 = np.random.default_rng(0).random((2, len(idx)))
    flip = b1 + b2 > 1
    b1[flip], b2[flip] = 1 - b1[flip], 1 - b2[flip]
    pts = t[idx, 0] + b1[:, None] * (t[idx, 1] - t[idx, 0]) + b2[:, None] * (t[idx, 2] - t[idx, 0])
    pu, pw = pts @ u, pts @ w
    u0, w0 = pu.min() - 0.05, pw.min() - 0.05
    grid = np.zeros((int((pu.max() - u0 + 0.05) / cell) + 1, int((pw.max() - w0 + 0.05) / cell) + 1), bool)
    grid[((pu - u0) / cell).astype(int), ((pw - w0) / cell).astype(int)] = True
    raw = grid.copy()
    grid = ndimage.binary_fill_holes(ndimage.binary_closing(grid, iterations=3))
    grid = ndimage.binary_opening(grid, structure=ndimage.generate_binary_structure(2, 1), iterations=4)  # drop slivers
    lab, _ = ndimage.label(grid)
    grid = lab == np.bincount(lab[lab > 0]).argmax()
    if DEBUG_DIR:  # red = dark faces on the pane, white = the opening kept
        rgba = np.zeros(grid.shape + (4,), np.float32)
        rgba[..., 0], rgba[..., 1], rgba[..., 2], rgba[..., 3] = raw | grid, grid, grid, 1
        img = bpy.data.images.new(f"mask{zone[0]}", grid.shape[0], grid.shape[1])
        img.pixels.foreach_set(rgba.transpose(1, 0, 2).ravel())
        img.filepath_raw, img.file_format = f"{DEBUG_DIR}/mask{zone[0]}.png", "PNG"
        img.save()
    gi, gj = np.nonzero(grid)
    c = np.array([gi.mean() * cell + u0, gj.mean() * cell + w0])
    pu, pw = gi * cell + u0 - c[0], gj * cell + w0 - c[1]
    nb = 240
    b = ((np.arctan2(pw, pu) + np.pi) / (2 * np.pi) * nb).astype(int) % nb
    r = np.zeros(nb)
    np.maximum.at(r, b, np.hypot(pu, pw))
    r = np.interp(np.arange(nb), np.flatnonzero(r), r[r > 0], period=nb)
    r = ndimage.gaussian_filter1d(r, 2.0, mode="wrap")
    return dict(u=u, w=w, d=d, q=q, c=c, r=r, zone=zone)


def outline_radius(op, U, W):
    a = (np.arctan2(W - op["c"][1], U - op["c"][0]) + np.pi) / (2 * np.pi) * len(op["r"])
    return np.interp(a, np.arange(len(op["r"]) + 1), np.r_[op["r"], op["r"][0]], period=len(op["r"]))


def cut_out(bm_faces_mask, v, tri, snap):
    """Vertices on the border of a face set get moved by snap(); returns the border vertex indices."""
    inside = np.zeros(len(v), bool)
    inside[tri[bm_faces_mask].ravel()] = True
    outside = np.zeros(len(v), bool)
    outside[tri[~bm_faces_mask].ravel()] = True
    border = np.flatnonzero(inside & outside)
    v[border] = snap(v[border])
    return border


def strip_interior(body):
    """A generated shell can carry a whole cabin (seats, dashboard, a steering wheel) welded into the same mesh,
    where it overlaps every real interior part. Delete the paint faces that are inside the cabin box AND enclosed:
    five rays fanned about the face normal all hit the body or its glass. Outer skin inside the box sees the sky
    and stays. Returns the number of faces removed."""
    bpy.context.view_layer.update()
    deps = bpy.context.evaluated_depsgraph_get()
    walls = [BVHTree.FromObject(o, deps) for o in [body] + [g for g in bpy.data.objects if g.name.startswith("GLASS_")]]
    lo, hi = Vector(CABIN_BOX[0]), Vector(CABIN_BOX[1])
    bm = bmesh.new()
    bm.from_mesh(body.data)
    bm.normal_update()
    gone = []
    for f in bm.faces:
        c = f.calc_center_median()
        if f.material_index != 0 or not all(lo[i] < c[i] < hi[i] for i in range(3)):
            continue
        n = f.normal
        u = n.orthogonal().normalized()
        w = n.cross(u)
        rays = [n] + [(n + 0.45 * d).normalized() for d in (u, -u, w, -w)]
        if all(any(t.ray_cast(c + r * 0.004, r)[0] is not None for t in walls) for r in rays):
            gone.append(f)
    bmesh.ops.delete(bm, geom=gone, context="FACES")
    bm.to_mesh(body.data)
    bm.free()
    return len(gone)


def repair(shell_path, out_blend, out_glb, target_tris=220000):
    shell, body = load_shell(shell_path), bpy.data.objects["Body"]
    me = shell.data
    v, tri, cen, nrm, lum = face_data(me)
    ops = [find_opening(v[tri], cen, nrm, lum, zone) for zone in ZONES]
    refine(me, ops)
    v, tri, cen, nrm, lum = face_data(me)
    remove = np.zeros(len(tri), bool)
    lip = {}  # border vertex -> inward direction (window seals)
    protect = []

    for op in ops:
        zone = op["zone"]
        U, W, D = cen @ op["u"], cen @ op["w"], cen @ op["d"]
        # everything inside the outline and near the pane goes, wipers and stray dark faces included
        g = (np.abs(D - quad_terms(U, W) @ op["q"]) < 0.10) & \
            (np.hypot(U - op["c"][0], W - op["c"][1]) < outline_radius(op, U, W))

        def snap(p, op=op):  # onto the outline, at the pane's depth: the glass rim is this same curve
            pu, pw = p @ op["u"] - op["c"][0], p @ op["w"] - op["c"][1]
            k = outline_radius(op, pu + op["c"][0], pw + op["c"][1]) / (np.hypot(pu, pw) + 1e-9)
            U2, W2 = op["c"][0] + pu * k, op["c"][1] + pw * k
            return np.outer(U2, op["u"]) + np.outer(W2, op["w"]) + np.outer(quad_terms(U2, W2) @ op["q"], op["d"])

        # Blend the 6 cm around the outline onto the pane's surface: generated shells are crumpled there
        # (wiper trough, pillar edge), and the edge must meet the glass.
        pu, pw, pd = v @ op["u"], v @ op["w"], v @ op["d"]
        res = pd - quad_terms(pu, pw) @ op["q"]
        t = np.clip((np.hypot(pu - op["c"][0], pw - op["c"][1]) - outline_radius(op, pu, pw)) / FLUSH_BAND, 0, 1)
        t = np.where(np.abs(res) < 0.08, t * t * (3 - 2 * t), 1.0)
        v += np.outer(res * (t - 1), op["d"])

        border = cut_out(g, v, tri, snap)
        for b in border:
            lip[int(b)] = -op["d"]
        remove |= g
        protect.append(np.flatnonzero(near_outline(op, v, 0.03)))
        print(f"OPENING {zone[0]}: {g.sum()} faces, border {len(border)} vertices, "
              f"size {2 * op['r'].max():.2f} m")

    # Wheels: the shell's own wheels go (the rig has real ones); the arch edge becomes a clean circle.
    hubs = [o for o in bpy.data.objects if o.name.startswith("Wheel_") and o.type == "EMPTY"]
    for hub in hubs:
        h = np.array(hub.matrix_world.translation)
        rr = np.hypot(cen[:, 1] - h[1], cen[:, 2] - h[2])
        side = (np.abs(cen[:, 0]) > WHEEL_INNER_X) & (np.sign(cen[:, 0]) == np.sign(h[0])) & ~remove
        # second term: the shell's tyre can sit lower than the rig's; nothing else is that close to the ground
        g = side & ((rr < ARCH_RADIUS) | ((rr < ARCH_RADIUS + 0.12) & (cen[:, 2] < h[2] - 0.28)))

        def snap(p, h=h):
            dy, dz = p[:, 1] - h[1], p[:, 2] - h[2]
            k = ARCH_RADIUS / (np.hypot(dy, dz) + 1e-9)
            q = p.copy()
            q[:, 1], q[:, 2] = h[1] + dy * k, h[2] + dz * k
            return q

        border = cut_out(g, v, tri, snap)
        remove |= g
        protect.append(border)
        print(f"WHEEL {hub.name}: {g.sum()} faces removed, border {len(border)}")

    # Push bar: everything ahead of the bumper becomes its own part with a plain material, so it does not depend
    # on the body texture and keeps its detail through the body's decimation.
    # Loose pieces of the shell: one that sticks out ahead of the main body is the push bar; one that reaches the
    # ground is wheel or axle junk (the rig has real wheels).
    n, lab = connected_components(coo_matrix((np.ones(len(tri) * 2), (np.r_[tri[:, 0], tri[:, 1]],
                                              np.r_[tri[:, 1], tri[:, 2]])), shape=(len(v), len(v))), directed=False)
    flab = lab[tri[:, 0]]
    main = np.bincount(flab).argmax()
    lo = np.full((n, 3), np.inf)
    np.minimum.at(lo, flab, v[tri].min(1))
    front = lo[main, 1]
    remove |= (flab != main) & (lo[flab, 2] < 0.02)
    if PUSH_BAR:
        g = (flab != main) & (lo[flab, 1] < front - 0.10) & ~remove
        used, inv = np.unique(tri[g], return_inverse=True)
        pm = bpy.data.meshes.new("PushBar")
        pm.from_pydata(v[used].tolist(), [], inv.reshape(-1, 3).tolist())
        pm.materials.append(bpy.data.materials["Trim_SatinBlack"])
        bar = bpy.data.objects.new("PushBar", pm)
        bpy.context.scene.collection.objects.link(bar)
        bar.parent = body
        sm = bar.modifiers.new("Smooth", "SMOOTH")  # generated surfaces are lumpy
        sm.factor, sm.iterations = 0.5, 6
        bpy.context.view_layer.objects.active = bar
        bpy.ops.object.modifier_apply(modifier=sm.name)
        decimate(bar, 14000)
        for poly in bar.data.polygons:
            poly.use_smooth = True
        remove |= g
        print(f"PUSHBAR {g.sum()} faces split off")

    me.vertices.foreach_set("co", v.ravel())
    keep = np.zeros(len(v), np.int32)
    keep[np.concatenate(protect)] = 1
    me.attributes.new("cut_edge", "INT", "POINT").data.foreach_set("value", keep)  # survives the re-indexing below
    seal = len(me.materials)
    me.materials.append(bpy.data.materials["Trim_GlossBlack"])  # before the bmesh round trip, or the index is lost
    bm = bmesh.new()
    bm.from_mesh(me)
    bm.faces.ensure_lookup_table()
    bm.verts.ensure_lookup_table()
    bmesh.ops.delete(bm, geom=[bm.faces[i] for i in np.flatnonzero(remove)], context="FACES")
    # Window seals: push the opening's edge 3 cm into the cabin so the shell reads as having thickness.
    edges = [e for e in bm.edges if e.is_boundary and e.verts[0].index in lip and e.verts[1].index in lip]
    dirs = {vv: lip[vv.index] for e in edges for vv in e.verts}
    ext = bmesh.ops.extrude_edge_only(bm, edges=edges)["geom"]
    strips = [x for x in ext if isinstance(x, bmesh.types.BMFace)]
    cut_edge = bm.verts.layers.int["cut_edge"]
    for f in strips:
        f.material_index = seal
        for vv in f.verts:
            if vv not in dirs:  # a new vertex: find the border vertex it was extruded from
                src = next(o for e in vv.link_edges for o in [e.other_vert(vv)] if dirs.get(o) is not None)
                vv.co += Vector(dirs[src]) * SEAL_DEPTH
                vv[cut_edge] = 1  # or the decimation shreds the strip
                dirs[vv] = None
    # The engine culls back faces, so a strip is seen from one side only: add its other side.
    back = bmesh.ops.duplicate(bm, geom=strips)["geom"]
    bmesh.ops.reverse_faces(bm, faces=[x for x in back if isinstance(x, bmesh.types.BMFace)])
    bm.to_mesh(me)
    bm.free()
    me.materials[0] = body.data.materials[0]

    for o in [o for o in bpy.data.objects if o.name.startswith(("GLASS_", "Trim_DoorGlassSurround"))]:
        bpy.data.objects.remove(o)
    names = {1: ("GLASS_FRONT_Windshield", "Glass_Windshield"), 2: ("GLASS_LEFT_Front", "Glass_DarkTint"),
             3: ("GLASS_RIGHT_Front", "Glass_DarkTint")}
    for op in ops:
        gid = op["zone"][0]
        # A new pane on the fitted surface, as rings of the outline shrunk toward its centre: smooth, and its rim
        # is the same curve the body edge was moved onto. (The shell's own glass is lumpy and in pieces.)
        ang = np.arange(0, len(op["r"]), 2)
        th = ang / len(op["r"]) * 2 * np.pi - np.pi
        rings = 10
        f = np.r_[0.0, np.repeat(np.arange(1, rings + 1) / rings, len(ang))]
        pu = op["c"][0] + f * np.r_[0.0, np.tile(op["r"][ang] * np.cos(th), rings)]
        pw = op["c"][1] + f * np.r_[0.0, np.tile(op["r"][ang] * np.sin(th), rings)]
        depth = quad_terms(pu, pw) @ op["q"] - GLASS_RECESS
        co = np.outer(pu, op["u"]) + np.outer(pw, op["w"]) + np.outer(depth, op["d"])
        n = len(ang)
        faces = [(0, 1 + k, 1 + (k + 1) % n) for k in range(n)]
        for ring in range(rings - 1):
            a0, a1 = 1 + ring * n, 1 + (ring + 1) * n
            faces += [(a0 + k, a1 + k, a1 + (k + 1) % n, a0 + (k + 1) % n) for k in range(n)]
        gm = bpy.data.meshes.new(names[gid][0])
        gm.from_pydata(co.tolist(), [], faces)
        gm.materials.append(bpy.data.materials[names[gid][1]])
        for poly in gm.polygons:
            poly.use_smooth = True
        bpy.context.scene.collection.objects.link(bpy.data.objects.new(names[gid][0], gm))

    # The repaired shell becomes the car's Body; everything parented to the old Body keeps its place.
    keep = np.zeros(len(me.vertices), np.int32)
    me.attributes["cut_edge"].data.foreach_get("value", keep)
    decimate(shell, int(target_tris), np.flatnonzero(keep))
    me = shell.data
    print(f"BODY {len(me.polygons)} triangles")
    old = body.data
    body.data = me
    bpy.data.objects.remove(shell)
    bpy.data.meshes.remove(old)
    print(f"INTERIOR {strip_interior(body)} faces of the shell's own cabin removed")
    for poly in body.data.polygons:
        poly.use_smooth = True
    bpy.ops.wm.save_as_mainfile(filepath=out_blend)
    bpy.ops.export_scene.gltf(filepath=out_glb, export_format="GLB", export_yup=True, export_apply=True,
                              export_animations=False, export_lights=True, export_cameras=False)


if __name__ == "__main__":
    repair(*sys.argv[sys.argv.index("--") + 1:])

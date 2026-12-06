#!/usr/bin/env python3
"""Check a car GLB against Swish's named-rig contract, without running Swish or Blender.

    python3 tools/car_builder/validate_glb.py path/to/car.glb [--json]

Mirrors the loader's checks (src/scene/Entity/CarRig.h, CarLights.h, docs/car-rig.md section 1). Exit 0 = every
hard check passes. Standard library only. shortcut: reads node transforms only (no mesh data), so "spinning pieces
under Wheel_XX" is checked as "has at least one mesh descendant"; upgrade if the loader's rule changes.
"""
import json
import math
import struct
import sys

WHEELS = ["Wheel_FL", "Wheel_FR", "Wheel_RL", "Wheel_RR"]
# authored glTF frame: Y up, nose +Z, left +X. Quadrant signs (x, z) per corner.
QUAD = {"Wheel_FL": (+1, +1), "Wheel_FR": (-1, +1), "Wheel_RL": (+1, -1), "Wheel_RR": (-1, -1)}
LAMPS_REQUIRED = ["Headlight_L_Lamp", "Headlight_R_Lamp", "TailLight_L_Lamp", "TailLight_R_Lamp",
                  "BrakeLight_L_Lamp", "BrakeLight_R_Lamp"]
LAMPS_OPTIONAL = ["RearLightBar_Lamp"]
OPTIONAL_PIVOTS = ["Caliper_FL", "Caliper_FR", "Caliper_RL", "Caliper_RR", "SteeringWheel", "Needle_RPM",
                   "Needle_Speed", "Wiper_Driver", "Wiper_Passenger"]
MAX_MATERIALS = 20  # MAT_CAR_0 .. MAT_CAR_19


def read_glb_json(path):
    with open(path, "rb") as f:
        magic, _version, _length = struct.unpack("<4sII", f.read(12))
        if magic != b"glTF":
            raise SystemExit(f"{path}: not a GLB file")
        clen, ctype = struct.unpack("<I4s", f.read(8))
        if ctype != b"JSON":
            raise SystemExit(f"{path}: first chunk is not JSON")
        return json.loads(f.read(clen))


def mat_mul(a, b):
    return [[sum(a[i][k] * b[k][j] for k in range(4)) for j in range(4)] for i in range(4)]


def local_matrix(n):
    if "matrix" in n:
        m = n["matrix"]  # column-major
        return [[m[c * 4 + r] for c in range(4)] for r in range(4)]
    tx, ty, tz = n.get("translation", [0, 0, 0])
    x, y, z, w = n.get("rotation", [0, 0, 0, 1])
    sx, sy, sz = n.get("scale", [1, 1, 1])
    r = [[1 - 2 * (y * y + z * z), 2 * (x * y - z * w), 2 * (x * z + y * w)],
         [2 * (x * y + z * w), 1 - 2 * (x * x + z * z), 2 * (y * z - x * w)],
         [2 * (x * z - y * w), 2 * (y * z + x * w), 1 - 2 * (x * x + y * y)]]
    return [[r[0][0] * sx, r[0][1] * sy, r[0][2] * sz, tx],
            [r[1][0] * sx, r[1][1] * sy, r[1][2] * sz, ty],
            [r[2][0] * sx, r[2][1] * sy, r[2][2] * sz, tz],
            [0, 0, 0, 1]]


def validate(path):
    g = read_glb_json(path)
    nodes = g.get("nodes", [])
    parent = {}
    for i, n in enumerate(nodes):
        for c in n.get("children", []):
            parent[c] = i
    world = {}

    def wm(i):
        if i not in world:
            m = local_matrix(nodes[i])
            world[i] = mat_mul(wm(parent[i]), m) if i in parent else m
        return world[i]

    by_name = {}
    for i, n in enumerate(nodes):
        by_name.setdefault(n.get("name", ""), []).append(i)

    def has_mesh_below(i):
        return "mesh" in nodes[i] or any(has_mesh_below(c) for c in nodes[i].get("children", []))

    def col(m, k):
        v = [m[0][k], m[1][k], m[2][k]]
        L = math.sqrt(sum(c * c for c in v)) or 1.0
        return [c / L for c in v], L

    errors, warnings, info = [], [], {}

    # --- wheels: all four or the loader falls back to clustering ---
    hubs = {}
    for w in WHEELS:
        ids = by_name.get(w, [])
        if len(ids) != 1:
            errors.append(f"{w}: expected exactly 1 node, found {len(ids)}")
            continue
        i = ids[0]
        m = wm(i)
        x, y, z = m[0][3], m[1][3], m[2][3]
        hubs[w] = (x, y, z)
        qx, qz = QUAD[w]
        if x * qx <= 0 or z * qz <= 0:
            errors.append(f"{w}: hub ({x:.3f}, {y:.3f}, {z:.3f}) is in the wrong quadrant (want x{'+' if qx > 0 else '-'}, z{'+' if qz > 0 else '-'}; nose +Z, left +X)")
        if not (0.4 <= abs(x) <= 1.2):
            errors.append(f"{w}: |x| = {abs(x):.3f} m outside 0.4-1.2 (half track)")
        if not (0.8 <= abs(z) <= 1.8):
            errors.append(f"{w}: |z| = {abs(z):.3f} m outside 0.8-1.8 (axle to origin; put the origin mid-wheelbase)")
        if not (0.2 <= y <= 0.6):
            errors.append(f"{w}: hub height y = {y:.3f} m outside 0.2-0.6")
        axle, sx = col(m, 0)  # local X = axle. Car space lateral is authored X.
        if abs(axle[0]) < 0.9:
            errors.append(f"{w}: local X axis {[round(c, 2) for c in axle]} is not lateral (need |x| >= 0.9)")
        scales = [col(m, k)[1] for k in range(3)]
        if any(abs(s - 1.0) > 1e-3 for s in scales):
            warnings.append(f"{w}: pivot scale {[round(s, 3) for s in scales]} is not (1,1,1)")
        if not has_mesh_below(i):
            errors.append(f"{w}: no mesh under the pivot (nothing would spin)")
        if not (0.25 <= y <= 0.45):
            errors.append(f"{w}: rolling radius (hub height) {y:.3f} m outside 0.25-0.45")
        if i in parent and nodes[parent[i]].get("name") in WHEELS:
            errors.append(f"{w}: parented under another wheel pivot")
    if len(hubs) == 4:
        info["wheelbase_m"] = round(abs(hubs["Wheel_FL"][2] - hubs["Wheel_RL"][2]), 3)
        info["track_front_m"] = round(abs(hubs["Wheel_FL"][0] - hubs["Wheel_FR"][0]), 3)
        info["track_rear_m"] = round(abs(hubs["Wheel_RL"][0] - hubs["Wheel_RR"][0]), 3)
        info["wheel_radius_m"] = round(sum(h[1] for h in hubs.values()) / 4, 3)
        if not (1.8 <= info["wheelbase_m"] <= 3.2):
            warnings.append(f"wheelbase {info['wheelbase_m']} m outside 1.8-3.2: the car profile will not use it")

    # --- lights: exact names, the node must carry KHR_lights_punctual ---
    lamps = 0
    for name in LAMPS_REQUIRED + LAMPS_OPTIONAL:
        ids = by_name.get(name, [])
        if not ids:
            (warnings if name in LAMPS_OPTIONAL else errors).append(f"{name}: missing (the light is silently absent in Swish)")
            continue
        n = nodes[ids[0]]
        if "KHR_lights_punctual" not in n.get("extensions", {}):
            errors.append(f"{name}: node has no KHR_lights_punctual light (export with lights on)")
            continue
        lamps += 1
        beam = [-c for c in col(wm(ids[0]), 2)[0]]  # local -Z
        want = +1 if name.startswith("Headlight") else -1
        if beam[2] * want < 0.5:
            errors.append(f"{name}: beam (local -Z) points {[round(c, 2) for c in beam]}, want {'nose +Z' if want > 0 else 'tail -Z'}")
    info["lamps"] = lamps

    # --- the rest ---
    if not any("GLASS_FRONT" in (n.get("name") or "") for n in nodes):
        warnings.append("no node name contains GLASS_FRONT: no windshield rain or wiper clear")
    for p in OPTIONAL_PIVOTS:
        if p not in by_name:
            info.setdefault("optional_missing", []).append(p)
    if g.get("skins"):
        errors.append(f"{len(g['skins'])} skin(s) found: use plain Empties, never an Armature")
    if g.get("animations"):
        warnings.append("animations present: export with animations off (the pose is driven at runtime)")
    nmat = len(g.get("materials", []))
    info["materials"] = nmat
    if nmat > MAX_MATERIALS:
        errors.append(f"{nmat} materials: Swish has {MAX_MATERIALS} car material slots")
    info["nodes"], info["meshes"] = len(nodes), len(g.get("meshes", []))
    tris = 0
    for mesh in g.get("meshes", []):
        for prim in mesh.get("primitives", []):
            acc = g["accessors"][prim["indices"]] if "indices" in prim else g["accessors"][prim["attributes"]["POSITION"]]
            tris += acc["count"] // 3
    info["triangles"] = tris
    if tris > 1_500_000:
        warnings.append(f"{tris:,} triangles: heavy for a car (the shipped 993 is the reference; aim under 1.5 M)")
    return errors, warnings, info


def main():
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    errors, warnings, info = validate(sys.argv[1])
    if "--json" in sys.argv:
        print(json.dumps({"ok": not errors, "errors": errors, "warnings": warnings, "info": info}, indent=1))
    else:
        print(f"{sys.argv[1]}: {'PASS' if not errors else 'FAIL'}  {info}")
        for e in errors:
            print("  ERROR  ", e)
        for w in warnings:
            print("  warning", w)
    sys.exit(1 if errors else 0)


if __name__ == "__main__":
    main()

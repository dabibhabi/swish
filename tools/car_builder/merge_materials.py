"""Merge a car .blend's materials down to Swish's 20 slots, from a JSON file with "merge" and "opaque"
(same keys as rig_existing.py). Exports a GLB and runs the validator on it.

    blender -b car.blend --python tools/car_builder/merge_materials.py -- materials.json out.blend out.glb
"""
import json
import os
import sys

import bpy

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from rig_existing import fix_materials  # noqa: E402
from validate_glb import validate  # noqa: E402

spec_path, blend, glb = sys.argv[sys.argv.index("--") + 1:]
with open(spec_path) as f:
    fix_materials(json.load(f))
bpy.ops.wm.save_as_mainfile(filepath=os.path.abspath(blend))
bpy.ops.export_scene.gltf(filepath=glb, export_format="GLB", export_yup=True, export_apply=True,
                          export_animations=False, export_lights=True, export_cameras=False)
errors, warnings, info = validate(glb)
print(f"merged {glb}: {'PASS' if not errors else 'FAIL'} {info}")
for e in errors + warnings:
    print("  ", e)
sys.exit(1 if errors else 0)

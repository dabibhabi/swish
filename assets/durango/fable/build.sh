#!/bin/bash
# Rebuild the repaired police Durango from the rigged v6 file and the untouched Meshy shell. Run on Arch from the
# repo root:  bash assets/durango/fable/build.sh <version>      e.g. v11  ->  durango_hellcat_police-v11-fable.glb
set -euo pipefail
V=${1:?usage: build.sh <version>}; D=$PWD/assets/durango; F=$D/fable; T=tools/car_builder; W=$F/work; mkdir -p "$W"
run() { blender -b "$1" --python "$T/$2" -- "${@:3}" 2>&1 | grep -E "^(FIT|OPENING|WHEEL|ARCH|PUSHBAR|BODY|INTERIOR|LINING|STEERING|PLUGGED|FIT|CLEARED|LIGHT|lights.json|merged|   )|Error|Traceback|line [0-9]" || true; }
run "$D/durango_hellcat_police-v6.blend" repair_shell.py "$D/durango_hellcat_body_matte-v2.glb" "$W/1-shell.blend" "$W/1.glb"
run "$W/1-shell.blend" make_wheels.py "$W/2-wheels.blend" "$W/2.glb"
run "$W/2-wheels.blend" make_lining.py "$W/3-lining.blend" "$W/3.glb"
run "$W/3-lining.blend" plug_part.py "$D/hellcat-dashboard-retextured-v2.glb" Body "$W/3a-dash.blend" "$W/3a.glb" yaw=180 replace=Interior_Dashboard fit_to=Interior_Dashboard_Hellcat as=Interior_Dashboard_Hellcat name=Dashboard_Skin nonmetal=1
run "$W/3a-dash.blend" plug_part.py "$D/hellcat-factory-wheel.glb" SteeringWheel "$W/3b-wheel.blend" "$W/3b.glb" yaw=180 scale=1.30 push=0.10 name=Wheel_Factory_Skin nonmetal=1 clear=Body,Interior_Dashboard
run "$W/3b-wheel.blend" add_light_modules.py "$F/police_lights.json" "$W/4-lights.blend" "$W/4.glb"
run "$W/4-lights.blend" merge_materials.py "$F/materials.json" "$F/durango_hellcat_police-$V-fable.blend" "$F/durango_hellcat_police-$V-fable.glb"
rm -rf "$W"

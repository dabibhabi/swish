---
name: glb-car-pipeline
description: GLB car loading, mesh normalization, wheel-piece grouping, and material-slot assignment for Swish. Use when touching ModelManager car load, cars/ assets, car_analyzer, or wheel ancestry/corner recovery.
---

# GLB car pipeline

## Docs
- [`docs/car_system.md`](docs/car_system.md) — load + normalization
- [`docs/wheels/README.md`](docs/wheels/README.md) — loader grouping decision
- Tool: `tools/car_analyzer`

## Phase A loader facts (shipped)
- GLB has no explicit wheel pivots — **loader-side grouping** by ancestry + exact translation clusters 1,138 wheel pieces into 4 corners.
- Piece nodes carry baked camber (1°/2°) + 180° left-side flip → per-corner frames and spin signs.
- Measured radii ~0.346/0.363 m; signs L+1 / R−1.

## Materials
- Car materials use `MAT_CAR_0 … MAT_CAR_19`. A second distinct GLB collides unless you partition or extend `MaterialId` and rebuild descriptors.
- Prefer reskin via `DrawCall::color` for traffic variants.

## Rules
- Keep physics out of the loader — loader recovers frames; `WheelKinematics` / `CarEntity` animate them.
- Do not require Blender re-export for pivot fixes unless grouping fails on a new asset.

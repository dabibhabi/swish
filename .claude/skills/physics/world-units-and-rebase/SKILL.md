---
name: world-units-and-rebase
description: Swish coordinate and unit conventions — util::units::kWuPerMetre (1 m = 1000 WU), WU↔SI conversion, treadmill origin rebase, and render-frame vs true-frame Z. Use whenever physics, traffic, road sampling, draw matrices, or positions touch units or the endless-road rebase.
---

# World units & origin rebase

## Units
- 1 scene-metre = 1000 world units (WU): `swish::util::units::kWuPerMetre` in `src/utils/units/Units.h` (the old `WORLD_SCALE` was removed 2026-09-29). Helpers `m()`, `ft()`, `to_m()`, `to_ft()`, `kPi`; never re-type `1000`, `0.3048` or pi.
- Physics math in pure headers (`CarPhysics.h` umbrella and its topic headers, `WheelKinematics.h`, traffic models) is **SI** (m, m/s, m/s²).
- Entity state and draw matrices are **WU**. Convert only at the `CarEntity` / App boundary.
- `CarEntity.h` keeps a private `kWorldUnitsPerMeter` alias of `kWuPerMetre`. Rough guide: 1 mph ≈ 447 WU/s.
- Getting SI/WU backwards is the most common physics bug in this codebase.

## Origin rebase (treadmill)
The endless corridor keeps render Z small for float32 precision:

$$ z_{\text{render}} = z_{\text{true}} + \text{origin\_shift} $$

- Rebase when `|renderZ| > kRebaseThreshold` (≈ 1.2 km).
- Shift by whole multiples of `kChunkLen` (300 m = 300 000 WU).
- Anything with a world Z (player, traffic, point lights) must follow the same convention — either store true Z and convert at draw time, or subtract the rebase delta when it fires.
- Symptom of getting it wrong: teleport ~300 m along the road every ~1.2 km of driving.

## Road Y
Always set Y from `RoadGeometry::road_surface_y(x)` after pose update. The road is crowned (`kCrownSlope = 0.02`); a flat Y sinks outer-lane wheels into asphalt.

## Related
- Full traffic implications → `traffic-system` skill
- Corridor details → `endless-corridor` skill / `docs/endless-road.md`

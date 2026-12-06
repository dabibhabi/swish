---
name: wheel-phase-b-spec
description: Wheel Phase B (ride height + quarter-car suspension) invariants, stability bound, substep rules, and test contracts. Use when planning or implementing suspension_step, ride height, or body heave/pitch/roll visuals.
---

# Wheel Phase B — ride height + suspension

**Status:** planned (Phase A shipped 2026-07-24). Ground truth: `docs/wheels/README.md`, `docs/wheels/research/03-implementation-plan.md` §2.3.

## Invariants (non-negotiable)
1. State + `suspension_step` live in `WheelKinematics.h` — pure header, same contract as `wheel_spin_step`.
2. **Compose into draw matrices only. Never write `m_position` or `m_rotation`.** Ribbon follower and crown Y-snap own those.
3. Fixed substep `h = 1/240 s`, accumulated from variable frame dt; clamp substeps per frame after stalls.
4. Semi-implicit (symplectic) Euler: **velocity updates before position** in the same step.
5. Call update **after** treadmill update so hub road samples use the current frame's road.
6. Road sample = four O(1) `RoadGeometry::road_surface_y` evaluations (crown) — not a new raycast.
7. Debug sliders `#ifdef SWISH_DEBUG_UI`; defaults must equal shipped constants (target fₙ ≈ 1.4 Hz, ζ ≈ 0.45).

## Stability bound
For natural frequency ωₙ and damping ratio ζ:

$$ h < \frac{2}{\omega_n}\left(\sqrt{1+\zeta^2} - \zeta\right) $$

Document margin at max slider stiffness. Defaults must stay bounded at `h = 1/240`.

## Scope
- **In:** crown ride-height / attitude, visual heave/pitch/roll from four corner z.
- **Out:** weight transfer (dive/squat/lean) — deferred past Phase B.

## Tests (must ship with implementation)
1. 29 mm crown-step response — overshoot consistent with ζ; settle ≈ 4/(ζ·ωₙ).
2. Stability at h=1/240 with max-slider stiffness — no divergence over bounded steps.

## Agent pipeline
1. `vehicle-dynamics-engineer` (spec step) — math/spec first
2. `vehicle-dynamics-engineer` (implement step) — wire into CarEntity/App
3. `debug-ui-engineer` — gated sliders
4. `build-verify-engineer` — tests + screenshots + CHANGELOG

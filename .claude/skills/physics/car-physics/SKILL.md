---
name: car-physics
description: Vehicle dynamics and math for the Swish car — longitudinal force balance, the dynamic bicycle model with saturating tires, friction-circle limits, understeer/stability, steering geometry, wheel rolling kinematics, suspension (Wheel Phase B), and the WU↔SI unit boundary. Use whenever the task touches car handling, acceleration, braking, top speed, steering, yaw/slip/drift, grip, tires, wheelbase, suspension, ride height, wheel spin, or a physics tuning/stability bug.
---

# Car physics & math

## 1. Architecture: pure math headers, unit-tested, no GPU

The physics is deliberately split so it can be tested without a Vulkan device:

| File | Contains | Units |
|---|---|---|
| [`src/scene/Entity/CarPhysics.h`](src/scene/Entity/CarPhysics.h) (umbrella; split 2026-09-29) over [`CarParams.h`](src/scene/Entity/CarParams.h) (`CarParams`, `TireParams`), `Powertrain.h`, `Tire.h`, `Drivetrain.h`, [`Longitudinal.h`](src/scene/Entity/Longitudinal.h) (`longitudinal_accel`), [`Bicycle.h`](src/scene/Entity/Bicycle.h) (`dynamic_bicycle_deriv`, `max_yaw_rate`, `steady_state_top_speed`), `WetGrip.h` | **SI** |
| [`src/scene/Entity/WheelKinematics.h`](src/scene/Entity/WheelKinematics.h) | `wrap_angle_2pi`, `wheel_spin_step` | **SI** |
| [`src/scene/Entity/CarEntity.cpp`](src/scene/Entity/CarEntity.cpp) | State, integration, input, draw matrices | **WU**, converts at the boundary |
| [`tests/test_car_physics.cpp`](tests/test_car_physics.cpp) | Catch2 cases for all of the above | SI |

**Keep this split.** New physics goes in a pure header with no GLFW/GLM/Vulkan dependency and gets
test coverage in `tests/` (register the file in `tests/CMakeLists.txt`). `CarEntity` is the only
place that converts units and owns state. `tests/golden/car_trajectory.csv` (`test_golden_car.cpp`) pins the real
`CarEntity::update`: never regenerate it to make a physics refactor pass.

**Unit boundary:** 1 scene-metre = 1000 world units = `util::units::kWuPerMetre` (`utils/units/Units.h`); `CarEntity.h`
keeps `kWorldUnitsPerMeter` as a private alias of it. Physics computes in m, m/s, m/s²; positions and
speeds stored on the entity are WU. 1 mph ≈ 447 WU/s. Getting this backwards is the most common
physics bug in this codebase — every formula below is SI unless the table says otherwise.

## 2. Longitudinal: an emergent top speed, not a clamp

`longitudinal_accel(v, throttle, brake, p)` returns net m/s²:

$$ F_{\text{drive}} = \texttt{throttle}\cdot\min\!\left(\frac{P_{\max}\,\eta}{\max(|v|,\,3)},\; \mu m g\right) $$
$$ F_{\text{brake}} = \texttt{brake}\cdot\mu m g,\qquad
   F_{\text{drag}} = \tfrac12 \rho C_d A v^2,\qquad
   F_{\text{roll}} = C_{rr} m g \;(|v| > 0.05) $$
$$ \dot v = \frac{F_{\text{drive}} - \operatorname{sgn}(v)\,(F_{\text{brake}} + F_{\text{drag}} + F_{\text{roll}})}{m} $$

`CarParams` defaults (992 Turbo S, AWD): m = 1670 kg, P<sub>max</sub> = 478 kW (~641 hp),
η = 0.85, C<sub>d</sub> = 0.39, A = 2.10 m², ρ = 1.225, C<sub>rr</sub> = 0.013, g = 9.81,
μ = 1.10, wheelbase = 2.45 m.

Three properties that are load-bearing — **do not "fix" them into a clamp**:

- **Top speed emerges** from `F_drive = F_drag + F_roll` (~92 m/s ≈ 205 mph). `steady_state_top_speed`
  finds it by 64-step bisection over [0, 150] m/s, valid because thrust falls and drag rises
  monotonically. `kMaxForwardSpeed` (92 000 WU/s) exists **only** to normalize UI/effects — it is
  not a speed limiter. Only reverse is hard-capped (`kMaxReverseSpeed`).
- **Launch is traction-limited**, not power-limited: at v→0 the `P·η/v` term explodes, so the
  `μmg` cap dominates and a₀ ≈ μg ≈ 10.8 m/s². The `max(|v|, 3.0)` floor exists to dodge the 1/v
  singularity, not to shape the curve.
- **Braking is tire-limited** at ~μg (≈1.1 g). `CarEntity::update` additionally zeroes the speed on
  a sign flip while braking so the car cannot be dragged backwards.

If a change makes acceleration feel wrong, check which regime you are in before touching constants:
below ~30 m/s it's the traction cap, above it's power ÷ v against v² drag.

## 3. Lateral: dynamic bicycle with saturating tires

`dynamic_bicycle_deriv(vx, vl, r, delta, p, t)` in a **right-positive body frame**:

$$ \alpha_f = \frac{v_l + a r}{\max(|v_x|,1)} - \delta,\qquad
   \alpha_r = \frac{v_l - b r}{\max(|v_x|,1)} $$
$$ F_{zf} = \frac{mgb}{L},\quad F_{zr} = \frac{mga}{L},\qquad
   F_{yf} = \operatorname{clamp}(-C_{\alpha f}\alpha_f,\ \pm\mu F_{zf}),\quad
   F_{yr} = \operatorname{clamp}(-C_{\alpha r}\alpha_r,\ \pm\mu F_{zr}) $$
$$ \dot v_l = \frac{F_{yf}+F_{yr}}{m} - v_x r,\qquad \dot r = \frac{a F_{yf} - b F_{yr}}{I_z} $$

`TireParams`: a = 1.49 m, b = 0.96 m (CG ≈ 61 % of the wheelbase back — rear-engine 911),
I<sub>z</sub> = 2600 kg·m², C<sub>αf</sub> = 80 000 N/rad, C<sub>αr</sub> = 150 000 N/rad.

**Why those stiffnesses.** The understeer gradient
$K = \frac{W_f}{C_{\alpha f}} - \frac{W_r}{C_{\alpha r}}$ must stay positive or the car has a finite
critical speed and spins. With W<sub>f</sub> = mgb/L ≈ 6418 N and W<sub>r</sub> = mga/L ≈ 9962 N:

$$ K = \frac{6418}{80000} - \frac{9962}{150000} = 0.0802 - 0.0664 = +0.0138 \ \text{rad} > 0 $$

Equivalently, stability needs $C_{\alpha r}/C_{\alpha f} > a/b \approx 1.55$; the shipped ratio is
1.875. **If you retune either cornering stiffness, re-check this inequality** — dropping the rear
stiffness or raising the front is how you accidentally build a car that snaps into a spin at speed.

**Friction circle.** After integrating, yaw rate is clamped to
$|r| \le \mu g / \max(|v_x|,1)$ (`max_yaw_rate`), i.e. lateral accel ≤ μg. Because
$\dot v_l = a_y - v_x r \to 0$ when saturated, this also stops sideslip growing without bound under
a sustained over-steer input. Lateral velocity is separately clamped to ±|vₓ|.

**Low-speed handoff.** The dynamic model's 1/vₓ is singular near standstill, so `CarEntity::update`
uses the kinematic yaw rate $r = (v_x/L)\tan\delta$ below `kBlendSpeed` = 5 m/s and `glm::mix`es
into the dynamic result over 5 → 8 m/s. While kinematic, it keeps `m_yaw_rate = r_kin` and
`m_lateral_velocity = 0` so the handoff has no discontinuity. **Preserve that state-priming** if you
touch the blend — dropping it produces a visible jolt at 5 m/s.

**Sign convention (easy to break):** yaw rate is right-positive but heading is applied as
`m_rotation.y -= degrees(r)·dt`, and forward is `(cos yaw, 0, −sin yaw)` with
`right = forward × up`. Any new lateral term must match that handedness.

## 4. Steering

Kinematic/control constants live in `CarEntity.h`, separate from the dynamics constants in
`CarParams`:

| Constant | Value | Note |
|---|---|---|
| `kMaxSteer` | 35° | road-wheel lock |
| `kWheelLockToDeg` | 450° | steering-wheel lock-to-lock |
| `kSteerRatio` | 450/35 ≈ 12.86 | road-wheel angle → steering-wheel angle (used by the cabin wheel + gizmo) |
| `kSteerRate` | 90 °/s | rate while a key is held |
| `kSteerReturn` | 120 °/s | self-centring when released |
| `kWheelbase` | 2450 WU (2.45 m) | matches `CarParams::wheelbase` |

There is deliberately **no speed-based steering-authority taper** any more — the μ·F<sub>z</sub> tire
saturation is the real high-speed grip limit. Do not re-add a `kSteerRefSpeed`-style fudge; it masks
the tire model instead of tuning it.

## 5. Wheel kinematics (Phase A — shipped)

Rolling without slip: $\omega = v/r$, integrated as
`theta' = wrap_angle_2pi(theta + (v/r)·dt)` per corner, with the loader-measured per-corner rolling
radius (default 0.34 m) and a signed v so reverse runs the wheels backward.

**Wrapping every step is not cosmetic.** Unwrapped, θ reaches ~10⁴ rad after a few km where a float
ULP is ~10⁻³ rad (≈0.06° of visible rim quantization) and degrades further; wrapped to [0, 2π) the
ULP stays ~4·10⁻⁷ rad.

Draw-matrix composition per corner (in car space) is
`T(P) · R_y(−δ) · F · R_x(s·θ) · F⁻¹`: steer sits **left** of spin so the axle turns with the
upright, and spin is conjugated through the corner's baked frame `F` so it happens about the *true*
cambered axle. Spinning about an untilted axis instead wobbles the rim by ±r·sin(2°) ≈ 13 mm at the
rear. Corner order is 0 FL · 1 FR · 2 BL · 3 BR; only the fronts steer; caliper submeshes steer but
never spin (`Submesh::wheel_spins == false`).

## 6. Wheel Phase B (suspension) — the invariants

Phase B (ride height + quarter-car suspension) is planned, not shipped. The non-negotiables, already
encoded in the repo's `.claude/agents/` specs:

- Suspension state and `suspension_step` belong in `WheelKinematics.h`, pure-header, same contract
  as `wheel_spin_step`.
- **Compose results into draw matrices only. Never write `m_position` or `m_rotation`.** The ribbon
  follower and the road-crown Y-snap own those; suspension fighting them is the failure mode.
- Fixed internal substep h = 1/240 s, accumulated from the variable frame dt, with a clamp on
  substeps per frame. The App loop already caps dt at 1/15 s to prevent a stall from exploding the
  sim — respect that, don't duplicate it.
- Semi-implicit (symplectic) Euler, with the stability bound stated explicitly: for stiffness k and
  mass m, explicit integration needs roughly $h < 2/\omega_n$ with $\omega_n=\sqrt{k/m}$; document
  the actual margin at the maximum slider stiffness.
- Call the update **after** the treadmill update for the frame, so road sampling under the hubs uses
  the current frame's road position.
- All sliders `#ifdef SWISH_DEBUG_UI` gated; defaults must reproduce shipped behaviour exactly.

## 7. Integration order in `CarEntity::update(dt)`

1. Longitudinal force balance in SI → `m_forward_speed` (WU/s); NaN guard; reverse cap; dead-stop
   below `kSpeedDeadZone` while coasting.
2. Wheel spin per corner (runs even at zero-ish speed, before the early-out).
3. **Early return if `m_forward_speed == 0`** — note the lateral block below never runs at a
   standstill.
4. Kinematic-vs-dynamic yaw blend → `m_yaw_rate`, `m_lateral_velocity`; friction-circle clamps.
5. Heading applied and wrapped to ±180°.
6. Position advanced by `forward·v + right·v_lateral` (lateral converted back to WU).
7. X clamped to road bounds.

`App::run` then snaps `pos.y = RoadGeometry::road_surface_y(pos.x)` (crown slope 0.02) and runs the
treadmill. Order matters — see §6.

## 8. Verification

- `make test` — 56/56 must stay green. Physics changes ship with new Catch2 cases; follow the style
  in `tests/test_car_physics.cpp` (assert *properties* — monotonicity, sign, emergent top speed,
  bounded decel — rather than magic numbers).
- Stability sweeps belong in tests: integrate the bicycle model to steady state across the speed
  range and assert the yaw rate stays bounded and K stays positive.
- Anything a human *feels or sees* (steering weight, wheel spin, suspension travel) also needs a
  real run: `make debug`, drive, window-only screenshot, both slider extremes. A clean build is not
  done — see [`tasks/lessons.md`](tasks/lessons.md).
- Append a dated `CHANGELOG.md` entry with LaTeX for any new math and a file-change table.

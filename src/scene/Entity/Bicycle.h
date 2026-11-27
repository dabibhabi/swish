#pragma once
// Dynamic bicycle model: yaw/sideslip limits, axle lateral forces, top speed.
// Part of the CarPhysics split (umbrella: CarPhysics.h). Verbatim move; SI units,
// no renderer/GLFW/GLM dependency.

#include "Longitudinal.h"

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace swish {

    struct BicycleDeriv {
        float vlDot;  // d(lateral velocity)/dt  (m/s²)
        float rDot;   // d(yaw rate)/dt          (rad/s²)
    };

    // QUASI-STEADY friction-circle limit on yaw rate: in a steady corner
    // v̇l = 0, so lateral accel a_y = vx·r ≤ μ·g and therefore |r| ≤ μg/|vx|.
    // Applied after integration, this caps cornering at the grip limit (understeer
    // plow at the edge) and — since v̇l = a_y − vx·r → 0 when saturated — also stops
    // sideslip from growing unbounded under a sustained over-drive input.
    //
    // |vx| (not vx): the bound is symmetric, so it is already correct at negative
    // vx. Phase 2 re-derived this (archive/docs/phase-2-hydroplane-spinout.md §5 claimed the
    // floor was `max(vx, 1)`; it was already `max(|vx|, 1)` before Phase 2 and needs
    // no sign-convention fix — a symmetric clamp on |r| carries no sign at all).
    //
    // LIMIT OF VALIDITY, and why Phase 2 relaxes it: v̇l = 0 is exactly what stops
    // being true in a spin. The general statement is a_y = v̇l + vx·r ≤ μg, which the
    // tire model already enforces structurally (both axle forces are clamped at
    // μ·Fz), so under a diverging sideslip this clamp is not physics — it is a
    // numerical rail that happens to suppress the divergence. See
    // yaw_rate_limit()/sideslip_limit() below.
    inline float max_yaw_rate(float vx, const CarParams& p) {
        return p.tireMu * p.gravity / std::max(std::fabs(vx), 1.0f);
    }

    // ── Phase 2: hydroplane-gated release of the quasi-steady clamps ──────────
    // archive/docs/phase-2-hydroplane-spinout.md, as-built §5.
    //
    // Kinematic pivot rail: a rigid body translating at speed V cannot exceed
    // r = V/ℓ while pivoting about a contact patch a distance ℓ from its CG. With
    // ℓ = L/2 (half the wheelbase) this is ~28 rad/s at highway speed — three
    // orders of magnitude above any observed spin, i.e. a pure NaN/blow-up guard
    // rather than a behavioural limit, which is the whole point: it replaces the
    // quasi-steady bound where that bound is invalid without substituting a new
    // invented number.
    inline float yaw_pivot_rail(float speed, const TireParams& t) {
        return std::max(std::fabs(speed), 1.0f) / (0.5f * (t.a + t.b));
    }

    // The yaw-rate clamp actually applied: the quasi-steady bound, blended toward
    // the pivot rail by `planeFrac` (0 = fully enforced, exactly max_yaw_rate();
    // 1 = released). planeFrac comes from hydroplane_fraction() below, which is
    // zero on dry roads, on merely-wet roads, and on standing water below the
    // hydroplane speed — so this is bit-identical to max_yaw_rate() everywhere
    // except when the tire is genuinely planing.
    inline float yaw_rate_limit(float vx, float speed, const CarParams& p, const TireParams& t, float planeFrac) {
        const float qs = max_yaw_rate(vx, p);
        if (planeFrac <= 0.0f) return qs;
        return qs + std::clamp(planeFrac, 0.0f, 1.0f) * (yaw_pivot_rail(speed, t) - qs);
    }

    inline float sideslip_limit(float vx, float speed, float planeFrac) {
        const float qs = std::fabs(vx);
        if (planeFrac <= 0.0f) return qs;
        return qs + std::clamp(planeFrac, 0.0f, 1.0f) * (std::max(std::fabs(speed), 1.0f) - qs);
    }

    inline float max_yaw_decel(const CarParams& p, const TireParams& t) {
        const float L = t.a + t.b;
        return 2.0f * p.tireMu * p.mass * p.gravity * t.a * t.b / (L * t.iz);
    }

    inline float rate_limited_bound(float bound, float prevMag, float maxRate, float dt) {
        return std::max(bound, std::fabs(prevMag) - std::fabs(maxRate) * dt);
    }

    inline float body_transport_accel(float vl, float r, float planeFrac) {
        return std::clamp(planeFrac, 0.0f, 1.0f) * vl * r;
    }

    struct AxleLateralForces {
        float front = 0.f;
        float rear  = 0.f;
    };

    inline AxleLateralForces axle_lateral_forces(float vx, float vl, float r, float delta, const CarParams& p,
                                                 const TireParams& t, AxleLongitudinal lon = AxleLongitudinal{},
                                                 float planeFrac = 0.0f) {
        const float vxs = std::max(std::fabs(vx), 1.0f);
        const float sgn = (vx >= 0.0f) ? 1.0f : -1.0f;
        const float L   = t.a + t.b;

        // Slip angles (right-positive): velocity heading at each axle minus steer.
        const float alphaF = (vl + t.a * r) / vxs - sgn * delta;
        const float alphaR = (vl - t.b * r) / vxs;

        // Static axle loads → per-axle friction limits (Phase-1 behaviour).
        const float FzF  = p.mass * p.gravity * t.b / L;
        const float FzR  = p.mass * p.gravity * t.a / L;
        float       capF = p.tireMu * FzF;
        float       capR = p.tireMu * FzR;

        if (planeFrac > 0.0f) {
            // Load transfer at the acceleration the longitudinal side actually

            const float    ax    = (lon.front + lon.rear) / p.mass;
            const AxleLoad load  = axle_loads_long(p, t, ax);
            const float    capF1 = friction_circle_fy_max(p.tireMu, load.front, lon.front);
            const float    capR1 = friction_circle_fy_max(p.tireMu, load.rear, lon.rear);
            const float    s     = std::clamp(planeFrac, 0.0f, 1.0f);
            capF                 = capF + s * (capF1 - capF);
            capR                 = capR + s * (capR1 - capR);
        }

        // Saturating linear tire forces (rightward-positive, opposing slip).
        AxleLateralForces fy;
        fy.front = std::clamp(-t.cAlphaFront * alphaF, -capF, capF);
        fy.rear  = std::clamp(-t.cAlphaRear * alphaR, -capR, capR);
        return fy;
    }

    inline AxleLateral axle_lateral_use(const AxleLateralForces& fy) {
        return AxleLateral{std::fabs(fy.front), std::fabs(fy.rear)};
    }

    inline BicycleDeriv dynamic_bicycle_deriv(float vx, float vl, float r, float delta, const CarParams& p,
                                              const TireParams& t, AxleLongitudinal lon = AxleLongitudinal{},
                                              float planeFrac = 0.0f) {
        const AxleLateralForces fy = axle_lateral_forces(vx, vl, r, delta, p, t, lon, planeFrac);

        // m(v̇l + vx·r) = FyF + FyR ;   Iz·ṙ = a·FyF − b·FyR
        const float vlDot = (fy.front + fy.rear) / p.mass - vx * r;
        const float rDot  = (t.a * fy.front - t.b * fy.rear) / t.iz;
        return {vlDot, rDot};
    }

    inline float top_speed_in_gear(int gear, const CarParams& p, const TireParams& t, const GearboxParams& g,
                                   float rWheelRear, const DrivetrainParams& d = DrivetrainParams{},
                                   const TorqueCurve& curve = kTurboS992TorqueCurve) {
        float lo = 0.0f, hi = 150.0f;
        for (int i = 0; i < 64; ++i) {
            const float mid = 0.5f * (lo + hi);
            if (longitudinal_accel(mid, 1.0f, 0.0f, gear, p, t, g, rWheelRear, d, AxleLateral{}, nullptr, curve) > 0.0f)
                lo = mid;
            else
                hi = mid;
        }
        return 0.5f * (lo + hi);
    }

    inline float steady_state_top_speed(const CarParams& p, const TireParams& t, const GearboxParams& g,
                                        float rWheelRear, const DrivetrainParams& d = DrivetrainParams{},
                                        const TorqueCurve& curve = kTurboS992TorqueCurve) {
        float best = 0.0f;
        for (int i = 0; i < g.gearCount; ++i)
            best = std::max(best, top_speed_in_gear(i, p, t, g, rWheelRear, d, curve));
        return best;
    }

}  // namespace swish

#pragma once

// Purpose:    One car's complete physics description (CarProfile) and the shipped profiles:
//             car_profiles::turbo_s_992() (the default; exactly the pre-profile numbers the goldens pin)
//             car_profiles::rs_993() (the 1995 911 Carrera RS of the rigged mesh) and
//             car_profiles::civic_ek9() (front-wheel drive), car_profiles::durango_hellcat() (AWD, 8-speed).
// Units:      SI (kg, m, N, N·m, rpm, rad, deg for the steering fields). CarEntity converts to WU.
// Complexity: O(1); every function here is constexpr.
// Example:    car.apply_profile(car_profiles::rs_993(&rigGeometry));
// See also:   CarParams.h, Powertrain.h (TorqueCurve, GearboxParams), Drivetrain.h (RWD = frontShareMax 0),
//             CarEntity::apply_profile.
// Test:       tests/test_car_profiles.cpp ([car][profile])

#include "CarParams.h"
#include "CarRigGeometry.h"
#include "Drivetrain.h"
#include "Powertrain.h"

#include <string_view>

namespace swish {

// Default member values ARE the 992 Turbo S: a default-constructed CarProfile is turbo_s_992(), so
// CarEntity's member default needs no function call and reproduces the pre-profile behaviour exactly.
struct CarProfile {
    std::string_view name = "992 Turbo S";
    CarParams        car{};
    TireParams       tire{};
    GearboxParams    gearbox{};
    TorqueCurve      torque = kTurboS992TorqueCurve;
    DrivetrainParams drivetrain{};  // AWD PTU; frontShareBase = frontShareMax = 0 is RWD
    // Driven (rear) rolling radius used until the loader's wheel frames arrive (then the measured
    // per-corner radius wins, CarEntity::rear_wheel_radius). 0.363 m = the 992 mesh's measured rear.
    float wheelRadiusM = 0.363f;
    float steerLockDeg = 35.f;          // road-wheel lock, each side
    float steerRatio   = 450.f / 35.f;  // steering-wheel deg per road-wheel deg (±450° at full lock)
};

// Cross-struct invariants a profile must keep (the per-struct ones are the Ch01 gearbox validators and
// torque_curve_valid). Margins, not equalities, where the runtime recomputes the value (Ch01 pitfall).
[[nodiscard]] constexpr bool car_profile_valid(const CarProfile& p) noexcept {
    const float L = p.tire.a + p.tire.b;
    return gearbox_params_valid(p.gearbox) && torque_curve_valid(p.torque) &&
           p.gearbox.upshiftRpm < p.torque.redline &&  // the box shifts before the fuel cut
           p.car.mass > 0.f && p.wheelRadiusM > 0.f && p.steerLockDeg > 0.f && p.steerRatio > 0.f && p.tire.a > 0.f &&
           p.tire.b > 0.f && L - p.car.wheelbase < 1e-3f && p.car.wheelbase - L < 1e-3f &&
           // Understeer at all speeds: Cα_r/Cα_f > W_r/W_f = a/b (TireParams comment).
           p.tire.cAlphaRear * p.tire.b > p.tire.cAlphaFront * p.tire.a &&
           p.drivetrain.frontShareBase <= p.drivetrain.frontShareMax;
}

namespace car_profiles {

// 992 Turbo S (AWD, 7-speed PDK): exactly the numbers CarParams / TireParams / GearboxParams /
// DrivetrainParams and the 992 torque table default to. The goldens pin this one.
[[nodiscard]] constexpr CarProfile turbo_s_992() { return CarProfile{}; }

// Plausibility window for a loader measurement; anything outside it (including an unset 0) is ignored.
inline constexpr float kMinWheelbaseM = 1.8f, kMaxWheelbaseM = 3.2f;
inline constexpr float kMinTyreRadiusM = 0.25f, kMaxTyreRadiusM = 0.45f;

// 1995 911 Carrera RS (993), RWD, G50/31 6-speed manual (driven here by the same auto-shift machine).
// Sources: [spec] = published factory figure (from memory; no web access when written, 2026-10-12);
// [est] = engineering estimate, reasoning given. `measured` (named-rig GLB) overrides the spec
// wheelbase and the rear tyre radius when its values are plausible; null = spec numbers only.
[[nodiscard]] constexpr CarProfile rs_993(const CarRigGeometry* measured = nullptr) {
    float wheelbase = 2.272f;  // m [spec]; the rigged mesh measures 2.259
    float radius    = 0.320f;  // m [spec-derived] 265/35ZR18 rear: 0.2286 + 0.35·0.265 = 0.321; mesh 0.320
    if (measured) {
        if (measured->wheelbase_m >= kMinWheelbaseM && measured->wheelbase_m <= kMaxWheelbaseM)
            wheelbase = measured->wheelbase_m;
        if (measured->tyre_radius_rear_m >= kMinTyreRadiusM && measured->tyre_radius_rear_m <= kMaxTyreRadiusM)
            radius = measured->tyre_radius_rear_m;
    }

    CarProfile p;
    p.name = "993 Carrera RS";

    // ── Chassis ──
    p.car.mass          = 1279.0f;    // kg kerb [spec; some sources give 1270]
    p.car.powerMax      = 221000.0f;  // W, 300 PS at 6500 rpm [spec] (reference only, as on the 992)
    p.car.drivetrainEff = 0.85f;      // [est] kept at the 992's generic value
    // Cd·A CALIBRATED to the 277 km/h [spec] top speed, as the 992 is to 330 km/h: in 6th at 76.94 m/s
    // (6484 rpm, at peak power) the wheels get ~2.44 kN, rolling takes 0.16 kN, so drag must be ~2.27 kN
    // ⇒ Cd·A ≈ 0.628 m² (bisection on longitudinal_accel). With A = 1.90 m² [est as briefed; the 0.8·w·h rule on
    // the 1.735 m × 1.27 m body gives 1.76, and only the product Cd·A matters] that is Cd ≈ 0.33, the published RS
    // figure [spec, fixed wing], so the calibration and the spec agree.
    p.car.dragCoeff   = 0.3305f;  // effective Cd at Vmax (calibrated; pinned by the top-speed test)
    p.car.frontalArea = 1.90f;    // m²
    // Period street rubber (225/40ZR18 F, 265/35ZR18 R) [spec sizes]; μ [est]. WetGripParams::muDry
    // tracks this via CarEntity::apply_profile.
    p.car.tireMu    = 1.0f;
    p.car.wheelbase = wheelbase;

    // ── Lateral / load transfer ──
    // ~40/60 F/R static distribution [spec-ish, est]: front load share b/L = 0.40 ⇒ a = 0.6 L.
    p.tire.a  = 0.6f * wheelbase;
    p.tire.b  = wheelbase - p.tire.a;
    p.tire.iz = 2336.0f;  // kg·m² [est] 992's 3050 scaled by mass, 3050·1279/1670
    // Same per-newton cornering stiffness as the 992 (14.65 / 17.70 rad⁻¹) on the 993's axle loads
    // Fz_f = 0.40·1279·9.81 = 5019 N, Fz_r = 7528 N [est]. Cα_r/Cα_f = 1.81 > a/b = 1.50 ⇒ understeer.
    p.tire.cAlphaFront = 73500.0f;   // N/rad
    p.tire.cAlphaRear  = 133200.0f;  // N/rad
    p.tire.hCg         = 0.46f;      // m [est]

    // ── Engine: M64/20 3746 cc flat-six, naturally aspirated ──
    // Anchors [spec]: 355 N·m at 5400 rpm; 221 kW at 6500 rpm ⇒ 221000 / (6500·2π/60) = 324.7 N·m.
    // Everything else [est]: a broad NA curve from ~900 rpm idle, peak power held at 6500 (P(6250) and
    // P(6600) both interpolate lower), and the fuel cut at 6800, where the painted tach's red zone starts.
    p.torque = TorqueCurve{
        .points  = {{{900.f, 220.f},
                     {1500.f, 255.f},
                     {2500.f, 295.f},
                     {3500.f, 320.f},
                     {4500.f, 342.f},
                     {5400.f, 355.f},
                     {6000.f, 344.f},
                     {6500.f, 324.7f},
                     {6700.f, 305.f},
                     {6800.f, 0.f}}},
        .count   = 10,
        .redline = 6800.f,
    };

    // ── Gearbox: G50/31 ──
    // Ratios and final drive as briefed (period figures, unverified offline) [spec?]. Speeds at the
    // 6800 rpm cut with r = 0.320 m: 75 / 119 / 157 / 192 / 233 / 290 km/h; 277 km/h in 6th is 6484 rpm,
    // at peak power, so top speed is drag-limited in top gear (consistent; no adjustment needed).
    p.gearbox.ratios     = {3.154f, 2.000f, 1.522f, 1.242f, 1.024f, 0.820f};  // later slots unused
    p.gearbox.gearCount  = 6;
    p.gearbox.finalDrive = 3.444f;
    // Shift band [est]: upshift 200 rpm under the cut (the 992 keeps 300 under its 7200). Worst landings:
    // up 6600·2.000/3.154 = 4185 > 3200 and down 3200·3.154/2.000 = 5046 < 6600, so the box cannot hunt.
    p.gearbox.upshiftRpm   = 6600.f;
    p.gearbox.downshiftRpm = 3200.f;
    p.gearbox.shiftDwell   = 0.3f;

    // ── Driveline: RWD, no front axle drive ──
    p.drivetrain.frontShareBase = 0.f;
    p.drivetrain.frontShareMax  = 0.f;

    p.wheelRadiusM = radius;

    // ── Steering ── ~2.7 turns lock-to-lock at ~16.5:1 [spec, from memory] ⇒ road-wheel lock
    // 2.7·360 / (2·16.5) = 29.45° ⇒ 29.5° [est]; check: 2·29.5·16.5 = 973.5° = 2.70 turns.
    p.steerLockDeg = 29.5f;
    p.steerRatio   = 16.5f;
    return p;
}

// 1997-2000 Honda Civic Type R (EK9), front-wheel drive, 5-speed manual (driven by the same auto-shift machine).
// Sources: [G] Goo-net catalogue GF-EK9; [H] Honda fact book 1997-08 (cv97-013); [L] lapmeta model 1432;
// [F] fastestlaps EK9 page; [est] = engineering estimate. Links: assets/cars/ek9/brief.md.
// shortcut: engine rpm and engine braking still follow the rear axle (CarEntity), so front wheelspin does not
// reach the limiter; give CarEntity a driven-axle switch if a second front-drive car arrives.
[[nodiscard]] constexpr CarProfile civic_ek9(const CarRigGeometry* measured = nullptr) {
    float wheelbase = 2.620f;  // m [G]
    float radius    = 0.298f;  // m, 195/55R15 [G]: 0.1905 + 0.55 * 0.195
    if (measured) {
        if (measured->wheelbase_m >= kMinWheelbaseM && measured->wheelbase_m <= kMaxWheelbaseM)
            wheelbase = measured->wheelbase_m;
        if (measured->tyre_radius_front_m >= kMinTyreRadiusM && measured->tyre_radius_front_m <= kMaxTyreRadiusM)
            radius = measured->tyre_radius_front_m;  // the driven axle
    }

    CarProfile p;
    p.name = "Civic Type R EK9";

    p.car.mass          = 1040.0f;    // kg kerb [G]
    p.car.powerMax      = 136000.0f;  // W, 185 PS at 8200 rpm [G] (reference only)
    p.car.drivetrainEff = 0.85f;      // [est] the 992's generic value
    // Cd * A calibrated to the 235 km/h top speed [F], as the 993 is to 277; pinned by the top-speed test.
    p.car.dragCoeff   = 0.322f;
    p.car.frontalArea = 1.84f;  // m^2 [est] 0.8 * 1.695 * 1.360
    p.car.tireMu      = 1.0f;   // [est] period street tyre, as the 993
    p.car.wheelbase   = wheelbase;

    // 61/39 front/rear static load [est, typical for a front-drive hatch]: a = 0.39 L.
    p.tire.a  = 0.39f * wheelbase;
    p.tire.b  = wheelbase - p.tire.a;
    p.tire.iz = 1899.0f;  // kg m^2 [est] the 992's 3050 scaled by mass
    // The 992's per-newton cornering stiffness (14.65 / 17.70 per rad) on 6223 N front, 3979 N rear [est].
    p.tire.cAlphaFront = 91200.0f;
    p.tire.cAlphaRear  = 70400.0f;
    p.tire.hCg         = 0.50f;  // m [est]

    // B16B 1595 cc. Anchors: 16.3 kg m = 159.8 N m at 7500 rpm [H]; 136 kW at 8200 rpm = 158.4 N m [G];
    // fuel cut 8400 rpm [L]. The rest [est]: a VTEC step near 6000 rpm.
    p.torque = TorqueCurve{
        .points  = {{{900.f, 95.f},
                     {2000.f, 118.f},
                     {3500.f, 132.f},
                     {5000.f, 138.f},
                     {5800.f, 140.f},
                     {6200.f, 150.f},
                     {7000.f, 157.f},
                     {7500.f, 159.8f},
                     {8200.f, 158.4f},
                     {8300.f, 150.f},
                     {8400.f, 0.f}}},
        .count   = 11,
        .redline = 8400.f,
    };

    p.gearbox.ratios     = {3.230f, 2.105f, 1.458f, 1.107f, 0.848f};  // [G]; later slots unused
    p.gearbox.gearCount  = 5;
    p.gearbox.finalDrive = 4.400f;  // [G]
    // Shift at peak power. Worst landings: up 8200 * 2.105 / 3.230 = 5344 > 4500, down 4500 * 3.230 / 2.105 = 6905 <
    // 8200.
    p.gearbox.upshiftRpm   = 8200.f;
    p.gearbox.downshiftRpm = 4500.f;
    p.gearbox.shiftDwell   = 0.3f;

    // All drive to the front axle: the lock fraction then stays 0 (no rear demand), so nothing spills rearward.
    p.drivetrain.frontShareBase = 1.f;
    p.drivetrain.frontShareMax  = 1.f;

    p.wheelRadiusM = radius;
    p.steerLockDeg = 33.f;  // [est] 2 * 33 * 15 = 990 deg = 2.75 turns lock to lock
    p.steerRatio   = 15.f;  // [est]
    return p;
}

// Dodge Durango SRT Hellcat (2021 on; the Jailbreak is the same car with free option choices), AWD, 8HP95 8-speed.
// Sources: [S] Stellantis launch sheet and Dodge 2023 spec sheet (710 hp, 645 lb-ft, gear ratios, quarter mile);
// [A] Auto123 2026 SRT Hellcat Jailbreak (3.70 axle, 295/45 R20); [C] CarBuzz (119.8 in wheelbase, 180 mph);
// [mem] = figure from memory, no source found this session; [est] = engineering estimate.
[[nodiscard]] constexpr CarProfile durango_hellcat(const CarRigGeometry* measured = nullptr) {
    float wheelbase = 3.043f;  // m, 119.8 in [C]
    float radius    = 0.387f;  // m, 295/45 R20 [A]: 0.254 + 0.45 * 0.295
    if (measured) {
        if (measured->wheelbase_m >= kMinWheelbaseM && measured->wheelbase_m <= kMaxWheelbaseM)
            wheelbase = measured->wheelbase_m;
        if (measured->tyre_radius_rear_m >= kMinTyreRadiusM && measured->tyre_radius_rear_m <= kMaxTyreRadiusM)
            radius = measured->tyre_radius_rear_m;
    }

    CarProfile p;
    p.name = "Durango SRT Hellcat";

    p.car.mass          = 2590.0f;    // kg, about 5,710 lb [mem]
    p.car.powerMax      = 529400.0f;  // W, 710 hp [S] (reference only)
    p.car.drivetrainEff = 0.85f;      // [est] the 992's generic value
    // Cd * A calibrated to the 180 mph (289.7 km/h) top speed [C], as the other profiles are; pinned by the test.
    p.car.dragCoeff   = 0.47f;
    p.car.frontalArea = 2.83f;  // m^2 [est] 0.8 * 1.93 * 1.83
    p.car.tireMu      = 1.0f;   // [est]
    p.car.wheelbase   = wheelbase;

    // 52/48 front/rear static load [mem]: a = 0.48 L.
    p.tire.a  = 0.48f * wheelbase;
    p.tire.b  = wheelbase - p.tire.a;
    p.tire.iz = 4730.0f;  // kg m^2 [est] the 992's 3050 scaled by mass
    // The 992's per-newton cornering stiffness (14.65 / 17.70 per rad) on 13212 N front, 12196 N rear [est].
    p.tire.cAlphaFront = 193600.0f;
    p.tire.cAlphaRear  = 215900.0f;
    p.tire.hCg         = 0.70f;  // m [est] a tall SUV

    // Supercharged 6.2 l V8. Anchors: 645 lb-ft = 875 N m [S] at 4300 rpm [mem]; 710 hp = 529.4 kW [S] at
    // 6100 rpm [mem] = 828.8 N m. Fuel cut 6400 rpm [est]. The rest [est]: a blown V8 is flat from low revs.
    p.torque = TorqueCurve{
        .points  = {{{900.f, 600.f},
                     {2000.f, 760.f},
                     {3000.f, 840.f},
                     {4300.f, 875.f},
                     {5000.f, 865.f},
                     {5600.f, 850.f},
                     {6100.f, 828.8f},
                     {6300.f, 780.f},
                     {6400.f, 0.f}}},
        .count   = 9,
        .redline = 6400.f,
    };

    p.gearbox.ratios     = {4.71f, 3.14f, 2.11f, 1.67f, 1.29f, 1.00f, 0.84f, 0.67f};  // [S]
    p.gearbox.gearCount  = 8;
    p.gearbox.finalDrive = 3.70f;  // [A]
    // Shift at peak power. Worst step 4.71 / 3.14 = 1.5: up lands at 4067 > 3000, down at 4500 < 6100.
    p.gearbox.upshiftRpm   = 6100.f;
    p.gearbox.downshiftRpm = 3000.f;
    p.gearbox.shiftDwell   = 0.2f;  // [est] a quick torque-converter automatic

    // Rear-biased all-wheel drive: 35 % front at rest, up to an even split under slip [mem: 40/60 to 30/70 by mode].
    p.drivetrain.frontShareBase = 0.35f;
    p.drivetrain.frontShareMax  = 0.50f;

    p.wheelRadiusM = radius;
    p.steerLockDeg = 33.f;  // [est] 2 * 33 * 16 = 1056 deg = 2.9 turns
    p.steerRatio   = 16.f;  // [est]
    return p;
}

// Nassau Chevy game baseline: reuse the SUV chassis model, with less power than the Hellcat.
// This is a gameplay approximation, not a verified Z71 performance specification.
[[nodiscard]] constexpr CarProfile nassau_chevy(const CarRigGeometry* measured = nullptr) {
    CarProfile p = durango_hellcat(measured);
    p.name = "Nassau Chevy Z71";
    p.car.powerMax *= 0.50f;
    for (auto& point : p.torque.points) point.nm *= 0.50f;
    return p;
}

// Civilian full-size SUV gameplay baseline; geometry comes from the exported hubs.
[[nodiscard]] constexpr CarProfile suburban_z71(const CarRigGeometry* measured = nullptr) {
    CarProfile p = nassau_chevy();
    p.name = "Chevrolet Suburban Z71";
    const float wheelbase = measured && measured->wheelbase_m >= 3.0f && measured->wheelbase_m <= 3.65f
                                ? measured->wheelbase_m : 3.41f;
    p.car.wheelbase = wheelbase;
    p.tire.a = 0.48f * wheelbase;
    p.tire.b = wheelbase - p.tire.a;
    p.wheelRadiusM = measured && measured->tyre_radius_rear_m >= 0.34f && measured->tyre_radius_rear_m <= 0.48f
                         ? measured->tyre_radius_rear_m : 0.42f;
    return p;
}

}  // namespace car_profiles

static_assert(car_profile_valid(car_profiles::suburban_z71()), "the Suburban profile must be valid");
static_assert(car_profile_valid(car_profiles::nassau_chevy()), "the Chevy SUV baseline must be valid");
static_assert(car_profile_valid(car_profiles::turbo_s_992()), "the 992 Turbo S profile must be valid");
static_assert(car_profile_valid(car_profiles::rs_993()), "the 993 Carrera RS spec profile must be valid");
static_assert(car_profiles::rs_993().gearbox.gearCount == 6, "the G50/31 is a 6-speed");
static_assert(car_profile_valid(car_profiles::civic_ek9()), "the Civic Type R EK9 spec profile must be valid");
static_assert(car_profile_valid(car_profiles::durango_hellcat()), "the Durango SRT Hellcat profile must be valid");
static_assert(car_profiles::durango_hellcat().gearbox.gearCount == 8, "the 8HP95 is an 8-speed");

}  // namespace swish

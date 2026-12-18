#pragma once

// Car lights (tasks/todo.md "Car lights"): headlight / tail / brake anchors read from
// the car GLB by exact node name, and the pure function that turns them into this
// frame's world-space spot lights. Header-only and GPU/GLFW-free so it is unit-tested
// in tests/test_car_lights.cpp.
//
// Asset convention (docs/car-asset-pipeline.md, Blender rig `porsche_rigged.blend`):
// each light is a pivot Empty (Headlight_L, TailLight_R, ...) holding its lens and
// housing meshes plus a `<Anchor>_Lamp` KHR_lights_punctual node. The exporter
// orients the lamp node so its local -Z is the beam direction (the Empty itself is
// not, after the Y-up axis swap), so the loader reads the `_Lamp` nodes.

#include "scene/SceneTypes.h"  // SpotLightDesc
#include "utils/light/Photometry.h"
#include "utils/types/Types.h"
#include "utils/units/Units.h"

#include <cmath>
#include <cstdint>
#include <glm/glm.hpp>
#include <optional>
#include <string_view>
#include <vector>

namespace swish {

enum class CarLightKind : uint8_t { Headlight, TailLight, BrakeLight, PoliceRed, PoliceBlue, LicensePlate, PoliceRightPillar };

struct PoliceFlash { bool red = false; bool blue = false; bool right = false; };

// Alternating double pulses. Both banks go dark between pulses.
inline PoliceFlash police_flash(bool enabled, double seconds) {
    if (!enabled || !std::isfinite(seconds) || seconds < 0.0) return {};
    const double phase = std::fmod(seconds, 1.0);
    const double bank_time = phase < 0.5 ? phase : phase - 0.5;
    const bool pulse = bank_time < 0.11 || (bank_time >= 0.19 && bank_time < 0.30);
    return {pulse && phase < 0.5, pulse && phase >= 0.5};
}

inline Vec3 police_light_color(bool red) {
    return red ? Vec3(1.0f, 0.025f, 0.015f) : Vec3(0.025f, 0.16f, 1.0f);
}

// One lamp in car space (the normalized, grounded mesh space ModelManager emits:
// metres, nose +X, up +Y). Multiplied by the car's model matrix each frame.
struct CarLightAnchor {
    CarLightKind kind;
    Vec3         position;
    Vec3         direction;  // unit
};

// What is switched on this frame.
struct CarLightState {
    bool  headlights_on = false;
    bool  taillight_on       = false;
    float brake      = 0.f;  // [0,1] brake pedal
    PoliceFlash police{};
    void update_brake(float brake_) { brake = brake_; }
    void update_headlights(bool headlights_on_) { headlights_on = headlights_on_; }
    void update_taillights(bool taillight_on_) { taillight_on = taillight_on_; }
    void update(bool headlights_on_, bool taillight_on_, float brake_) {
        headlights_on = headlights_on_;
        taillight_on = taillight_on_;
        brake = brake_;
    }
};

struct CarLightParams {
    Vec3  head_color{1.0f, 0.94f, 0.82f};
    float head_lumens       = 1200.0f;  // one low beam, about 1,000 to 1,500 lm
    float head_range_metres = 60.0f;
    float head_inner_deg    = 12.0f;
    float head_outer_deg    = 28.0f;
    bool  head_cutoff       = false;  // low-beam horizontal cutoff (lighting L6.4)
    bool  head_cone_rule    = false;  // candela from the cone's solid angle (physical) instead of flux / pi

    Vec3  tail_color{1.0f, 0.05f, 0.02f};
    float tail_lumens       = 20.0f;   // tail lamp, a few candela
    float brake_lumens      = 300.0f;  // stop lamp, tens of candela
    float tail_range_metres = 6.0f;
    // FV-19: ECE R7 / SAE J586 aim tail and stop light within +-10 deg vertical; 70 lit the road red.
    float tail_outer_deg = 15.0f;

    
    void update(float head_lumens_, float head_range_metres_, float head_inner_deg_, float head_outer_deg_,
                bool head_cutoff_, bool head_cone_rule_, float tail_lumens_, float brake_lumens_,
                float tail_range_metres_, float tail_outer_deg_) {
        head_lumens       = head_lumens_;
        head_range_metres = head_range_metres_;
        head_inner_deg    = head_inner_deg_;
        head_outer_deg    = head_outer_deg_;
        head_cutoff       = head_cutoff_;
        head_cone_rule    = head_cone_rule_;
        tail_lumens       = tail_lumens_;
        brake_lumens      = brake_lumens_;
        tail_range_metres = tail_range_metres_;
        tail_outer_deg    = tail_outer_deg_;
    }
};

// Node name -> lamp kind, exact match on the rig's `_Lamp` nodes only.
inline std::optional<CarLightKind> car_light_kind_from_node(std::string_view name) {
    if (name == "Headlight_L_Lamp" || name == "Headlight_R_Lamp") return CarLightKind::Headlight;
    if (name == "TailLight_L_Lamp" || name == "TailLight_R_Lamp" || name == "RearLightBar_Lamp")
        return CarLightKind::TailLight;
    if (name == "BrakeLight_L_Lamp" || name == "BrakeLight_R_Lamp") return CarLightKind::BrakeLight;
    if (name == "PoliceRed_Front_Lamp" || name == "PoliceRed_Rear_Lamp" ||
        name == "PoliceRed_FrontBumper_Lamp" || name == "PoliceRed_RearBumper_Lamp") return CarLightKind::PoliceRed;
    if (name == "PoliceBlue_Front_Lamp" || name == "PoliceBlue_Rear_Lamp" ||
        name == "PoliceBlue_FrontBumper_Lamp" || name == "PoliceBlue_RearBumper_Lamp") return CarLightKind::PoliceBlue;
    if (name == "LicensePlate_Lamp") return CarLightKind::LicensePlate;
    if (name == "PoliceRightPillar_Lamp") return CarLightKind::PoliceRightPillar;
    return std::nullopt;
}

// Anchors (car space) + car model matrix (car space -> world, incl. the 1000 WU/m
// entity scale) -> this frame's world spot lights. Lamps that are off are omitted,
// so an all-off state returns an empty list (identity: no light added).
inline std::vector<SpotLightDesc> car_spot_lights(const std::vector<CarLightAnchor>& anchors, const Mat4& model,
                                                  const CarLightState& state, const CarLightParams& p) {
    std::vector<SpotLightDesc> out;
    out.reserve(anchors.size());
    const glm::mat3 basis(model);
    const auto      cosDeg = [](float deg) { return std::cos(glm::radians(deg)); };

    for (const CarLightAnchor& a : anchors) {
        SpotLightDesc s{};
        s.position  = Vec3(model * Vec4(a.position, 1.f));
        s.direction = glm::normalize(basis * a.direction);
        switch (a.kind) {
            case CarLightKind::Headlight:
                if (!state.headlights_on) continue;
                s.color     = p.head_color;
                s.intensity = p.head_cone_rule
                                  ? util::light::cone_candela_from_lumens(p.head_lumens, glm::radians(p.head_outer_deg))
                                  : util::light::spot_candela_from_lumens(p.head_lumens);
                s.range     = util::units::m(p.head_range_metres);
                s.cosInner  = cosDeg(p.head_inner_deg);
                s.cosOuter  = cosDeg(p.head_outer_deg);
                s.cutoff    = p.head_cutoff;
                break;
            case CarLightKind::TailLight:
                if (!state.taillight_on) continue;
                s.color     = p.tail_color;
                s.intensity = util::light::spot_candela_from_lumens(p.tail_lumens);
                s.range     = util::units::m(p.tail_range_metres);
                s.cosInner  = cosDeg(p.tail_outer_deg * 0.5f);
                s.cosOuter  = cosDeg(p.tail_outer_deg);
                break;
            case CarLightKind::BrakeLight:
                if (state.brake <= 0.f) continue;
                s.color     = p.tail_color;
                s.intensity = util::light::spot_candela_from_lumens(p.brake_lumens) * state.brake;
                s.range     = util::units::m(p.tail_range_metres);
                s.cosInner  = cosDeg(p.tail_outer_deg * 0.5f);
                s.cosOuter  = cosDeg(p.tail_outer_deg);
                break;
            case CarLightKind::LicensePlate:
                if (!state.taillight_on) continue;
                s.color = Vec3(1.0f, 0.92f, 0.78f);
                s.intensity = util::light::cone_candela_from_lumens(6.f, glm::radians(55.f));
                s.range = util::units::m(1.1f);
                s.cosInner = cosDeg(30.f);
                s.cosOuter = cosDeg(55.f);
                break;
            case CarLightKind::PoliceRightPillar:
                if (!state.police.right) continue;
                s.color = Vec3(0.84f, 0.91f, 1.0f);
                s.intensity = util::light::cone_candela_from_lumens(130.f, glm::radians(22.f));
                s.range = util::units::m(24.f);
                s.cosInner = cosDeg(12.f);
                s.cosOuter = cosDeg(22.f);
                break;
            case CarLightKind::PoliceRed:
            case CarLightKind::PoliceBlue: {
                const bool red = a.kind == CarLightKind::PoliceRed;
                if (!(red ? state.police.red : state.police.blue)) continue;
                s.color = police_light_color(red);
                s.intensity = util::light::cone_candela_from_lumens(150.f, glm::radians(45.f));
                s.range = util::units::m(18.f);
                s.cosInner = cosDeg(18.f);
                s.cosOuter = cosDeg(45.f);
                break;
            }
        }
        if (s.intensity <= 0.f) continue;
        out.push_back(s);
    }
    return out;
}

}  // namespace swish

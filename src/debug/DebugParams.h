#pragma once

#include "HudFeed.h"                        // C3b HUD feed (pure header)
#include "scene/Entity/GaugeNeedles.h"      // kGaugeDefaults (Tunables.def "gauges" defaults)
#include "scene/LightingLab/LightingLab.h"  // LabProbe
#include "scene/SceneTypes.h"               // MaterialOverride, MAT_COUNT, MaterialId
#include "utils/input/GamepadMapping.h"     // GamepadConfig defaults (pure header)
#include "utils/light/Atmosphere.h"
#include "utils/light/Photometry.h"
#include "utils/light/SkyVisibility.h"
#include "utils/types/Types.h"  // swish::Vec3 / Vec4 (glm aliases)

#include <array>
#include <glm/glm.hpp>
#include <optional>

namespace swish {

// Release-vs-debug default selection for registry tunables (see Tunables.def).
// `release_value` is the pure rule; `build_default` applies it for this build config:
// debug-UI builds use the debug default, release builds use the `.release` override
// when one exists (none do today, so release == debug == the shipped look).
template <class T>
constexpr T release_value(T def, std::optional<T> rel) {
    return rel.value_or(def);
}
template <class T>
constexpr T build_default(T def, std::optional<T> rel) {
#ifdef SWISH_DEBUG_UI
    (void)rel;
    return def;
#else
    return release_value<T>(def, rel);
#endif
}

// ══════════════════════════════════════════════════════════════════════
// DebugParams — every live-tunable scene parameter, in one plain struct.
//
// Defaults here MUST match the current shipped look exactly; the debug UI
// mutates this struct in-place each frame and the Renderer reads it when
// composing push constants / UBOs. This whole subsystem is compiled only
// under -DSWISH_DEBUG_UI, but the struct itself is header-only and harmless
// to include unconditionally (it pulls in no ImGui/Vulkan symbols).
// ══════════════════════════════════════════════════════════════════════
// True in the debug build. Debug-first items default on here and off in release until promoted (tasks/todo.md);
// batches 4A/4B promoted the look and the world, so only the start time of day still keys on it.
#ifdef SWISH_DEBUG_UI
inline constexpr bool kDebugBuild = true;
#else
inline constexpr bool kDebugBuild = false;
#endif

struct DebugParams {
    // ── Grade / composite (tone map + color grade in composite.frag) ──
    float exposure = 1.55f;  // retuned 2026-08-15 (lie preset had 2.0) — matches the release literal
    float bloomThreshold =
        2.74f;  // exposed-space luminance above which bloom extracts (L1.6); 2.74 = old raw 1.77 x 1.55
    float bloomIntensity = 0.45f;  // retuned 2026-08-15 (lie preset had 1.097) — matches the release literal
    float bloomMax =
        16.0f;  // VR-02: exposed-luminance cap per extracted pixel (a lamp head stops blooming into a disc)

    // ── Auto-exposure (eye adaptation) ────────────────────────────────
    // On (the shipped default, release too): the composite exposure follows the smoothed scene luminance,
    //   EV100 = clamp(ev100(avgLum) - evCompensation, evMin, evMax)   (HdrFinalizePass, util::light)
    // Off: the manual Exposure value above (debug) or the shipped EV100 (release). See renderer/Passes/Exposure.h.
    bool  autoExposure = true;
    float aeSpeed      = 2.0f;  // adaptation rate (per second)
    // Positive brightens: it is subtracted from the metered EV. 1.53 stops = log2(0.30 / 0.104), the look of the
    // old aeKey 0.30 (exposure = aeKey / avgLum is the EV law with a key of 0.104).
    float evCompensation = 1.53f;
    // Clamp on the EV100 actually used. WeatherController overwrites these per preset (set_preset); the values
    // here are PartlyCloudy's. The shipped fixed EV (15.7144) sits inside every preset's range.
    float evMin       = 13.5f;
    float evMax       = 17.5f;
    float brightness  = 0.0f;   // retuned 2026-08-15 (lie preset had 0.032) — matches the release literal
    float contrast    = 1.12f;  // retuned 2026-08-15 (lie preset had 1.499) — matches the release literal
    float saturation  = 1.2f;   // retuned 2026-08-15 (lie preset had 0.988) — matches the release literal
    float temperature = 0.0f;   // warm/cool shift   [-1, 1]
    float tint        = 0.0f;   // green/magenta shift [-1, 1]

    // ── Sky (gradient endpoints lerped by `clarity`; sun disc) ────────
    glm::vec3 skyHorizonOvercast{0.86f, 0.87f, 0.89f};  // LIE overcast: even light grey-white
    glm::vec3 skyHorizonClear{0.85f, 1.0f, 1.25f};  // lie preset (was 0.55,0.82,1.30) — bright light blue near horizon
    glm::vec3 skyZenithOvercast{0.76f, 0.79f, 0.83f};  // overcast: slightly darker grey (subtle gradient)
    glm::vec3 skyZenithClear{0.5f, 0.8f, 1.35f};       // lie preset (was 0.28,0.52,1.50) — deep azure
    float     clarity = 0.242f;                        // lie preset (was 0.0) — 0 = overcast, 1 = clear
    int       environmentHdri =
        0;  // index into renderer/IBLManager/HdriCatalog.h  // index into renderer/IBLManager/HdriCatalog.h
    // Sky while it rains (any rain level): an overcast HDRI, coupled to the rain (no sun, clarity 0, EV shift).
    // 9 = Misty Morning (owner decision, rain round 3). Overrides the weather preset's HDRI and the procedural sky.
    int   rainEnvironmentHdri = 9;
    float rainEvShift = 0.0f;  // stops the auto-exposure clamp drops under rain (HDRI path is on the legacy scale)
    // Rain sky latch: rain turns it on at once; after the rain stops the overcast stays until the road has dried
    // below this wetness (clouds linger; a clear sky over a soaked road read as a dark, wrong noon).
    float rainSkyClearWetness = 0.15f;
    bool  rainSkyActive       = false;  // runtime state written by WeatherController::apply_debug; never saved
    // Rain onset: the visible sky fades from the procedural sky to the rain HDRI over this many seconds (clouds
    // rolling in). Only the background fades; the IBL light swaps at once. Clearing is smooth through the latch.
    float rainSkyFadeSeconds = 20.0f;
    float rainSkyBlend       = 1.0f;    // runtime 0..1 (0 = procedural sky shown), written by WeatherController
    float sunDiscExpMin      = 32.0f;   // disc sharpness at overcast
    float sunDiscExpMax      = 220.0f;  // disc sharpness at clear
    float sunDiscStrMin      = 0.242f;  // lie preset (was 0.3) — disc strength at overcast
    float sunDiscStrMax      = 0.9f;    // disc strength at clear

    // ── Sun / directional light ───────────────────────────────────────
    glm::vec3 sunColor{1.0f, 0.95f, 0.85f};
    float     sunAmbient = 0.50f;  // retuned 2026-08-15 (lie preset had 0.823) — matches the release literal
    // azimuth/elevation (radians) drive the sun direction vector; WeatherController converts
    // them → sunDir (world space) via sun_dir_from_az_el. Defaults are the angles of the shipped
    // sun (0.3, 0.6, 0.15), so untouched sliders reproduce the previous direction (L0.7).
    float sunAzimuth   = 1.1071487f;  // [-PI, PI], 0 = +Z, PI/2 = +X
    float sunElevation = 1.0610566f;  // [0, PI/2], 0 = horizon, PI/2 = zenith

    // ── Fog (distance-based atmospheric haze) ─────────────────────────
    glm::vec3 fogColor{0.52f, 0.57f, 0.63f};
    float     fogDist63 = 150000.0f;  // WU to ~63% at full wetness: heavy-rain visibility (reference photos 2026-11-20)
    float     fogMax    = 0.9f;       // rain fog is wetness-gated in lighting.frag, so dry roads are unchanged
    // Always-on aerial-perspective haze (dry days too, not wet-gated). Distant geometry
    // dissolves into the horizon sky so the road reads with depth to the far plane.
    float hazeDist = 900000.0f;  // distance (WU) at which haze reaches ~63%
    float hazeMax  = 0.5f;       // haze ceiling [0,1] — fraction dissolved into sky at range

    // ── Registry tunables (src/debug/Tunables.def — single source) ─────
    // Fields + defaults below are generated from Tunables.def:
    //   ssr        SSR view-space depth ray-march, added to the composite (world units,
    //              1 m = 1000 WU). Artifact-prone — tune live against the scene.
    //   reflection envGlossExp (Fresnel/gloss falloff exponent) + IBL split-sum environment
    //              lighting: iblDiffuse = cosine-weighted sky irradiance, iblSpecular =
    //              prefiltered sky reflection × Karis env-BRDF. 1.0 = physically scaled.
    //   wet        wetPorosity / wetRoughness / puddlesEnabled / puddleCoverage (rest of the wet/rain block below)
#define TUNE_B(n, g, k, def, label, rel) bool n = build_default<bool>(def, rel);
#define TUNE_F(n, g, k, def, lo, hi, label, sfmt, prec, push, rel) float n = build_default<float>(def, rel);
#include "Tunables.def"

    // ── God-rays (screen-space light shafts, Mitchell 2007) ───────────
    // Sun-anchored radial blur of the lit HDR, added at composite. UN-gated in the
    // renderer (ships in release); these defaults ARE the release look — the record
    // path reads them via a default-constructed DebugParams when SWISH_DEBUG_UI is off,
    // so the debug defaults and the shipped literals are the same source of truth.
    bool  godraysEnabled  = true;
    float godrayDensity   = 0.9f;   // how far the samples span toward the sun (0..1)
    float godrayDecay     = 0.95f;  // per-step attenuation along the march
    float godrayWeight    = 0.35f;  // per-sample weight
    float godrayIntensity = 0.04f;  // overall additive strength (gain ≈ weight×Σdecayⁱ is large)

    // ── SSAO (screen-space ambient occlusion) ─────────────────────────
    // Runs at 1/2 render res before Lighting, which applies it to the indirect (sky / IBL) terms only.
    // radius/bias are in view-space world units (1 m = 1000 WU); tune live toward subtle contact
    // darkening. Disabled → intensity forced to 0 (shader outputs 1 = no AO).
    bool  ssaoEnabled   = true;
    float ssaoRadius    = 1000.0f;  // hemisphere radius (WU); taps reach <= 0.43 of it (~0.43 m). Was 400 (rain P2b)
    float ssaoBias      = 50.0f;    // view-space depth bias to fight self-occlusion (WU)
    float ssaoIntensity = 1.0f;     // occlusion strength multiplier

    // ── Shadows (single sun shadow map + depth bias) ──────────────────
    float shadowBias       = 0.0018f;    // restored 2026-08-15 — required once shadows are live (acne)
    float shadowFloor      = 0.0f;       // no fake floor: the sky fill lights shadows (fix 18); batch 4A in release
    float shadowHalfExtent = 45000.0f;   // (legacy single-map; unused by CSM)
    float shadowDepthRange = 200000.0f;  // (legacy single-map; unused by CSM)
    float depthBiasConst   = 4.0f;       // vkCmdSetDepthBias constant factor
    float depthBiasSlope   = 1.5f;       // vkCmdSetDepthBias slope factor
    float shadowLightSize  = 2.0f;       // PCSS penumbra scale (0 = hard/off in the debug path)
    // ── CSM (cascaded shadow maps) ────────────────────────────────────
    float csmShadowFar = 400000.0f;  // furthest distance shadows are cast (WU ≈ 400 m)
    float csmLambda    = 0.7f;       // split blend: 0 = uniform, 1 = logarithmic

    // ── Culling (per-draw distance + frustum; ships in release) ────────
    // Defaults are chosen so the RENDERED IMAGE is identical to draw-everything:
    // the G-buffer pass frustum-culls (off-screen draws don't change pixels) and
    // distance-culls only past the camera far; the shadow pass drops casters
    // farther from the camera than the shadow range can reach. The record path
    // reads these unconditionally (like god-rays/DOF), so debug defaults == the
    // shipped literals. Pull `cullMainViewDist` in to preview streaming (Layer 1).
    bool  cullEnabled      = true;        // master; off = submit every draw (pre-cull behavior)
    bool  cullFrustum      = true;        // frustum-cull the G-buffer pass (zero visible change)
    float cullMainViewDist = 4300000.0f;  // main-pass max draw distance (WU); default = camera far
    float cullShadowDist   = 600000.0f;   // shadow-pass max caster distance from camera (WU) > csmShadowFar
    // Read-only last-frame tallies (written by the Renderer each frame).
    int cullMainSubmitted   = 0;
    int cullMainTotal       = 0;
    int cullShadowSubmitted = 0;
    int cullShadowTotal     = 0;

    // ── Wet / rain ────────────────────────────────────────────────────
    float rainIntensity = 1.0f;  // lie preset (was 0.0) — [0,1] rain amount (drives haze + wetness)
    // wetPorosity / wetRoughness (+ puddles below): generated from Tunables.def (see the registry block above).
    float streakLen = 5162.0f;  // lie preset (was 3200) — windshield / surface streak length

    // ── Puddles (W9 — road-gated standing water) ──
    // puddlesEnabled / puddleCoverage: generated from Tunables.def (wet group). A world-space
    // procedural pool mask on the asphalt (gbMaterial.a road tag) that locally saturates the wet
    // model to a mirror, reflecting the sky (IBL) and the scene (SSR, same coverage in release
    // since 2026-09-29). Faded in with wetness, so only shows when raining.

    // ── Road spray (W9 — GPU compute particles behind the car) ──────────
    // Additive mist kicked up off a wet road at speed. Emission is gated by
    // wetness × speed, so a dry road (and the release build) shows nothing.
    bool  sprayEnabled  = true;
    float sprayDensity  = 0.42f;   // per-dead-particle respawn chance at full wetness × speed
    float sprayLifetime = 1.5f;    // particle lifetime (s)
    float spraySize     = 450.0f;  // billboard base size (WU ≈ 0.45 m); grows ~2.6× over life
    float sprayOpacity  = 0.16f;   // additive strength

    // ── Per-wheel spray (debug-only; OFF = the legacy single rear-axle emitter, i.e. today's look) ──
    // App builds four wheel emitters (WheelSpray.h) from the car and hands them to SpraySystem::set_emitters
    // while this is on; release never reads it. TOML table [wheel_spray].
    bool perWheelSpray = true;  // Spray v2 (issue 2): all four wheels emit (debug); off = legacy rear-axle origin

    // ── Wet lens model (debug-only CPU model, no renderer upload yet; LensWetness.h) ──
    // Defaults == LensWetnessParams{}. TOML table [lens_wet].
    float lensWetRate         = 0.35f;  // 1/s coverage gain at rain = 1
    float lensClearSpeedStart = 8.0f;   // m/s: airflow starts clearing
    float lensClearSpeedFull  = 25.0f;  // m/s: airflow clears at full rate
    float lensClearRate       = 3.0f;   // 1/s clearing at full airflow
    float lensDrainRate       = 0.02f;  // 1/s slow gravity drain

    // ── Slip visuals thresholds (debug-only; SlipVisuals.h, defaults == SlipVisualParams{}) ──
    // Angles are in degrees here (radians in the struct). TOML table [slip].
    float slipSkidRatio     = 0.20f;  // |slip ratio| above which a wheel skids
    float slipSkidAngleDeg  = 8.0f;   // |slip angle| above which a wheel skids
    float slipRatioStart    = 0.08f;  // spray-boost ramp start (boost 1)
    float slipRatioFull     = 0.30f;  // spray-boost ramp end (boost = slipSprayBoostMax)
    float slipAngleStartDeg = 4.0f;
    float slipAngleFullDeg  = 12.0f;
    float slipSprayBoostMax = 3.0f;

    // ── Car (paint override for tuning) ───────────────────────────────
    float     carMetalness = 0.0f;
    glm::vec3 carPaint{1.0f, 1.0f, 1.0f};
    float     carRoughnessMul = 1.0f;
    bool      carOverride     = false;  // when true, use the above instead of the asset's material

    // ── Clearcoat + flake (car paint BRDF) ─────────────────────────────
    // clearcoatMul/flakeDensityMul are GLOBAL multipliers over the per-material
    // authored defaults (SceneTypes.h: default_clearcoat_strength/default_flake_density),
    // same "global multiplier over an authored table" pattern as ssaoIntensity/iblDiffuse.
    // Identity (1,1) here matches the shipped release literals exactly. Set
    // flakeDensityMul to 0 to isolate the clearcoat lobe while tuning (todo.md).
    // clearcoatRoughness/flakeRoughness are the SHARED (not per-material) lobe
    // roughnesses — real automotive clearcoat is tight/near-mirror regardless of
    // the base paint; flake's highlight is broader, giving discrete glints rather
    // than a mirror. flakeScale/flakeJitter size and strength the procedural
    // per-pixel flake-cell normal perturbation (gbuffer.frag) — broadcast into
    // every draw's push constants (paint.zw), not authored per-material.
    float clearcoatMul       = 1.0f;
    float flakeDensityMul    = 1.0f;
    float clearcoatRoughness = 0.045f;  // tight, near-mirror
    float flakeRoughness     = 0.12f;   // broader than clearcoat — discrete glints, not a mirror
    float flakeScale         = 8.0f;    // flake cell size (WU; 1 m = 1000 WU) ≈ 8 mm
    float flakeJitter        = 0.35f;   // flake normal-perturbation strength [0,1]

    // ── Per-material override table (per-submesh material editor) ─────
    // Indexed by MaterialId; an enabled entry replaces that material's metalness /
    // roughness / colour in the G-buffer draw. matEditSlot is the panel's selection.
    MaterialOverride matOverrides[MAT_COUNT];
    int              matEditSlot = MAT_CAR_0;

    // ── Quality ───────────────────────────────────────────────────────
    float ssaaScale          = 2.0f;   // lie preset (was 1.5) — internal supersample factor (matches kRenderScale)
    bool  ssaaApplyRequested = false;  // set by the UI "Apply" button; Renderer consumes + clears it

    // ── TAA + motion blur (W9) ─────────────────────────────────────────
    // Reprojection TAA with per-frame sub-pixel jitter + neighborhood clamp, on top of SSAA.
    // On in both builds since batch 4B: no ghosting on the car or lane paint while driving (VR-09).
    bool  taaEnabled        = true;
    float taaHistoryBlend   = 0.9f;  // reprojected-history weight [0, 1]
    bool  motionBlurEnabled = false;
    float motionBlurScale   = 1.0f;  // velocity smear strength

    // ── Depth of field (debug-only post-process) ──────────────────────
    // Single-pass gather DOF: CoC grows with distance from the focus plane, then a
    // 16-tap disk of the HDR is averaged. Off by default → identical to today.
    bool  dofEnabled    = false;
    float dofFocusDist  = 40000.0f;   // in-focus distance (WU)
    float dofFocusRange = 120000.0f;  // distance over which CoC ramps to max (WU)
    float dofMaxCoC     = 6.0f;       // max circle-of-confusion radius (texels)

    // ── Sun-direction gizmo (ImGuizmo rotate handle) ──────────────────
    // When on (and in edit mode), a rotate gizmo at the origin orients the sun.
    // sunGizmoRot accumulates the rotation; the Renderer derives the sun direction
    // as normalize(mat3(sunGizmoRot) * baseSunDir).
    bool      showSunGizmo = false;
    glm::mat4 sunGizmoRot  = glm::mat4(1.0f);

    // ── Steering-wheel gizmo / override ───────────────────────────────
    // steerOverride (edit mode) poses the wheel from steerAngleDeg instead of the
    // sim. steerPivotWorld is written by App each frame so the gizmo sits on the
    // wheel; showSteerGizmo draws the rotate handle. steerMaxDeg mirrors the lock.
    bool      showSteerGizmo  = false;
    bool      steerOverride   = false;
    float     steerAngleDeg   = 0.0f;
    float     steerMaxDeg     = 35.0f;
    glm::mat4 steerPivotWorld = glm::mat4(1.0f);
    // Spin-axis calibration: edit pitch/yaw/roll OR the raw quaternion (canonical)
    // to reorient how the wheel rotates. steerAxisEdit applies it (edit mode).
    bool      steerAxisEdit = false;
    glm::vec3 steerEuler{0.0f, 0.0f, 0.0f};       // pitch, yaw, roll (degrees) — slider state
    glm::vec4 steerQuat{0.0f, 0.0f, 0.0f, 1.0f};  // x, y, z, w — quaternion editor (applied)

    // ── Road wheels (kinematic spin + steer articulation) ─────────────
    // Defaults ARE the shipped behavior (spin + steer on, 1× rate) — App
    // pushes these into CarEntity every frame under SWISH_DEBUG_UI, and the
    // entity's own defaults match, so an untouched panel changes nothing.
    // wheelSpinMul exaggerates ω for eyeballing slow footage.
    bool  wheelSpinEnabled  = true;
    bool  wheelSteerEnabled = true;
    float wheelSpinMul      = 1.0f;

    // ── Telemetry HUD (speed/gear/rpm/grip readout; issue 5's readout half) ──
    // The cockpit gauge cluster is BAKED PIXELS in the GLB texture atlas
    // (verified: zero gauge/needle/dial nodes across 3341 nodes — the needle
    // is painted at zero and can never move), so it cannot serve as a speed
    // readout; this panel is the only one available. Read-only — no tuning
    // here. Like cullMainSubmitted/steerPivotWorld above, these fields are
    // NOT written by the debug UI itself: the app pushes CarEntity's live
    // state into them once per frame (mirroring the steerPivotWorld push in
    // App.cpp, under SWISH_DEBUG_UI), and DebugUI::begin_frame only displays
    // them. Consequently they're excluded from TOML presets, same as the
    // other transient/runtime fields in this struct.
    bool  showTelemetry     = true;     // master visibility toggle for the Telemetry panel
    float telemetrySpeedMps = 0.0f;     // CarEntity::get_speed() / kWorldUnitsPerMeter (m/s)
    int   telemetryGear     = 0;        // CarEntity::get_gear(), 0 = 1st ... 6 = 7th
    float telemetryRpm      = 0.0f;     // CarEntity::get_engine_rpm()
    float telemetryRedline  = 7200.0f;  // CarEntity::get_redline_rpm() (active CarProfile's fuel cut)
    float telemetryMu       = 1.05f;    // CarEntity::get_effective_mu(); matches CarParams::tireMu dry default
#ifdef SWISH_DEBUG_UI
    HudFeed hud;  // C3b in-game HUD strip + minimap: App writes it each frame, HudOverlayPass draws it (not in TOML)
#endif

    // ── Driving tools (record / replay / gamepad / FFB readout) ──────
    // Debug-only and transient (NOT in Tunables.def / TOML presets: the registry is for converted
    // scene-look groups and is size-pinned by tests). Identity defaults: keyboard source, nothing
    // recording or replaying, so an untouched panel leaves the drive path exactly as before.
    // The UI writes the control block; App (AppDrivingTools.cpp) consumes the *Requested pulses and
    // writes the readout block once per frame. Deadzone/expo defaults are GamepadConfig's own.
    int   drvInputSource     = 0;  // 0 = Keyboard (CarEntity::handle_input), 1 = Gamepad
    float drvDeadzone        = GamepadConfig{}.steer_deadzone;
    float drvExpo            = GamepadConfig{}.steer_expo;
    bool  drvRecord          = false;  // rising edge starts a fresh clip
    bool  drvReplay          = false;  // rising edge replays the ring's recorded inputs
    bool  drvExportRequested = false;  // one-shot: App writes <user cache>/telemetry/*.csv, then clears
    // Readouts (written by App).
    bool  drvGamepadConnected = false;
    char  drvGamepadName[64]  = "";
    float drvAxisSteer        = 0.0f;  // [-1,1] driver command (gamepad: mapped frame; else the car's applied value)
    float drvAxisThrottle     = 0.0f;  // [0,1]
    float drvAxisBrake        = 0.0f;  // [0,1]
    int   drvRingSize         = 0;
    int   drvRingCapacity     = 0;
    int   drvReplayPos        = 0;
    int   drvReplaySize       = 0;
    char  drvStatus[96]       = "";    // last export / replay message
    float drvFfbTorqueNm      = 0.0f;  // front-axle self-aligning torque target (no device output)
    float drvFfbNormalized    = 0.0f;  // torque / FfbParams::max_torque_nm in [-1,1]
    // Per-wheel slip readout (0 FL, 1 FR, 2 BL, 3 BR; CarEntity::get_wheel_slip_visuals) and per-lens wet readout
    // (0 Headlight_L, 1 Headlight_R, 2 TailLight_L, 3 TailLight_R; LensWetnessModel). Pushed by App, not persisted.
    struct TelemetryWheel {
        float slipRatio  = 0.0f;
        float slipAngle  = 0.0f;  // rad
        float sprayBoost = 1.0f;
        bool  skid       = false;
    };
    struct TelemetryLens {
        float coverage = 0.0f;
        float dropSize = 0.0f;
        float streak   = 0.0f;
    };
    TelemetryWheel telemetryWheel[4];
    TelemetryLens  telemetryLens[4];

    // ── Lighting L2 to L10 (docs/lighting-l2-l10.md). The look items are on in both builds since batch 4A. ──
    // L2: procedural sky + time of day. Off = the HDRI weather presets.
    bool skyProcedural = true;
    int  timeOfDay = kDebugBuild ? 2 : 3;  // TimeOfDay index; release starts at golden hour (owner). T key or the panel
    float                  turbidity  = 2.5f;  // haze: 2 = very clear, 10 = hazy
    float                  cloudCover = 0.3f;  // 0 clear .. 1 overcast. The weather preset (G key) sets it
    float                  moonLux    = 0.0f;  // moonlight at the ground; a full moon is about 0.2
    bool                   skyStars   = true;
    bool                   lampsOn    = false;  // street lamps and car lights (set by the time of day)
    util::light::SkyParams sky;                 // what the sky shader gets; filled by WeatherController each frame
    // L3: sun shadows.
    bool  shadowStableFit  = true;      // stable light up vector + texel snapping of the cascades
    float cascadeBlend     = 0.12f;     // fraction of a cascade blended into the next (0 = hard pick)
    float sunAngularRadius = 0.00465f;  // radians (0.27 degrees); PCSS penumbra width
    // L4: materials.
    bool  energyCompensation = true;  // multiscatter GGX energy compensation
    float paintFlakeDensity  = 0.3f;  // metallic flakes in the body paint (L4.3); 0 = off
    float paintClearcoat     = 1.0f;  // body-paint coat, a whole layer (VR-13)
    // L5 / L6 / L8: emissive, lamps, retroreflection.
    float lensNitsHead    = 60000.0f;  // headlight lens luminance when on, cd/m²
    float lensNitsTail    = 1500.0f;
    float lensNitsBrake   = 12000.0f;
    float lampHeadNits    = 20000.0f;  // a street-lamp head
    bool  corridorLamps   = true;      // street lamps on the LIE corridor
    float lampLumens      = 16000.0f;
    float retroGain       = 8.0f;  // lane-marking retroreflection strength (0 = off)
    bool  headlightCutoff = true;  // low-beam horizontal cutoff
    int   spotsUploaded   = 0;     // read-out: spot lights sent this frame
    int   spotsTotal      = 0;     //           of this many in the world
    // L10: wet.
    bool carWettable = false;  // let rain wet the car's exterior (the whole car is tagged dry by default)

    // ── Car showcase (docs/car-showcase.md). Debug only. ──
    bool  turntable       = false;  // orbit the camera around the car
    float turntableRadius = 6.5f;   // metres
    float turntableHeight = 1.5f;   // metres
    float turntableSpeed  = 18.0f;  // degrees per second
    float turntableAngle  = 0.0f;   // state
    bool  groundingShadow = true;   // the car's body blocks area light on the ground around it
    int   carLightsMode   = 0;      // 0 follow the time of day, 1 off, 2 parking (tail only), 3 low beam, 4 brake held
    // VR-13: debug starts on Metallic; the asset's 31%-metal paint is mostly Lambert and reads as clay.
    int  paintFinish   = 2;     // 0 as the asset, 1 solid gloss, 2 metallic, 3 pearl, 4 satin, 5 matte
    int  paintColour   = 0;     // 0 as the asset, 1 black, 2 white, 3 silver, 4 red, 5 deep blue, 6 yellow
    int  carSurface    = 0;     // 0 clean, 1 wet (beaded drops), 2 dusty
    bool materialFixes = true;  // sensible metal / roughness for rubber, glass, chrome, plastic and leather
    bool bloomPyramid  = true;  // wide multi-level bloom (L4.4)
    int  rectsTotal    = 0;     // read-out: area lights in the world

    // ── Lighting lab (tasks/todo.md "Lighting lab"; docs/lighting-lab.md) ──
    // Sun illuminance (lux) and the sky scale (cd/m² per cube unit). WeatherController mirrors the preset's
    // values here on a preset change, then reads them back every frame, so the sliders override the preset.
    float sunLux  = util::light::kLegacyUnitLux;
    float skyNits = util::light::kLegacyUnitLux;
    // Pre-exposure follows the exposure instead of the fixed 1e-5. Needed for dusk and night (a fixed value puts a
    // dark road near the half-float floor). On in both builds (the T-key night presets need it).
    // Known cost: TAA history is one frame behind in brightness while the exposure is moving.
    bool adaptivePreExposure = true;
    int  labViewMode         = 0;  // composite view: 0 normal, 1 false colour (exposed value), 2 bloom mask
    // Set by App::build_lab_scene (SWISH_LAB=1). The roof volumes go to lighting.frag as sky-visibility boxes.
    bool                                                              labActive    = false;
    int                                                               labTeleport  = -1;  // one-shot: station index
    int                                                               labRoofCount = 0;
    std::array<util::light::RoofVolume, util::light::kMaxRoofVolumes> labRoofs{};
    // Read-outs (written by the Renderer and the App each frame, shown in the "Lighting lab" panel).
    struct ExposureMeter {
        float nits        = 0.0f;      // adapted average scene luminance, cd/m²
        float ev          = 0.0f;      // EV100 that luminance implies
        float evUsed      = 15.7144f;  // after compensation and the preset clamps
        float exposure    = 1.55f;     // multiplier on the HDR image
        float preExposure = 1.0e-5f;   // what the lights were multiplied by
        int   clamp       = 0;         // -1 held at evMin, +1 held at evMax
    };
    ExposureMeter meter;
    LabProbe      labProbe;                // sky visibility and lamp lux under the car (lab only)
    float         labSunLuxGround = 0.0f;  // sun illuminance on flat ground, ignoring shadows

    // ── UI state (not a scene parameter, but lives with the rest) ─────
    bool editMode  = false;  // true explicitly pauses car/camera updates while tuning
    bool showPanel = true;   // master visibility toggle for the debug window
};

// The procedural sky is drawn only when it is ticked AND the rain sky is off (rain round 3: any rain, and the
// still-wet road after it, use the rain HDRI). One rule for the weather controller and the shader flag.
inline bool procedural_sky_active(const DebugParams& p) { return p.skyProcedural && !p.rainSkyActive; }

}  // namespace swish

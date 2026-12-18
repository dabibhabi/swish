#pragma once

#include "core/CameraController/CameraController.h"
#include "scene/CameraMode.h"
#include "scene/Corridor/CorridorDriver.h"  // real LIE corridor (owned by App)
#include "scene/Corridor/CorridorRamps.h"   // C3a SignalLens
#include "scene/Entity/Wiper.h"             // WiperState / WiperParams (V-key wipers)
#include "scene/LightingLab/LightingLab.h"
#include "scene/WeatherPreset.h"
#include "utils/input/InputFrame.h"
#include "utils/log/LogManager.h"
#ifdef SWISH_DEBUG_UI
#include "renderer/WindshieldRainPass/LensWetness.h"  // debug-only CPU lamp-lens wetness model
#include "scene/Entity/KeyboardSteer.h"
#endif

#include <array>
#include <memory>
#include <utility>
#include <vector>

struct GLFWwindow;

namespace swish {

class Window;
class Renderer;
class TextureManager;
class SceneManager;
class ModelManager;
class Camera;
class CarEntity;
#ifdef SWISH_DEBUG_UI
class GlfwGamepadSource;
class TelemetryRecorder;
struct DebugParams;
#endif

class App {
public:
    App();
    ~App();

    int run();

private:
    // Small edge-detect helper: `pressed()` is true once per key-down transition,
    // so a held key fires exactly once. Each key binding below owns one.
    struct KeyEdge {
        bool prev = false;
        bool pressed(GLFWwindow* window, int key);
    };

    // One row of the data-driven key table (`m_key_bindings`, built by
    // init_key_bindings()). Rows are polled in table order every frame.
    struct KeyBinding {
        int     key;
        KeyEdge edge;
        void (App::*action)();
    };

    // Owned subsystems. unique_ptr gives deterministic, exception-safe teardown:
    // construction order defines destruction order (reverse), so a throw during
    // run() can't leak or double-free these (the old raw new/delete pairs, split
    // across run() and ~App, were a use-after-free waiting to happen).
    util::log::LogManager           m_log;  // every log line goes through here (colors + swish.log)
    std::unique_ptr<Window>         m_window;
    std::unique_ptr<Renderer>       m_renderer;
    std::unique_ptr<TextureManager> m_textureManager;
    std::unique_ptr<SceneManager>   m_sceneManager;
    std::unique_ptr<ModelManager>   m_modelManager;
    std::unique_ptr<CarEntity>      m_car;

    // Mouse state for delta calculation
    bool  m_first_mouse     = true;
    float m_last_mouse_x    = 0.0f;
    float m_last_mouse_y    = 0.0f;
    bool  m_cursor_captured = true;

    // ── Real-world LIE corridor (Phase 3a) ────────────────────────────
    // (Replaced the endless-road Treadmill, which App no longer owns.)
    // The baked OSM-derived alignment plus the finite-corridor mechanics that
    // replaced the treadmill: origin rebase, visible-segment window, corridor-
    // frame drivable bounds, and the terminus stops / U-turn pads.
    CorridorAlignment m_corridor_alignment;
    CorridorDriver    m_corridor;

    // Camera presets (C cycles): cockpit, chase, hood, bumper, roof, side,
    // helicopter, free-fly. Placement, FOV kick, shake and mouse-look state all live in
    // CameraController; see CameraMode.h.
    CameraController m_camera_ctl;

    // Rain (R key cycles off → light → heavy → off)
    int  m_rain_level         = 0;
    bool m_paint_look_applied = false;  // the paint finish wrote the body-paint overrides (both builds)

    // Windshield wipers (V cycles Off -> Intermittent -> Low -> High; scene/Entity/Wiper.h). The params
    // come from config/car.toml [wipers] at load_car; debug builds tune them live (Tunables "wiper").
    WiperState  m_wiper{};
    WiperParams m_wiper_params{};

    // Weather HDRI preset (G key cycles partly cloudy → cloudy → very cloudy → golden hour)
    WeatherPreset m_weather_preset = WeatherPreset::PartlyCloudy;

#ifdef SWISH_DEBUG_UI
    // Optional pause state, toggled from the detached controls window or backtick.
    bool m_debug_edit_mode = false;
    bool m_lookdevMode     = false;
    // Lighting lab (SWISH_LAB=1): the walled test world of scene/LightingLab. Implies the lookdev paths
    // (no LIE corridor, larger window). The lights and roof volumes are kept for the car light probe.
    bool                                 m_labMode = false;
    std::vector<LightDesc>               m_labLights;
    std::vector<util::light::RoofVolume> m_labRoofs;
    KeyboardKeys                         m_controlsKeyboard{};

    // Driving tools (AppDrivingTools.cpp): lazily created on first use; with the panel at its
    // defaults (keyboard, no record/replay) neither is touched and handle_input() drives the car.
    std::unique_ptr<GlfwGamepadSource> m_gamepad;
    std::unique_ptr<TelemetryRecorder> m_recorder;
    bool                               m_prev_record = false;
    bool                               m_prev_replay = false;
    bool                               m_drv_stepped = false;  // step_driving_tools drove the car this frame
    InputFrame                         m_drv_frame{};          // ...with this command
    // Debug-only wet-lens model (stepped per frame from rain + car speed; no renderer upload yet) and the
    // per-wheel-spray latch that lets us clear SpraySystem's emitters exactly once when the toggle goes off.
    LensWetnessModel m_lens_wetness;
    bool             m_lens_wetness_ready = false;
    bool             m_wheel_spray_active = false;
    // C1 demo ramp sliders as last seen (on, ahead m, dy m) and seconds they have been still (<0 = built).
    std::array<float, 17> m_corridorKey{};
    float                 m_corridorIdle = -1.0f;
#endif
    // C3a: signal lens draws as (corridor segment, lens) and the clock that cycles them.
    std::vector<std::pair<size_t, SignalLens>> m_signalLenses;
    double                                     m_signalClock = 0.0;
    bool m_police_lights = false;
    double m_police_clock = 0.0;
    bool m_right_pillar_strobe = false;
    double m_right_pillar_clock = 0.0;

    // Key table (Esc, C, R, V, G, and backtick under SWISH_DEBUG_UI), polled in order.
    std::vector<KeyBinding> m_key_bindings;

    // ── Startup (run() step 1: init) ────────────────────────────────────
    void init();
    void init_window_and_renderer();            // Window, Renderer, GLFW callbacks, ImGui (debug)
    void init_textures();                       // material textures + 1x1 defaults + rumble strip
    void build_road_scene(Renderer& renderer);  // Scene callback: corridor alignment/segments + POV camera
#ifdef SWISH_DEBUG_UI
    void build_lookdev_scene(Renderer& renderer);  // small car studio for live lighting work
    void build_lab_scene(Renderer& renderer);      // lighting lab: tunnels, overpasses, lamps, calibration lot
#endif
    void init_scenes();  // SceneManager + activate scene 0
    void load_car();     // SWISH_CAR override, corridor start pose, dynamic geometry
    void init_key_bindings();

    // ── Per-frame stages, in call order (run() step 2: loop) ────────────
    float frame_delta(double& last_frame_time) const;  // wall-clock dt, clamped to [0, 1/15] s
    bool  debug_edit_mode() const;                     // always false in release
    void  poll_events();                               // pollEvents + consume the resize flag
    void  process_key_bindings();                      // walks m_key_bindings
    void  update_car(float dt, bool debug_edit);       // drive, Y-snap, corridor, wheel visuals, wiper, renderer push
    void  update_camera(float dt, bool debug_edit);    // CameraController::update
    void  shutdown();                                  // reverse-order GPU cleanup

    // update_car() sub-steps
    void step_car_simulation(float dt, bool debug_edit);
    void update_wiper(float dt);  // step the wiper model; the one angle goes to the car and the renderer
    void push_car_to_renderer();
    void step_signals(float dt);  // C3a: span-wire signal lenses cycle (props only)
#ifdef SWISH_DEBUG_UI
    void sync_car_with_debug_panel(bool debug_edit);
    // Driving tools. step_driving_tools returns true when it drove the car this frame (gamepad
    // source, recording or replaying); false means "use CarEntity::handle_input as before".
    bool step_driving_tools(float dt);
    void sync_driving_tools_panel(DebugParams& dp);
    void ensure_driving_tools();
    void sync_car_with_debug_panel(float dt, bool debug_edit);
    void sync_wheel_fx_with_debug_panel(float dt);  // slip telemetry, per-wheel spray emitters, lens wetness
#endif

    // Key-table actions (see init_key_bindings)
    void on_toggle_cursor_capture();
    void on_cycle_camera_mode();
    void on_cycle_rain();
    void on_cycle_wiper();
    void on_cycle_weather();
    void on_cycle_time_of_day();  // T: next time-of-day preset (procedural sky; both builds since batch 4A)
    void on_toggle_police_lights();
    void on_toggle_right_pillar_strobe();
#ifdef SWISH_DEBUG_UI
    void on_toggle_debug_edit();
    void on_cycle_render_scale();    // F3: SSAA render scale 1.0 -> 1.5 -> 2.0 (applied next frame)
    void on_toggle_hud();            // H: in-game HUD strip + minimap (C3b)
    void sync_hud(DebugParams& dp);  // C3b: speed, district, next exit, road piece, minimap route (AppHud.cpp)
    void on_toggle_debug_controls();
    void on_controls_key(int key, int action);
    void on_capture_frame();  // F12: dump the frame to build-debug/captures/ (Shift also dumps the HDR scene colour)
    // The one writer of edit mode: frees/captures the cursor and freezes the sim.
    void set_debug_edit_mode(bool edit);
    // The panel's "Edit mode" checkbox / Reset write DebugParams::editMode directly;
    // route a change there through set_debug_edit_mode so App's state follows.
    void sync_debug_edit_mode_from_panel();
#endif

    static void mouse_callback(GLFWwindow* window, double xpos, double ypos);
    // Owns the GLFW user pointer once App::run sets it, so the framebuffer
    // resize callback must also be App's — otherwise GLFW would still call
    // Window::framebufferResizeCallback with an App* miscast as Window*,
    // corrupting App fields. See git history for the segfault this fixed.
    static void framebuffer_resize_callback(GLFWwindow* window, int width, int height);

    // ── Accessors (archive/src/core/App/REFACTOR.md §3b) ────────
    int  rain_level() const { return m_rain_level; }
    void set_rain_level(int level);

    WeatherPreset weather_preset() const { return m_weather_preset; }
    void          set_weather_preset(WeatherPreset preset);

    WiperMode wiper_mode() const { return m_wiper.mode; }
    void      set_wiper_mode(WiperMode mode);

    CameraMode camera_mode() const { return m_camera_ctl.mode(); }
    void       set_camera_mode(CameraMode mode);

    bool cursor_captured() const { return m_cursor_captured; }
    void set_cursor_captured(bool captured);
};

}  // namespace swish

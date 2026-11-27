# 23. Side glass and water on paint

> **Kind:** 🌧 rain (RN9) · **Effort:** 3-5 days (estimate) · **Needs:** 19 (windshield) ·
> **Audit ids:** SH-26 (the tangent frame; the rest is task 19)
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `shaders/windshield_rain.frag` at lines 198-221 and find the mask and the two typed flow directions
> - [ ] **Measure:** rain 1.0 and 0 snaps, cockpit (left mirror) and chase, at rest and 30 m/s; `WindshieldRain` and `Lighting` GPU times
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** the drop pass works on any pane with its own flow, drops obey the size rule, and water beads and runs on the paint
> - [ ] **Done-check:** at 30 m/s side-glass beads lie back along the glass, and `tests/test_drop_rule.cpp` passes
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

Rain on a moving car is a tug of war on every bead. Gravity pulls it down the panel. The wind pulls it toward
the back of the car. The bead's own grip on the surface holds it still. Think of people on a windy hillside: the
heavy ones walk downhill, the light ones are blown along, and the smallest just hold on to the grass. Today
Swish plays this only on the windshield, and the beads on the car body never move at all. This task lets the
same drop effect run on any pane of glass, each with its own "downhill" and its own wind, and makes water on
the paint bead on the hood and run in lines down the doors.

## Why it matters

The driver looks at the mirrors through the side windows, and they are dry in a downpour. In the chase camera
the car is the largest thing on screen and its water is frozen, which reads as a texture, not as rain. Streaks
that lie back along the side glass are also the strongest cue of speed that rain can give.

## What exists today

| File | What is there now |
|---|---|
| [shaders/windshield_rain.frag](../../shaders/windshield_rain.frag) lines 198-204 | The mask: keep only fragments whose object-space normal points forward (`fragLocalNormal.x`) |
| same file, lines 209-221 | One flow for the whole pass, typed in mesh UV space: gravity `(0, -1)`, wind `(0.15, 1)`, blended by speed. The comment notes the V axis is "inverted" and was found by trial |
| same file, lines 84-87, 108-109, 149-165 | `DropLayer2` scrolls by one global time `t`; `Drops` composes a static layer and two sliding layers that share one flow |
| [shaders/windshield_rain.vert](../../shaders/windshield_rain.vert) lines 13-16, 25-28 | `inTangent` is declared at location 3 and not passed on |
| [src/renderer/WindshieldRainPass/WindshieldRainPass.cpp](../../src/renderer/WindshieldRainPass/WindshieldRainPass.cpp) lines 143, 153 | Draws `geo.windshield_draws()` only |
| same file, lines 320-327, 662-665 | Per draw: a push of model + colour (80 bytes), nothing about the surface |
| same file, lines 677-680 | `VK_CULL_MODE_FRONT_BIT`: the cockpit camera sees the cabin-side face |
| [src/scene/Entity/CarEntity.cpp](../../src/scene/Entity/CarEntity.cpp) lines 722-737 | `get_windshield_draw_calls`: glass submeshes with `is_windshield` |
| [src/scene/Entity/CarRig.h](../../src/scene/Entity/CarRig.h) lines 67-72 | Windshield = node name contains `GLASS_FRONT`. The comment lists `GLASS_LEFT/RIGHT[_QUARTER]` and `GLASS_REAR` as "plain glass" |
| [src/scene/ModelManager/ModelManager.cpp](../../src/scene/ModelManager/ModelManager.cpp) lines 460-463 | Where `is_windshield` is decided; cars without the named rig use another name test |
| [src/renderer/WindshieldRainPass/LensWetness.h](../../src/renderer/WindshieldRainPass/LensWetness.h) lines 4-25, 68-84 | A tested CPU model of "coverage" per named surface, with rain gain and airflow clearing. Marked STUB: not wired to the renderer |
| [shaders/lighting.frag](../../shaders/lighting.frag) line 316 | `carWet`: the wet-car amount, unpacked from the albedo alpha |
| same file, lines 465-479 | Static beads: 14 mm cells in the car's frame, the bulge added to `N`, roughness to 0.04. Line 476 is `smoothstep(r, r * 0.55, ...)`: reversed edges, the same undefined behaviour as SH-26 |
| same file, lines 701-713 and 892-894 | The clearcoat lobes use the base `N` and `R` (comment at 707). There is no separate clearcoat normal |
| [shaders/common/lights.glsl](../../shaders/common/lights.glsl) lines 37-38 | `carBoxCenter`: position and yaw. No car speed reaches `lighting.frag` |
| [src/core/App/App.cpp](../../src/core/App/App.cpp) lines 513-517 | The wet amount comes from road wetness when `carRainWet` is on. Check whether this block is inside `SWISH_DEBUG_UI` |

## Measure first

1. `scripts/arch/snap.sh`, rain 1.0, noon and midnight: cockpit camera looking at the left mirror, at rest and
   at 30 m/s. Chase camera at rest and at 30 m/s. And all four at rain 0.
2. GPU time of `WindshieldRain` and `Lighting` from the task 01 table at rain 1.0.
3. Open the car GLB's node list (the test in `tests/test_car_rig.cpp` loads it). Write down the exact names of
   the side and rear glass nodes.
4. On paper, with the rule below and $c_g = 4$, $c_a = 1$, $c_p = 0.1$, $\sin\alpha = 0.5$: which of the widths
   0.08, 0.25 and 0.9 move at $U = 0$ and at $U = 1$, and which way?

Prediction: "At 30 m/s the side-glass streaks lie within N degrees of horizontal. Lighting GPU time changes by X."

## Your task

1. **Any pane.** Make the drop pass take a per-surface flow and a per-surface mask in place of the
   forward-normal test and the typed UV directions. Then enable the side glass. At speed its beads streak backward.
2. Drive each drop layer with this rule ($w$ = drop width, $\alpha$ = tilt from horizontal, $U$ = air speed):

   $$F = c_g\, w^3 \sin\alpha \;-\; c_a\, w^2\, U^2, \qquad \text{move only if } |F| > c_p\, w$$

   Gravity grows as $w^3$, drag as $w^2$, grip as $w$: big drops fall, middle drops are blown, small ones stay.
   Write it as a small pure function with a unit test. $c_g$, $c_a$, $c_p$ are tuning numbers.
3. **Water on paint.** Static beads on up-facing panels. On near-vertical panels, thin scrolling streak normals
   that run along gravity at rest and along the reversed car velocity at speed. Apply both to the **clearcoat
   normal only**: the paint underneath must not move.

## Done when

- [ ] Rain 1.0, cockpit: beads on the side windows. At rest they creep down; at 30 m/s they lie back along the glass
- [ ] On the windshield at 30 m/s, large drops still run down while smaller ones climb
- [ ] The wiper still clears only the windshield; side glass ignores the wiper band
- [ ] `tests/test_drop_rule.cpp` passes: small drops pinned at any speed, large drops fall at rest, middle drops
      reverse direction as $U$ rises, a pinned drop's phase does not change
- [ ] Chase camera, rain 1.0: beads on hood and roof, moving runs on the doors; flake and base colour under a
      run do not shift (compare a zoomed screenshot with the runs off)
- [ ] Changing speed does not make drops jump (watch one bead while braking hard)
- [ ] Rain 0 looks the same as before, cockpit and chase, day and night
- [ ] `tests/golden/release_spv.sha256` changes for `windshield_rain.vert.spv`, `windshield_rain.frag.spv` and
      `lighting.frag.spv`. Intended: record it in the changelog. Do not regenerate goldens just to pass
- [ ] New tuning numbers are lines in `src/debug/Tunables.def` and rows in `docs/rain/tuning-notes.md`

## Think about it first

1. The windshield's flow was typed in UV space and its V axis had to be found by trial. What would you have to
   find by trial for five more panes? What does every pane already carry that says which way its UV axes point?
2. On the windshield gravity and wind are opposite, so one signed number describes the net force. What is the
   angle between them on a door window? What replaces the signed number?
3. If a drop's position is `speed * time` and `speed` changes with the car, what happens to the drop in the
   frame the speed changes? (Audit SH-38 is this bug in the falling rain.)
4. `lighting.frag` is a deferred shader with one normal per pixel. What must it compute twice to give the
   clearcoat its own normal, and where is the base normal still needed?
5. From inside you see the back face of a side window. From the chase camera you see its front face. What does
   `VK_CULL_MODE_FRONT_BIT` do in each view?

> [!question] Interview nugget: Citadel Securities, IMC
> "Your drop's position is speed times time, and speed changes every frame. Why does it jump, and what do you integrate instead?" Finding the jump yourself is what lets you spot the same bug in any time-varying rate.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - The mask and the typed flow: `windshield_rain.frag` 198-204 and 213-218. The layers: 84-87, 108-109, 149-165.
> - The unused tangent: `windshield_rain.vert` line 16. The vertex attributes the pipeline already binds:
>   `WindshieldRainPass.cpp` line 676.
> - Which submeshes are drawn: `CarEntity.cpp` 722-737, `CarRig.h` 70, `ModelManager.cpp` 460-463, and the two
>   setters in `src/renderer/GeometryProducer/GeometryProducer.h` 66-69.
> - The per-draw push: `WindshieldRainPass.cpp` 320-327 and 662-665; `vkx::push_range<T>` in
>   `src/utils/vulkan/PushConstants.h`.
> - A ready coverage model for surfaces without a wetness map: `LensWetness.h`, test `tests/test_lens_wetness.cpp`.
> - Paint: `lighting.frag` 316, 465-479, 701-713, 892-894. The rain clock: `SP_RAIN_CLOCK` (line 108). Where a new
>   scene value would go: `src/debug/SceneParamsUniform.cpp`.
> - Guide chapter 7, "Speed changes everything" and "Water on paint".

> [!hint]- Hint 2: the approach
>
> **Flow from the surface, not from a table.** Take gravity and the wind (the reverse of the car's forward
> direction) as world vectors. Remove from each the part along the surface normal. What is left lies in the
> glass: up the windshield for the wind, backward on a side window, down on both for gravity. Convert those two
> world directions to UV directions with the vertex tangent and bitangent. No per-pane numbers are typed.
>
> **The rule as vectors.** The net force is gravity's pull times its in-plane vector plus the drag times the
> wind's in-plane vector. On the windshield the two are opposite and you get exactly the signed formula. Its
> direction gives the flow for a layer; its length, minus the grip, gives the layer's speed.
>
> **No teleporting.** Integrate each layer's travelled distance on the CPU (`phase += speed * dt`) and send the
> phase. The shader uses the phase where it used time. A pinned layer has a constant phase and freezes.
>
> **Mask.** Send each draw a small "surface" vector: use the screen-space wetness map and the wiper (windshield)
> or a scalar coverage from `LensWetnessModel` (side glass). Keep the forward-normal test only for cars whose
> glass is one mesh.
>
> **Paint.** In the wet block, build a bump vector from beads (up-facing) and streaks (near-vertical). If the
> pixel has clearcoat, add it to a new clearcoat normal and leave `N` alone; otherwise add it to `N` as today.
> Make the clearcoat lobes use the new normal. Compute streaks for the gravity direction and for the wind
> direction separately and cross-fade them, so nothing rotates when the speed changes.
>
> Order: tangent frame with a debug colour, flow on the windshield only (must look like before at rest), the
> rule and its test, side glass, then paint.

> [!hint]- Hint 3: a snippet for the hard part
>
> The flow for one drop width, on any pane:
>
> ```glsl
> // windshield_rain.frag. fragTangent / fragBitangent come from the vertex shader (world space).
> vec2 toUV(vec3 d) { return vec2(dot(d, fragTangent), dot(d, fragBitangent)); }   // world direction -> UV direction
>
> vec2 flowFor(float w, float U, vec3 n, vec3 carFwd) {
>     const vec3 g = vec3(0.0, -1.0, 0.0);
>     vec3 gT = g - n * dot(g, n);                 // gravity along the glass; its length is sin(alpha)
>     vec3 wT = -carFwd - n * dot(-carFwd, n);     // relative wind along the glass
>     vec2 F  = toUV(DR_CG * w * w * w * gT + DR_CA * w * w * U * U * wT);
>     return dot(F, F) > 1.0e-12 ? normalize(F) : vec2(0.0, 1.0);   // balanced: the drop is pinned anyway
> }
> ```
>
> Check it with a debug colour before anything else: at rest every pane must show "down".

> [!question] Interview nugget: AMD, NVIDIA
> "Why subtract the normal part of gravity before going to UV space? And what does the sign in `inTangent.w` tell you?" If an AI wrote `toUV`, you will not know that mirrored UVs flip the bitangent.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> Not compiled, not run. `DR_CG`, `DR_CA`, `DR_CP` live in the shared constants header of task 04. The numbers
> are tuning values chosen so that widths 0.08 / 0.25 / 0.9 give the three behaviours; they are not measured.
>
> **1. The rule** (`src/renderer/WindshieldRainPass/DropRule.h`, std only):
>
> ```cpp
> #pragma once
> #include <algorithm>
> #include <cmath>
>
> namespace swish {
>
> struct DropRuleParams { float cg = 4.0f, ca = 1.0f, cp = 0.1f, rate = 0.6f; };  // tuning numbers
> // How gravity and wind lie in one pane. cosGW = cosine of the angle between them in the glass.
> struct PaneGeom { float sinAlpha, cosGW, windShare; };
> inline constexpr PaneGeom kWindshieldPane{0.5f, -1.0f, 1.0f};   // raked glass: wind runs up, against gravity
> inline constexpr PaneGeom kSidePane{1.0f, 0.0f, 1.0f};          // vertical glass: wind runs back, across gravity
>
> // Speed of a drop of width w (0..1) at air speed u (0..1). 0 = pinned.
> inline float drop_speed(float w, float u, const PaneGeom& g, const DropRuleParams& p = {}) {
>     const float G   = p.cg * w * w * w * g.sinAlpha;        // gravity along the glass
>     const float A   = p.ca * w * w * u * u * g.windShare;   // drag along the glass
>     const float mag = std::sqrt(std::max(G * G + A * A + 2.0f * G * A * g.cosGW, 0.0f));  // |G - A| when cosGW = -1
>     return p.rate * std::max(mag - p.cp * w, 0.0f);         // move only if |F| > cp * w
> }
>
> // State in, state out. The caller keeps one phase per layer per pane kind.
> inline float drop_phase_step(float phase, float w, float u, const PaneGeom& g, float dt, const DropRuleParams& p = {}) {
>     return phase + drop_speed(w, u, g, p) * dt;
> }
>
> }  // namespace swish
> ```
>
> Test (`tests/test_drop_rule.cpp`, add it to `tests/CMakeLists.txt` if tests are listed by name):
> `drop_speed(0.08f, u, kWindshieldPane) == 0` for `u` in {0, 0.5, 1}; `drop_speed(0.9f, u, ...) > 0` for the same;
> the middle drop moves at `u = 0`, is pinned at the balance speed `u = std::sqrt(0.5f)` (there $G = A$), and moves
> again at `u = 1`: that dip to zero is the change of direction. `drop_phase_step` returns `phase` unchanged for a
> pinned drop. Hand check for $w = 0.25$, $U = 1$: $G = 4 \cdot 0.0156 \cdot 0.5 = 0.031$, $A = 0.0625$,
> $|F| = 0.031 > c_p w = 0.025$, so it climbs. Why a speed and not a position: the phase is integrated, so a change
> of `u` changes the slope of the path and never the place.
>
> **2. Plumbing.**
>
> - `Submesh`: add `bool is_side_glass`. In `CarRig.h` add `car_rig_is_side_glass_node(name)` beside the
>   windshield test (the names you wrote down in "Measure first"). `CarEntity::get_windshield_draw_calls` returns
>   both kinds; the draw carries which kind it is. `DrawCall` has no field for that: add
>   `uint8_t rainPane = 0;  // 0 windshield, 1 side` rather than overloading `surface`.
> - Push block, replacing the 80-byte model + colour range for this pipeline only:
>
> ```cpp
> struct GlassRainPush {
>     Mat4 model;
>     Vec4 color;
>     Vec4 surface;  // x = 1 use the wetness map + wiper, 0 use y; y = scalar coverage; z = pane kind; w unused
> };
> static_assert(sizeof(GlassRainPush) % 16 == 0, "MoltenVK: push blocks are 16-byte multiples");
> // createPipeline: const VkPushConstantRange pcRange = vkx::push_range<GlassRainPush>(VERTEX | FRAGMENT);
> ```
>
> - `WindshieldRainUBO` gains two rows, in the C++ struct and the GLSL block together:
>   `Vec4 carFwd` (xyz world, w unused) and `Vec4 dropPhase` (xy = big and middle layer on the windshield,
>   zw = the same on side glass). `step()` advances the four phases with `drop_phase_step`.
> - Side coverage: own a `LensWetnessModel` in the pass, `add_lens("SideGlass")`, step it in `update` with the
>   rain intensity and the speed in m/s (`util::units::to_m`; check the name in `utils/units/Units.h`).
> - Culling stays `FRONT` for now: correct in the cockpit, no drops on side glass from outside. See the table.
>
> **3. Shaders.** Vertex: `fragTangent = normalize(mat3(push.model) * inTangent.xyz);`
> `fragBitangent = cross(fragNormal, fragTangent) * inTangent.w;` at locations 4 and 5. Fragment:
>
> ```glsl
> float U     = rain.flowAndTime.z;
> vec3  n     = normalize(fragNormal);
> bool  side  = push.surface.z > 0.5;
> vec2  phase = side ? rain.dropPhase.zw : rain.dropPhase.xy;
> vec2  fBig  = flowFor(0.9, U, n, rain.carFwd.xyz);
> vec2  fMid  = flowFor(0.25, U, n, rain.carFwd.xyz);
>
> // Drops() takes one UV per sliding layer; rot() is the two dot products that dropField() does today.
> float s  = StaticDrops(fragUV, rain.flowAndTime.w * 0.18) * l0;          // small beads: pinned, they only fade
> vec2  m1 = DropLayer2(rot(fragUV, fBig), phase.x) * l1;                    // big drops
> vec2  m2 = DropLayer2(rot(fragUV * 1.9, fMid), phase.y) * l2;              // middle drops
>
> // Mask: the windshield keeps the screen-space map; other panes use the scalar coverage.
> float wetGate = mix(push.surface.y, smoothstep(0.02, 0.20, wmap), push.surface.x);
> float front   = side ? 1.0 : smoothstep(0.30, 0.60, fragLocalNormal.x);    // keep the old test for one-mesh glass
> ```
>
> `DropLayer2` uses its `t` for the scroll and for the stick-slip `fract(t + n.z)`, so a frozen phase freezes the
> drop. The finite-difference normal calls the field three times; pass the flows in, do not recompute them.
> With the tangent frame in hand, SH-26's glint fix is one line:
> `vec3 dropNw = normalize(fragTangent * dropN.x + fragBitangent * dropN.y + n * dropN.z);`.
>
> **4. Paint** (`lighting.frag`, replacing 468-479):
>
> ```glsl
> vec3 Ncoat = N;                                   // declare before the wet block
> float coatRough = SP_CLEARCOAT_ROUGHNESS;
> // One family of runs along direction d. Returns the bump to add to the normal.
> vec3 runsAlong(vec3 o, vec3 Ng, vec3 d) {
>     vec3  dT  = d - Ng * dot(d, Ng);
>     if (dot(dT, dT) < 1.0e-6) return vec3(0.0);
>     dT        = normalize(dT);
>     vec3  acr = cross(Ng, dT);
>     float a   = dot(o, acr) / 9.0;                                   // 9 mm columns
>     float hc  = fract(sin(floor(a) * 91.7) * 43758.5453);
>     float s   = fract(dot(o, dT) / 220.0 - SP_RAIN_CLOCK * mix(0.4, 1.6, hc) + hc);   // a run every 22 cm
>     float run = step(0.6, hc) * smoothstep(0.0, 0.15, s) * (1.0 - smoothstep(0.5, 1.0, s));
>     float x   = fract(a) - 0.5;
>     return acr * (x * 2.4 * run * (1.0 - smoothstep(0.15, 0.5, abs(x))));
> }
>
> if (carWet > 0.0) {
>     // ... fwd, rgt, o, f, h, r as today ...
>     float U     = SP_CAR_SPEED01;                                    // new scene value, 0..1
>     float upF   = smoothstep(0.55, 0.85, N.y);                       // hood, roof
>     float sideF = 1.0 - smoothstep(0.25, 0.60, abs(N.y));            // doors, wings
>     float drop  = step(0.55, h) * (1.0 - smoothstep(r * 0.55, r, length(f))) * carWet * upF * (1.0 - 0.7 * U);
>     float aero  = smoothstep(0.10, 0.50, U);
>     vec3  bump  = (fwd * f.x + vec3(0.0, f.y, 0.0) + rgt * f.z) * (drop * 1.6)
>                 + mix(runsAlong(o, N, vec3(0.0, -1.0, 0.0)), runsAlong(o, N, -fwd), aero) * (sideF * carWet);
>     float water = clamp(drop + length(bump), 0.0, 1.0);
>     if (clearcoatStrength > 0.0) { Ncoat = normalize(N + bump); coatRough = mix(coatRough, 0.04, water); }
>     else                         { N     = normalize(N + bump); roughness = mix(roughness, 0.04, drop); }
> }
> ```
>
> In the clearcoat block (701-713) compute the lobe from `Ncoat`: its own `dot(Ncoat, H)`, `dot(Ncoat, L)`,
> `dot(Ncoat, V)` and `reflect(-V, Ncoat)`, with `coatRough`. Check the names of the half vector and sun direction
> just above line 701. Do the same at 894 for lamps. `SP_CAR_SPEED01` needs a free component in the set-4 UBO:
> check `SceneParamsUniform.cpp`; if none is free, add a row there and in the GLSL block together.
>
> Why cross-fade two run families: rotating one family as speed changes swings the pattern about the car's
> centre. Fading keeps every run in place. Why the bead test is rewritten: the old line had reversed
> `smoothstep` edges. Why lenses and trim keep the old path: they have no clearcoat lobe to perturb.

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| Project gravity and wind into the tangent frame (Solution) | Works on any pane of any car; also fixes the SH-26 glint | Needs valid tangents on glass; one more push vector | Now |
| Tangent frame from screen derivatives (`dFdx`) | No vertex data needed | Noisy at grazing angles; more code | If the GLB has no tangents on glass |
| Screen-space drops on side glass | No UVs at all | Drops swim when the camera turns | Lens drops on exterior cameras, not panes |
| Simulated drop map per pane (Kaneda-style) | Real merging and trails | A texture and a pass per pane; a week | When the windshield is the hero shot |
| Phase per layer from the CPU (Solution) | No jumps; unit-testable rule | Only two size classes move | Now |
| Clearcoat normal only (Solution) | Paint stays put; reads as water on lacquer | The coat lobe is evaluated with its own vectors | Painted panels |
| Cull none on the drop pass | Drops visible from outside too | Doubled drops if the glass mesh has two shells | After checking the mesh |

The Solution uses the tangent-frame projection, CPU phases and a clearcoat-only bump. It adds no assets and no
new pass. It leaves rear glass, mirrors and exterior-camera lens drops for later; all three are now "one more
draw with a surface vector".

## Pattern in play

**Parameterise, do not fork.** One pass, with the things that differ per surface passed in as data, instead of
a copy of the pass per pane. This is the strategy idea of task 21 in its smallest form. **Pure step function**:
`drop_phase_step` is state in, state out, like `wheel_spin_step` in `src/scene/Entity/WheelKinematics.h` and
the wiper's `wiper_step`. **Single source of truth**: the rule's constants are read by C++ and GLSL from one header.

## Pitfalls

- A wrong bitangent sign. Drops then run up at rest on one side of the car only. Use the debug colour first.
- Adding UBO rows in C++ only. Every later field in the GLSL block is then read from the wrong offset.
- Multiplying a changing speed by time in the shader. The drop teleports. Integrate on the CPU.
- Perturbing `N` before the clearcoat branch reads it. The base lobe then moves too.
- The wetness map is screen space. If side glass samples it, the wiper band can cut across a side window.

> [!question] Interview nugget: NVIDIA
> "You add a `vec4` row to a uniform block in C++ only. Which fields now read garbage, and how do you catch it at compile time?" A `static_assert` you wrote after a bad frame sticks; one handed to you does not.

## Resources

- **Fundamentals (read before any summary):** [Integration basics (Gaffer on Games)](https://gafferongames.com/post/integration_basics/), [LearnOpenGL: PBR theory](https://learnopengl.com/PBR/Theory), [Vulkan guide: push constants](https://docs.vulkan.org/guide/latest/push_constants.html), [alignas](https://en.cppreference.com/w/cpp/language/alignas)

- Rain guide, chapter 7 "Water on glass", sections "Speed changes everything" and "Water on paint":
  [swish-rain-guide.pdf](../../docs/rain/guide/swish-rain-guide.pdf); source [tex/s7.tex](../../docs/rain/guide/tex/s7.tex).
- Hooshanginejad and Lee, "Dynamics of a partially wetting droplet under wind and gravity", Physical Review
  Fluids 7, 033601 (2022), as reported by [Science News](https://www.sciencenews.org/article/physics-raindrops-car-windows-gravity-wind).
- Kaneda, Kagawa, Yamashita, [Animation of Water Droplets on a Glass Plate](https://home.hiroshima-u.ac.jp/kin/publications/CA93/wdroplet.html).
- Sébastien Lagarde, [Water drop 2a](https://seblagarde.wordpress.com/2012/12/27/water-drop-2a-dynamic-rain-and-its-effects/)
  (sliding droplets, lens drops).
- Audit [SH-26 and SH-38](../../docs/audit/shaders-lighting-and-weather/README.md).
- [docs/tutorials/typed-cpp/12-pure-step-functions.md](../../docs/tutorials/typed-cpp/12-pure-step-functions.md).
- Goldens: [tests/golden/README.md](../../tests/golden/README.md).

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)

# 04. One header for C++ and GLSL constants

> **Kind:** 🔧 tools · **Effort:** 0.5-1 day (estimate) · **Needs:** nothing · **Audit ids:** none in the
> Vulkan audit; related: the puddle rebase finding in the vehicle-physics audit
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `shaders/common/puddle.glsl:19-24` and `src/scene/Entity/WetGrip.h:111-120` side by side and list the numbers they share.
> - [ ] **Measure:** rain 1.0 screenshots at noon and midnight, the `release_spv.sha256` check output, and the `make test` output.
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** one file, read by both glslc and the C++ compiler, holds the puddle numbers.
> - [ ] **Done-check:** a search for `0.00013` and `43758.5453` finds them in one file only, and the `.spv` hashes still verify.
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

Swish decides where puddles are twice. The graphics card decides where to *draw* them, and the physics decides
where the tyres *lose grip*. Both use the same recipe with the same nine numbers, but the numbers are typed by
hand in two files in two languages. It is like a restaurant with the recipe pinned up in the kitchen and a
second copy at the front desk: change one and the menu no longer matches the plate. This task puts the numbers
in one place that both languages read.

## Why it matters

If someone changes the puddle cell size in the shader and not in the physics, the car hydroplanes on dry-looking
road and grips in a visible pool. Nothing fails: no test compares the two copies. Task 14 (height-field
puddles) will change these numbers on purpose, so the single source must exist before then.

## What exists today

| File | What is there now |
|---|---|
| [shaders/common/puddle.glsl:1-8](../../shaders/common/puddle.glsl) | Header comment. It says the C++ mirror is in `CarPhysics.h` / `CarEntity.cpp`. That is stale: the mirror is `WetGrip.h` |
| [shaders/common/puddle.glsl:11](../../shaders/common/puddle.glsl) | `puddleHash`: literals `127.1`, `311.7`, `43758.5453` |
| [shaders/common/puddle.glsl:12-18](../../shaders/common/puddle.glsl) | `puddleNoise`: value noise with Hermite smoothing |
| [shaders/common/puddle.glsl:19-24](../../shaders/common/puddle.glsl) | `puddleAmount`: `0.00013` (cell scale), `0.65` / `0.35` (octave weights), `2.7` and `11.0` (second octave), `0.12` (shoreline width) |
| [shaders/common/puddle.sha.json](../../shaders/common/puddle.sha.json) | **Not a hash guard.** Seven lines of empty editor metadata (`"passes": {"Image": ...}`, `"script": ""`). Nothing reads it |
| [shaders/lighting.frag:158](../../shaders/lighting.frag), [shaders/ssr.frag:51](../../shaders/ssr.frag) | The two shaders that `#include "puddle.glsl"` |
| [src/scene/Entity/WetGrip.h:74-84](../../src/scene/Entity/WetGrip.h) | Comment: "THIS IS A THIRD MANUAL COPY". Also stale: `ssr.frag` no longer has its own copy, so there are two copies, not three |
| [src/scene/Entity/WetGrip.h:85-88](../../src/scene/Entity/WetGrip.h) | `puddle_hash`: `127.1f`, `311.7f`, `43758.5453f` |
| [src/scene/Entity/WetGrip.h:90-104](../../src/scene/Entity/WetGrip.h) | `puddle_noise` |
| [src/scene/Entity/WetGrip.h:111-120](../../src/scene/Entity/WetGrip.h) | `puddle_amount`: `0.00013f`, `0.65f`, `0.35f`, `2.7f`, `11.0f`, `0.12f` |
| [src/scene/Entity/WetGrip.h:122-125](../../src/scene/Entity/WetGrip.h) | Coverage is already single-sourced: `kPuddleCoveragePhysics = road::kPuddleCoverage` |
| [src/scene/RoadScene/RoadParams.h:38-42](../../src/scene/RoadScene/RoadParams.h) | `kPuddleCoverage = 0.501f` with a `static_assert` that pins the value |
| [tests/test_debug_params_io.cpp:398-403](../../tests/test_debug_params_io.cpp) | Pins the `Tunables.def` default of `puddleCoverage` to `road::kPuddleCoverage` |
| [tests/test_car_physics.cpp:936](../../tests/test_car_physics.cpp) | `[puddle]` tests of the C++ copy alone (determinism, range, coverage 0) |
| [src/renderer/Bindings.h:17-19](../../src/renderer/Bindings.h) | **The precedent.** C++ includes `shaders/common/bindings.glsl` inside `namespace swish::bind` |
| [shaders/common/bindings.glsl:1-6](../../shaders/common/bindings.glsl) | "Plain C-preprocessor text (only `#define NAME <int>`) so it can be #included from C++ as well as GLSL" |
| [CMakeLists.txt:318-319](../../CMakeLists.txt) | Only the `swish` target has `shaders/common` on its include path. `swish_scene_core` (line 250), where `WetGrip.h` lives, does not |
| [tests/golden/release_spv.sha256](../../tests/golden/release_spv.sha256), [tests/golden/README.md](../../tests/golden/README.md) | SHA-256 of the 33 release `.spv` files, checked with a `shasum -c` one-liner |
| [tests/golden/car_trajectory.csv](../../tests/golden/car_trajectory.csv) | Car trajectory golden. It has a wet steady-turn scenario, so it reacts to grip changes |

### The guards that do exist, and what each one sees

The brief for this page expected a "sha guard" in `puddle.sha.json`. There is none. The real guards are:

| Guard | Catches | Misses |
|---|---|---|
| `release_spv.sha256` | Any change to the compiled bytes of `lighting.frag` or `ssr.frag`, so a GLSL-side number change | C++ changes; whether GLSL and C++ agree |
| `car_trajectory.csv` (`tests/test_golden_car.cpp`) | A C++ grip change big enough to move the car by 1e-3 | GLSL changes; small constant changes that do not move this trajectory |
| `[puddle]` cases in `test_car_physics.cpp` | The C++ function breaking its own contract | Any drift from GLSL |
| `test_debug_params_io.cpp:403` | Coverage default drifting from `kPuddleCoverage` | The other nine numbers |

So drift between the two copies is caught by nobody. That is the gap this task closes, by removing the second copy
of the numbers.

## Measure first

- Screenshots at rain 1.0, noon and midnight, from a fixed spawn and camera, with `scripts/arch/snap.sh`. Puddles
  must be clearly visible in frame.
- Release build, then `(cd build/shaders && shasum -a 256 -c ../../tests/golden/release_spv.sha256)`. Save the output.
- `make test` output, noting the `[golden]` and `[puddle]` cases.
- Prediction to write down: will the `.spv` hashes of `lighting.frag` and `ssr.frag` change if you replace a
  literal with a `#define` of the same literal? Why?

## Your task

1. List every number the two puddle implementations share. Give each a name.
2. Put the names and values in one file that both glslc and the C++ compiler can read.
3. Make `puddle.glsl` and `WetGrip.h` use the names. No bare copy of these numbers stays in either file.
4. Prove nothing changed: same `.spv` hashes, same goldens, same screenshots.
5. Fix the two stale comments, and decide what to do with `puddle.sha.json`.

Sharing the *functions* (hash, noise, amount) is not part of this task. Only the numbers.

## Done when

- [ ] One file holds the nine puddle numbers; a text search for `0.00013` and `43758.5453` finds them nowhere else under `shaders/` and `src/`
- [ ] `make test` and `make test-debug` pass with no golden regenerated
- [ ] `release_spv.sha256` still verifies, or you can explain exactly which bytes moved and why (then it is a changelog entry, not a quiet regenerate)
- [ ] Screenshots at rain 1.0 match the "before" set; rain 0 looks the same as before
- [ ] A deliberate test: change the cell scale in the one file, rebuild, and see **both** the drawn puddles and the `[puddle]` physics test react. Then revert
- [ ] The comments in `puddle.glsl:1-8` and `WetGrip.h:74-84` describe the code as it is

## Think about it first

1. GLSL writes `0.00013`. C++ writes `0.00013f`. What is the type of each literal in its own language, and
   what happens in C++ if you assign the unsuffixed one to a `float`?
2. Is `static_cast<float>(0.00013)` guaranteed to be the same bit pattern as `0.00013f`? How would you check
   at compile time instead of arguing?
3. The preprocessor replaces a name with its text before the compiler sees it. Should the SPIR-V change when a
   literal becomes a `#define` of the same literal? What else in the file could change the bytes?
4. `WetGrip.h` is scene code. `shaders/common/` is renderer territory. Which way may a dependency point under
   the project's layering rules, and does a file of plain numbers break them?
5. If the numbers lived in a uniform buffer instead, what would the physics read?

> [!question] Interview nugget: Citadel Securities, D. E. Shaw
> "Convert a decimal literal to double and then to float, or straight to float. Can the two results differ? Why?" Your own `static_assert` either fires or it does not; that is a fact you saw, not one you were told.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - The working example of one file read by both compilers: `src/renderer/Bindings.h` and `shaders/common/bindings.glsl`.
> - The include path that makes it work: `CMakeLists.txt:318-319`. The target that owns `WetGrip.h`: `CMakeLists.txt:250`.
> - The compile-time pin trick: `RoadParams.h:42`.
> - The audit note about leaked macros: VK-13 in `docs/audit/vulkan-and-gpu/README.md` (`Bindings.h` forgets one `#undef`).
> - The X-macro style used elsewhere: `src/debug/Tunables.def`, `src/renderer/Passes/PassList.def`.

> [!hint]- Hint 2: the approach
>
> Copy the `bindings.glsl` idea. A file that contains only `#ifndef` guards, comments in `/* */` form and
> `#define NAME value` lines is valid in both languages.
>
> Order of work:
>
> 1. Create the constants file with the nine values, spelled exactly as GLSL spells them today.
> 2. Change `puddle.glsl` to include it and use the names. Build release. Check the `.spv` hashes. Stop here
>    until they match or you understand why not.
> 3. Give the scene target the include path. Add a small C++ header that includes the constants file inside a
>    namespace, turns each macro into a typed `constexpr float`, and undefines the macro again.
> 4. For each constant add a `static_assert` that the converted value equals the old `f`-suffixed literal. This
>    is the migration proof. It can stay as documentation or be removed once green.
> 5. Change `WetGrip.h` to use the constants. Run the tests.
> 6. Do the deliberate-change test from "Done when", then revert it.

> [!hint]- Hint 3: a snippet for the hard part
>
> The hard part is the C++ side: typed constants, no macro leaks, and a proof of bit-identity.
>
> ```cpp
> namespace swish::puddle {
>
> #include "puddle_constants.glsl"  // only #define lines; valid C and GLSL
>
> inline constexpr float kCellScale = static_cast<float>(PUDDLE_CELL_SCALE);
> // Migration proof: the shared spelling converts to exactly the float the physics used before.
> static_assert(kCellScale == 0.00013f, "puddle cell scale changed bit pattern");
>
> #undef PUDDLE_CELL_SCALE  // macros must not escape this header (see audit VK-13)
>
> }  // namespace swish::puddle
> ```
>
> The `#include` sits inside the namespace only for tidiness. Macros ignore namespaces, which is why every one
> needs an `#undef`.

> [!question] Interview nugget: Bloomberg, MongoDB
> "A header defines `PUDDLE_CELL_SCALE` inside `namespace swish::puddle`. Does the namespace stop it clashing with an identifier of that name elsewhere? What does?" You learn this for good the first time a missing `#undef` breaks your own build.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> Written from reading the code. Not compiled, never run. In particular, the claim that the `.spv` bytes stay
> identical is a prediction to verify, not a result.
>
> **1. `shaders/common/puddle_constants.glsl`** (new):
>
> ```glsl
> /* puddle_constants.glsl -- the numbers of the road puddle mask. ONE source for the shader (puddle.glsl) and the
>    wet-grip physics (src/scene/Entity/PuddleConstants.h). Only `#define NAME <literal>` lines: valid C and GLSL.
>    No `f` suffix (GLSL 4.5 without extensions rejects it); the C++ side casts. 1 m = 1000 WU. */
> #ifndef SWISH_PUDDLE_CONSTANTS_GLSL
> #define SWISH_PUDDLE_CONSTANTS_GLSL
>
> #define PUDDLE_HASH_KX 127.1
> #define PUDDLE_HASH_KY 311.7
> #define PUDDLE_HASH_AMP 43758.5453
> #define PUDDLE_CELL_SCALE 0.00013 /* 1 / WU: about 7.7 m puddle cells */
> #define PUDDLE_OCTAVE0_WEIGHT 0.65
> #define PUDDLE_OCTAVE1_WEIGHT 0.35
> #define PUDDLE_OCTAVE1_FREQ 2.7
> #define PUDDLE_OCTAVE1_OFFSET 11.0
> #define PUDDLE_SHORE_WIDTH 0.12
>
> #endif
> ```
>
> Reason: same shape as `bindings.glsl`, so there is nothing new to learn or to build. Check the `f`-suffix
> remark against the `#version` line of `lighting.frag`; if the shaders already use suffixed literals elsewhere,
> the remark is wrong but the file is still fine.
>
> **2. `shaders/common/puddle.glsl`** (changed lines only):
>
> ```glsl
> #include "puddle_constants.glsl"
> float puddleHash(vec2 p) {
>     return fract(sin(dot(p, vec2(PUDDLE_HASH_KX, PUDDLE_HASH_KY))) * PUDDLE_HASH_AMP);
> }
> // puddleNoise: unchanged
> float puddleAmount(vec2 worldXZ, float coverage, float road) {
>     if (coverage <= 0.0 || road < 0.5) return 0.0;
>     vec2  p = worldXZ * PUDDLE_CELL_SCALE;
>     float n = puddleNoise(p) * PUDDLE_OCTAVE0_WEIGHT
>             + puddleNoise(p * PUDDLE_OCTAVE1_FREQ + PUDDLE_OCTAVE1_OFFSET) * PUDDLE_OCTAVE1_WEIGHT;
>     return smoothstep(1.0 - coverage, 1.0 - coverage + PUDDLE_SHORE_WIDTH, n);
> }
> ```
>
> Reason: the token stream after preprocessing is the same as before, so the compiler should see the same
> program. A nested `#include` is new, though, and glslc records include handling in the module. If the hashes of
> `lighting.frag.spv` or `ssr.frag.spv` move, diff the disassembly (`spirv-dis`) of old and new before deciding
> anything. Do not regenerate the golden to get past it.
>
> **3. `CMakeLists.txt`**, next to line 250:
>
> ```cmake
> target_include_directories(swish_scene_core PUBLIC ${CMAKE_SOURCE_DIR}/shaders/common)  # puddle_constants.glsl
> ```
>
> `PUBLIC`, because `WetGrip.h` is a header and the tests and the game include it.
>
> **4. `src/scene/Entity/PuddleConstants.h`** (new):
>
> ```cpp
> #pragma once
> // Typed C++ view of shaders/common/puddle_constants.glsl (the single source). Mirrors renderer/Bindings.h.
>
> namespace swish::puddle {
>
> #include "puddle_constants.glsl"
>
> inline constexpr float kHashKx        = static_cast<float>(PUDDLE_HASH_KX);
> inline constexpr float kHashKy        = static_cast<float>(PUDDLE_HASH_KY);
> inline constexpr float kHashAmp       = static_cast<float>(PUDDLE_HASH_AMP);
> inline constexpr float kCellScale     = static_cast<float>(PUDDLE_CELL_SCALE);
> inline constexpr float kOctave0Weight = static_cast<float>(PUDDLE_OCTAVE0_WEIGHT);
> inline constexpr float kOctave1Weight = static_cast<float>(PUDDLE_OCTAVE1_WEIGHT);
> inline constexpr float kOctave1Freq   = static_cast<float>(PUDDLE_OCTAVE1_FREQ);
> inline constexpr float kOctave1Offset = static_cast<float>(PUDDLE_OCTAVE1_OFFSET);
> inline constexpr float kShoreWidth    = static_cast<float>(PUDDLE_SHORE_WIDTH);
>
> // Migration proof (2026-11): each shared value is bit-identical to the literal WetGrip.h used before.
> static_assert(kHashKx == 127.1f && kHashKy == 311.7f && kHashAmp == 43758.5453f);
> static_assert(kCellScale == 0.00013f && kOctave0Weight == 0.65f && kOctave1Weight == 0.35f);
> static_assert(kOctave1Freq == 2.7f && kOctave1Offset == 11.0f && kShoreWidth == 0.12f);
>
> #undef PUDDLE_HASH_KX
> #undef PUDDLE_HASH_KY
> #undef PUDDLE_HASH_AMP
> #undef PUDDLE_CELL_SCALE
> #undef PUDDLE_OCTAVE0_WEIGHT
> #undef PUDDLE_OCTAVE1_WEIGHT
> #undef PUDDLE_OCTAVE1_FREQ
> #undef PUDDLE_OCTAVE1_OFFSET
> #undef PUDDLE_SHORE_WIDTH
> #undef SWISH_PUDDLE_CONSTANTS_GLSL
>
> }  // namespace swish::puddle
> ```
>
> Reasons:
>
> - `static_cast<float>` of a `double` literal, because GLSL cannot spell `f`. The `static_assert`s turn "is it
>   the same float?" into a compile error if not. If one fires, the decimal needs more digits, or the old `f`
>   literal was the odd one; decide which side is the truth and write it down.
> - The asserts carry bare literals on purpose: they are the "before" value. Once the task is done they would
>   fail the "found nowhere else" search in "Done when". Delete them after the first green build, or keep them
>   and loosen the search. Your call; say which in your notes.
> - Every macro is undefined. The include guard is undefined too, so a second translation unit pattern (include
>   again elsewhere) still works. `Bindings.h` missed one `#undef` (VK-13); do not repeat it.
> - The cell scale stays a raw `1 / WU` number. It is not a length, so `utils/units/Units.h` does not apply.
>   If you would rather store "7.7 m" and derive the scale with `m()`, that is a behaviour change (the bits
>   move) and belongs in task 14.
>
> **5. `src/scene/Entity/WetGrip.h`**: include `"PuddleConstants.h"` (same directory, bare name) and replace the
> literals, for example:
>
> ```cpp
> inline float puddle_hash(float x, float y) {
>     const float s = std::sin(x * puddle::kHashKx + y * puddle::kHashKy) * puddle::kHashAmp;
>     return s - std::floor(s);
> }
> // in puddle_amount:
>     const float px = worldX * puddle::kCellScale;
>     const float pz = worldZ * puddle::kCellScale;
>     const float n  = puddle_noise(px, pz) * puddle::kOctave0Weight +
>                      puddle_noise(px * puddle::kOctave1Freq + puddle::kOctave1Offset,
>                                   pz * puddle::kOctave1Freq + puddle::kOctave1Offset) * puddle::kOctave1Weight;
>     const float hi = lo + puddle::kShoreWidth;
> ```
>
> **6. Clean-up.** Rewrite the two stale comments. For `puddle.sha.json`: it is tracked, unused, and misleading
> by name. Ask `git log` who added it; if it is an editor sidecar, delete it and ignore the pattern.
>
> **7. Changelog.** This is a refactor, so it needs an entry in `docs/changelog/2026-11.md`.

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| A `#define`-only `.glsl` included by both compilers (the Solution) | Already done once in this repo; no generator; compile-time values on both sides | Macros leak unless undefined; no `f` suffix, so casts; scene target gains a `shaders/common` include path | Constants that never change at run time |
| An X-macro `.def` (`PUDDLE_CONST(name, value)`) included by C++ and expanded for GLSL | One line per constant; the list can also drive tests or a UI | GLSL has no token pasting story as rich as C; needs a GLSL-side wrapper anyway | When the same list must generate three or more things |
| A script generates `puddle_constants.glsl` and a `.h` from a TOML or Python table | Each language gets native syntax (`f` suffixes, units); can emit docs | A build step, a generator to maintain, generated files to keep out of or in git | Many constants, or constants with units and ranges |
| Put the numbers in the set-4 scene-params UBO | Live-tunable in the debug UI; physics reads the same CPU struct | Changes the SPIR-V (golden changes); uses UBO rows; a constant becomes a run-time load | Numbers you want to tune live, as task 14 will |
| Keep two copies, add a test that parses the GLSL text and compares | Smallest diff today | Still two copies; a regex over shader text is brittle | Only as a stopgap |

The Solution uses the first row: lowest cost, a proven precedent, and no change to compiled output. It does
not make the numbers live-tunable. When task 14 needs that, the UBO row is the next step and this file becomes
the place the defaults come from.

## Pattern in play

**Single source of truth.** One fact, written once, read by everyone. Swish already does this with
`shaders/common/bindings.glsl` (binding numbers), `src/debug/Tunables.def` (live numbers),
`src/renderer/Passes/PassList.def` (frame order), `scene/RoadScene/RoadParams.h` (road dimensions) and
`utils/units/Units.h` (unit conversions). The `static_assert` pin is the companion idea: when you move a
value, make the compiler prove it did not change. See section 5, "DRY hotspots", in
[docs/DESIGN_PATTERNS.md](../../docs/DESIGN_PATTERNS.md).

## Pitfalls

- Getting clever in the shared file. Keep each value a plain literal (an expression needs parentheses, and
  then the C++ and GLSL type rules start to differ). `bindings.glsl` uses `/* */` comments; copy that habit.
- Forgetting an `#undef`. A macro called `PUDDLE_CELL_SCALE` then rewrites any later identifier of that name.
- Declaring victory on a green build. Do the deliberate-change test. A single source that one side does not
  actually read is worse than two honest copies.
- Regenerating `release_spv.sha256` because "it is only a refactor". If bytes moved, find out which.
- Thinking the two sides now agree exactly. They share numbers, not arithmetic. `sin` on the GPU and
  `std::sin` on the CPU differ in the last bits, and `fract(sin(x) * 43758.5453)` amplifies that. The comment
  at `WetGrip.h:83-84` already says the C++ copy "can only ever be an APPROXIMATION". Sharing constants removes
  human drift, not floating-point drift.
- The treadmill rebase shifts world coordinates, and the puddle noise is not periodic in the rebase step (see
  the vehicle-physics audit). Out of scope here; do not "fix" it by changing the cell scale.

> [!question] Interview nugget: Two Sigma
> "The GPU and the CPU compute `fract(sin(x) * 43758.5453)` for the same x. Why can the outputs differ by far more than one ulp?" Sharing the constants by hand shows you the drift is not in the numbers but in `sin`.

## Resources

- **Fundamentals (read before any summary):** [Macro replacement (`#define`)](https://en.cppreference.com/w/cpp/preprocessor/replace), [Floating-point literal](https://en.cppreference.com/w/cpp/language/floating_literal), [static_assert](https://en.cppreference.com/w/cpp/language/static_assert), [GLSL 4.60 specification](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.4.60.pdf)
- [src/renderer/Bindings.h](../../src/renderer/Bindings.h) and [shaders/common/bindings.glsl](../../shaders/common/bindings.glsl): the in-repo precedent
- [tests/golden/README.md](../../tests/golden/README.md): what each golden is bound to and when regenerating is allowed
- The OpenGL Shading Language specification, sections on the preprocessor and on floating-point literals: <https://registry.khronos.org/OpenGL/index_gl.php> (find "GLSL 4.60 specification")
- Rain guide chapter 5 (wet road), for what the puddle mask is for: [docs/rain/guide/swish-rain-guide.pdf](../../docs/rain/guide/swish-rain-guide.pdf), and [docs/rain/guide/README.md](../../docs/rain/guide/README.md)
- Vehicle-physics audit, the puddle rebase finding: [docs/audit/vehicle-physics-and-assets/README.md](../../docs/audit/vehicle-physics-and-assets/README.md) (search for `puddle.glsl`)
- Audit VK-13 (macro leak in `Bindings.h`): [docs/audit/vulkan-and-gpu/README.md](../../docs/audit/vulkan-and-gpu/README.md)
- [docs/tutorials/lighting/L10-wet-pass.md](../../docs/tutorials/lighting/L10-wet-pass.md): where the puddle mask enters lighting
- [docs/KEEPING_IT_CLEAN.md](../../docs/KEEPING_IT_CLEAN.md): rules for `shaders/common/`

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)

# 28. Rain sound

> **Kind:** 🌧 rain (RN11) · **Effort:** 3-5 days (estimate) · **Needs:** an audio library (not in the repo yet);
> better with 13 (roof map), 14 (water depth), 19 (wiper) · **Audit ids:** none
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `src/scene/Entity/Wiper.h` at lines 38-42 and find the three wiper values a sound could follow
> - [ ] **Measure:** a once-per-second log of speed, wetness, rain intensity and wiper phase over a two-minute drive through the tunnel
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** an audio library that builds on both machines, then tyre hiss, roof drumming and the wiper beat
> - [ ] **Done-check:** `tests/test_rain_audio.cpp` passes, and a forced slow frame makes no crackle
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

Swish is named after a sound it cannot make yet: the hiss of tyres on a wet road. This task gives the game its
first three sounds. The tyre hiss, which rises with speed and with the depth of water. Rain drumming on the
roof, which stops in the tunnel. And the beat of the wipers. A game makes sound the way a radio DJ runs a
mixing desk: a few sources play all the time, and the game only moves the faders. The game already knows
everything the faders need. It just has no desk.

## Why it matters

Rain without sound is a picture of rain. Sound also carries facts the picture cannot: how deep the water under
the tyre is, whether you are under a roof, how fast the wipers run. All three values exist in the code today
and nothing listens to them. This is also the first audio in the project, so the choices made here (library,
threading, where the code lives) are the ones every later sound will inherit.

## What exists today

| File | What is there now |
|---|---|
| [CMakeLists.txt](../../CMakeLists.txt) lines 41-54, 62-103 | Dependencies: GLFW, GLM, Vulkan by `find_package`; toml++, tinygltf, VMA, ImGui, ImGuizmo by `FetchContent`. **No audio library.** `grep -rli audio CMakeLists.txt src` prints nothing |
| same file, line 250 | The one vendored header (`include/stb_image.h`) is added as a `SYSTEM` include, which keeps its warnings out of the first-party count |
| [docs/nice-to-have/presentation/README.md](../../docs/nice-to-have/presentation/README.md) lines 100-101, 133 | Library options; "keep the audio thread separate from the render loop"; choice C recommends miniaudio |
| [docs/research/traffic-ai/roadmap/README.md](../../docs/research/traffic-ai/roadmap/README.md) lines 206-215 | Track C: milestone C1 "engine and road" includes rain on the roof. This task is the rain part of C1 |
| [src/scene/Entity/CarEntity.h](../../src/scene/Entity/CarEntity.h) lines 88-92 | `get_speed()` in WU/s and `get_speed_mps()` |
| same file, lines 120-129 | Road wetness pushed by `App` each frame; the comment mentions standing-water depth at the car's position |
| [src/scene/Entity/Wiper.h](../../src/scene/Entity/Wiper.h) lines 26, 38-42, 90 | `WiperMode`, `WiperState { mode, phase, dwell }` with `phase` in [0,1) through one wipe, `wiper_active` |
| [src/core/App/App.cpp](../../src/core/App/App.cpp) lines 175-196 | `update_wiper`: the one place the wiper is stepped each frame |
| same file, lines 39-54, 513 | The rain intensity (`set_rain_level`) and `m_renderer->get_wetness()` |
| [src/renderer/Passes/IRenderPass.h](../../src/renderer/Passes/IRenderPass.h) lines 49-51 | `FrameState`: integrated wetness and current rain intensity |
| [src/core/App/App.h](../../src/core/App/App.h) lines 61-66 | Owned subsystems are `unique_ptr` members; declaration order is teardown order |

Not in the code yet: a "sky open" value at the car (task 13) and a water depth in millimetres at each wheel
(task 14). Until they exist use 1.0 and the road wetness.

## Measure first

1. Confirm the starting point: `grep -rli "audio\|miniaudio\|openal" CMakeLists.txt src` prints nothing.
2. Log once per second for a two-minute drive at rain 1.0 with wipers on Low, through the tunnel: speed in m/s,
   road wetness, rain intensity, wiper phase. These are the ranges your mappings must cover.
3. Frame time from the task 01 table, rain 1.0. Audio must not change it.
4. `make build` on the Mac and on the Arch machine: both configure and build today.

Prediction: "The hiss is silent below N m/s and reaches full level at M m/s on a 1 mm film. Under the tunnel
roof the drumming falls to zero in about T seconds."

## Your task

1. **Choose and add a library.** miniaudio is the recommendation in the presentation notes. Add it so that both
   machines build, first-party warnings stay at 0, and the game still runs when no sound device exists.
2. **Tyre hiss** from speed and water depth.
3. **Roof drumming** from rain rate times sky-open. It stops in the tunnel.
4. **Wiper beat** from the wiper state, in time with the blade.
5. The mapping from game values to gains is a pure function with a unit test. The mixer can be run without a
   device, so a test can render one second and check it.

The picture must not change. No shader is touched.

## Done when

- [ ] `make build` and `make test` pass on both machines with the library added; warnings still 0
- [ ] With no audio device (or the device call failing) the game starts and runs silent, with one log line
- [ ] Rain 1.0: a hiss that is silent at rest, rises with speed, and swells through standing water
- [ ] Rain 1.0: drumming on the roof that fades out in the tunnel and returns after it (needs task 13)
- [ ] Wipers on Low and High: one beat per reversal, in step with the blade (45 and 65 wipes per minute by default)
- [ ] Rain 0 on a dry road: these three sources are silent
- [ ] Drag the window or force a slow frame: no crackle, no stutter in the sound
- [ ] `tests/test_rain_audio.cpp` passes: gains are zero when dry, when stationary (hiss) and under a roof
      (drumming); one rendered second is finite, within -1..1, silent when all gains are 0
- [ ] The game quits cleanly (no callback after the mixer is destroyed)
- [ ] Rain 0 and rain 1.0 screenshots are the same as before; `tests/golden/release_spv.sha256` is unchanged
- [ ] The library, its version and its licence are recorded in the changelog entry

## Think about it first

1. The render loop runs every 16 ms, sometimes 50 ms. A sound card wants about 480 new samples every 10 ms,
   without fail. What follows for where the sound is computed?
2. The game sets "hiss gain = 0.8" once per frame. If the audio code jumps to that value, what do you hear?
3. Two threads touch the gain. Why is a mutex in the audio callback a bad idea, and what is the cheapest safe
   alternative for a single float?
4. A recorded two-second rain loop is played end to end. What do you hear every two seconds, and how do two
   copies of the same loop hide it?
5. Fading from a "light rain" loop to a "heavy rain" loop with gains $1-t$ and $t$ makes the middle sound
   quieter. Why, and which pair of gains keeps the loudness even?

> [!question] Interview nugget: Hudson River Trading
> "Your callback has a hard 10 ms deadline. List everything that can make it block, including the innocent-looking calls." The list you build after hearing your own crackle is the one you remember.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - How a dependency is added today: `CMakeLists.txt` lines 62-103 (`FetchContent`) and line 250 (a vendored
>   header as a `SYSTEM` include). The warning flags: search the same file for `SWISH_WERROR`.
> - Where a new subsystem is owned and torn down: `App.h` lines 61-66; where per-frame values are pushed to a
>   subsystem: `App.cpp` lines 175-196 (the wiper frame is the model to copy).
> - The values: `CarEntity.h` 88-92 and 120-129, `Wiper.h` 38-42 and 90, `App.cpp` 39-54 and 513, `IRenderPass.h` 49-51.
> - Mass flow at the tyre, if task 17 is done: `wheel_spray_mass_flow` in `src/renderer/SpraySystem/WheelSpray.h`.
> - Where a new source folder goes and how it is globbed: `docs/DIRECTORY.md`, `docs/KEEPING_IT_CLEAN.md`,
>   `make new-class`.
> - The library's own manual is the comment block at the top of `miniaudio.h`: read "Building" and the low-level
>   device section first.

> [!hint]- Hint 2: the approach
>
> **Two threads, one small bridge.** The library calls a function of yours on its own thread whenever the sound
> card needs samples. That function must never wait: no locks, no allocation, no file access, no logging. The
> game thread writes a handful of target numbers into atomics once per frame. The audio thread reads them and
> glides toward them over a few milliseconds.
>
> **Three layers.**
>
> 1. A pure function: game values in, target gains out. Unit-tested. No library.
> 2. A mixer: targets in, samples out. It owns the filters and the glide. It has a `render(buffer, frames)`
>    method that the device callback calls, and that a test can call directly.
> 3. A thin shell that opens the device and connects the callback. It is the only file that includes the library.
>
> **Start with noise, not files.** Hiss and drumming are filtered noise, so the first version needs no sound
> assets at all. Tyre hiss is noise with the low end removed, brighter with speed. Roof drumming is noise with
> the high end removed. The wiper beat is a short low thump. Recorded loops can replace each source later; that
> is when crossfading matters.
>
> **Events.** The wiper beat is an event, not a level. Count reversals on the game thread, publish the counter,
> and let the audio thread fire when the number it sees changes.
>
> Order: library builds and plays a test tone; the shell with a silent mixer; hiss; drumming; wiper; tests.

> [!hint]- Hint 3: a snippet for the hard part
>
> The bridge between the threads, and the glide that removes "zipper" noise:
>
> ```cpp
> // Game thread, once per frame. Relaxed is enough: each value is independent and a frame late is fine.
> void RainMixer::set_targets(const RainAudioTargets& t, uint32_t wiperBeats) noexcept {
>     m_hissGain.store(t.hissGain, std::memory_order_relaxed);
>     m_hissCutoff.store(t.hissCutoffHz, std::memory_order_relaxed);
>     m_roofGain.store(t.roofGain, std::memory_order_relaxed);
>     m_wiperBeats.store(wiperBeats, std::memory_order_relaxed);
> }
>
> // Audio thread, start of render(): read each target once per block.
> const float hissT = m_hissGain.load(std::memory_order_relaxed);
> // ... then per sample, a one-pole glide of about 10 ms:
> m_hiss += (hissT - m_hiss) * kGlide;   // kGlide = 1 - exp(-1 / (0.010 * sampleRate))
> ```

> [!question] Interview nugget: Jump Trading, Tower Research
> "Why is `memory_order_relaxed` enough here, and when would you need release and acquire? Is `std::atomic<float>` always lock-free?" Pick the ordering yourself and you can defend it; copy it and you cannot.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> **This is a design plus a sketch.** Nothing here was compiled, and no audio library was available to check the
> calls against. The miniaudio names are from memory of its documented low-level API; verify each one against the
> header you add. The gains and frequencies are starting points to tune by ear.
>
> **Design decisions.**
>
> - **Library:** miniaudio, pinned to one release tag through `FetchContent` like tinygltf, included as `SYSTEM`.
>   One `.cpp` defines `MINIAUDIO_IMPLEMENTATION`. Its manual says which system libraries Linux needs
>   (thread, maths and dynamic-loading libraries) and what macOS needs; read "Building" before guessing.
> - **Where:** a new `src/audio/` layer. It depends on `utils/` and the library only. It does not include scene or
>   renderer headers; `App` fills a plain `AudioFrame` struct and hands it over, the way it hands a `WiperFrame`
>   to the renderer. Check that the CMake source globs pick the folder up.
> - **Ownership:** `std::unique_ptr<AudioSystem>` in `App`, declared after the things it reads from, so it is
>   destroyed first. Its destructor closes the device, which stops the callback, before the mixer goes away.
> - **Synthesis first:** no assets, nothing to licence, and the mixer is deterministic so it can be tested.
>
> **SKETCH 1: mapping, pure** (`src/audio/RainAudio.h`):
>
> ```cpp
> #pragma once
> #include <algorithm>
> #include <cmath>
> #include <cstdint>
>
> namespace swish {
>
> struct AudioFrame {          // filled by App once per frame; SI units, no engine types
>     float speedMps = 0, wetness = 0, waterDepthMm = 0, rainIntensity = 0, skyOpen = 1;
> };
> struct RainAudioTargets { float hissGain = 0, hissCutoffHz = 800, roofGain = 0; };
> struct RainAudioParams {
>     float filmMm = 0.1f, tyreWidthM = 0.30f;   // as in the spray rate (task 17)
>     float refFlowKgS = 9.0f;                   // flow that gives full hiss: 1 mm of water at 30 m/s
>     float hissBaseHz = 800.0f, hissHzPerMps = 60.0f;
> };
>
> inline RainAudioTargets rain_audio_targets(const AudioFrame& f, const RainAudioParams& p = {}) {
>     // Water met by one tyre, kg/s: rho * b * h * v (rain guide chapter 8). Loudness follows its square root.
>     const float h    = (f.wetness * p.filmMm + std::max(f.waterDepthMm, 0.0f)) * 1.0e-3f;   // mm -> m
>     const float flow = 1000.0f * p.tyreWidthM * h * std::max(f.speedMps, 0.0f);
>     RainAudioTargets t;
>     t.hissGain     = f.wetness > 0.0f ? std::clamp(std::sqrt(flow / p.refFlowKgS), 0.0f, 1.0f) : 0.0f;
>     t.hissCutoffHz = p.hissBaseHz + p.hissHzPerMps * f.speedMps;
>     t.roofGain     = std::clamp(f.rainIntensity, 0.0f, 1.0f) * std::clamp(f.skyOpen, 0.0f, 1.0f);
>     return t;
> }
>
> }  // namespace swish
> ```
>
> `1000.0f` here is the density of water in kg/m³ and `1.0e-3f` is millimetres to metres; neither is the world-unit
> factor. Speed comes from `get_speed_mps()`, so no unit conversion is typed.
>
> **SKETCH 2: the mixer** (`src/audio/RainMixer.h/.cpp`; `set_targets` is in Hint 3):
>
> ```cpp
> void RainMixer::render(float* out, uint32_t frames) noexcept {   // interleaved stereo, audio thread or a test
>     const float    hissT = m_hissGain.load(std::memory_order_relaxed);
>     const float    roofT = m_roofGain.load(std::memory_order_relaxed);
>     const float    fc    = m_hissCutoff.load(std::memory_order_relaxed);
>     const uint32_t beats = m_wiperBeats.load(std::memory_order_relaxed);
>     if (beats != m_seenBeats) { m_seenBeats = beats; m_thump = 1.0f; m_thumpPhase = 0.0f; }   // a new beat
>     const float a = 1.0f - std::exp(-2.0f * util::units::kPi * fc / kSampleRate);   // one-pole coefficient
>
>     for (uint32_t i = 0; i < frames; ++i) {
>         m_hiss += (hissT - m_hiss) * kGlide;
>         m_roof += (roofT - m_roof) * kGlide;
>         const float n1 = noise(), n2 = noise();                 // white noise in -1..1 (a small LCG; no rand())
>         m_lpA += (n1 - m_lpA) * a;                              // low-pass ...
>         const float hiss = (n1 - m_lpA) * m_hiss * 0.5f;        // ... subtracted = high-pass: bright hiss
>         m_lpB += (n2 - m_lpB) * 0.03f;                          // heavy low-pass: dull drumming through the roof
>         const float roof = m_lpB * m_roof * 3.0f;
>         m_thump *= kThumpDecay;                                 // about 60 ms
>         m_thumpPhase += 90.0f / kSampleRate;                    // a 90 Hz thud
>         const float wiper = std::sin(2.0f * util::units::kPi * m_thumpPhase) * m_thump * 0.3f;
>         const float s = std::clamp(hiss + roof + wiper, -1.0f, 1.0f);
>         out[2 * i] = out[2 * i + 1] = s;
>     }
> }
> ```
>
> The members read by both threads are `std::atomic<float>` and `std::atomic<uint32_t>`. Everything else
> (`m_hiss`, the filter states, the noise seed) belongs to the audio thread alone. Nothing in the loop can block.
>
> **SKETCH 3: the shell** (`src/audio/AudioSystem.cpp`, the only file that includes the library):
>
> ```cpp
> #define MINIAUDIO_IMPLEMENTATION
> #include <miniaudio.h>
>
> namespace swish {
>
> static void data_cb(ma_device* dev, void* out, const void* /*in*/, ma_uint32 frames) {
>     static_cast<RainMixer*>(dev->pUserData)->render(static_cast<float*>(out), frames);
> }
>
> bool AudioSystem::init() {
>     ma_device_config cfg  = ma_device_config_init(ma_device_type_playback);
>     cfg.playback.format   = ma_format_f32;
>     cfg.playback.channels = 2;
>     cfg.sampleRate        = static_cast<ma_uint32>(kSampleRate);
>     cfg.dataCallback      = data_cb;
>     cfg.pUserData         = &m_impl->mixer;
>     if (ma_device_init(nullptr, &cfg, &m_impl->device) != MA_SUCCESS) return false;   // no device: run silent
>     m_impl->open = ma_device_start(&m_impl->device) == MA_SUCCESS;
>     return m_impl->open;
> }
>
> AudioSystem::~AudioSystem() { if (m_impl->open) ma_device_uninit(&m_impl->device); }   // stops the callback first
>
> }  // namespace swish
> ```
>
> `m_impl` is a `std::unique_ptr<Impl>` so the large library header stays out of `AudioSystem.h`.
>
> **In `App`, once per frame:** fill an `AudioFrame` from the car and the renderer; count wiper reversals by
> watching `WiperState::phase` cross 0.5 (the top of the wipe) and wrap to 0 (park); then
> `m_audio->mixer().set_targets(rain_audio_targets(frame), m_wiperBeats)`. `skyOpen` is task 13's value at the
> car, or 1. `waterDepthMm` is task 14's depth at the wheels, or 0.
>
> **Crossfading loops (when recordings replace the noise).** Keep two loops per source, for example light and
> heavy rain on the roof, and blend with equal-power gains $g_A = \cos(\tfrac{\pi}{2}t)$, $g_B = \sin(\tfrac{\pi}{2}t)$
> so $g_A^2 + g_B^2 = 1$ and the loudness stays even. Hide the loop seam by playing two copies of the same loop
> half a length apart and fading each out before its own seam. Change pitch a little with speed for the tyre loop.
>
> **Tests** (`tests/test_rain_audio.cpp`): the targets are zero when `wetness = 0`, when `speedMps = 0` (hiss) and
> when `skyOpen = 0` (drumming); hiss gain rises with speed and with depth. Then construct a `RainMixer`, call
> `set_targets`, call `render` on a buffer of 48000 frames, and check every sample is finite and within -1..1,
> that the RMS is above zero with gains set, and exactly zero with all gains at zero and no beat.

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| miniaudio, low-level callback (Solution) | One header, permissive licence, same code on macOS and Linux; you write and understand the mixer | You write the mixer | Now: three sources, learning is the point |
| miniaudio's high-level engine | Loads files, loops, volume and pitch per sound in a few calls | Less to learn; synthesis still needs a custom source | When recorded loops arrive |
| OpenAL Soft | 3D positions and Doppler built in | A shared library to install on both machines; older API | When traffic needs positioned sources (roadmap C2) |
| FMOD or Wwise | Authoring tools, mixing by ear without recompiling | Commercial licence; a large SDK; the tool is another thing to learn | A team with a sound designer |
| Synthesised noise (Solution) | No assets, deterministic, testable | Sounds like filtered noise until tuned | First version |
| Sound from the render loop | No threads | Crackles on every slow frame | Never |

The Solution is the smallest thing that makes the three sounds and teaches the threading rule. It unblocks
roadmap milestone C1 (engine and road noise use the same shell) and thunder for task 24. It blocks nothing: a
move to the high-level engine or to OpenAL replaces the shell and keeps the mapping function.

## Pattern in play

**Functional core, imperative shell**, across a thread boundary. The mapping is pure. The mixer is a small
state machine advanced by `render`. The shell owns the device. It is the same split as `wiper_step` and
`App::update_wiper`, and as the tutorial chapter on pure step functions. The second idea is a **single-writer
hand-off**: one thread writes a value, another reads it, nobody waits. The third is **RAII**: closing the device
in a destructor, ordered by member declaration, as `App` already does for the window and renderer.

## Pitfalls

- A lock, an allocation or a log call in the callback. It works on your machine and crackles on a busy one.
- Destroying the mixer while the device is still running. The callback then writes through a dead pointer.
- Jumping straight to a new gain. Every frame boundary becomes a click.
- Including the library header in a widely included header. Build times jump; keep it in one `.cpp`.
- Testing only with sound on. The Arch capture machine may have no device at all.

> [!question] Interview nugget: Optiver
> "Gain and cutoff are stored separately. Can the audio thread see a new gain with an old cutoff? Does it matter, and how would you publish both at once?" You only spot this torn read if you wrote both sides of the bridge.

## Resources

- **Fundamentals (read before any summary):** [std::memory_order](https://en.cppreference.com/w/cpp/atomic/memory_order), [Acquire and release semantics (Preshing)](https://preshing.com/20120913/acquire-and-release-semantics/), [An introduction to lock-free programming (Preshing)](https://preshing.com/20120612/an-introduction-to-lock-free-programming/), [ThreadSanitizer](https://clang.llvm.org/docs/ThreadSanitizer.html)

- miniaudio by David Reid: the manual is the comment block at the top of `miniaudio.h` ("Building", the
  low-level device API, the null back end). No link here; use the copy you add.
- [docs/nice-to-have/presentation/README.md](../../docs/nice-to-have/presentation/README.md), section on audio
  and choice C; its source list names A. Farnell, *Designing Sound*, MIT Press, 2010 (procedural rain and wind).
- [docs/research/traffic-ai/roadmap/README.md](../../docs/research/traffic-ai/roadmap/README.md), section 5 "Track C: sound".
- Rain guide, chapter 8 (mass flow at the tyre) and chapter 9 (step R11):
  [swish-rain-guide.pdf](../../docs/rain/guide/swish-rain-guide.pdf); [guide README](../../docs/rain/guide/README.md), gap 10.
- [docs/tutorials/typed-cpp/11-raii-ownership.md](../../docs/tutorials/typed-cpp/11-raii-ownership.md) and
  [12-pure-step-functions.md](../../docs/tutorials/typed-cpp/12-pure-step-functions.md).
- cppreference, `std::atomic` and `std::memory_order`: <https://en.cppreference.com/w/cpp/atomic/atomic>.

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)

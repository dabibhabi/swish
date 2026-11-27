---
status: idea (not a commitment, nothing here is built)
written: 2026-11-26
owner: docs-scribe
---

# Presentation: photo mode, replays, HUD, sound, motion, trailer mode

> **Idea, not a plan.** Nothing on this page is built or scheduled. What exists today: a debug-only HUD strip and
> minimap ([HudOverlayPass.cpp](../../../src/renderer/Passes/HudOverlayPass.cpp), gated on `SWISH_DEBUG_UI`), a debug
> input record / replay ([TelemetryRecorder.h](../../../src/debug/TelemetryRecorder.h), [ReplayDriver.h](../../../src/utils/telemetry/ReplayDriver.h)),
> debug-only DoF, and no audio at all. AI-assisted draft; check the facts before you build on them.
> Back to the [nice-to-have index](../README.md).

## 1. In plain words

Pause any moment and turn it into a poster: fly the camera around the wet Porsche, set the focus, scrub the time
of day, take a big clean screenshot. After a run, watch the replay from trackside cameras that cut like a TV
broadcast. In the release build, a clean speedometer and minimap that move with a bit of life (the needle
overshoots, the gear digit flicks). Hear the flat-six climb through the revs, the rain on the roof, the tires
squeal and a siren pass with the Doppler drop. And a one-key **showcase mode** that plays dawn to night, dry to
storm, with cinematic cameras: the trailer for Swish, made by Swish.

## 2. How it works (rigor)

### 2.1 Photo mode

| Piece | Exists | Add |
|---|---|---|
| Pause the sim | the debug sim pause | a release toggle |
| Free camera | [CameraController](../../../src/core/CameraController/CameraController.h) | a fly mode limited to a radius around the car |
| Focus, aperture | DoF pass (debug-only) | promote it for photo mode only |
| Time of day, rain | [TimeOfDay.h](../../../src/scene/TimeOfDay/TimeOfDay.h), rain amount | sliders in a small photo panel |
| Capture | | copy the final image to a host buffer and write a PNG |

**High-resolution capture by tiling.** Render an $n \times n$ grid of tiles, each with the projection shifted by
a sub-frustum offset (scale the projection by $n$ and translate by the tile index), then stitch. Screen-space
effects (SSR, SSAO, bloom) see only one tile, so either pad tiles with an overlap and crop, or use SSAA at a
larger internal size instead. The swapchain needs `VK_IMAGE_USAGE_TRANSFER_SRC_BIT` for a direct copy; copying
from the internal HDR or LDR target before present avoids that dependency.

### 2.2 Replays and cinematic cameras

Today's replay feeds recorded **inputs** back in and does not restore the start pose. Input replay is only exact
if the simulation is bit-deterministic (fixed `dt`, same float order), which breaks easily. Recommended: record
**state snapshots** per frame: the car pose, wheel states, light and wiper states, plus each NPC's pose (from the
traffic layer). At about 200 bytes per car per frame, 10 minutes at 60 Hz for one car is
$600 \times 60 \times 200 \approx 7.2$ MB, much less with delta encoding. The renderer then needs nothing new: it
draws snapshot poses.

**The director** picks shots by a score per candidate camera each second:

$$\text{score} = w_1\,\text{visibility} + w_2\,\text{screen size in band} + w_3\,\text{action (slip, speed, heat)}
- w_4\,\text{same shot penalty}$$

with a minimum shot length (2-4 s) and the 180-degree rule (do not cross the action line on a cut). Candidates:
trackside cameras placed every 150-250 m along the road (on gantries and overpasses, which exist), a chase
spring, bumper and wheel cameras, a helicopter orbit. Follow cameras use the critically damped smoothing already
in [Smoothing.h](../../../src/utils/math/Smoothing.h); camera rails use Catmull-Rom splines.

```mermaid
stateDiagram-v2
    [*] --> Trackside
    Trackside --> Chase: car leaves view or shot over 4 s
    Chase --> Wheel: high slip or drift
    Chase --> Helicopter: pursuit heat 3 or more
    Wheel --> Trackside: slip ends, shot over 2 s
    Helicopter --> Trackside: shot over 5 s
    Trackside --> Trackside: next camera ahead scores higher
```

### 2.3 HUD and minimap in release

The debug HUD has the right content (speed, road, next exit, minimap from the network map lines). A release
version needs its own small renderer: a signed-distance-field font atlas for crisp text at any size, a quad batch
for bars and icons, and line strips for the map, all in one pass after tonemapping. The data feed
([AppHud.cpp](../../../src/core/App/AppHud.cpp)) can stay; the drawing changes. Additions: heat level and cooldown
for pursuits, a gear and rev bar, a mission marker.

### 2.4 Audio

**Engine.** A four-stroke engine fires each cylinder once every two revolutions, so the base firing frequency of
the flat-six is

$$f_\text{fire} = \frac{\text{rpm}}{60}\cdot\frac{n_\text{cyl}}{2} = \frac{\text{rpm}}{20}\ \text{Hz}\quad (n_\text{cyl}=6)$$

about 350 Hz at 7000 rpm. Two common methods: **loop crossfade** (recorded loops at fixed rpm and load, pitched
and crossfaded) or **granular** playback of a recorded sweep, indexed by rpm. Synthesising harmonics of
$f_\text{fire}$ is possible but hard to make sound real. Inputs: rpm and throttle from
[Powertrain.h](../../../src/scene/Entity/Powertrain.h) / [Drivetrain.h](../../../src/scene/Entity/Drivetrain.h).

**World.** Tire squeal from slip, rain on the roof scaled by rain amount and speed, wind noise rising with speed,
wipers, reverb in the tunnel and under overpasses (sky visibility gives the "how enclosed" value), NPC engines and
sirens with Doppler:

$$f' = f\,\frac{c + v_r}{c - v_s},\qquad c \approx 343\ \text{m/s}$$

($v_r$, $v_s$ the listener and source speeds along the line between them, positive when approaching).

**Library options on macOS:** miniaudio (single header, permissive licence), OpenAL Soft, Apple's AVAudioEngine /
Core Audio, or FMOD / Wwise (commercial licences, strong tools). Keep the audio thread separate from the render loop.

### 2.5 Motion design for HUD and menus

Animate HUD values with a damped spring, not linear tweens:

$$\ddot x = -k\,(x - x_\text{target}) - c\,\dot x,\qquad \zeta = \frac{c}{2\sqrt{k}}$$

$\zeta \approx 0.5$ for the speed needle (a small overshoot reads as "mechanical"), $\zeta = 1$ for bars and
text. Micro-interactions: the gear digit slides on a shift, the heat stars pulse once when they rise, the exit tab
slides in. Add a "reduce motion" setting that sets every spring to critical damping and removes the pulses.

### 2.6 Showcase / trailer mode

A scripted timeline (TOML: time, camera shot, time of day, rain, traffic density) played by the director. Two
outputs: **live** (a demo loop) and **offline**: fixed `dt`, every effect at maximum, SSAA high, write a PNG per
frame for later encoding with ffmpeg. Offline mode can be slower than real time, so it looks better than
real-time play.

### 2.7 Sources

- F. Thomas, O. Johnston, *The Illusion of Life: Disney Animation* (1981): timing, overshoot, follow-through.
- A. Farnell, *Designing Sound*, MIT Press (2010): procedural engine and environment sound.
- T. Lowe, "Critically Damped Ease-In/Ease-Out Smoothing", *Game Programming Gems 4* (2004): the follow spring.
- C. Green, "Improved Alpha-Tested Magnification for Vector Textures and Special Effects", SIGGRAPH (2007): SDF text.

## 3. Choices for you

| Choice | Option 1 | Option 2 | Recommendation |
|---|---|---|---|
| **A. Replay data** | input replay (exists, needs determinism) | state snapshots | **Snapshots.** Robust, and they record NPCs for free. |
| **B. Release HUD** | ImGui in release | custom SDF text + quads | **Custom.** Release does not compile ImGui today, and the look should be designed. |
| **C. Audio library** | miniaudio | FMOD / Wwise | **miniaudio** to start (one header, no licence questions). |
| **D. Trailer mode** | live only | live + offline frame dump | **Both.** Offline is a small step once the director exists. |

**Smallest first step (1-2 days):** photo mode: a key that pauses the sim, frees the camera around the car,
hides the HUD, and writes a PNG of the final image. Most of it exists.

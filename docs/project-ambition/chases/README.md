# Ambition 3: chases that look like Need for Speed Hot Pursuit

> Largely AI-generated (Claude), 2026-11-27. Back to the [project ambition index](../README.md).
> **Labels.** *Fact*: a primary or checked source. *Reported*: press or an interview. **Guess**: my reasoning
> about how it probably works. Criterion has published no talk on Hot Pursuit's cameras or cop AI. Nothing here
> is built.

**Picture version:** [chases-dark.pdf](chases-dark.pdf) (dark mode, diagrams and code).

This page builds on, and does not repeat:
[the cinematic guide: shot list, director, lens, sound, pacing](../../research/traffic-ai/cinematic/README.md) ·
[replay and drone camera](../../research/traffic-ai/replay/README.md) ·
[presentation ideas: photo mode, showcase](../../nice-to-have/presentation/README.md) ·
[Need for Speed in the games survey](../../research/traffic-ai/games/README.md) ·
[papers](../papers/README.md#3-cinematic-chases-the-hot-pursuit-look).

## In plain words

The Hot Pursuit trailer, with the Reventon threading through police cars, looks magnificent for reasons that
have little to do with detail. Four things do the work. **The camera sits low and wide**, so the road rushes.
**The frame rate is 30 with motion blur**, which reads as film. **The cars are lit by the world around them**,
so they sit in the scene. And **the game cuts away for a second or two of slow motion** when something big
happens, then hands the car back.

Swish already has most of the parts: the cameras, a velocity buffer, image-based lighting, wet roads, a sky
that changes. What it lacks is the low wide camera, motion blur switched on, and the cutaway.

## What the sources say

| Finding | Label | Source |
|---|---|---|
| Hot Pursuit (2010) renders 720p with 2x MSAA plus a custom extra anti-aliasing step, **locked at 30 fps**. The only slowdown is in **takedown and crash scenes** and in cinematics before and after a race, which the player does not control | Fact (a frame-by-frame tech analysis) | [Image Quality Matters, 2010](https://imagequalitymatters.blogspot.com/2010/11/tech-analysis-need-for-speed-hot.html) |
| Motion blur "often helps in making the game feel a tad smoother than it is", like a film shutter | Fact (same analysis) | same |
| **Cars are lit by image-based lighting.** The environment and its lighting are rendered first; the cars are drawn in a separate pass and shaded by it. Moving cloud cover changes the lighting on the cars from moment to moment. At night, many light sources plus cloud gave "an incredibly realistic look" | Fact (same analysis) | same |
| Criterion chose 30 fps here, where Burnout Paradise ran at 60, to spend the frame on visuals | Reported (retrospectives; a Digital Foundry interview with Criterion's Alex Fry and Richard Parr exists but I could not open it) | [Game Informer](https://gameinformer.com/games/need_for_speed_hot_pursuit/b/pc/archive/2010/11/09/criterion-races-into-pole-position-with-hot-pursuit) |
| Cop tools: EMP, a called-in **roadblock that has gaps in it**, a helicopter that drops a spike strip. Racers get a jammer and a decoy. The player calls these in whenever they like | Reported (hands-on and a developer interview) | [Kotaku](https://kotaku.com/need-for-speed-hot-pursuit-eyes-on-impressions-hot-fu-5564677), [PlayStation Blog](https://blog.playstation.com/2010/09/29/need-for-speed-hot-pursuit-social-modes-and-ea-answers-your-questions/) |
| No bullet-time "pursuit breakers" as in older games, because in multiplayer one player would be in slow motion while the other was not | Reported (hands-on) | Kotaku, above |
| The reveal trailer showed a high-speed chase with three racers | Fact | [Wikipedia](https://en.wikipedia.org/wiki/Need_for_Speed:_Hot_Pursuit_(2010_video_game)) |
| A third-person camera needs debug views, collision tests and blending between cameras to be robust | Fact (read today) | [Game AI Pro ch. 47](../papers/cinematic/gameaipro-ch47-third-person-camera-tips.pdf) |

## How it probably works: maths and code guesses

Everything here is a **guess** unless a row above backs it. The numbers were computed today for a 1280 x 720
frame and a car at 80 m/s (179 mph). Code is illustrative C++.

### 1. Why low and wide feels fast

What the eye reads as speed is how fast things slide across the screen. For a camera moving forward at $v$,
with focal length $f$ in pixels ($f = \tfrac{W/2}{\tan(\text{FOV}/2)}$), a roadside point at sideways offset $x$
and depth $z$ moves across the screen at

$$ \dot u = \frac{f\,x\,v}{z^{2}} \quad \text{pixels per second} $$

and a point on the road under a camera at height $h$ moves down the screen at $\dot w = f h v / z^{2}$. Put the
point at the screen edge and two simple rules fall out:

$$ \dot u_\text{edge} = \frac{(W/2)^2\, v}{f\, x}, \qquad \dot w_\text{bottom} = \frac{(H/2)^2\, v}{f\, h} $$

- **Wider lens, smaller $f$, more rush.** Going from 70° to 85° takes $f$ from 914 to 698 pixels: the edge of
  the frame moves **31 % faster** at the same speed.
- **Lower camera, smaller $h$, more rush.** Dropping the camera from 1.6 m to 0.6 m makes the road at the bottom
  of the frame move **2.67 times faster** (7,090 to 18,906 pixels per second).

That is the whole trick of the low chase camera. It costs nothing to render.

### 2. Why 30 fps with blur reads as film

Blur length is the shutter fraction times the screen speed times the frame time,
$\ell = s\,\dot u\,\Delta t$. With a film-style half-open shutter ($s = 0.5$), a post 4 m to the side:

| Post is | Screen speed | Blur at 30 fps | Blur at 60 fps |
|---|---|---|---|
| 10 m ahead | 2,925 px/s | 48.7 px | 24.4 px |
| 20 m ahead | 731 px/s | 12.2 px | 6.1 px |
| 30 m ahead | 325 px/s | 5.4 px | 2.7 px |

At 30 fps the near roadside smears by about 50 pixels while the car and the far road stay sharp. That contrast
(sharp subject, streaked surroundings) is the "speed" look, and it is why Criterion's 30 fps did not feel slow.
At 60 fps the same shutter gives half the streak, so a 60 fps game that wants this look opens the shutter wider.

### 3. The cutaway: one second of someone else driving

*Fact:* takedown and crash scenes are not player-controlled. **Guess** at the mechanism: on a big event the
game slows time, cuts to a camera on the wreck, lets an autopilot hold the player's car, then cuts back.

The danger is the hand-back. In slow motion the car still moves:

$$ d = v \cdot \sigma \cdot T $$

where $\sigma$ is the time scale and $T$ the real seconds the shot lasts. At 80 m/s, a 2.0 s shot at 0.3x speed
moves the car **48 m**; a 1.5 s shot at 0.25x moves it 30 m. So the rule is: allow the cutaway only if the road
ahead is clear for that distance plus a margin, and never when another car is closing.

```cpp
// guess: a takedown cutaway. Runs only if handing the car back will be safe.
bool can_cut_away(const Player& p, float real_seconds, float time_scale) {
    float travel = p.speed * time_scale * real_seconds;          // 48 m at 80 m/s, 0.3x, 2 s
    return road_clear_ahead(p, travel + 1.0f * p.speed)          // plus one second of normal driving
        && !any_car_closing(p) && seconds_since_last_cut() > 45.0f;
}
void begin_cut_away(Event e) {
    time.scale_to(0.3f, 0.15f);            // ease in over 0.15 s, never a hard step
    autopilot.hold_lane(player);           // the player keeps their line and speed
    camera.cut_to(best_view_of(e.where));  // trackside or orbit, on the action side
}                                          // after T seconds: ease time back, cut back, release
```

Multiplayer is why Hot Pursuit dropped player-triggered slow motion: time cannot run at two speeds for two
players. Swish has one player, so it can use it freely.

### 4. Cars that belong in the scene

*Fact:* Hot Pursuit lights its cars from the rendered environment. Swish does the same in principle (irradiance
and prefiltered cubes, set 3 in `lighting.frag`). The difference that shows in the trailer is that the lighting
**moves**: cloud shadow sweeps across the paint. **Guess** at the cheapest version: do not re-render the cube;
scale the diffuse and specular image-based terms by a slowly moving cloud-shadow value sampled at the car.

$$ L_\text{car} = \big(k_d\,E(\mathbf n) + k_s\,R(\mathbf r,\alpha)\big)\cdot\big(1 - c\,S(\mathbf p, t)\big) $$

$S$ is the cloud shadow at the car's position, $c$ how deep the shadow is. One texture lookup per car.

### 5. Police lights without lights

A light bar is the cheapest drama in the game. Swish cannot spend spot-light slots on it (the player's car uses
7 of 40). **Guess** that works on any engine: make the bar an emissive strip that alternates red and blue, and
let bloom and the wet road's reflections do the rest. The road already mirrors bright emissive pixels through
screen-space reflections, so a wet night road doubles every flash for free.

### 6. Framing three cars

To hold cars spread over a width $w$ in frame, the camera distance is $D = \dfrac{w}{2\tan(\text{FOV}/2)}$. Three
cars across 14 m need 10.0 m at 70°, or 19.2 m at a 40° long lens. The long lens flattens the cars together and
is the trackside "pass-by" shot; the wide one is the chase.

## How Swish makes this real

The cinematic guide already lists the shots and the director. This page adds exact numbers and one new system.

| Piece | Swish today | What to add | Effort |
|---|---|---|---|
| Low wide chase camera | Chase camera exists, rigid | A "pursuit" preset: height 0.6 m, FOV 70° rising to 85° with speed, spring follow | 0.5-1 day |
| Film motion blur | In the TAA pass, debug build only | Promote it and set shutter 0.5; a 30 fps "cinema" option for replays and photo mode | 0.5 day |
| Letterbox, grain, vignette | none | A few lines in `composite.frag` (already listed in the cinematic guide) | 0.5 day |
| Cloud shadow on cars | image-based lighting is static between rebakes; no cloud-shadow value exists yet | A scrolling cloud-shadow value, used to scale the image-based terms at the car | 1-2 days |
| Light bars | no police cars yet | Emissive red and blue strips; needs police P1 | with P1 |
| Takedown cutaway | none | Time scale with easing, lane-hold autopilot, the safety check above, a trackside or orbit camera | 2-3 days, needs traffic T1 |
| Roadblock with gaps, spike strips | none | Tactics in police P3 | with P3 |

**Smallest first slice (1 day, needs nothing else):** a debug toggle for the "pursuit look": camera at 0.6 m
and 85°, motion blur on at shutter 0.5, letterbox bars. Take the same screenshot with it off and on at midnight
in the rain on the Arch machine (`scripts/arch/shot.sh`). Pass test: the "on" frame shows streaked road edges
and a sharp car; rain 0 and release output are unchanged when the toggle is off.

**What to copy, what to avoid.**

- Copy: low and wide; 30 fps film blur as an option; cars lit by a world that changes; short non-interactive
  cutaways; roadblocks that leave a gap.
- Avoid: cutaways when the road ahead is not clear; slow motion more than once every 45 s; camera shake with no
  cause. Offer a "reduce motion" setting that turns blur, shake and cutaways off.

**Engine limits.** No hardware ray tracing on macOS, so reflections of light bars come from screen-space
reflections and can vanish at the screen edge. Motion blur and the cutaway must stay behind the debug gate until
they are verified to leave the release build's default output unchanged.

## Open questions

- I could not open Digital Foundry's interview with Criterion's engineers; the 30 fps reasoning is second-hand.
- No source describes how Hot Pursuit picks its takedown camera or how its cops drive.
- Whether the Reventon trailer is in-engine or pre-rendered is not established in any source I found.
- Group 3 of [the Reddit list](../reddit-todo.md) would add what players remember of the cameras.

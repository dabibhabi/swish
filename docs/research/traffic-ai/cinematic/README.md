---
written: 2026-11-26
status: design guide (AI-assisted reasoning, nothing here is built or tested)
---

# Cinematic Swish: how to make a drive look and sound like a film

> **Largely AI-generated (Claude), owner review pending.** This page is a design guide. The "what exists" tables
> were checked against the code on 2026-11-26 (file and line given). Everything else is **Reasoning**: film
> craft applied to Swish, untested. It builds on the idea page
> [presentation](../../../nice-to-have/presentation/README.md) (photo mode, replay, audio, trailer mode) and does
> not repeat its maths.

## 1. In plain words

A film feels like a film for four reasons. Swish can do all four, and traffic is what ties them together.

1. **Things happen at the right moment.** A truck pulls out just as you arrive. Brake lights ripple toward you.
   Cars part for you like water. This is *choreography*, and it comes from the traffic rules, not from scripts.
2. **The camera knows where to stand.** Low and close when you are fast. High and wide when the police arrive.
   It cuts when something happens, not at random.
3. **The picture looks like it came through a lens.** Blur on the road rushing past, soft focus behind the car,
   glowing headlights on a wet road, a colour mood for each time of day.
4. **You can hear it.** An engine that climbs, a horn that drops in pitch as it passes, a siren two blocks
   away, and silence just before the hit.

Swish already has most of part 3. It has the cameras for part 2 but nobody to direct them. Part 1 needs the
traffic. Part 4 does not exist at all yet.

**The shortest path to a cinematic clip:** record a drive, then replay it with a director choosing the cameras
and the look turned up, and write the frames to disk. A replay can render slower than real time, so it can look
better than the game does while you play.

## 2. What exists today

Checked 2026-11-26. "Both" means release and debug builds.

| Piece | State | Where | Build |
|---|---|---|---|
| Camera modes | 8: Cockpit, Chase, Hood, Bumper, Roof, Side, Helicopter, FreeFly; `C` cycles | [CameraMode.h:11](../../../../src/scene/CameraMode.h), [CameraController.cpp](../../../../src/core/CameraController/CameraController.cpp) | both |
| Camera life | only Cockpit has smoothing, speed FOV (+10°), an acceleration kick (+4°) and shake; exterior modes are rigid | CameraController.cpp:27-41, 146, 161-192 | both |
| Helicopter orbit | yes, `Q`/`E` zoom | CameraController.cpp:43, 104 | both |
| Motion blur | inside TAA, **off by default** | [TaaPass.cpp:55](../../../../src/renderer/Passes/TaaPass.cpp), DebugParams.h:267-269 | both |
| Depth of field | exists, off by default | [PassList.def:20](../../../../src/renderer/Passes/PassList.def) (`PASS_DEBUG`) | debug only |
| Bloom, wide pyramid | yes | PassList.def:28-31 | both |
| God rays, SSR, auto-exposure | yes, on | PassList.def:18-19, HdrFinalizePass.cpp | both |
| Tonemap and grade | AgX; contrast 1.12, saturation 1.2 | shaders/composite.frag:36, 156-159 | both |
| Vignette, film grain, lens flare, letterbox | **none** | | |
| Time of day | 6 presets, `T` key | [TimeOfDay.h:18](../../../../src/scene/TimeOfDay/TimeOfDay.h) | both |
| Weather, rain | 4 sky presets (`G`), rain amount (`R`), wet road, spray, windshield drops | WeatherPreset.h:12, WeatherController.h | both |
| Frame capture | `F12` writes one PPM (PFM for HDR); no PNG, no burst | [FrameCapture.h](../../../../src/renderer/FrameCapture/FrameCapture.h) | debug only |
| Replay | records inputs and car state, replays **inputs**; start pose not restored | [TelemetryRecorder.h](../../../../src/debug/TelemetryRecorder.h) | debug only |
| Car lights | headlights, tail, brake for the player car; the builder is a pure function, usable per car | [CarLights.h:39, 79](../../../../src/scene/Entity/CarLights.h) | both |
| Turn signals, hazards | **none** | | |
| Audio | **none** (no audio library is fetched) | CMakeLists.txt:41-98 | |
| Photo mode | **none** | | |
| NPC traffic | **none** (plan: T1-T5) | | |

**Platform fact:** macOS/MoltenVK has no hardware ray tracing. Reflections are IBL plus screen-space reflection.
Every look below is built from the passes above.

---

## 3. Part one: traffic as choreography

Film traffic is never random. It is arranged so that each shot has a subject, a threat and an escape. Swish
cannot arrange cars by hand on a 30-mile road, so the arranging has to come from rules. Each row below is one
film moment, the rule that produces it, and the plan step it needs.

| Film moment | What the audience sees | The rule that makes it | Needs |
|---|---|---|---|
| **The parting** | cars ahead move right, one after another, as you come up fast | calm drivers raise their keep-right bias when the player forecast says you arrive within 6 s ([brainstorm](../brainstorm/README.md) idea 3). Stagger their signal timers by 0.3-0.8 s so it rolls like a wave | T2 |
| **The red wave** | brake lights ripple back through dusk traffic toward the camera | IDM already does it; add brake lamps and enough density (brainstorm idea 6) | T1, T5 |
| **The needle** | you thread a gap between two cars with a metre each side | two cars side by side with a 1.2 lane gap, held for a few seconds: lower both cars' lane-change wish while the player is within 3 s | T2, drama director |
| **The door closes** | the gap you were aiming for shrinks; you commit or brake | an NPC with a low MOBIL threshold starts a signalled lane change into the gap, timed from your arrival time; it must still pass the safety test | T2, drama director |
| **The near miss** | a car drifts into your lane, jerks back; your camera shakes | blind-spot cut-in with the abort rule (brainstorm idea 2) | T2 |
| **The lone truck** | one slow, lit truck on an empty night road, passed in a long shot | midnight density plus one truck spawned 800 m ahead | T5 |
| **The angry headlights** | a car behind fills your mirror, flashing | road-rage chase with caps (brainstorm idea 4) | T2 |
| **The closing net** | police cars slide into place around you, one per shot | box-in slots filled one at a time, 2-3 s apart, never all at once | P3 |
| **The helicopter light** | a white pool of light finds your car on a dark road | helicopter as a spot light from above, range 150 m | P3 |
| **The escape** | you dive down a ramp; the cruisers overshoot | police sent on the forecast's most likely branch; a feint works because the forecast was wrong | P1, P2 |

**Three rules for staging without cheating (Reasoning).**

1. **Stage with timing, not with physics.** The drama director may change *when* a driver acts and *which*
   driver acts. It may not change grip, speed limits of the model, or spawn a car in view. Then every moment
   could have happened by chance, and it survives the player watching the replay.
2. **Give every beat a tell.** A blinker 2 s before the door closes. A brake light before the wave reaches you.
   A radio line before the roadblock. The audience must be able to say "I saw that coming". Without the tell it
   reads as the game being unfair.
3. **Follow a tension curve.** Films alternate pressure and rest. The director tracks a tension value (speed
   over the limit, headway, cars within 50 m, police heat) and lets it rise and fall over 2-4 minutes. After a
   peak it clears the road for 30 s. Rest is what makes the next peak land.

**Density is a lens choice.** The same road looks like three different films:

| Time | Density | Film |
|---|---|---|
| 03:00, rain | 5-10 cars per km | lonely night drive: long shots, reflections, one set of tail lights far ahead |
| 08:00, clear | at the capacity peak | commuter pressure: tight framing, red waves, constant small decisions |
| 18:30, golden hour | medium, long shadows | the hero drive: glints on roofs, cars as moving foreground for the sun |

---

## 4. Part two: cameras and replay

### 4.1 A shot list for the cameras that exist

Swish has the camera positions. What it lacks is life in the exterior ones (they are rigid) and someone to
choose between them.

| Shot | Mode today | Lens | Use it when | What to add |
|---|---|---|---|---|
| **Low chase** | Chase | 24-28 mm look (wide FOV, about 70°), 0.6 m above the road | speed, weaving | spring follow, lower height, FOV that widens with speed |
| **Bumper** | Bumper | wide, 0.3 m high | sense of speed, wet road reflections | a little road shake |
| **Hood** | Hood | 35 mm look | a calm cruise, time-of-day beauty | nothing |
| **Wheel / side** | Side | long (FOV 25-30°), close to the front wheel | a drift, a lane change, a near miss | track the wheel, shallow focus |
| **Cockpit** | Cockpit | 60-75° | rain, tension, being hunted (mirror) | already alive |
| **Roof / high chase** | Roof | 50° | traffic patterns, the parting | nothing |
| **Helicopter** | Helicopter | long, slow orbit | a pursuit at heat 3+, an interchange | drift and search light |
| **Trackside** | (new) | long lens, fixed, pans with the car | the pass-by, with Doppler | camera spots on gantries and overpasses every 150-250 m |
| **Target cam** | (new) | from the car, looking at an NPC or cop | a road-rage car behind you, a cruiser pulling alongside | look-at target |

**Making a rigid camera feel held by a person (Reasoning).** Three small things, in order of effect:

1. **Lag.** Follow the car with a critically damped spring ([Smoothing.h](../../../../src/utils/math/Smoothing.h)
   has it) with a different time constant per axis: 0.15 s along the road, 0.35 s sideways, 0.5 s in yaw. The car
   then moves inside the frame when it turns or brakes, and that movement is what the eye reads as weight.
2. **Speed in the lens.** FOV $= \text{FOV}_0 + k \cdot \text{clamp}(v / v_\text{max}, 0, 1)$ with $k \approx 8$-$12°$,
   and pull the camera 0.5 m closer as it widens. The cockpit already does this; copy it to Chase and Bumper.
3. **Shake with a cause.** Low-amplitude noise scaled by speed, plus one-shot impulses: a near miss (a car
   within 0.5 m at over 15 m/s relative), a hard brake, a contact. Decay in 0.3 s. Offer a "reduce motion"
   setting that turns it off.

### 4.2 The director: who picks the shot

The presentation page gives the scoring formula and a state diagram. With traffic, the "action" term has real
inputs:

| Signal from the traffic layer | Shot it calls for | Hold |
|---|---|---|
| near miss in the next 1.5 s (from the forecast) | Wheel/side on the near side, or Bumper | 1.5-2.5 s |
| the parting ahead | Roof or high chase | 3-4 s |
| road-rage car behind, time gap under 0.6 s | Target cam looking back, then Cockpit with the mirror | 2-3 s each |
| police unit gains sight | cut to that unit's view of you (a camera on the cruiser's hood) | 1.5 s |
| heat rises a level | Helicopter | 4-5 s |
| nothing for 8 s | Trackside pass-by, or Hood | 4-6 s |

Rules that stop it looking like a random slideshow:

- **Minimum shot length 2 s**, maximum about 6 s in action and 10 s in calm.
- **Do not cross the line.** Keep the camera on one side of the car's direction of travel across a cut, or the
  car appears to reverse.
- **Cut on action.** Change shot at the moment something happens (a brake light, a lane change start), not on
  a timer.
- **Slow motion is a spice.** 0.3x speed for 1.5 s of game time, at most once per 45 s, only on a near miss
  under 0.3 m or a successful escape. Slow the audio pitch with it.

The director runs **live** (spectator view, demo loop) and **in replay**. In replay it can look ahead in the
recording, so it knows a near miss is coming and is already on the wheel camera when it happens. That
look-ahead is why replays can look directed and live play cannot.

### 4.3 Replay: record state, not inputs

> The full treatment is in [replay/](../replay/README.md): how Gran Turismo, Project CARS, iRacing, Forza and the
> Rockstar Editor do it, the snapshot format (36 bytes for the player, 16 per NPC, about 2 MB per minute at
> 30 Hz), a camera rig that can target any car, drone mode, the follow-me director and export. One correction
> from that page: [Smoothing.h](../../../../src/utils/math/Smoothing.h) has a first-order ease only, not a
> critically damped spring, so the "spring follow" in section 4.1 needs a small new helper.

Today's recorder replays inputs and does not restore the start pose. With traffic, an input replay would need
every NPC decision to repeat bit for bit. **Record poses** (the presentation page's choice A):

| Per frame | Size |
|---|---|
| player: pose, wheel states, lights, wipers | about 200 bytes |
| each NPC within 400 m: road id, station, lane offset, speed, light bits | about 24 bytes |
| world: time of day, rain amount, origin offset | 32 bytes |

At 60 Hz with 60 near NPCs that is about $(200 + 60 \times 24 + 32) \times 60 \approx 100$ KB per second, 6 MB
per minute before any compression. Record at 30 Hz and interpolate, and it halves. NPCs are stored in road
coordinates, so the recording survives the treadmill's origin rebase.

The traffic layer's "short future path per car" (the Driver: San Francisco idea adopted in
[games/](../games/README.md) section 6) is the same data. A replay is that path kept instead of thrown away.

### 4.4 Photo mode and the trailer

Both are in the presentation page. The order that gives results soonest:

1. **Photo mode** (1-2 days): pause, free camera in a radius around the car, hide the HUD, write a PNG.
2. **Pose replay** (3-5 days, needs T1 for the NPC part): record and play back.
3. **Offline render** (2-3 days): play a replay at a fixed time step, every effect at its best setting, a frame
   to disk each step, then join the frames with ffmpeg on the Arch box. Not real time, and it does not need to be.
4. **Director** (3-5 days): automatic shots over the replay.
5. **Timeline file** (2-3 days): a TOML list of time, shot, time of day, rain and traffic density, for a
   scripted trailer.

---

## 5. Part three: look and lens

### 5.1 What a film lens does that a game camera does not

| Lens effect | What it says to the eye | Swish today | Work |
|---|---|---|---|
| **Motion blur** | speed, and 24-frame film | in TAA, off | turn on; tune shutter |
| **Shallow focus** | "look here" | DoF pass, debug only | promote for replay and photo mode |
| **Bloom and glare** | brightness beyond the screen | yes | tune per look |
| **Anamorphic streak** | the classic night-drive film look: a thin horizontal flare on every headlight | none | a wide horizontal blur of the bloom's brightest pixels, tinted blue; one extra blur pass |
| **Vignette** | focus toward the centre | none | 3 lines in composite.frag |
| **Film grain** | hides banding, adds texture | none | 5 lines in composite.frag |
| **Letterbox (2.39:1)** | "this is cinema" | none | two black bars; costs nothing |
| **Colour grade** | mood | AgX with a fixed contrast and saturation | a grade per look: lift, gamma, gain and a tint for shadows and highlights |

**Shutter.** Film uses a 180° shutter: each frame is exposed for half the frame time. Blur length in pixels is

$$\ell = \text{shutter} \cdot |\mathbf v_\text{screen}| \cdot \Delta t,\qquad \text{shutter} = 0.5$$

At 60 fps that is a short blur (1/120 s). For a 24 fps film look in an offline render, render at 24 fps with
shutter 0.5 (1/48 s), or render at 120 fps and average five frames into one, which gives clean blur with no
artifacts from the screen-space method.

**Focus.** For a thin lens with focal length $f$, f-number $N$, focus distance $s$, and circle of confusion $c$,
the depth of field is roughly

$$\text{DoF} \approx \frac{2 N c\, s^2}{f^2}\quad (s \gg f)$$

So focus falls off fast with a long lens ($f^2$) and a close subject ($s^2$). That is why the wheel camera
(long lens, 2 m away) gives a soft background and the chase camera (wide lens, 6 m away) does not. Do not force
shallow focus on a wide shot; it looks like a miniature.

### 5.2 Four looks

Each look is a preset: time of day, weather, grade, lens settings, traffic density. All values are starting
points to tune by eye on the Arch box.

| Look | Time, weather | Grade | Lens | Traffic |
|---|---|---|---|---|
| **Night rain** | Midnight, rain 0.7 | cool shadows (teal), warm highlights from sodium lamps, contrast high | anamorphic streaks on, bloom wide, motion blur on, grain light | sparse; tail lights as red points in the spray |
| **Golden hour** | GoldenHour, partly cloudy | warm overall, soft contrast, lifted blacks | bloom soft, god rays on, vignette light, long lenses | medium; roofs catch the sun |
| **Rush hour** | Morning, clear | neutral, slightly desaturated | deep focus, little bloom, handheld shake | at capacity; red waves |
| **Pursuit** | Evening, dry or light rain | high contrast, saturated red and blue from the light bars | wide lens low, fast cuts, helicopter light, shake | medium; cars pulling aside |

**Why wet roads at night are the easy win (Reasoning).** A wet road is a mirror, and Swish already renders the
wet road, SSR and bloom. Every NPC adds two red points behind and two white points in front, each with a streak
on the road under it. Twenty cars turn a dark frame into a full one. This is the look to build first once T1
gives you cars with lights.

**A limit to know:** screen-space reflection only reflects what is on screen. A car just outside the frame
leaves no streak, so reflections can pop at the screen edge when cars enter. Frame shots so cars enter from the
distance, not from the side, and keep a 5 % overscan in offline renders if it shows.

### 5.3 Lights on traffic

- Brake, tail and head lamps per car: the light builder in `CarLights.h` is a pure function, so it works per
  car. The limit is the light budget (40 spot lights, 32 point lights, shared with street lamps). Give real
  lights only to the 3-4 nearest cars. Everything further is an emissive surface that reads through bloom.
- Far cars (tier 1) need a small lamp sprite or they vanish, and distant lamps are most of the night image.
- Turn signals and police light bars are new emissive channels. A light bar is two colours alternating at about
  2 Hz with a short double flash; near the player it is two of the point lights.

---

## 6. Part four: sound and pacing

There is no audio in Swish today. The presentation page recommends miniaudio (one header). Sound is half of a
film, and traffic gives it something to play.

### 6.1 The sound list, in build order

| # | Sound | Driven by | Why it matters |
|---|---|---|---|
| 1 | Player engine | rpm and throttle | the base layer; without it nothing else feels right |
| 2 | Road and wind | speed, rain amount | sense of speed even with eyes closed |
| 3 | **Pass-by whoosh** | each NPC passing within 4 m at over 8 m/s relative | the single most "film" traffic sound; it sells speed |
| 4 | Horns | NPC anger state (annoyed, rage), blind-spot abort | makes other drivers people |
| 5 | Tyre squeal | player slip; NPC hard brake | danger |
| 6 | Sirens | police units, with distance and Doppler | you hear the chase before you see it |
| 7 | Radio chatter | dispatcher events: sighting, lost, roadblock ahead | the tell for police tactics |
| 8 | Rain on the roof, wipers | rain amount | the cockpit mood |
| 9 | Music | tension value | optional; it changes the game's tone the most |

**Doppler** for horns, sirens and pass-bys (the formula is in the presentation page). A siren at 700 Hz on a car
closing at 30 m/s is heard about 10 % high ($343/313$), and drops by about 16 % as it passes ($313/373$). That drop is the sound of a
chase.

**Pass-by, cheaply.** One filtered-noise sample, played when an NPC crosses the camera's side plane. Volume from
relative speed, stereo pan from the side, pitch from the Doppler ratio. A truck gets a lower, longer sample.

### 6.2 Pacing: the tension curve

The same tension value drives the traffic director, the camera director and the audio mix. One number, three
systems, so they agree.

$$\text{tension} = w_1\,\frac{v - v_\text{lim}}{v_\text{lim}} + w_2\,\frac{1}{\max(\text{headway}, 0.3\ \text{s})} + w_3\,n_{50\text{m}} + w_4\,\text{heat}$$

smoothed over 2 s. Starting weights: 1.0, 0.5, 0.1, 0.5 (tune).

| Tension | Traffic | Camera | Sound |
|---|---|---|---|
| low | open road, a lone truck | long shots, slow moves | engine low, wind, rain; music quiet |
| rising | a platoon ahead, a signal | tighter, lower | pass-bys, a horn |
| peak | the door closes, the near miss | wheel camera, shake, maybe slow motion | a beat of near silence, then the hit of sound |
| release | the road clears | wide, high | long exhale: engine settles, siren fades behind |

**Silence is a tool.** Dropping everything except the engine for half a second before a near miss or an impact
makes it land harder than any extra effect.

**A chase in three acts (Reasoning; the meters come from the pursuit plan).**

1. **Discovery** (heat 1): one cruiser, lights in the mirror, siren far. Cockpit and target cam.
2. **Pressure** (heat 2-3): units join, radio lines announce tactics, the box forms one car at a time.
   Low chase, helicopter cut on each heat level.
3. **Escape or bust** (cooldown): line of sight breaks, sirens fade, the search passes you while you sit in the
   dark under an overpass. Static camera, rain sound, a cruiser's lights sweeping the wall. This quiet scene is
   the payoff of the whole police system; make sure the cooldown is long enough to enjoy it.

---

## 7. How to make a 60-second clip, step by step

This is the working recipe once the pieces exist. Each step names what it needs.

1. Pick a look from section 5.2 and set time of day, weather and density. *(exists, except density: T5)*
2. Drive the scene with recording on. Drive it several times; keep the best take. *(pose replay)*
3. Open the take in replay. Let the director propose shots; override the two or three that matter. *(director)*
4. Render offline at 24 fps, shutter 0.5, DoF on, grain and letterbox on. *(offline render, look additions)*
5. Join the frames and the recorded audio with ffmpeg on the Arch box. *(audio)*

Until traffic exists, the same recipe works with the player car alone, and photo mode plus the offline render
are worth building first: they need nothing from the traffic plan.

## 8. Choices for you

| Choice | Option 1 | Option 2 | Recommendation |
|---|---|---|---|
| **A. First cinematic target** | photo mode stills | a rendered clip | **Stills first** (1-2 days), then the clip path. Stills also serve the visual checks you already do. |
| **B. Film look in play, or replay only** | motion blur, grain and letterbox while driving | only in replay and photo mode | **Replay only by default**, with a setting. Blur and bars cost control feel. |
| **C. Frame rate of clips** | 24 fps (film) | 60 fps (game) | **24 fps** for trailers, 60 for gameplay captures. |
| **D. Slow motion in live play** | yes, on near misses | replay only | **Replay only** at first. In live play it interrupts driving. |
| **E. Music** | adaptive music layer | no music, sound design only | **No music first.** Engine, rain and sirens carry a driving film; add music when the mix is good. |
| **F. Drama director** | on | off, pure systemic traffic | **Log tension first**, decide later (same as brainstorm choice D). |

## 9. Where this comes from

- Existing Swish pages: [presentation](../../../nice-to-have/presentation/README.md) (photo mode, replay data,
  director formula, audio formulas, trailer mode), [brainstorm](../brainstorm/README.md) (the traffic ideas),
  [games/](../games/README.md) (Driver: San Francisco's per-car future path; Burnout's traffic patterns tuned for
  near misses; Need for Speed's meters).
- The film-craft rules in sections 4 and 6 (shot length, the 180-degree line, cutting on action, tension and
  release) are common practice in film editing textbooks. No specific source was opened for this page; treat
  them as conventions to try, not facts.
- The thin-lens depth-of-field approximation and the 180° shutter convention are standard photography. Check the
  DoF formula against the constants in the DoF pass before tuning by it.

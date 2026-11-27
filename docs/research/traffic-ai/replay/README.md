---
written: 2026-11-26
status: research + design (AI-assisted, nothing here is built)
---

# Replay, drone mode and the follow-me camera

> **Largely AI-generated (Claude), owner review pending.** Section 2 is web research; each claim is labelled
> **Fact** (a source was opened and says it), **Community** (a fan guide, forum post or search snippet) or
> **Reasoning** (my own inference). Section 3 onward is **Reasoning**: a design, untested. Code facts were
> checked against the source on 2026-11-26. This page builds on [cinematic](../cinematic/README.md) sections 2
> and 4, the [presentation](../../../nice-to-have/presentation/README.md) idea page and
> [roadmap](../roadmap/README.md) track B, and does not repeat them.

## 1. In plain words

- **A replay is a diary, not a film.** The game does not save pictures. It writes down where every car was,
  thirty times a second. Later it reads the diary back and draws the scene again, from any camera you like.
- **That diary is small.** One minute with 60 cars around you is about 2 MB, less than one phone photo. A
  ten-second film clip of the same quality is bigger.
- **Instant replay is a tape loop.** The game always keeps the last five minutes in memory, like a dashcam.
  Press a key and you are watching what just happened. Nothing has to be "switched on" first.
- **Every camera is a camera operator with one instruction card.** The card says *who to film* (you, a
  taxi, a police car, or "whoever is doing something interesting") and *how* (chase, orbit, fixed tripod,
  drone). Because "who" is just a number on the card, any camera can film any car.
- **Trackside cameras are tripods on the furniture.** The road already has sign gantries, overpasses and lamp
  posts. The game picks one about every 200 m, like a TV crew that set up along the route, and each one films
  you with a long zoom lens as you come past.
- **Drone mode is a toy helicopter with a leash.** You can fly it yourself, or tell it "stay behind that police
  car" and it does. The leash keeps it inside the part of the world that is switched on.
- **Follow-me is a film crew on autopilot.** One key, and a director picks shots and cuts between them. While
  you drive it only uses views you can steer from. In a replay it knows what happens next, so it is already
  on the right camera when the near miss comes.
- **The timeline is a strip of film with sticky notes.** Notes mark the near misses, lane changes, the moment
  a cop saw you, and each heat change. You jump from note to note, pick a camera for each stretch, and export.
- **Export is slow on purpose.** The game replays the diary one frame at a time, at the best quality, and
  saves each frame as a picture. A separate tool (ffmpeg) glues them into a video.
- **What exists today:** eight camera views, a debug recorder that saves the last 60 seconds of *your inputs*
  and replays them, and a one-picture screenshot key. No replay viewer, no drone, no director, no traffic.

## 2. How the games do it

### 2.1 Gran Turismo (GT6, GT Sport, GT7)

**What is documented**

- **Fact** (GT6 manual, opened): the replay viewer has play/pause, restart, rewind and fast forward, "change
  view", "change target car", a live timing view, and a Race Photo button that freezes the replay. Up/Down
  changes the target car. There are full replays and best-lap replays, and the manual warns that a replay may
  not record every lap of a long race. Saved replays live in a gallery. There is a link to a MoTeC data export.
- **Fact** (GT6 manual, Race Photo page, opened): Race Photo shows how many cameras recorded the race. You
  cycle through them. Some are fixed and cannot be moved; the others can be moved with the stick.
- **Fact** (GT7 product page and Gematsu's State of Play write-up, both opened): GT7 has "Music Replay", which
  generates camera positions and cuts automatically to fit the music, differently each run. Scapes places your
  car in over 2,500 photographed real-world spots with HDR data; Race Photo takes pictures on track.
- **Not verified:** the GT7 online manual pages returned only a title to my fetch tool (they render with
  JavaScript), so GT7's exact replay camera list is not confirmed here. I found **no** Polyphony talk or
  interview about the replay file format. The common belief that GT replays are tiny because they store inputs
  and re-run the physics is plausible but **unsourced** in this page.

**Copy:** target-car switching on one button; a photo mode entered *from* the replay; cameras that are part
fixed, part movable; a director that can cut to a beat. **Avoid:** silently losing the end of a long
recording.

### 2.2 Project CARS 1-3 and Automobilista 2 (Madness engine)

**What is documented**

- **Fact** (Bandai Namco's Project CARS 2 FAQ, opened): Project CARS 2 added a broadcast/director mode with
  live timing, and an enhanced photo mode. The FAQ does not describe the replay itself.
- **Community** (Reiza forum thread, opened): in Automobilista 2 a free camera in replay is reached with
  Ctrl+K pressed twice; it works from every camera except Trackside; users say it is less precise than the
  photo mode's "Drone Camera" and ask for a camera fixed to a spot instead of the car.
- **Community** (search snippets only, pages blocked): a PS4 user reported that a one-hour Project CARS 2 race
  saved only the first 30 minutes; another said replay storage is capped by file size. Reiza's Renato Simioni
  is quoted in an interview snippet saying AMS2 will not get an iRacing-style replay, because live track and
  weather play out in real time and jumping around can break them. **Not opened.**

**Copy:** a "drone" in photo mode. **Avoid:** a free camera that is bolted onto existing car cameras (users
immediately ask for one that is not tied to the car), and world state that cannot be jumped (see 3.1: Swish
records the weather values instead of re-simulating them).

### 2.3 Forza Motorsport and Forza Horizon

**What is documented**

- **Fact** (Forza Motorsport news post, August 2024, opened): two cameras were added to spectate and replay.
  "Rail Cam" moves with the focus car, left stick moves the camera around it, right stick changes the target or
  height. "Point of Interest" cameras are fixed and aimed at key sections, at least three per track.
- **Community** (search snippet; the FM7 support page returned 403): FM7's replay camera moves between
  trackside positions like a TV broadcast, and has car-relative moves named Slow Spin, Side Dolly, Pan Across.
- **Community** (guides returned 403; snippets only): Forza Horizon's Drone Mode has existed since Horizon 3,
  sits in the pause menu, and uses left stick to move, right stick to look, triggers for up and down, a bumper
  for boost. A forum thread asks for zoom and aperture in drone mode, which it lacks.
- **Fact** (Escapist article, opened): Horizon 5's drone lets you leave the car and roam the map freely, fast
  enough to cross biomes in minutes. It gives no tether distance.

**Copy:** the Horizon stick layout (it is what players already know); Rail Cam's "camera rides with the car,
sticks offset it". **Avoid:** a drone without lens controls. Swish's drone gets zoom and focus from day one.

### 2.4 Assetto Corsa and ACC

**What is documented**

- **Community** (search snippet; the tutorial thread returned 403): a track's `cameras.ini` holds numbered
  `[CAMERA_n]` blocks with a position, forward and up vectors, `MIN_FOV`, `MAX_FOV`, `IN_POINT` and `OUT_POINT`.
  In and out points are fractions 0-1 of the AI line; each camera's out point is the next one's in point.
  The FOV narrows when the car is far and widens when it is close. Several camera sets can exist per track.
- **Fact** (CamTool README on GitHub, opened): CamTool is a community replay-only app. You place cameras
  around a lap, give them keyframes, have them track a car, and animate FOV and depth of field. Version 3
  shows a ribbon of the lap you drag to scrub, and a map of which camera covers which stretch.
- **Fact** (acreplay-parser README, opened): a community parser reads `.acreplay` files into per-driver data
  with chassis and wheel transforms. The README does not document the byte layout.
- **Community** (snippet only): ACC replays are reported to cap at about 1 h 15 min.

**Copy:** the camera file idea exactly: *a camera owns a stretch of road*. It is the simplest director there
is, and it maps onto road station directly. **Avoid:** a FOV range that is too wide (the snippet's own advice).

### 2.5 iRacing

**What is documented** (all **Fact**, official camera tool article, opened, unless noted)

- A camera has a **position type** (Fixed, Blimp, Chopper, Chase, On Car, Driver) and an **aim type** (Static,
  At Car, At Group). Chopper trails the car on a spring and damper. Blimp circles a centre point with a radius
  and speed. At Group frames nearby cars like a broadcast.
- **Auto zoom:** with Auto on, a slider sets what share of the screen the car fills, 25 to 100 %. Zoom stops
  when the car is too far or too close. **Auto focus** aims at the car's centre. Aperture runs f/1 to f/32.
- **Shot Range:** each camera has a start and end lap position. A camera stays live until its end; ranges
  should overlap slightly. Cameras live in **groups**; a "Scene Group" takes over when the focus car is gone.
- **Director:** automatic focus on crashes, on the leader, or "most exciting". Shot selection can be turned
  off for manual control.
- **Replay keys:** frame step, slow motion, jump to next/previous lap or **incident**; next/previous car.
- Cameras have a **microphone** setting, so sound belongs to the camera, not the car.
- **Fact** (2009 developer primer, opened): when shot ranges overlap, the code picks among them at random, so
  the same lap does not always look the same.
- **Fact** (Traxion guide, opened): replays are spooled to disk for a whole session, and you can cut a section
  with start and end marks before saving.

**Copy:** nearly all of it. Position type × aim type is the cleanest camera model found (3.2 uses it).
Screen-share auto zoom, jump-to-incident, "most exciting". **Avoid:** nothing; note only that editing is
unreliable without a car present, so Swish cameras should preview with a ghost target.

### 2.6 rFactor 2

- **Fact** (Studio 397 CAM file page, opened): camera types are LocalCam (onboard), TrackingCam (trackside,
  follows the car) and StaticCam. A flags field combines Auto Zoom, Chase, Shake and Handheld. A tracking
  camera lists several `ActivationLocation` points, each with a radius (25 in the example), plus `Groups`,
  `TrackingRate`, `MovementRate` and `MinimumFOV`. The page does not explain those keys.
- **Fact** (community reverse-engineering page for the `.vcr` replay, opened): the file is a header, a driver
  list, then **time slices**, each holding a time and a list of **events** with a packed header (driver, size,
  type, class). Position updates and things like overtakes, penalties and pit stops are all events.

**Copy:** events in the same stream as poses (that is what makes timeline markers free), and "handheld" as a
per-camera flag. **Avoid:** activation by radius; station ranges are simpler on a road.

### 2.7 BeamNG.drive

- **Fact** (official docs, opened): replays are `.rpl` files that record the simulation, not video. Smoothness
  depends on the frame rate while recording. Playback has speed control and short/long seeks. A replay may fail
  if a vehicle or the game version changed. The **Camera Path Editor** builds a path from markers with position,
  rotation, FOV, timing and smoothing; in a replay the marker times are relative to the replay timeline. Video
  needs outside capture software.

**Copy:** a camera path whose keys live on the replay's clock. **Avoid:** tying sample rate to frame rate
(Swish records at a fixed 30 Hz), and having no built-in export.

### 2.8 GTA V Rockstar Editor (the open-world example)

- **Fact** (GTABase guide, opened): two recording modes. Manual recording starts and stops on a key. **Action
  Replay** buffers in the background and saves only when you ask, after the moment happened. In the editor
  you place **markers** on a clip; each marker can change camera, effects, speed and more, and new markers
  inherit the previous one. Cameras: game camera, preset angles, and a free camera with look-at-target and a
  blend mode between markers. Depth of field can track a focus target. Export goes to a video file.
- **Community** (snippets from mod pages, not opened): the stock free camera has a range limit around the
  player, which mods remove.

**Copy:** this is the closest model for Swish. Action Replay is the ring buffer. Markers that inherit are the
camera track. A recording (clip) is separate from an edit (project). The free camera has a leash for the same
reason Swish needs one: only the world near the player was recorded.

### 2.9 Others, briefly

- **DiRT Rally 2.0. Community** (snippets only): no native photo mode or free replay camera; players use a
  third-party camera injector and ask for the helicopter view as its own option.
- **Burnout Paradise. Fact** (Wikipedia, opened): the article describes no replay system. Nothing to copy.
- **TV broadcast. Fact** (Sports Video Group report on the 2023 Miami Grand Prix, opened): 28 track cameras,
  six RF handhelds, three pit-wall cameras, a helicopter, a cable camera and about ten specialty cameras. The
  article gives no lens data. **Reasoning:** on a circuit of roughly 5.4 km that is one track camera per 190 m
  or so, which supports the 150-250 m spacing already proposed.

### 2.10 Replay data techniques

- **Fact** (Shawn Hargreaves, "MotoGP: replays", opened): three options. Full state every frame (simple, big).
  Periodic state plus interpolation. Inputs only (tiny, but needs perfect determinism and cannot seek). MotoGP
  mixed the last two: inputs every frame, a full physics **keyframe** every 10 s, in a fixed 1 MB buffer. The
  keyframe interval grew with race length; a very long race got none and could not rewind, and a stalled
  player could fill the buffer, which he describes as having "ran out of film for the camera". Only bike
  physics was saved; on a jump the game deleted particles and skid marks and ran one update. He lists what
  breaks determinism: variable timestep, shared or time-seeded random numbers, draw code that changes state,
  threading, and float differences between builds.
- **Fact** (Glenn Fiedler, "Snapshot Compression", opened): a rotation fits in 29 bits with "smallest three"
  (a 2-bit index and three 9-bit parts). Positions quantised to about 2 mm fit in 50 bits. At 60 Hz he drops
  velocity because linear interpolation is good enough. Delta coding against an older snapshot lets an
  unchanged object cost one bit.
- **Fact** (GDC Vault page, opened; talk **not watched**): Mark Wesley (2K Marin), "Implementing a Rewindable
  Instant Replay System for Temporal Debugging", GDC 2013. The description argues a state-recording rewind
  buffer beats deterministic replay for debugging and can be built in days.
- **Fact** (GDC Vault page, opened; talk **not watched**): Philip Orwig (Blizzard), "Replay Technology in
  'Overwatch': Kill Cam, Gameplay, and Highlights", GDC 2017. Not used beyond confirming it exists.
- **Fact** (boxcars parser docs, opened): Rocket League replays hold header properties, keyframes and
  per-frame network data; the network format changes with most patches, which breaks parsers.

**Reasoning, the lesson for Swish:** every input-based format above carries a "may not replay after an update"
warning. Every state-based format can seek. Swish's traffic will change weekly for months, so state it is.

### 2.11 Comparison

| Game | Replay data | Camera sets | Free / drone cam | Photo mode | Export |
|---|---|---|---|---|---|
| Gran Turismo 6/7 | not documented (**unverified**: inputs) | TV-style replay camera plus onboard views; Music Replay auto cuts | movable cameras in Race Photo only | Race Photo, Scapes | photos; MoTeC data (GT6) |
| Project CARS 2 / AMS2 | not documented; length caps reported (Community) | trackside plus car cameras; director mode | free cam on car cameras, not trackside (Community) | yes, with a drone camera | not found |
| Forza Motorsport | not documented | TV camera, Point of Interest, car-relative moves | Rail Cam | yes | not found |
| Forza Horizon | not documented | (replay is weak, Community) | **Drone Mode**, free roam | yes | not found |
| Assetto Corsa | `.acreplay`, state per car (parser exists) | `cameras.ini`: station in/out, FOV range | community CamTool with keyframes | via apps | outside capture |
| iRacing | state, spooled to disk | groups; shot range by lap position; auto zoom | full camera tool, blimp, chopper | via camera tool | outside capture |
| rFactor 2 | `.vcr`: time slices of events | `.cam`: tracking/static, activation points | camera editor | added later (not checked) | outside capture |
| BeamNG | `.rpl`, simulation state at frame rate | (none built in) | free cam plus Camera Path Editor | yes | outside capture |
| GTA V | clips (state), Action Replay buffer | game, preset, free | free cam on a leash, look-at, blends | (Snapmatic, not checked) | built-in video export |
| MotoGP (2002-era) | inputs plus 10 s keyframes, 1 MB | not described | not described | no | no |

---

## 3. Design for Swish

Everything below is **Reasoning**. Units are SI inside the maths; convert to world units once at the pose
boundary with [Units.h](../../../../src/utils/units/Units.h) (1 m = 1000 WU).

### 3.1 Replay data

**What the existing recorder does and does not do** (checked in the source):

| | [TelemetryRecorder.h](../../../../src/debug/TelemetryRecorder.h) + [ReplayDriver.h](../../../../src/utils/telemetry/ReplayDriver.h) |
|---|---|
| Does | each step, pushes one sample (time, position in WU, yaw, speed, gear, rpm, steer, pedals, grip, four wheel angles, four suspension travels, the input frame) into a ring of 3600 samples (60 s at 60 Hz); saves and loads CSV; replays the recorded **inputs** at a fixed step |
| Is wired | yes, in `src/core/App/AppDrivingTools.cpp`. The header comment that says "NOT wired yet" is stale |
| Does not | restore the start pose, wetness or road bounds (its own TODO); record pitch and roll; record any other car; seek or rewind; survive a physics change; exist in release builds |

So it is a good **telemetry** tool and a poor **replay**. Keep it for what it is. The replay needs a second,
separate stream: poses of everything, in road coordinates.

```mermaid
graph LR
    SIM[Sim step: player, NPCs, police] --> SNAP[Snapshot writer 30 Hz]
    EVT[Traffic and police events] --> SNAP
    SNAP --> RING[Ring buffer: last 5 min in RAM]
    RING -->|save| FILE[.swrp file]
    FILE -->|load| SRC[Replay source]
    RING -->|instant replay| SRC
    SIM -->|live| POSES[Pose provider: entity id to pose]
    SRC -->|time t, interpolated| POSES
    POSES --> RIG[Camera rig]
    POSES --> DRAW[Draw list]
    RIG --> CAM[Camera: eye, aim, FOV, focus]
    CAM --> DRAW
    DRAW --> OUT[Screen or frame export]
```

The key box is **Pose provider**. Cameras and the draw list ask it "where is entity 17 now?" and do not know
whether the answer comes from the live simulation or from a recording. That one seam is what makes every
camera work in both modes.

**Road coordinates.** `NetPos` in [CorridorNetwork.h](../../../../src/scene/Corridor/CorridorNetwork.h) already
describes a place as road (or ramp), station `s`, lateral `lat` and side. Record that, not world positions.
It survives the treadmill's origin rebase and packs small.

**Per-frame layout** (little-endian, fixed-size records):

| Block | Field | Type | Step, range |
|---|---|---|---|
| Frame header, 16 B | time since start | u32 | 1 ms |
| | time of day, rain, wetness, heat | u16, u8, u8, u8 | as the sim holds them |
| | entity count, flags, pad | u8, u8, 5 B | |
| Player, 36 B | piece (road or ramp), station | u16, u32 | 1 mm, 4295 km |
| | lateral, height above road | i16, i16 | 2 mm (±65 m), 1 mm |
| | yaw (relative to road), pitch, roll | 3 × i16 | 0.0055° |
| | speed | u16 | 1 cm/s |
| | wheel slip ×4, suspension ×4 | 4 × i8, 4 × i8 | 1 %, 1 mm |
| | steer, light bits | i8, u8 | 0.5°; brake, head, blinker L/R, wipers, reverse |
| | rpm, gear, throttle, brake, pad | u16, i8, u8, u8, 3 B | for sound and HUD later |
| NPC or police on rails, 16 B | id, piece, station | u16, u16, u32 | |
| | lateral, yaw, speed | i16, i16, u16 | |
| | steer, bits | i8, u8 | bits add siren and light bar |
| Physics-promoted NPC | id + the player layout | 38 B | only for the few cars under real physics |

Two details that are easy to get wrong:

- **Do not store wheel angle.** At 100 m/s a 0.33 m wheel turns 48 times a second. Sampled at 30 Hz the angle
  aliases and the wheel appears to turn backwards. Store slip and integrate $\omega = (v/r)(1+\text{slip})$
  during playback.
- **Spawns are events.** When an NPC enters the bubble, write one event with its id, model, colour and persona.
  Frames then carry ids only.

**Sizes.** Frame bytes $= 16 + 36 + 16\,n$. With $n$ recorded cars at 30 Hz:

| Scene | Bytes per frame | Per second | Per minute | 30 min drive |
|---|---|---|---|---|
| player alone (today) | 52 | 1.6 kB | 0.09 MB | 2.8 MB |
| 30 NPCs | 532 | 16 kB | 0.96 MB | 29 MB |
| 60 NPCs + 8 police | 1140 | 34 kB | **2.05 MB** | 62 MB |
| same at 60 Hz | 1140 | 68 kB | 4.1 MB | 123 MB |

(MB = 10^6 bytes. The [cinematic](../cinematic/README.md) page estimated 6 MB per minute at 60 Hz with
unpacked fields; this layout is the same data, packed, at half the rate.)

**Sample rate and interpolation.** Linear interpolation between two samples of a quantity with acceleration
$a$ is wrong by at most

$$e_\text{max} = \frac{a\,\Delta t^{2}}{8}$$

At 30 Hz and a hard 10 m/s² stop that is $10 \times (1/30)^2 / 8 \approx 1.4$ mm. So **linear is enough at
30 Hz**, which matches Fiedler's finding at 60 Hz. At 10 Hz the error is 12.5 mm and worth a cubic Hermite
using the stored speed $v$ as the tangent:

$$s(u) = (2u^3-3u^2+1)\,s_0 + (u^3-2u^2+u)\,\Delta t\,v_0 + (-2u^3+3u^2)\,s_1 + (u^3-u^2)\,\Delta t\,v_1,\quad u\in[0,1]$$

Yaw, pitch and roll are small angles relative to the road, so they interpolate linearly along the shorter arc
(the wrap in [Smoothing.h](../../../../src/utils/math/Smoothing.h) shows the pattern). A quaternion slerp is
only needed if a car can tumble; add it then. Light bits and gear take the earlier sample.

**Keyframes.** Start with **every frame absolute** (no deltas). Seeking is then a table lookup. At 2 MB per
minute there is nothing to save yet. If files ever matter: an absolute keyframe every 2 s (60 frames), and
deltas between (station as i16 mm, the rest as i8, a change mask per car), roughly 6 bytes per car instead of
16, about 0.8 MB per minute (**estimate**). Then seek = jump to the keyframe before $t$, apply up to 59 deltas.

**Ring buffer for instant replay.** A fixed array of frame slots, each sized for 128 cars:
$16 + 36 + 128 \times 16 = 2100$ bytes. Five minutes at 30 Hz is 9000 slots, **18.9 MB** of RAM, allocated
once. The writer overwrites the oldest slot. It runs all the time, like GTA's Action Replay. "Save" copies the
ring to a file; "instant replay" points the replay source at the ring and stops the writer.

**File sketch** (`.swrp`):

```text
header   64 B   magic "SWRP", version, sample rate, road-data hash, start time of day,
                weather preset, frame count, offsets of the three tables below
frames   var    [frame header][player][n cars] ...
index    4 B/frame   byte offset of each frame (7.2 kB per minute)
events   12 B each   time ms, type, entity a, entity b, value
                     spawn, despawn, lane change, near miss, contact, police sighting, heat change
names    var    entity id to model, colour, persona
```

The **camera edit is a separate sidecar file** (TOML: cuts and keys on the replay clock). The recording never
changes; you can keep several edits of one drive. This is the Rockstar clip/project split.

**Seeking and rewind.** Frame index $= \lfloor t \cdot 30 \rfloor$, read two frames, interpolate. Rewind is
just $t$ going down. Three things are **not** in the file and must be handled on any jump or camera cut:

1. Temporal anti-aliasing history and motion vectors: reset on the cut frame, or the old image ghosts in.
2. Auto-exposure: snap to the new view's target instead of adapting over a second.
3. Particles, spray, the wetness map: clear and pre-roll about 0.5 s before showing (MotoGP did the same).

**What must match at playback:** the road data (hence the hash in the header) and the car models. The physics
does not have to match, which is the point.

### 3.2 The camera rig

One small description covers every camera. It is iRacing's position type × aim type, with a target that can
be any entity.

| Part | Values |
|---|---|
| **Target** | an entity id (player = 0, any NPC, any police unit), or `Action` (highest interest score), or `None` |
| **Place** (where the eye is) | `Attached` (offset in the car's frame), `Follow` (spring behind), `Orbit`, `Fixed` (a trackside spot), `Path` (spline), `Free` (sticks) |
| **Aim** (where it looks) | `Forward` (along the car), `AtTarget` (with lead), `AtGroup` (frames cars near the target), `Manual` |
| **Lens** | FOV or auto-zoom screen share; focus mode (auto on target, manual); aperture; shake amount |
| **Params** | offsets, spring times, orbit radius and rate, leash, min height |

The eight modes in [CameraMode.h](../../../../src/scene/CameraMode.h) become presets of this table (Chase =
Attached + Forward, Helicopter = Orbit + AtTarget, FreeFly = Free + Manual). Today
[CameraController.cpp](../../../../src/core/CameraController/CameraController.cpp) reads the player
`CarEntity` directly; the change is that it reads a pose from the pose provider by id instead.

**"The action".** Each second, score every car near the player and aim at the top one:

$$I_i = w_1\frac{\lvert v_i-\bar v\rvert}{10} + w_2\frac{\lvert a_i\rvert}{5} + w_3\frac{1}{\max(\text{TTC}_i,\,0.5)} + w_4\,[\text{police}] + w_5\,[\text{pursued}]\cdot\text{heat} + w_6\,e^{-d_i/200}$$

($\bar v$ the mean speed nearby, TTC the time to collision with its nearest neighbour in seconds, $d_i$ the
distance to the player in metres.) Change target only if a new car beats the current one by 30 % for a full
second. Starting weights 1, 1, 2, 1.5, 1, 1; tune.

**Look-at with lead.** Aim at where the target will be, not where it is:

$$\mathbf p^{*} = \mathbf p + \mathbf v\,t_\ell$$

If the aim is eased with rate $k$ (1/s), it trails a steadily moving target by $1/k$ seconds, so
$t_\ell = 1/k$ cancels the lag exactly. To leave "lead room" in the frame (space in front of the car), turn
the aim by

$$\delta = \arctan\!\big(\ell\,\tan(\tfrac{\text{FOV}_h}{2})\big)$$

toward the direction of travel, where $\ell \in [0, \tfrac13]$ is how far off-centre the car should sit as a
share of the half-width.

**Zoom to a constant screen size.** A camera with vertical field of view FOV sees, at distance $d$, a slab of
height $2d\tan(\text{FOV}/2)$. An object of height $h$ fills the share

$$f_s = \frac{h}{2\,d\,\tan(\text{FOV}/2)} \quad\Longrightarrow\quad \text{FOV} = 2\arctan\!\Big(\frac{h}{2\,d\,f_s}\Big)$$

For the car's length $L$ against the frame **width**, the same formula gives the horizontal angle; convert
with $\tan(\text{FOV}_v/2) = \tan(\text{FOV}_h/2)/\text{aspect}$. Example: $L = 4.5$ m filling 40 % of the
width from 120 m needs $\text{FOV}_h = 2\arctan(4.5/96) = 5.4°$, or 3.0° vertical at 16:9. On a 36 mm wide
sensor that is $f = 18/\tan(2.7°) \approx 384$ mm: a real broadcast long lens. Clamp FOV to about 3°-60° and
ease it; when the clamp is hit the car is out of this camera's range and the director should cut.

**Spring follow.** Note: [Smoothing.h](../../../../src/utils/math/Smoothing.h) holds a **first-order** ease
only (no velocity state). It trails a target moving at speed $v$ by $v/k$: 6 m at 40 m/s with a 0.15 s time
constant. A critically damped spring (the Lowe form cited by the presentation page) has velocity and settles
without overshoot:

$$\ddot x = -\omega^{2}(x - x_t) - 2\omega\,\dot x$$

with the exact step, for $\Delta = x - x_t$ and $E = e^{-\omega\,dt}$:

$$T = (\dot x + \omega\Delta)\,dt,\qquad x' = x_t + (\Delta + T)\,E,\qquad \dot x' = (\dot x - \omega T)\,E$$

It still trails a steady mover by $2v/\omega$. Two fixes, use both: spring the **offset in the target's own
frame** (along-road, sideways, up) so steady speed means zero error, and give each axis its own $\omega$ (the
cinematic page's 0.15 s, 0.35 s, 0.5 s become $\omega = 2/\tau$).

**Orbit.** Eye on a sphere of radius $r$ around the target, azimuth $\theta$ from the car's tail, elevation
$\phi$:

$$\mathbf e = \mathbf p + r\cos\phi\,(-\hat{\mathbf f}\cos\theta + \hat{\mathbf r}\sin\theta) + r\sin\phi\,\hat{\mathbf y}$$

This is `update_helicopter` today. Add $\dot\theta$ (a slow 5-15°/s drift) and spring $r$.

**Trackside pan.** A fixed camera at sideways distance $D$ from the car's path, car at along-road offset $x$
and speed $v$. The pan angle and its rate are

$$\theta = \arctan\!\frac{x}{D},\qquad \dot\theta = \frac{v\,D}{D^{2}+x^{2}},\qquad \dot\theta_\text{max} = \frac{v}{D}$$

At 40 m/s and $D = 15$ m the peak is 153°/s, a whip pan. So a long-lens trackside shot films the **approach**
and cuts before the car is alongside. Use the camera while the view angle off the road axis
$\alpha = \arctan(D/\lvert x\rvert)$ is under about 35°, where $\dot\theta = v\sin^{2}\!\alpha / D$ stays calm.

**Drone path.** A Catmull-Rom spline through control points $\mathbf p_0..\mathbf p_3$; the uniform segment
between $\mathbf p_1$ and $\mathbf p_2$ is

$$\mathbf p(u) = \tfrac12\big[\,2\mathbf p_1 + (\mathbf p_2-\mathbf p_0)\,u + (2\mathbf p_0-5\mathbf p_1+4\mathbf p_2-\mathbf p_3)\,u^{2} + (-\mathbf p_0+3\mathbf p_1-3\mathbf p_2+\mathbf p_3)\,u^{3}\big]$$

Use the **centripetal** knot spacing ($t_{i+1} = t_i + \lVert\mathbf p_{i+1}-\mathbf p_i\rVert^{0.5}$) when
points are unevenly spaced; it has no loops or cusps inside a segment. Fly it at a chosen speed, not at
constant $u$:

$$\frac{du}{dt} = \frac{v}{\lVert\mathbf p'(u)\rVert},\qquad v \le \min\!\Big(v_\text{max},\ \sqrt{a_\text{max}/\kappa}\Big),\qquad \kappa = \frac{\lVert\mathbf p'\times\mathbf p''\rVert}{\lVert\mathbf p'\rVert^{3}}$$

so the drone slows in tight bends like a real one ($a_\text{max} \approx 6$ m/s²). Control points can be
stored **relative to the target** (a flyby that travels with the car) or in road coordinates (a fixed crane).

**Collision push-out.** Work in road coordinates $(s, \text{lat}, h)$, where it is nearly one-dimensional:

1. Ground: $h \ge h_\text{min}$ above the road surface under the camera (0.3 m).
2. Decks: for each overpass or viaduct span over this station (from `structures()` and the corridor dressing),
   with underside $H$ and thickness $T$, the band $[H - c,\ H + T + c]$ is forbidden ($c$ = 0.5 m clearance).
   If $h$ falls in it, move to the nearer edge. Ease the correction so the camera ducks instead of popping.
3. Walls and barriers: clamp `lat` to stay on one side.
4. Line of sight: a CPU segment test from eye to target against the same boxes. If blocked for more than
   0.3 s, a follow camera raises itself; a fixed camera gives up the shot to the director.

No ray tracing is involved; this is the same segment test the police plan needs for sight.

**Focus for depth of field.** Focus distance is the eased eye-to-target distance,
$s = \lVert\mathbf p^{*}-\mathbf e\rVert$. For a thin lens of focal length $f$ and f-number $N$, a point at
distance $d$ blurs to a circle of diameter

$$c(d) = \frac{f^{2}}{N\,(s-f)}\cdot\frac{\lvert d-s\rvert}{d},\qquad c_\infty = \frac{f^{2}}{N\,(s-f)}$$

with $f = \dfrac{24\ \text{mm}}{2\tan(\text{FOV}_v/2)}$ for a 24 mm tall sensor. Example: the 384 mm shot
above at f/4 focused at 120 m gives $c_\infty = 0.31$ mm, 1.3 % of the frame height, about 14 pixels across at
1080p. The existing pass (`dofFocusDist`, `dofFocusRange`, `dofMaxCoC` in
[DebugParams.h](../../../../src/debug/DebugParams.h)) ramps blur linearly, so map: focus distance $= s$,
max blur radius $= c_\infty/2$ in texels, range $\approx s$. **Check against the pass before trusting it.**

### 3.3 Drone mode

**Camera state, all features together:**

```mermaid
stateDiagram-v2
    [*] --> Drive
    Drive --> FollowMe: toggle director
    FollowMe --> Drive: toggle, or danger ahead
    Drive --> DroneAssist: drone key
    FollowMe --> DroneAssist: drone key
    DroneAssist --> Drive: drone key
    DroneAssist --> DroneManual: sticks moved (replay or paused only)
    DroneManual --> DroneAssist: pick an assist mode
    Drive --> Replay: instant replay key
    Replay --> Drive: exit replay
    state Replay {
        [*] --> Director
        Director --> Manual: user picks a camera
        Manual --> Director: resume auto
        Manual --> Drone: drone key
        Drone --> Manual: drone key
    }
```

**Assisted modes** (each is a rig preset; all work on any target):

| Mode | Place | Aim | Use |
|---|---|---|---|
| Follow at offset | Follow, default 8 m behind, 3 m up, 2 m to the side | AtTarget with lead | the default; left stick nudges the offset |
| Orbit | Orbit, $r$ 10-60 m, $\dot\theta$ from the stick | AtTarget | beauty shot; a box-in forming |
| Lead-ahead flyby | Path: starts 120 m ahead of the target, low, ends beside it | AtTarget | the pass-by; repeats every few seconds |
| Top-down pursuit | Orbit at $\phi = 80°$, $r$ 60-150 m | AtGroup (target plus police) | reading a chase like a news helicopter |
| Parked | Fixed where the drone is now | AtTarget, auto zoom | a tripod anywhere, in one press |

**Manual flight.** Sticks follow the Forza Horizon layout because players know it (Community, section 2.3).

| Action | Gamepad | Keyboard and mouse |
|---|---|---|
| Move forward/back, strafe | left stick | W A S D |
| Look | right stick | mouse |
| Up / down | RT / LT | Space / Left Ctrl |
| Boost / precision | RB / LB | Shift / Alt |
| Zoom (FOV) | LB + right stick up/down | mouse wheel |
| Next / previous target | D-pad right / left | `]` / `[` |
| Next police unit | D-pad up | `P` |
| Nearest car to the drone | X | `N` |
| Lock or release target | A | `F` |
| Cycle assist mode | D-pad down | `1`-`5` |
| Back to the player | B | `Home` |

These keys are a **proposal**; check them against the live key map (`C`, `T`, `G`, `R`, `Q`, `E`, `F12` and
backtick are taken).

**Speed-relative control.** With a target locked, the stick commands velocity **relative to the target**:

$$\mathbf v_\text{drone} = \mathbf v_\text{target} + v_\text{stick}\,\mathbf u,\qquad v_\text{stick} = v_0\,(1 + h/20\ \text{m})\cdot\{0.25,\ 1,\ 4\}$$

So hands off the sticks means "hold position beside a car doing 150 km/h". Speed grows with height $h$ so
high flight is not a crawl; the last factor is precision, normal, boost; $v_0 \approx 8$ m/s. With no lock,
$\mathbf v_\text{target} = 0$. Ease velocity with the spring so the drone has weight.

**Limits.**

| Limit | Value | Why |
|---|---|---|
| Leash to the **player** | 350 m | NPCs and road chunks only exist in a bubble around the player; the same is true of what a replay recorded |
| Leash to the target | 300 m | beyond that the car is a dot |
| Height | 0.3 m to 150 m above the road | under it is the ground; over it the corridor looks empty |
| Speed | 60 m/s relative, 6 m/s² | readable motion |
| Target lost (despawned) | fall back to nearest car, then the player | never film an empty road |

Hitting the leash is a soft wall: the spring target is clamped, so the drone slows instead of stopping dead.

**Live versus replay.**

| | Live (world keeps simulating) | Replay or paused |
|---|---|---|
| Who has the sticks | the player is still driving, so the drone is **assisted only**: mode and target on the D-pad, small offset nudges. Full manual needs a second device (gamepad flies, keyboard drives) | the drone has all inputs |
| Time | real time only | scrub, slow motion, frame step; drone position can be keyed on the timeline |
| Targets | any car in the bubble | any car in the recording |
| Cost | one more culling view centred on the drone; the treadmill stays centred on the player | none extra |
| Risk | you crash while watching a police car | none |

### 3.4 The follow-me cinematic camera

One toggle. A director scores candidate shots once a second, using the presentation page's formula with the
interest score above as its "action" term, and holds each shot between a minimum and a maximum time.

**Shot list.**

| Shot | Rig | Lens | Live | Replay |
|---|---|---|---|---|
| Low chase | Follow, 5 m back, 0.6 m up | 70° | yes | yes |
| High chase | Follow, 9 m back, 3.5 m up | 55° | yes | yes |
| Rear three-quarter | Follow, offset to one side | 45° | yes | yes |
| Hood / bumper | Attached | 60-75° | yes | yes |
| Helicopter | Orbit, slow drift | 35° | yes (heading-up) | yes |
| Wheel | Attached at the front wheel, looking back | 28°, shallow focus | no | yes |
| Trackside long lens | Fixed, auto zoom | 3-25° | no | yes |
| Flyby | Path | 40° | no | yes |
| Target cam | Attached to the player, AtTarget on an NPC or cop | 40° | no | yes |
| Pursuer's view | Attached to a police unit, AtTarget on the player | 50° | no | yes |

**Live uses only the "safe set"**: views that look roughly where the car is going, so you can still steer.

**Cut rules** (these extend the cinematic page's four rules; they are conventions to try, not facts):

- Hold at least 2 s (replay) or 4 s (live). At most 6 s in action, 10 s in calm.
- Stay on one side of the direction of travel across a cut. A sequence of trackside cameras is placed on one
  side of the carriageway for this reason.
- Do not cut between two shots that differ by less than 30° of angle and less than 1.5× of framing. It reads
  as a glitch.
- Cut on an event (brake lamp, blinker, heat change), else at the hold limit.
- On every cut: reset the temporal history, snap exposure (3.1), and start the new camera's springs settled.
- Live only: if the forecast shows a car inside 1.5 s time to collision, drop to high chase at once. Safety
  beats style.

**Slow motion.** Replay only by default. Ramp the clock from 1× to 0.3× over 0.2 s, hold for 1.5 s of game
time, ramp back; at most once per 45 s; only on a near miss under 0.3 m, a contact, or an escape. Because
playback interpolates, slow motion costs nothing: at 0.3× and 60 fps there are about seven drawn frames per
recorded sample, all smooth.

**Why replay looks better.** Live, the director reacts: the near miss has started before it can cut. In
replay it reads the event list ahead of time and **pre-rolls**: it cuts to the wheel camera 1.5 s *before* the
event, picks the side the other car will be on, and starts the slow-motion ramp so the closest point lands
mid-shot. It can also solve the whole edit backwards from the events, so shot lengths come out even. Live can
borrow a little of this from the traffic layer's forecast, at lower confidence.

### 3.5 Trackside cameras on an endless road

There is no lap, so cameras cannot be hand-placed. Place them from the furniture, per road, once at load:

1. **Candidates:** every sign gantry (over the lanes, 6-7 m up), every overpass deck edge, every third lamp
   post (10 m up, on the verge), and a "tripod" on the verge where nothing else exists. Sources:
   `CorridorSigns`, `CorridorDressing`, `structures()`.
2. **Windows:** walk the road in 200 m windows. Keep the best candidate in each. Windows with none get a tripod.
3. **Score** a candidate at station $s_c$, sideways $D$, height $H$:

$$\text{score} = w_1\,\text{vis} + w_2\,g(D) + w_3\,\text{variety} - w_4\,[\text{wrong side}] - w_5\,[\text{looks into a wall}]$$

   where vis is the share of its coverage stretch with a clear segment test to the lane centre, $g(D)$ peaks
   for $D$ between 8 and 25 m (a gantry at $D \approx 0$ is a head-on shot and scores on height instead), and
   variety rewards a different type and height from the previous camera.
4. **Coverage** is a station range, as in Assetto Corsa and iRacing. The far end is where the lens runs out:
   from the zoom formula with the car's height $h = 1.3$ m at a 15 % screen share and a 3° minimum FOV,
   $d_\text{max} = 1.3 / (2 \times 0.15 \times \tan 1.5°) \approx 165$ m. The near end is where the pan gets
   fast, $x = D/\tan 35° \approx 1.4\,D$. So each camera films roughly 150 m of approach, 3.7 s at 40 m/s,
   which fits the shot-length rules. Overlap neighbours by 5 m.
5. **Both directions:** a camera facing oncoming cars also gives a "going away" shot for cars that passed.
   Give it two coverage ranges.

Where two cameras cover the same stretch, pick at random with a fixed seed per replay (iRacing's trick), so a
replay is repeatable but two drives down the same road do not look the same.

### 3.6 UI and export

**Replay timeline** (ImGui, debug build first; the release HUD does not have ImGui):

```text
 |<  <<  [>]  >>  >|   0.3x  1x  2x        00:41.20 / 03:12.00        target: police 2  [prev][next]
 ---------------------------------v---------------------------------------------------
 events   ' lane  ' lane   ! near miss      P sighted    H1        ! near miss   H2
 cameras  [ low chase ][ trackside 14 ][ wheel L ][ pursuer ][ helicopter      ][ chase ]
 drone         o-----------o------o                                   o-------o
 lens     fov ___/''''\______   focus ____/''\___
```

- **Events row:** from the file's event table. Keys jump to the next/previous event (iRacing's
  next-incident key). Filter by type.
- **Cameras row:** blocks from the director. Drag an edge to move a cut; click a block to change its camera
  or target. A manual block is locked; the director fills the gaps around it.
- **Drone row and lens row:** keys with position, aim, FOV, focus and aperture. A new key copies the previous
  one (Rockstar's inheritance rule). Position keys feed the Catmull-Rom path.
- **Save edit** writes the sidecar file.

**Export to frames.** Step the replay clock exactly: frame $k$ shows $t_k = t_0 + k/\text{fps}$ for 24, 30 or
60 fps. Wait for each frame's readback before stepping; speed does not matter. For clean motion blur at 24 fps,
render five sub-frames at 120 Hz and average them (the cinematic page's method).

What [FrameCapture.h](../../../../src/renderer/FrameCapture/FrameCapture.h) gives today: one PPM per request,
two frames late, written on the render thread, debug only, no burst and no PNG. Export needs a burst mode
with a frame number in the file name. Disk use to plan for: a 1080p PPM is 6.2 MB, so 60 s at 24 fps is
1440 frames, **9 GB**; at 60 fps, 22 GB. Either write PNG, or pipe raw frames straight into ffmpeg.

```text
ffmpeg -framerate 24 -i frame_%06d.ppm -c:v libx264 -crf 16 -pix_fmt yuv420p clip.mp4
```

(Run on the Arch box, as the roadmap already says.)

---

## 4. Build steps

Estimates in focused working days, not including owner review or app testing. They refine roadmap track B
(B3-B5); they do not replace it.

| # | Step | Demo (what you see) | Effort | Needs traffic? |
|---|---|---|---|---|
| 1 | **Rig model.** Target, place, aim, lens as data; a pose provider; the eight modes become presets; spring follow and lead on Chase | the chase camera lags and swings like a held camera; nothing else changes | 2-3 | no |
| 2 | **Pose ring and instant replay.** Snapshot writer at 30 Hz, 5 min ring, playback with interpolation, scrub and pause | drive, press a key, watch the last minute from any of the eight cameras, scrub backwards | 3-4 | no (player only) |
| 3 | **Trackside cameras.** Auto-placement from gantries, overpasses, lamps; station coverage; auto zoom and focus | in replay, a long lens on a gantry tracks the Porsche in, then cuts to the next one 200 m on | 3-4 | no |
| 4 | **Drone.** Assisted modes, manual flight, leash, push-out, lens controls | in replay, fly around the car, park the drone on an overpass, zoom in as the car passes under | 3-4 | no |
| 5 | **Everyone in the recording.** NPC and police records, spawn events, file save and load, target cycling | press "next target": the drone swings to a taxi; press "police": it follows the cruiser chasing you | 3-5 | **yes** (A1; police part A5) |
| 6 | **Timeline and markers.** Event rows, camera blocks, drone and lens keys, sidecar edit file | jump from near miss to near miss; drag a cut; reload the edit tomorrow | 4-6 | markers need A2; the rest no |
| 7 | **Frame export.** Burst capture, fixed clock, sub-frame blur, ffmpeg recipe | a folder of numbered frames becomes a 24 fps clip on Arch | 2-3 | no |
| 8 | **Follow-me director.** Scoring, cut rules, safe set live, pre-roll and slow motion in replay | toggle it while driving: the view changes every few seconds and you can still steer; in replay it is already on the wheel when the near miss happens | 4-6 | works alone; **much** better with A2 |
| 9 | **Polish.** Camera shake with a cause, handheld noise on tripods, focus pulls, "reduce motion" | a trackside shot breathes like a person is holding it | 2-3 | no |

About **26 to 38 days** in all (**estimate**). Steps 1-4 and 7 need nothing from the traffic plan and give a
complete solo-car replay with drone and export in roughly 13-18 days.

**Tests that need no window:** quantise then dequantise a pose within the stated steps; interpolation error
under 2 mm on a synthetic braking run; ring wrap keeps the newest 9000 frames; a saved file reloads
byte-identical; the zoom formula returns the requested screen share; the spring settles to the same value at
30 Hz and 240 Hz; push-out never leaves the camera inside a deck band.

**What to check in the app** (owner): no pop at the ring's wrap point; no ghosting on a cut; a car followed by
the drone does not jitter at 150 km/h; trackside shots never look through a sign panel.

## 5. Choices for you

| Choice | Option 1 | Option 2 | Recommendation |
|---|---|---|---|
| **A. Replay data** | state snapshots, 30 Hz, every frame absolute | inputs plus keyframes (MotoGP style) | **Snapshots, no deltas yet.** 2 MB per minute, seeks instantly, survives every physics and traffic change. Inputs would need bit-exact traffic. |
| **B. Always-on ring** | on by default, 19 MB RAM | only when recording is switched on | **Always on.** The best moment is never the one you planned to record. |
| **C. Drone while driving** | assisted modes only | full manual with a second device | **Assisted only** at first. Manual flight lives in replay and pause, where nobody crashes. |
| **D. Follow-me while driving** | safe set only, 4 s minimum | the full shot list | **Safe set.** Trackside and wheel shots are undrivable. Offer the full list as a "spectator" option once NPC autopilot exists. |
| **E. Trackside cameras** | auto-placed from furniture | hand-authored file per road | **Auto**, with an optional override file per road for hero spots (an interchange, the tunnel). |
| **F. Camera edit storage** | sidecar file next to the recording | inside the replay file | **Sidecar.** Recordings stay immutable; several edits per drive. |
| **G. Release or debug** | ship the viewer in release | debug build first | **Debug first** (same as roadmap choice D): the timeline needs ImGui, and capture is debug-gated today. The ring writer is small enough to promote early. |

**Risks**

| Risk | Why it matters | Mitigation |
|---|---|---|
| The treadmill and culling assume the camera is near the player | a drone 350 m away may see unloaded chunks or culled cars | leash to the player; measure before raising it |
| Temporal effects across cuts | ghosting, exposure pumping | reset flags on every cut (3.1); test with two cameras 180° apart |
| Narrow FOV (3°) | depth precision, shadow cascade fit, SSR at grazing angles may break | clamp at 5° first; widen only after looking |
| Recording NPC poses on rails but promoted cars under physics | two record sizes | the promoted record is the player layout; cap at 8 as the roadmap does |
| Export disk use | 9 GB per minute of PPM | PNG or a pipe to ffmpeg before anyone renders a long clip |
| Road data changes | old replays place cars on the wrong road | the hash in the header; refuse or warn |

## 6. Sources

| Source | Type | Opened and checked? | Used for |
|---|---|---|---|
| [GT6 manual: Replays](https://www.gran-turismo.com/hk/gt6/manual/replay/about.html) | official manual | yes | replay controls, replay types, target car |
| [GT6 manual: Race Photo](https://www.gran-turismo.com/us/gt6/manual/photo/replay.html) | official manual | yes | fixed and movable replay cameras |
| [Gran Turismo 7 product information](https://www.gran-turismo.com/world/products/gt7/) | official page | yes | Music Replay, Scapes, Race Photo |
| [Gematsu: GT7 State of Play details](https://gematsu.com/2022/02/gran-turismo-7-state-of-play-presentation-details) | press | yes | Music Replay cuts are generated each run |
| [GT7 online manual](https://www.gran-turismo.com/us/gt7/manual/race/02) | official manual | **no content returned** (title only) | nothing; listed as a gap |
| [Project CARS 2 FAQ](https://www.bandainamcoent.com/news/project-cars-2-faq) | publisher | yes | director mode, photo mode |
| [Reiza forum: free camera in replay](https://forum.reizastudios.com/posts/201203/) | forum | yes | AMS2 free camera keys and limits |
| GTPlanet Project CARS replay threads | forum | **snippet only** (403) | replay length complaints |
| Overtake interview with Renato Simioni | press | **snippet only** (403) | AMS2 replay limits and live track |
| [Forza Motorsport, August 2024 news](https://forza.net/news/motorsport-community-august-2024) | official | yes | Rail Cam, Point of Interest cameras |
| Forza support: FM7 replays | official | **snippet only** (403) | TV-style camera, named moves |
| Forza Horizon 5 drone guides (several sites) | fan guides | **snippet only** (403) | drone stick layout, history |
| [Escapist: Horizon 5 Drone Mode](https://www.escapistmagazine.com/forza-horizon-5-drone-mode-is-brilliant-virtual-tourism/) | press opinion | yes | free roam drone |
| Overtake: Assetto Corsa track cameras tutorial | forum | **snippet only** (403) | `cameras.ini` keys |
| [CamTool on GitHub](https://github.com/tmeedend/camtool) | community tool | yes (README) | keyframed replay cameras, lap ribbon |
| [acreplay-parser on GitHub](https://github.com/abchouhan/acreplay-parser) | community tool | yes (README only) | AC replay holds per-car transforms |
| [iRacing: camera tool](https://support.iracing.com/support/solutions/articles/31000157467) | official | yes | position/aim types, auto zoom, shot range, director |
| [iRacing: camera editing primer (2009)](https://www.iracing.com/camera-editing-primer/) | official blog | yes | random pick among overlapping shots |
| [Traxion: saving iRacing replays](https://traxion.gg/your-guide-to-utilizing-saving-iracing-replays/) | press guide | yes | spooling, cutting a section |
| [Studio 397: camera file](https://docs.studio-397.com/x/iAFDAg) | official docs | yes (partly documented) | rF2 camera types and flags |
| [rFactor 2 VCR format](https://lordp.github.io/rFactor2-VCR-format) | community reverse engineering | yes | time slices and events |
| [BeamNG: replay](https://documentation.beamng.com/getting_started/replay/) | official docs | yes | `.rpl`, limits |
| [BeamNG: path camera](https://documentation.beamng.com/tutorials/camera/path_cam/) | official docs | yes (page says it is incomplete) | camera path markers on the replay clock |
| [GTABase: Rockstar Editor](https://www.gtabase.com/grand-theft-auto-v/rockstar-editor/) | fan guide | yes | Action Replay, markers, camera modes |
| Rockstar Editor free-camera range | mod pages | **snippet only** | the leash exists |
| DiRT Rally 2.0 replay cameras | forum, mod page | **snippet only** | no native free camera |
| [Wikipedia: Burnout Paradise](https://en.wikipedia.org/wiki/Burnout_Paradise) | encyclopedia | yes | no replay described |
| [Sports Video Group: F1 Miami 2023](https://www.sportsvideo.org/2023/05/05/f1-miami-grand-prix-with-interest-at-all-time-high-in-u-s-formula-1s-broadcast-media-team-puts-the-pedal-the-metal/) | trade press | yes | broadcast camera counts |
| [Shawn Hargreaves: MotoGP replays](https://www.shawnhargreaves.com/blog/motogp-replays.html) | developer blog | yes | inputs versus state, keyframes, determinism |
| [Glenn Fiedler: Snapshot Compression](https://www.gafferongames.com/post/snapshot_compression/) | developer article | yes | quantisation, linear interpolation, deltas |
| [GDC Vault: Wesley, rewindable instant replay (2013)](https://gdcvault.com/play/1017769/Implementing-a-Rewindable-Instant-Replay) | talk page | page yes, **talk not watched** | state-recording rewind buffers exist as practice |
| [GDC Vault: Orwig, Overwatch replay technology (2017)](https://gdcvault.com/play/1024053/Replay-Technology-in-Overwatch-Kill) | talk page | page yes, **talk not watched** | existence only |
| [boxcars docs](https://docs.rs/boxcars) | community parser | yes | Rocket League keyframes, patch breakage |
| [Unity Cinemachine: Group Framing](https://docs.unity3d.com/Packages/com.unity.cinemachine@3.1/manual/CinemachineGroupFraming.html) | engine docs | yes | "screen share" framing by zoom or dolly as common practice |
| [Wikipedia: centripetal Catmull-Rom spline](https://en.wikipedia.org/wiki/Centripetal_Catmull%E2%80%93Rom_spline) | encyclopedia | yes | knot spacing, no cusps |
| T. Lowe, "Critically Damped Ease-In/Ease-Out Smoothing", *Game Programming Gems 4* | book | **not opened** (cited by the presentation page) | the spring step form |
| Swish source files linked in the text | code | yes, 2026-11-26 | what exists |

## 7. Not verified / gaps

- **Gran Turismo's replay file.** No source on its contents or on why it is small. The "inputs plus
  deterministic physics" explanation is a common belief I could not source. No Polyphony talk on replays found.
- **GT7 manual.** The pages did not render for my tool. GT7's exact replay camera names are unconfirmed.
- **Project CARS and AMS2 replay limits, ACC's 1 h 15 min cap, FM7 camera names, Horizon drone controls,
  Assetto Corsa `cameras.ini` keys, the Rockstar free-camera range, DiRT Rally 2.0.** All from search snippets
  of pages that refused the fetch. Treat as Community until someone opens them.
- **Forza Horizon drone:** whether the world keeps simulating and whether there is a tether was not found.
- **Both GDC talks** are cited from their abstract pages only. *Game Programming Gems* was not opened.
- **Broadcast lenses and camera placement rules:** only camera counts were sourced. The "one camera per
  190 m" figure divides a count by a circuit length I did not source in this session.
- **Film grammar** (the 30° rule, minimum shot lengths, the 180° line): conventions, no source opened.
- **Swish code not checked:** whether culling, shadows and the treadmill tolerate a camera 350 m from the
  player; whether the DoF pass's linear ramp can match the thin-lens formula; the exact gantry, lamp and deck
  position data in the dressing code; the key map for conflicts; Project CARS 1 and 3 specifically.
- **All sizes and day counts** are arithmetic or estimates. Nothing here has been built or measured.

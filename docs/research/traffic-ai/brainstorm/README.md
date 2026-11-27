---
written: 2026-11-26
status: brainstorm (AI-assisted reasoning, nothing here is built or tested)
---

# Brainstorm: ideas that make Swish traffic feel alive

> **Largely AI-generated (Claude), owner review pending.** This page is design reasoning, not research. Each
> statement carries one of three labels: **Fact** (a source in this folder backs it), **Community** (players
> report it, see [community/](../community/README.md)), **Reasoning** (my own argument, untested). Every number
> without a label is a starting value to tune, not a measurement.
> Build order and effort live in [roadmap/](../roadmap/README.md). Film-style use of these ideas lives in
> [cinematic/](../cinematic/README.md).

## 1. In plain words

The base plan gives every car two small rules: keep a gap (IDM) and change lanes when it pays (MOBIL). That
makes traffic that is *correct*. It does not yet make traffic that feels like *people*. People signal late, miss
you in the blind spot, hesitate, get angry, and remember what you did. Police do not know where you are; they
guess, search and talk to each other.

The nine ideas below add those human parts. They share one trick: **the game knows everything, so we make the
drivers know less.** A driver who cannot see you in the mirror, or who reacts one second late, looks far more
real than a driver with perfect knowledge. It also costs almost nothing, because "knowing less" is a few
comparisons per car.

- **Ideas 1 to 3** make ordinary traffic look human.
- **Ideas 4 to 6** make drivers and police react to *you*.
- **Idea 7** is a ruler: a score that says if the traffic looks real, with no screenshots.
- **Ideas 8 and 9** stage the film moments.

## 2. The ranked list

Rank = how much the player sees, divided by how much it costs to build and how risky it is (**Reasoning**).

| # | Idea | What the player sees | CPU per car | First step | Plan step |
|---|---|---|---|---|---|
| 1 | [Human motion](#idea-1-human-motion-signals-hesitation-late-merges) | blinkers 2-3 s before a move, cars that hesitate, drift a little, merge late | about 10 extra operations per tick | blinker + delay before the lane change | T2 |
| 2 | [A realism score](#idea-7-a-realism-score-that-runs-headless-on-arch) | nothing directly; it stops the traffic from getting worse | zero in game (offline test) | log headway and speed from a 5-minute headless run | R4 |
| 3 | [Blind spots and reaction delay](#idea-2-blind-spots-mirrors-and-reaction-delay) | a car starts to move into you, then jerks back; trucks never see you alongside | 1 cone test + 1 delayed read | "sees player" flag from two cones | T2 |
| 4 | [Predicting the player](#idea-3-predicting-the-player) | cars clear the lane *before* you arrive; police cut you off at the ramp | 1 short forecast, shared by all cars | forecast lane and arrival time, draw it in the debug view | T2, P1 |
| 5 | [Police memory](#idea-5-police-memory-and-search) | cops go where they last saw you, fan out, and the helicopter finds you again | 1 belief update, shared | last-known-position marker that grows | P2 |
| 6 | [Road rage with safety caps](#idea-4-road-rage-with-safety-caps) | flashing, honking, a brake check, a short chase | 1 integrator + a state | anger meter in the debug view | T2, T3 |
| 7 | [Brake-light ripple and jam waves](#idea-6-brake-light-ripples-and-jam-waves) | a wave of red lights rolls toward you at dusk | zero extra (IDM already does it) | brake light on when IDM brakes harder than 1 m/s² | T1 |
| 8 | [Drama director](#idea-8-a-drama-director) | a gap closes just as you reach it; a truck pulls out during a chase | 1 scheduler, not per car | score the "tension" each second, log it | after T2 |
| 9 | [Witnesses and radio](#idea-9-witnesses-and-the-police-radio) | a driver you cut off "calls it in"; cops arrive from the direction that makes sense | per event only | provoked car raises heat after 10 s | P2 |

The sections below follow the order of the plan (traffic first, police later), not the rank.

---

## Idea 1: human motion (signals, hesitation, late merges)

**What the player sees.** A car's blinker comes on. Two or three seconds later it starts to move. Sometimes it
changes its mind. Cars wander a few centimetres in the lane. On a ramp, some cars merge at once and some run to
the end of the lane and squeeze in.

**Mechanism.**
- **Signal before the move (Reasoning).** MOBIL says "go". Do not start the lateral move. Start a timer
  $t_\text{sig} \sim \mathcal U(1.5, 3.5)$ s and switch the indicator on. When the timer ends, run the MOBIL
  safety test again. If it still passes, move. If not, cancel and switch the indicator off after 1 s. An
  aggressive persona uses $t_\text{sig} \sim \mathcal U(0, 0.8)$ s, and with probability 0.4 no signal at all.
- **Hesitation (Reasoning).** During the first third of the lateral move the car may abort if the new follower's
  required braking passes $b_\text{safe}$. The lateral offset blends back with the same minimum-jerk curve.
  This single rule makes the "starts to come over, then jerks back" motion.
- **Lane wander (Fact for the model, Reasoning for the use).** An Ornstein-Uhlenbeck process on the lateral
  offset, $\mathrm d d = -\theta\, d\,\mathrm dt + \sigma\,\mathrm dW$, with $\theta \approx 0.5$ s⁻¹ and
  $\sigma \approx 0.08$ m·s^-1/2 for a calm driver. It gives a stationary spread of
  $\sigma/\sqrt{2\theta} \approx 0.08$ m. [foundations/](../foundations/README.md) section 1.5 already asks for
  the same wander on $T$ and $v_0$.
- **Late merge (Reasoning).** Each merging car draws a "merge point" as a fraction of the acceleration lane:
  early $\mathcal U(0.2, 0.5)$, late $\mathcal U(0.7, 0.95)$. Before that point its MOBIL threshold is high;
  after it the threshold drops and its politeness goes to zero. The end of the lane is still a standing leader,
  so the car stops rather than crashes.
- **Speed that breathes (Reasoning).** Multiply $v_0$ by a slow OU factor (time constant 30 s, spread 3 %).
  Without it, every car in free flow holds an exact speed, which looks like cruise control.

**Cost.** One timer, one random draw per decision, and two OU updates per tick: about 10 floating-point
operations per car per tick. Nothing to measure.

**Swish systems.** The mood and signal states are states in `swish::fsm`
([Fsm.h](../../../../src/utils/fsm/Fsm.h)). **Turn signals do not exist yet:**
[CarLights.h](../../../../src/scene/Entity/CarLights.h) has headlight, tail and brake anchors and a
`CarLightState` with those three values only. The indicator needs two new fields (left, right) and an amber
emissive pulse at about 1.5 Hz; the function that builds the lights is already a pure function of the anchors
and the car's matrix, so it can be called per car. Lateral offset lives in the NPC's road coordinates, so the
treadmill and origin rebase never see it. `CorridorNetwork::place()` returns a pose in the right-hand lane only
today, so T1 must add a lane index and lateral offset to it first.

**Risks.**
- Too much wander reads as drunk. Clamp the offset to ±0.35 m.
- Signals need a visible lamp. With the Porsche as the only model, the amber lamp must be bright enough to read
  at 100 m at night and by day. Check both.
- Abort logic can loop (start, abort, start). Add a 4 s cool-off after an abort.

**First step (1-2 days).** After T1 has MOBIL: add `t_sig`, a `Signalling` state, and the re-check. Unit test:
with a follower closing at 10 m/s, the car signals, then cancels. In the app: count how many of ten lane
changes you could predict from the blinker.

---

## Idea 2: blind spots, mirrors and reaction delay

**What the player sees.** Sit beside a car's rear quarter and it may start to move into you. Sit beside a truck
and it will. Flash past a distracted driver and their brake lights come on a full second late.

**Mechanism.** The NPC does not read the player's true state. It reads a **perceived** state built from three
gates (**Reasoning**, modelled on how people drive; the reaction-time numbers are **Fact** from
[foundations/](../foundations/README.md) section 2.2).

1. **Field of view.** The player is visible to the NPC if they are inside the forward cone (half-angle about
   60°, range 150 m), or inside a mirror zone. Mirror zones are three narrow rear cones: centre mirror (half-angle
   10°, range 80 m, blocked by any car directly behind), left and right door mirrors (each about 15° wide, aimed
   back and slightly out). What is left over on each side is the **blind spot**: a wedge from the door mirror
   edge to the driver's shoulder line, about 1 to 5 m behind the driver's seat, one lane out. A truck's blind
   spots are longer (the whole trailer length on the right side) and include 6 m directly in front.

   With the player at $(x, y)$ in the NPC's frame ($x$ forward, $y$ left), each cone is one test:

   $$\text{in cone} \iff r < R \;\text{ and }\; |\operatorname{atan2}(y - y_c,\, x - x_c) - \phi_c| < \alpha_c$$

   In practice use the dot-product form, with no `atan2`.

2. **Attention.** Mirrors only work when the driver looks. Each NPC glances at a mirror at a Poisson rate
   $\lambda_\text{glance}$ (calm 0.25 s⁻¹, distracted 0.05 s⁻¹). Before a lane change a calm driver always
   checks; a shoulder check (which covers the blind spot) happens with probability $p_\text{shoulder}$: calm
   0.8, aggressive 0.5, distracted 0.2, truck 0 (it cannot). The perceived state of a car in a mirror zone is
   the state at the **last glance**, not now.

3. **Reaction delay.** What the driver sees is used $\tau_r$ seconds late. Draw $\tau_r$ per driver at spawn:
   log-normal with median 1.1 s for brake lights and unexpected events, clamped to $[0.6, 2.5]$ s. The distracted
   persona uses 1.5-2.0 s. Implementation: the ring buffer already planned in foundations 2.2 (20 samples at
   10 Hz, 160 bytes per NPC). The NPC reads the sample from $\tau_r$ ago.

MOBIL then runs on the perceived world. If the player is unseen, MOBIL's "new follower" slot is empty and the
safety test passes. The car signals and starts to move. The **hesitation rule** from idea 1 is the safety net:
once the lateral move starts, a proximity check on *true* positions (the "the other driver honks and I flinch"
moment) aborts it if the gap is under 0.5 m laterally. That is where the jerk-back comes from.

**Cost.** Four dot products and one delayed read per NPC near the player. Only cars within 80 m of the player
need it; the rest keep perfect knowledge of each other (nobody watches two far cars closely). About 30
operations per near car per tick.

**Swish systems.** Pure functions in `utils/` (a `ViewCone` test and a ring buffer), called from the traffic
update between "localize" and "MOBIL". The same cone test is reused for police sight in P2. No renderer change.
A debug overlay draws the cones on the minimap ([HudOverlayPass.cpp](../../../../src/renderer/Passes/HudOverlayPass.cpp), debug only).

**Risks.**
- The player cannot tell a blind-spot cut-in from a bug unless the car shows intent. The blinker (idea 1) and a
  late jerk-back are what make it read as human. Build idea 1 first.
- Too many cut-ins are annoying. Cap blind-spot moves to one per 20 s near the player, and never during the
  first 60 s of a session.
- Perceived state must never feed IDM's emergency braking. Keep a true-state floor: if the true gap is under
  2 m, brake at the maximum.

**First step (1-2 days).** A `sees_player()` flag from the forward cone and two mirror cones, shown as a
coloured dot over each near car in the debug view. No behaviour change yet. Drive alongside cars and check the
dot goes dark where a real blind spot would be.

---

## Idea 3: predicting the player

**What the player sees.** Cars two hundred metres ahead begin to clear the left lane before you get there, as
real drivers do when they see fast headlights. A police car does not follow your tail; it takes the next ramp
and is waiting where you were going.

**Mechanism.** One forecast of the player, computed once per tick and shared by everyone who can see the player.

- **Along the road (Fact for the kinematics).** In road coordinates the forecast is one line:

  $$s(t) = s_0 + v\,t + \tfrac12 a\,t^2,\qquad t \in [0, T_h],\quad T_h = 4\text{-}6\ \text{s}$$

  with $v$ and $a$ taken from a filtered estimate, not the player's inputs. An alpha-beta filter on observed
  positions is enough (the pursuit page already proposes it).

- **Off the road (Fact, the CTRA model).** When the car is sliding or off the lane, use constant turn rate and
  acceleration. With heading $\theta$, yaw rate $\omega \ne 0$, speed $v$, acceleration $a$:

  $$x(t) = x_0 + \frac{(v + a t)\sin(\theta + \omega t) - v\sin\theta}{\omega} + \frac{a\,[\cos(\theta + \omega t) - \cos\theta]}{\omega^2}$$

  $$y(t) = y_0 - \frac{(v + a t)\cos(\theta + \omega t) - v\cos\theta}{\omega} + \frac{a\,[\sin(\theta + \omega t) - \sin\theta]}{\omega^2}$$

  (differentiate to check: $\dot x = (v + a t)\cos(\theta + \omega t)$). For $|\omega| < 10^{-3}$ fall back to
  the straight-line form. Clamp $v + a t \ge 0$.

- **Which lane (Reasoning, in the spirit of multi-hypothesis predictors such as MultiPath, see
  [autonomy/](../autonomy/README.md)).** Keep a small set of hypotheses with probabilities that sum to 1: keep
  lane, move left, move right, take the next exit. Score each from the lateral offset $d$ (in lane widths) and
  lateral speed $\dot d$:

  $$w_\text{keep} = e^{b},\quad w_\text{left} = e^{\,k_d d + k_v \dot d},\quad w_\text{right} = e^{-k_d d - k_v \dot d},\qquad P_i = \frac{w_i}{\sum_j w_j}$$

  with $d$ positive to the left, a keep-lane bias $b \approx 3$ (so a centred car reads about 90 % "keep"),
  $k_d \approx 8$ and $k_v \approx 6$ s. A lane that does not exist gets weight 0. In the right lane within
  about 400 m of an exit, "right" is replaced by "takes the exit", with extra weight for slowing down. Smooth
  the probabilities with a 0.3 s filter so they
  do not flicker.

- **How drivers use it (Reasoning).** A calm NPC ahead in a lane with $P(\text{that lane}) > 0.5$ and a
  time-to-arrival under 6 s raises its keep-right bias: the "move over" behaviour, now triggered by the forecast
  and not by the gap. A blocked NPC that is about to pull out checks the forecast, not the present gap, so it
  waits for you to pass.
- **How police use it (Reasoning).** The dispatcher sends units to the network node the player reaches first
  under the most likely hypothesis, plus one unit on the second most likely (usually the next exit). A unit in
  the terminal phase aims at $s(t^*)$ where $t^*$ solves the intercept quadratic in the pursuit page.

**Cost.** One forecast for the whole world: about 200 operations per tick. Each NPC that uses it does one lookup.

**Swish systems.** Lane and exit geometry from `CorridorNetwork` ([CorridorNetwork.h](../../../../src/scene/Corridor/CorridorNetwork.h));
the player's station from [CorridorDriver.h](../../../../src/scene/Corridor/CorridorDriver.h). The forecast lives
in a small struct owned by the traffic layer. Police read the same struct only while they have sight; otherwise
they read the belief from idea 5.

**Risks.**
- **It can feel like mind reading.** The forecast must only use what a watcher could see: position, speed,
  indicator. Never the steering or pedal input.
- Yielding too early empties the road and removes the fun of weaving. Only personas with politeness above 0.3
  yield, and only when the closing speed is over 10 m/s.
- A wrong forecast is good. Let it be wrong: a feint (signal left, go right) should fool the police unit sent
  to the wrong ramp.

**First step (1-2 days).** Compute the forecast and the four lane probabilities, and draw them in the debug
view as a ghost car 3 s ahead and four bars. No behaviour reads it yet. Drive and see if the bars match what
you were about to do.

---

## Idea 4: road rage with safety caps

**What the player sees.** Tailgate someone for ten seconds and they flash the hazards or tap the brakes. Cut an
aggressive driver off and they sit on your bumper, flashing, for half a minute, then give up.

**Mechanism.** The anger integrator and its states are already designed (**Fact** that the design exists:
[foundations/](../foundations/README.md) 2.3 and the NPC idea page 2.5). This idea adds two things.

- **Frustration from MOBIL (Reasoning).** Anger should also grow without the player. MOBIL already computes how
  much a driver would gain by changing lane. When the gain is large but the move is blocked, that is frustration:

  $$\dot A = -\frac{A}{\tau_A} + k_P\,P(t) + k_F\,\max\big(0,\ \tilde a_c - a_c - \Delta a_\text{th}\big)\cdot[\text{blocked}]$$

  A driver boxed in behind a slow truck for a minute arrives at "annoyed" on their own. Then your cut-in is the
  last straw. This is what makes the rage feel caused, not random.

- **Safety caps (Reasoning).** Rage is only fun if it never becomes a pile-up you did not cause.

  | Cap | Value | Why |
  |---|---|---|
  | Cars in road rage at once | 1 near the player, 2 in the world | more looks like a riot |
  | Brake check deceleration | at most 4 m/s², for at most 0.8 s | the player can always stop from a 0.6 s gap at that rate |
  | Brake check only if | the car *behind the player* has a gap over 1.5 s | no chain collision |
  | Chase length | 30-60 s, then forced cool-down | the plan's number |
  | Chase closing speed | under 5 m/s relative | it tailgates, it does not ram |
  | Cool-off per driver | 120 s after any rage state | no repeat offenders |
  | Rain or night | thresholds 20 % higher | fewer incidents when visibility is poor |

**Cost.** One integrator and one state per NPC within 150 m. About 15 operations per tick.

**Swish systems.** States in `swish::fsm`. Honk and flash need the lights from idea 1 and, later, the audio
layer in [cinematic/](../cinematic/README.md). A chase swaps the NPC's leader to the player (the plan's
mechanism). Contact needs T3 (physics hand-off).

**Risks.**
- **Tone.** Keep it to driving behaviour: flashing, horn, tailgating, a brake tap. No drivers leaving cars, no
  weapons. That is a different game.
- The brake check is the one behaviour that can cause a crash the player blames on the game. Ship it last, and
  behind a setting.
- Without sound, flashing headlights are the only cue. It may be invisible by day; test at noon.

**First step (1-2 days).** The anger value and state as a number over each near car in the debug view, driven by
tailgating only. No reactions yet. Tune $\tau_A$ and $k_P$ until "annoyed" takes about 8 s of tailgating.

---

## Idea 5: police memory and search

**What the player sees.** Break line of sight and the cops do not turn with you. They drive to where you
vanished, slow down, and spread out along the roads you could have taken. If you doubled back, they are looking
the wrong way. The helicopter widens its circle until it finds you.

**Mechanism.**
- **Belief, not truth (Reasoning; games/ section 1 gives the GTA V precedent as Community).** While any unit sees
  the player, the shared belief is the true position. When sight is lost, the belief becomes a set of
  **network positions**: every lane position the player could have reached. Start with the last known position
  and speed. Each second, push the set forward along the network graph at the last seen speed plus a margin:

  $$s_\text{max}(t) = s_\text{LKP} + (v_\text{LKP} + \Delta v)\,t,\qquad s_\text{min}(t) = s_\text{LKP} + \max(0,\ v_\text{LKP} - b\,t)\,t$$

  At each exit the set splits and each branch gets a probability (from idea 3's exit hypothesis at the moment
  sight was lost). This is the growing circle from the existing design, but shaped like the road network, which
  is what lets the player outthink it.
- **Search (Reasoning).** Each free unit takes the branch with the highest unexplored probability, drives it, and
  removes the stretch it can see from the belief. When the total remaining probability falls under 5 %, the
  search ends and the cooldown starts.
- **Radio (Reasoning).** A sighting updates the shared belief after a 1.5 s delay (the time to call it in).
  During that delay only the unit that saw you reacts. The delay is why ducking out of one cop's view just as
  another arrives can work.
- **Helicopter (Reasoning).** A unit with a wide cone looking down: range 600 m, blocked by tunnel and overpass
  volumes ([SkyVisibility.h](../../../../src/utils/light/SkyVisibility.h) already answers "is there sky above
  this point"). It is slow to turn and does not stop you; it only refreshes the belief. In rain or at night its
  range halves.
- **Line of sight** is the CPU segment test from the pursuit page. **Fact:** macOS/MoltenVK has no hardware ray
  tracing and none is needed for a few dozen segment tests.

**Cost.** One belief (a few dozen intervals) updated at 2 Hz. Per unit: one sight test per tick. Well under
0.1 ms for 8 units.

**Swish systems.** `CorridorNetwork` for the graph and exits; the keep-out lots in
[CorridorCity.h](../../../../src/scene/Corridor/CorridorCity.h) as occluders; `SkyVisibility` for the helicopter.
The belief is plain data owned by a dispatcher object in the police layer.

**Risks.**
- On a single expressway the search is boring: you are ahead or behind. It gets interesting only where there are
  exits, service roads and the Queens network. Test P2 at an interchange.
- If the search is too good the chase never ends. The cooldown must win in about 60-90 s when the player is
  really hidden.
- The player must be able to *see* the cops being wrong. Show the last-known-position marker on the map.

**First step (1-2 days, inside P2).** The last-known-position marker and the growing interval on the minimap,
with one unit that drives to it. Hide under an overpass and watch the interval pass you.

---

## Idea 6: brake-light ripples and jam waves

**What the player sees.** At dusk, a wave of red lights rolls back toward you through the traffic before you
feel the slowdown. It is the most "film" image traffic can give, and it is free.

**Mechanism (Fact: IDM produces stop-and-go waves without scripting; the wave speed for the plan's numbers is
about −17 km/h, see the artifact's IDM section).**
- Brake lamp on when IDM's acceleration is under −1 m/s², off above −0.3 m/s² (hysteresis), with a 0.1 s on-ramp
  so it does not flicker.
- Waves need density. The time-of-day density curve (T5) must push the 8 a.m. and 5 p.m. road past the peak of
  the flow curve on some stretches.
- A small "driver lapse" (a random 30 % speed drop at a rate of about one per 4 minutes per car) seeds waves
  where the density is high. The artifact's hero demo already uses this trick.

**Cost.** Nothing new. One comparison per car.

**Swish systems.** `CarLights` per NPC; only the nearest few lamps become real point lights
(`MAX_POINT_LIGHTS = 32` is shared with the street lamps), the rest are emissive and read through bloom.

**Risks.** Emissive brake lights on tier-1 cars (far, merged mesh) need a lamp sprite or they vanish at
distance. That is the distance at which the ripple matters most.

**First step (1-2 days, inside T1).** Brake lamp from IDM acceleration on the first 20 cars. Drive at dusk and
brake-test the car ahead.

---

## Idea 7: a realism score that runs headless on Arch

**What the player sees.** Nothing. This is the test that tells you, after any tuning change, whether the traffic
moved toward real traffic or away from it. Without it, tuning is guesswork by screenshot.

**Mechanism (Fact for the idea: Waymo's Sim Agents challenge scores simulated agents by how likely their
behaviour is under real data, see [autonomy/](../autonomy/README.md); the cheap version here is Reasoning).**

1. Run the traffic sim with no renderer for 10 simulated minutes on a fixed seed, on a fixed stretch.
2. Log, per car per second: speed, acceleration, time headway to the leader, time-to-collision, lane-change
   events.
3. Build a histogram per feature. Compare each to a reference histogram with the Jensen-Shannon divergence
   (base 2, so it is between 0 and 1):

   $$\mathrm{JSD}(P \,\|\, Q) = \tfrac12\,\mathrm{KL}(P \,\|\, M) + \tfrac12\,\mathrm{KL}(Q \,\|\, M),\qquad M = \tfrac12 (P + Q)$$

4. The score is $1 - \text{mean JSD}$ over the features, with hard gates that fail the run outright:

   | Gate | Rule |
   |---|---|
   | Collisions | zero between kinematic cars |
   | Negative speed | never |
   | Time headway under 0.3 s | under 0.1 % of samples |
   | Hard braking (under −6 m/s²) | under 0.1 % of samples |
   | Flow at capacity | 1800-2200 vehicles per hour per lane (the range the docs already cite) |

5. The reference histograms are the output of R4 (fitting to highD and NGSIM). **Only the histograms are stored
   in the repo**, never the raw tracks: highD's licence forbids redistribution
   ([simulators/](../simulators/README.md) section 2.5).

**Cost.** Zero at run time. The headless run should take seconds: the docs estimate about 1 ms per frame for
1000 cars, so 10 minutes of 200 cars at 60 Hz is about 36,000 frames and a few seconds of CPU (**estimate**).

**Swish systems.** A Catch2 test plus a small tool under `tools/`. It needs the traffic update to be callable
with no renderer and a fixed `dt`, which the layering rule (scene code never calls Vulkan) already implies. Runs
on the Arch box with `make test`.

**Risks.**
- German autobahn data is not the LIE. Use it for the *shape* of the distributions, and NGSIM for US headways.
  Treat the score as a trend line, not a pass mark.
- A score invites over-tuning. Keep the gates hard and the score soft.
- Golden-test rule: the reference histograms are goldens. Do not regenerate them to make a change pass.

**First step (1-2 days, right after T1).** The headless run and the log, with only the gates. Add the
histograms and JSD when R4 has reference data.

---

## Idea 8: a drama director

**What the player sees.** The drive has rhythm. A quiet stretch, then a knot of traffic that takes skill, then
open road. A gap you aimed at closes a little. During a chase a truck starts a lane change at the worst moment.
None of it looks staged.

**Mechanism (Reasoning; the idea of a pacing director is well known from other genres, and Burnout's designers
said traffic patterns were tuned for near-misses, see [games/](../games/README.md) section 5).**
- A **tension** value from what the player is doing: speed over the limit, time headway to the car ahead, number
  of cars within 50 m, police heat.
- The director wants tension to follow a slow wave (period 2-4 minutes). When tension has been low for too long,
  it spends from a small budget of **nudges**. Every nudge is something an ordinary driver could have done:

  | Nudge | What it changes | Limit |
  |---|---|---|
  | Spawn a platoon | raise spawn density 500 m ahead, out of view | one per 90 s |
  | Slow truck in the middle lane | pick an existing truck, raise its lane-change incentive | one per 2 min |
  | Late lane change | lower one NPC's MOBIL threshold as the player closes | only if the gap leaves 1.2 s of time headway |
  | Clear road | lower spawn density for 30 s | after any tension peak |

- **The rule that keeps it fair:** a nudge may change *parameters and timing*, never physics, never a spawn in
  view, and never a move that fails the MOBIL safety test on the true state.

**Cost.** One scheduler at 1 Hz.

**Swish systems.** The spawner and the density curve (T5), persona parameters. The same tension value feeds the
camera director and the audio mix in [cinematic/](../cinematic/README.md).

**Risks.**
- Players notice patterns. Randomise the period and never repeat a nudge type twice in a row.
- It can read as rubber-banding for traffic. Keep the budget small and log every nudge so a session can be
  audited.
- Build it only after plain traffic already feels good. A director cannot fix dull traffic.

**First step (1-2 days).** Compute and log tension only. Plot it against a recorded drive and see if the peaks
match the moments you remember.

---

## Idea 9: witnesses and the police radio

**What the player sees.** Nothing happens when you cut someone off on an empty road. Do it in rush hour and, half
a minute later, a patrol car appears from the direction of the nearest ramp, looking for a car like yours.

**Mechanism (Community: GTA V players describe crimes counting only when seen or reported, see
[games/](../games/README.md) section 1; the rest is Reasoning).** An NPC whose anger passed the "annoyed" line
raises a report after 5-15 s. The report carries a position with a 50-100 m error and a direction of travel. It
adds a little heat and seeds the belief from idea 5 with a wide interval. A unit is sent only if heat is already
above zero or the reports pile up (three in two minutes).

**Cost.** Per event only.

**Swish systems.** Anger state (idea 4), the dispatcher (idea 5), heat (P1).

**Risks.** If every honk brings police, the player stops driving hard. Reports should matter only on top of
real offences.

**First step (1-2 days, inside P2).** A provoked car adds a fixed heat amount after 10 s, with a debug line that
says who reported what.

---

## 4. How the ideas plug into the plan

```mermaid
graph LR
    T1[T1 IDM + MOBIL, 20-40 cars] --> I6[6 brake-light ripple]
    T1 --> I7[7 realism score: gates]
    T1 --> T2[T2 personalities + reactions]
    T2 --> I1[1 human motion]
    I1 --> I2[2 blind spots + delay]
    T2 --> I3[3 player forecast]
    T2 --> I4[4 road rage + caps]
    I3 --> I4
    R4[R4 calibrate from highD / NGSIM] --> I7b[7 realism score: histograms]
    I7 --> I7b
    T2 --> T3[T3 physics hand-off]
    T3 --> T4[T4 car models]
    T4 --> T5[T5 density by time of day]
    T5 --> I8[8 drama director]
    I3 --> P1[P1 heat + one cruiser]
    P1 --> P2[P2 sight, search, cooldown]
    I2 --> P2
    P2 --> I5[5 police memory]
    I4 --> I9[9 witnesses + radio]
    I5 --> I9
    I5 --> P3[P3 tactics + helicopter]
```

Shared parts, built once:

| Part | Used by |
|---|---|
| View-cone test | blind spots (2), police sight (P2), helicopter (5) |
| Delayed-state ring buffer | reaction delay (2), distracted persona (T2), radio delay (5) |
| Player forecast | yielding (3), rage chase (4), interception (P1), search branches (5) |
| Tension value | drama director (8), camera director and audio mix (cinematic) |
| Headless traffic run | realism score (7), every traffic unit test, replay recording (cinematic) |

## 4b. What the two research pages changed

Both pages were written in parallel with this one. Their findings that bear on the ideas above:

| Finding | Label | Effect here |
|---|---|---|
| Braking in real rear-end emergencies starts about 0.42 s after the "looming" of the car ahead passes 0.2 s⁻¹ (Markkula and others 2016, in [autonomy/](../autonomy/README.md)) | Fact | Idea 2: for the distracted persona, trigger braking from looming ($\Delta v / s > 0.2$ s⁻¹) plus a short delay, not from a fixed clock. It gives "late, then hard" braking for one divide per tick. |
| highD records about 0.12 lane changes per vehicle-kilometre (autonomy/) | Fact | Idea 7: a first reference number for the lane-change rate before R4 has histograms. |
| Sim Agents composite scores: constant velocity 0.287, best 2023 entry 0.645, real data 0.722 (autonomy/) | Fact | Idea 7: even real data does not score 1. Expect a ceiling well under 1 and judge by trend. |
| GTA VI players were annoyed by NPCs honking and swerving around them while they obeyed a red light ([community/](../community/README.md)) | Community | Idea 4: impatience only when the player is well under the flow speed for several seconds, never for driving at the limit. |
| GTA VI dropped the minimap vision cones for "what the police know" icons (several reviews, community/) | Community | Idea 5: show the player knowledge icons and the last known position; keep cones as a debug overlay. This differs from the copy-the-cones advice in [games/](../games/README.md) section 1. |
| GTA VI traffic still jams itself: boxed-in cars rock back and forth, a stuck truck blocks a road (community/) | Community | A stuck-car watchdog belongs in T1: a car with no progress for 20 s out of view is despawned; in view it waits. |
| GTA V mods already do siren yielding, merging around a blocked lane and line-of-sight police (community/) | Community | Supports the claim that ideas 1, 3 and 5 are small rules on top of a basic traffic brain. |

## 5. Choices for you

| Choice | Option 1 | Option 2 | Recommendation |
|---|---|---|---|
| **A. How wrong may drivers be?** | blind-spot cut-ins can touch the player | they always abort before contact | **2** until T3 (physics hand-off) exists. Contact without physics looks broken. |
| **B. Forecast for yielding** | cars yield from the forecast (early, smooth) | cars yield only from the mirror gap (late, GTA-like) | **1 for calm drivers, 2 for the rest.** The mix is the realism. |
| **C. Brake checks** | on by default | behind a setting, off by default | **Setting, off** until the caps are proven in a 30-minute drive. |
| **D. Drama director** | build it | leave traffic fully systemic | **Build the tension log only** (first step). Decide after seeing the plot. |
| **E. Realism score reference** | highD shape + NGSIM headways | NGSIM only (redistributable) | **1**, storing histograms only. |

## 6. Where the facts come from

This page cites the other pages in this folder and does not add external sources of its own:
[foundations/](../foundations/README.md) (IDM, MOBIL, reaction times, anger model, pursuit maths),
[games/](../games/README.md) (GTA V sight cones, NFS meters, Driver SF, Burnout),
[simulators/](../simulators/README.md) (datasets and licences, CPU budget),
[autonomy/](../autonomy/README.md) (prediction models, the Sim Agents realism metric),
[community/](../community/README.md) (what players report).
The CTRA equations in idea 3 were derived on this page and checked by differentiating; check them once more
against a textbook before coding.

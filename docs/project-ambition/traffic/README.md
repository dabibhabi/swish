# Ambition 1: traffic that feels like GTA

> Largely AI-generated (Claude), 2026-11-27. Back to the [project ambition index](../README.md).
> **Labels used here.** *Fact*: a primary or checked source says it. *Reported*: press repeating someone else.
> *Community*: players' observations. **Guess**: my reasoning about how it probably works; Rockstar has published
> no code and no technical talk on GTA VI. Nothing here is built.

**Five-page picture version:** [traffic-dark.pdf](traffic-dark.pdf) (dark mode, diagrams and code).

This page does not repeat the earlier research. It adds what is new since then and turns it into maths, code
guesses and a build path. Background lives in:
[games survey](../../research/traffic-ai/games/README.md) ·
[what players saw](../../research/traffic-ai/community/README.md) ·
[the maths](../../research/traffic-ai/foundations/README.md) ·
[roadmap](../../research/traffic-ai/roadmap/README.md) ·
[papers](../papers/README.md#1-traffic-gta-style-ambient-cars).

## In plain words

GTA traffic is a stage trick with three parts. **Cars exist only near you**: they appear just out of sight and
vanish when you are far enough away. **Each car follows dots on the road** and obeys a few on/off rules.
**Almost nothing is simulated far away.** GTA VI kept the trick and spent a new console generation on doing
much more of it: narrower roads, far more cars, visible to the horizon, at 30 frames a second.

Swish can do the same on its own engine, and can do the *driving* part better than GTA V did, because the
lane-change maths it plans to use is safe by design where GTA V's was random.

## What is new since the last research round

| Finding | Label | Source |
|---|---|---|
| GTA 3, Vice City and San Andreas spawned cars **70 m ahead where you look and 15 m away where you do not**, and removed them at **90 m in view / 25 m out of view**. Speedrunners clear the road by looking backwards. San Andreas needed about 2 s of looking away. GTA IV used the same code with larger distances | Fact (the developer, Obbe Vermeij, said so; read via press) | [MeinMMO](https://mein-mmo.de/en/there-are-so-many-cars-in-gta-that-rockstar-needs-a-trick-to-manage-the-traffic,1191346) |
| Cars spawn on road nodes; when no node was free, odd things happened | Fact (same source) | same |
| GTA V cars steer toward the **next node** like a magnet. The files do not say when to change lane; the engine picks **at random**. A car knocked off its node swerves hard to get back, even across the oncoming lane | Reported (a YouTuber's dig through the game files, via press) | [Vida Extra](https://www.vidaextra.com/accion/coches-gta-v-no-chocan-contigo-a-proposito-tampoco-se-solucionaria-intermitentes) |
| GTA V junctions run on attributes of the junction nodes, not on the traffic-light props. Every junction shares one cycle, **40 s red and 5 s green**, with no all-red gap, so NPCs hit each other | Reported (same) | same |
| In GTA Online a car can swerve for an object that existed for 10 ms or only on another player's screen | Reported (same) | same |
| The "GTA 6 traffic AI patent" (US 11,071,916) claims a **coarse road graph for route search** and **measured per-car speed tables**. It does not claim a smart-driver system. Road tags include "no wagons" and "river": Red Dead Redemption 2 heritage | Fact (I read the claims and description) | [patent PDF](../papers/traffic/take-two-patent-us11071916-virtual-navigation.pdf) |
| GTA VI: about 1440p internal, 30 fps target on every console, no 60 fps mode. Digital Foundry's reasoning, as reported: 40 fps would cut the frame from 33.3 ms to 25 ms and force cuts to traffic, crowds or physics. Traffic and street lamps run to the horizon | Reported (several outlets on Digital Foundry's 2026-11-18 review; I did not watch it) | [Pure Xbox](https://www.purexbox.com/news/2026/11/three-big-takeaways-from-digital-foundrys-gta-6-analysis-for-xbox-series-xs), [VGTimes](https://vgtimes.com/gaming-news/175004-ray-tracing-realistic-physics-and-30-fps-digital-foundry-takes-a-technical-deep-dive-into-gta-6.html) |
| A far truck drawn skewed into another, snapping right as the player nears. One player calls it a distant-position precision glitch; the poster's theory (traffic slows you so the map can load) was rejected by most replies | Community (one Reddit thread, pasted by the owner) | [reddit-todo.md](../reddit-todo.md), paste 1 |
| GTA V: some roads cap every car's top speed; cars seemed to spawn at junctions timed to hit you | Community (same thread, memory of GTA V) | same |

## How it probably works: maths and code guesses

Everything in this section is a **guess** unless a row above backs it. The code is illustrative C++, not Swish
code and not Rockstar's.

### 1. The spawn bubble

Two distances, one for where you look and one for where you do not. With hysteresis so a car on the edge does
not flicker:

$$
d_\text{spawn} = \begin{cases} 70\ \text{m} & \text{in view} \\ 15\ \text{m} & \text{out of view} \end{cases}
\qquad
d_\text{despawn} = \begin{cases} 90\ \text{m} & \text{in view} \\ 25\ \text{m} & \text{out of view} \end{cases}
$$

Those are the 2001-2004 numbers. A modern game scales them with speed, because a car must appear before you can
reach it. If the player closes on traffic at $\Delta v$ and a spawned car needs $t_\text{min}$ seconds on screen
before it matters, then $d_\text{spawn} \ge \Delta v \, t_\text{min}$. At 100 mph past 65 mph traffic,
$\Delta v = 16$ m/s, so a car 400 m ahead is reached in 25 s. An **oncoming** car closes at 74 m/s and is on you
in 5.4 s, which is why oncoming traffic needs the longest spawn distance.

```cpp
// guess: one pass per frame over candidate road nodes around the player
bool in_view = dot(normalize(node.pos - cam.pos), cam.forward) > cos(cam.half_fov + margin);
float d = distance(node.pos, player.pos);
float d_spawn = in_view ? kSpawnInView : kSpawnHidden;       // far when visible, near when not
if (d > d_spawn && d < d_spawn + kRing && link_count(node) < target(node)) spawn_on(node);
// despawn uses the larger radii, and (San Andreas) a timer: unseen for 2 s before removal
```

### 2. How many cars: density per road, not per circle

The patent counts cars **along the road** so an overpass does not steal the budget of the road under it. A
simple controller does the rest. For each link with length $L$ and target density $\rho^*$ (cars per km per lane):

$$ n^* = \rho^* \, L \, n_\text{lanes}, \qquad \text{spawn if } n < n^*, \quad \text{stop spawning if } n \ge n^* $$

Real-road numbers from the car-following model Swish plans to use (computed today, IDM with $v_0$ = 70 mph,
$T$ = 1.5 s, $s_0$ = 2 m):

| Speed | Gap that drivers settle at | Density | Flow |
|---|---|---|---|
| 30 mph | 22.5 m | 37 cars/km/lane | 1,788 cars/h/lane |
| 60 mph | 62.2 m | 15 cars/km/lane | 1,447 cars/h/lane |
| 65 mph | 89.9 m | 10.6 cars/km/lane | 1,108 cars/h/lane |

So a bubble of 400 m ahead and 150 m behind, on 6 lanes, holds about **33 cars** in free flow (10 per km per
lane), 83 when busy (25) and 149 in a jam (45). That is the whole "traffic to the horizon" budget for the cars
that drive. Anything further is a light, not a car (see 5).

### 3. Driving: chase the next dot

GTA V, as reported: steer at the next node, pick lane changes at random. That explains the famous swerves. A
steering rule of that kind is pure pursuit. With look-ahead distance $\ell$, wheelbase $W$ and angle $\alpha$
between the car's heading and the line to the target point:

$$ \delta = \arctan\!\left(\frac{2 W \sin\alpha}{\ell}\right) $$

When a car is shoved sideways, $\alpha$ jumps and so does $\delta$: the hard swerve back toward its node.

```cpp
// guess at GTA V's ambient driver, per car per tick
Node& target = path[next];                       // a dot on the road
steer = pure_pursuit(car, target.pos, lookahead);
speed = min(node_speed_limit, style & kStopForCars ? gap_limited_speed() : node_speed_limit);
if (rand01() < kLaneChangeChancePerSecond * dt) next_lane = neighbour_lane();   // random, not safety-checked
```

**Where Swish can beat it.** Replace the last two lines with the two models already chosen in the plan:

$$ \dot v = a\left[1 - \left(\frac{v}{v_0}\right)^{4} - \left(\frac{s^*(v,\Delta v)}{s}\right)^{2}\right],
\qquad s^* = s_0 + vT + \frac{v\,\Delta v}{2\sqrt{ab}} $$

and change lane only if the new follower does not have to brake harder than $b_\text{safe}$ **and**

$$ \underbrace{\tilde a_c - a_c}_{\text{my gain}} + p\,\big[\underbrace{(\tilde a_n - a_n) + (\tilde a_o - a_o)}_{\text{others' loss}}\big] > \Delta a_\text{th} $$

($p$ is politeness; a New York cab has a low $p$). No random swerves, and the "cut you off" moments become a
dial, not an accident.

### 4. Junctions: a clock on the node

One shared cycle with a phase per approach. Reported GTA V values: 40 s red, 5 s green, no all-red. Green share
is $5/45 = 11\%$, which is why GTA V junctions back up.

$$ \text{green}(t) = \big[(t + \phi_\text{approach}) \bmod T_\text{cycle}\big] < T_\text{green} $$

A fix costs nothing: add an all-red gap $T_\text{clear}$ so cars already in the box leave before the cross
street goes. Swish's expressway has no junctions today; this matters when ramps meet service roads.

### 5. Far away: lights, not cars

**Guess.** GTA VI's traffic to the horizon cannot be 149 simulated cars per 550 m for kilometres. The cheap
explanation is three tiers:

| Tier | Distance | What it is | Cost |
|---|---|---|---|
| Physical | 0-60 m | full car, same physics as the player | high |
| Kinematic | 60-400 m | a car model sliding along its lane (IDM + MOBIL only) | about 100 operations per car per tick |
| Impostor | 400 m to the horizon | head- and tail-light points moving along the road at lane speed | a few bytes and one sprite each |

The skewed far truck in the Reddit clip fits the impostor tier: a distant object placed with a coarse position
that is corrected when it is promoted to a real car. That is my reading of one clip, not a known fact.

### 6. Routes: search a small graph

*Fact from the patent.* Build a coarse graph from fork nodes only, search that, then expand the route back into
road nodes. For Swish: the LIE alone is about 4,800 nodes at 10 m spacing but only about 120 junction nodes.
A route search touches the 120.

## How Swish makes this real

Swish already has what GTA calls nodes: [`NetPos`](../../../src/scene/Corridor/CorridorNetwork.h) (road, ramp,
distance `s`, lateral offset, side) with `step()` and `place()`. The active plan already names the steps (T1-T5
in [tasks/todo.md](../../../tasks/todo.md)). This page changes none of them. It adds four cheap details.

| Step in the plan | What this page adds | Budget |
|---|---|---|
| **T1** 20-40 kinematic cars, IDM + MOBIL, spawn and despawn on the treadmill | Two spawn radii (in view / hidden) with hysteresis and the 2 s unseen rule. Spawn distance scaled by closing speed; oncoming carriageway gets the longest. Density counted along `s`, per link | 33 cars at free flow; 2,400 car-updates per second at 60 Hz (estimate: well under a millisecond per frame; measure it) |
| **T2** personalities | Rule bits (stops for lights, signals, reckless) beside the IDM numbers; politeness $p$ as the aggression dial | none |
| **T3** hybrid physics | Three tiers, not two: add the **impostor** tier (light points on the road beyond 400 m) | one instanced draw of a few hundred points |
| **T5** density by time of day | Target density per link per time slot, from the table in section 2 | none |
| later | Coarse junction graph for routes; junction clocks with an all-red gap | small |

**Smallest first slice (1-2 days), unchanged from T1 but with the trick visible:** 20 cars on the LIE mainline
with IDM only (no lane changes), the two spawn radii, and a debug overlay that draws the spawn and despawn rings
and colours each car by tier. The test of success: drive at 100 mph for two minutes and never see a car appear
or vanish.

**What to copy, what to avoid.**

- Copy: the two-radius spawn bubble, density per link, rule bits, the coarse graph, the impostor tier.
- Avoid: random lane changes, magnet-to-node recovery (use MOBIL and a bounded steering rate), one shared
  junction clock with no all-red gap.

**MoltenVK and engine limits that matter.** All car drawing goes through the single dynamic-geometry slot today
(the traffic engineer's notes); 30+ cars need instancing or a second slot. Impostor lights are additive points
and must respect the 40 spot-light cap by **not** being lights (emissive sprites only).

## Open questions

- No first-hand read of Digital Foundry's GTA VI review; the frame-time claims are second-hand.
- NPC use of turn signals in GTA VI is a single-source community claim.
- The impostor tier is my guess. A player clip with a debug camera, or a Rockstar talk, would settle it.
- More Reddit evidence is on the owner's list: [reddit-todo.md](../reddit-todo.md), group 1.

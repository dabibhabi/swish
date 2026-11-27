---
status: idea (not a commitment, nothing here is built)
written: 2026-11-26
owner: docs-scribe
---

# NPC traffic AI: a living expressway

> **Idea, not a plan.** Nothing on this page is built or scheduled. Today Swish has exactly one vehicle (the
> player's Porsche) and no NPC traffic. AI-assisted draft; check the facts before you build on them.
> Back to the [nice-to-have index](../README.md).

## 1. In plain words

The LIE and the Queens roads fill up with other cars. They keep their lanes, keep a safe gap, slow down
in a queue and speed up when it clears. Each driver has a personality: a calm commuter, an aggressive driver who
tailgates and cuts in, a distracted one who drifts and brakes late, a slow truck that stays right. They notice
you: if you come up fast behind them, polite drivers move right; an angry one brake-checks you, flashes the
lights, honks and follows you. Cars join from on-ramps and leave at exits, so the road feels like the real
expressway at 8 a.m., not an empty test track. Everything else on the wish list (police, crashes, spray from
other cars) builds on this.

## 2. How it works (rigor)

### 2.1 Where an NPC lives: road coordinates, not world coordinates

Store each NPC in **road (Frenet) coordinates** on the network that already exists:

| Field | Meaning | Reuses |
|---|---|---|
| `piece` | road id + carriageway, or ramp id | `NetPos` in [CorridorNetwork.h](../../../src/scene/Corridor/CorridorNetwork.h) |
| `s` (double, m) | arc length along the piece | the same station the [CorridorDriver](../../../src/scene/Corridor/CorridorDriver.h) uses |
| `lane`, `d` (m) | target lane, lateral offset from the lane centre | lane counts per road asset |
| `v`, `a` (m/s, m/s²) | speed, acceleration (SI) | `util::units` at the WU boundary |
| `persona`, `mood` | parameters and state (sections 2.4, 2.5) | `swish::fsm` ([Fsm.h](../../../src/utils/fsm/Fsm.h)) |

The world pose is computed only at draw time, from the alignment the player already drives on. That avoids the
**render-frame vs true-frame trap** in the [traffic-system skill](../../../.claude/skills/traffic/traffic-system/SKILL.md) §3: the
AI never sees the origin rebase, and the conversion adds the origin offset in `double` before the float matrix.
Neighbour search is a per-lane array sorted by `s`, so the leader and follower are found with a binary search.

### 2.2 Longitudinal: the Intelligent Driver Model (IDM)

$$\dot v = a\left[1-\left(\frac{v}{v_0}\right)^{\delta}-\left(\frac{s^*(v,\Delta v)}{s}\right)^{2}\right],\qquad
s^*(v,\Delta v)=s_0+vT+\frac{v\,\Delta v}{2\sqrt{ab}}$$

with gap $s$ to the leader's rear bumper, approach rate $\Delta v = v - v_\text{lead}$, desired speed $v_0$,
time headway $T$, jam gap $s_0$, comfortable acceleration $a$, comfortable braking $b$, and $\delta = 4$. IDM is
collision-free for sensible parameters and gives real stop-and-go waves without scripting them. A lane end (the
end of an acceleration lane, a work-zone taper from [CorridorWorkZone.h](../../../src/scene/Corridor/CorridorWorkZone.h))
is a standing virtual leader at the taper point, as Treiber and Kesting do in their book.

Integrate with the "ballistic" update (constant $\dot v$ per step, clamp $v \ge 0$), not plain Euler, so a
hard brake cannot make the speed go negative. The step is the frame `dt`, capped at 0.1 s.

### 2.3 Lateral: MOBIL lane changes

A driver $c$ in its lane, with old follower $o$ and prospective new follower $n$, changes lane when

$$\underbrace{\tilde a_c - a_c}_{\text{own gain}} + p\Big[(\tilde a_n - a_n) + (\tilde a_o - a_o)\Big] > \Delta a_\text{th} + a_\text{bias}
\qquad\text{and}\qquad \tilde a_n \ge -b_\text{safe}$$

where $\tilde a$ is the IDM acceleration after the change, $p$ is politeness (0 = selfish, 1 = altruistic),
$\Delta a_\text{th}$ is a switching threshold that stops dithering, and $b_\text{safe}$ is the most braking a
change may force on the new follower. The asymmetric "keep right except to pass" rule (New York law) is the
$a_\text{bias}$ term from the MOBIL paper: positive for a change to the left, negative to the right.

The lateral move is a **minimum-jerk** blend over $T_\text{lc} \approx 3\text{–}6$ s, $\tau = t/T_\text{lc}$:

$$d(\tau) = d_0 + (d_1-d_0)\,(10\tau^3 - 15\tau^4 + 6\tau^5)$$

and the yaw is the road heading plus $\arctan(\partial d/\partial s)$. That is enough to look right. It is a
kinematic car, not the player's dynamic bicycle model (see Choice A).

### 2.4 Personalities are parameter sets

| Persona | $v_0$ (x limit) | $T$ (s) | $a$ / $b$ (m/s²) | $p$ | $\Delta a_\text{th}$ | Extra |
|---|---|---|---|---|---|---|
| Calm commuter | 1.0-1.1 | 1.5 | 1.2 / 2.0 | 0.5 | 0.2 | keeps right |
| Aggressive | 1.25-1.4 | 0.8 | 2.5 / 3.5 | 0.0 | 0.05 | weaves, tailgates, can enter road rage |
| Distracted | 0.9-1.05 | 1.8 | 1.0 / 2.0 | 0.3 | 0.3 | reaction delay $\tau_r$ 1-2 s, lateral drift |
| Truck (16 m) | 0.85 | 2.0 | 0.5 / 1.5 | 0.5 | 0.3 | right two lanes only, wide spray later |

Per-car jitter (a seeded hash of the car id) spreads every value by ±10 % so no two cars match. The distracted
drift is an Ornstein-Uhlenbeck process, $\mathrm d d = -\theta d\,\mathrm dt + \sigma\,\mathrm dW$, which wanders
and returns. Its late braking is IDM fed the leader state from $\tau_r$ seconds ago (a small ring buffer).

### 2.5 Reacting to the player

Each NPC near the player keeps a **provocation** signal and an **anger** level as a leaky integrator:

$$\dot A = -\frac{A}{\tau_A} + k \cdot P(t),\qquad
P = w_1\,[\text{closing speed}] + w_2\,[\text{time gap} < 0.6\,\text{s}] + w_3\,[\text{cut-in}] + w_4\,[\text{near miss}]$$

```mermaid
stateDiagram-v2
    [*] --> Cruise
    Cruise --> Following: leader within IDM range
    Following --> Cruise: gap opens
    Cruise --> LaneChange: MOBIL says go
    Following --> LaneChange: MOBIL says go
    LaneChange --> Cruise: tau = 1
    Cruise --> Yield: player closing fast in my lane
    Yield --> LaneChange: a_bias pushes right
    Following --> Annoyed: A > A1
    Annoyed --> Following: A decays below A0
    Annoyed --> RoadRage: A > A2 (aggressive persona only)
    RoadRage --> Cooling: player gone or timer
    Cooling --> Cruise: A < A0
```

| Reaction | Who | Mechanism |
|---|---|---|
| Move right / yield | calm, truck | raise $a_\text{bias}$ toward the right while the player closes faster than 10 m/s |
| Flash lights, honk | annoyed | emissive pulse on headlights ([CarLights.h](../../../src/scene/Entity/CarLights.h)), sound event later |
| Brake check | road rage | short $-4$ m/s² pulse while the player's gap is under 0.6 s |
| Tailgate, chase | road rage | leader := player, $T \to 0.5$ s, $v_0 \to 1.5\,v_\text{lim}$, for at most 30-60 s |
| Late, nervous change | distracted | MOBIL with $\Delta a_\text{th}$ low after a near miss |

Hysteresis ($A_0 < A_1 < A_2$) stops flicker between states.

### 2.6 Ramps and merging

On-ramps are the N2a free-path ramps (`NetRamp`, arc length `u`). A merging NPC uses MOBIL with a high
politeness for the mainline follower and a hard deadline: the end of the acceleration lane is a standing leader,
so IDM brakes it to a stop if no gap ever opens (realistic). Mainline drivers near a merge get a small
courtesy term: they slow by up to $0.5$ m/s² if that lets the merger in (Treiber and Kesting call this a
cooperative merge). Exiting NPCs pick an exit at spawn and move right in time: the target lane cost grows as
$1/(s_\text{exit} - s)$.

### 2.7 The simulation bubble (LOD) on the corridor

| Tier | Distance from player | Simulated | Drawn |
|---|---|---|---|
| 0 | 0-300 m | full IDM + MOBIL + mood, 60 Hz | full car, CSM cascade 0 shadow, lamps as lights |
| 1 | 300 m to the far plane (about 2.4 km) | IDM + MOBIL at 10 Hz | merged low-detail mesh, no shadow, lamp sprites |
| 2 | beyond | not simulated: a density per lane per km | nothing |

Spawn on the bubble edge **outside the frustum**, behind the player for faster traffic and ahead for slower,
only where the gap passes the IDM safe gap. Despawn past the rear edge. The population comes from a target
density $\rho(t_\text{day})$ (rush-hour curve tied to [TimeOfDay.h](../../../src/scene/TimeOfDay/TimeOfDay.h)) so a
slow player cannot pile up a queue. Cars live in a fixed pool with a free list (the planned "traffic pool" row
in [DESIGN_PATTERNS.md](../../DESIGN_PATTERNS.md)).

```mermaid
graph LR
    D[density by time of day] --> S[spawner: bubble edge, off-screen, safe gap]
    S --> P[pool of NPC states, road coords]
    P --> B[behaviour: IDM, MOBIL, mood FSM]
    B --> P
    P --> W[pose: alignment + origin offset, double]
    W --> DC[DrawCall list, Path A, same GLB]
    DC --> R[Renderer dynamic geometry]
    P --> X[despawn past rear edge]
```

### 2.8 Rendering and budgets

- **Path A** from the traffic-system skill: every NPC reuses the Porsche GLB's index ranges with its own
  `model` matrix and a `dc.color` repaint. Zero renderer changes for the first slice.
- Draw calls grow as $N_\text{cars} \times N_\text{submeshes} \times (1 + N_\text{cascades})$. Merge tier-1
  cars to one submesh and keep them out of the shadow cascades.
- Give NPC draws real `boundsCenter` / `boundsRadius` (the player's `-1` means "never cull").
- `MAX_POINT_LIGHTS = 32` ([SceneTypes.h](../../../src/scene/SceneTypes.h)) is shared with the street lamps: only the
  nearest few NPC lamps become lights, the rest are emissive only.
- CPU target: 200 agents at 0.3 ms per frame (sorted lanes, $O(n \log n)$). GPU: measure with the cull readout.
- MoltenVK: nothing special for Path A. True instancing (Path C) needs a per-instance matrix buffer and a new
  vertex input. Do it only past 30-50 cars, and measure first.

### 2.9 Sources

- M. Treiber, A. Hennecke, D. Helbing, "Congested traffic states in empirical observations and microscopic
  simulations", *Physical Review E* 62 (2000): the IDM.
- M. Treiber, A. Kesting, *Traffic Flow Dynamics: Data, Models and Simulation*, Springer (2013): IDM, MOBIL,
  ballistic update, merges, lane ends.
- A. Kesting, M. Treiber, D. Helbing, "General lane-changing model MOBIL for car-following models",
  *Transportation Research Record* 1999 (2007): MOBIL and the asymmetric bias.
- T. Flash, N. Hogan, "The coordination of arm movements", *Journal of Neuroscience* 5 (1985): minimum-jerk profile.
- Phase 3 already names SUMO / TraCI for offline traffic ([phase-3-osm-lie-corridor.md](../../phase-3-osm-lie-corridor.md)).

## 3. Choices for you

| Choice | Option 1 | Option 2 | Recommendation |
|---|---|---|---|
| **A. NPC motion** | kinematic agents in road coords (IDM + minimum-jerk lateral) | full `CarEntity` physics per NPC | **1.** Cheap and stable. Switch one car to physics only for a crash (see [damage-and-physics](../damage-and-physics/README.md)). |
| **B. Population** | bubble with tiers (above) | simulate the whole 30 mi all the time | **1.** Tier 2 as a density number is enough until police need to "call in" far units. |
| **C. Brain** | in-engine IDM / MOBIL in a pure header ([Longitudinal.h](../../../src/scene/Entity/Longitudinal.h) pattern) | SUMO over TraCI as a side process | **1** at runtime. Use SUMO offline to calibrate densities and check the model. |
| **D. Look** | Porsche GLB repainted (Path A) | a few new car models (Path B) | **A first.** CURRENT.md lists "a second model before Path A" as a non-goal. |

**Smallest first step (1-2 days):** 20 repainted Porsches on the LIE eastbound, IDM only (no lane changes),
spawned behind and ahead off-screen, stored in road coordinates, despawned behind. Drive past a rebase to prove
they do not jump. Add MOBIL next. It already looks like traffic.

---
status: idea (not a commitment, nothing here is built)
written: 2026-11-26
owner: docs-scribe
---

# Police pursuit: Need for Speed on the LIE

> **Idea, not a plan.** Nothing on this page is built or scheduled. It needs the
> [NPC traffic](../npc-traffic-ai/README.md) layer first. AI-assisted draft; check the facts before you build on them.
> Back to the [nice-to-have index](../README.md).

## 1. In plain words

Drive at 120 mph past a speed trap on a gantry and a patrol car pulls out of the median turnaround, lights on.
A heat meter climbs. Keep running and more units join: they work the radio, set a rolling roadblock ahead, try to
box you in against the barrier, and at high heat they lay spike strips at the next ramp and a helicopter lights
you up. Lose them by breaking line of sight: dive under an overpass, take a ramp at the last second, slip into
the Queens-Midtown Tunnel, or hide in a city block. Then a cooldown runs while they search the area where they
last saw you. The cops must feel smart and fair: they drive by the same physics you do and never teleport.

## 2. How it works (rigor)

### 2.1 Heat as a leaky integrator

$$\dot H = -\lambda(\text{seen})\,H + \sum_i w_i\,e_i(t),\qquad
\lambda = \begin{cases} 0 & \text{police see you} \\ 1/\tau_\text{cool} & \text{they do not} \end{cases}$$

Events $e_i$ (impulses or rates): speeding over the radar ($w \propto v - v_\text{lim}$), ramming a cop, a
wrong-way stretch, a PIT that worked, a busted roadblock. The **heat level** is $H$ quantised with hysteresis
(up at $H_k$, down at $0.8H_k$) and picks the unit count and the tactics allowed:

| Level | Units | Tactics unlocked |
|---|---|---|
| 1 | 1-2 patrol | follow, pull-over attempt |
| 2 | 3 | box-in, rolling roadblock |
| 3 | 4-5 | PIT, roadblock at ramps |
| 4 | 6 + helicopter | spike strips |
| 5 | 8, heavy SUVs | all, coordinated |

### 2.2 Detection: who knows where you are

- **Line of sight.** A cop sees the player inside a view cone (about 120°) and range (300 m by day, less in rain
  or fog), if the segment between them is clear. There is **no hardware ray tracing on MoltenVK**, and none is
  needed: the test is a CPU segment test against coarse occluders on a uniform grid: city-block lots
  ([CorridorCity.h](../../../src/scene/Corridor/CorridorCity.h) keep-outs), overpass decks, tunnel and viaduct volumes,
  and big trucks. A few dozen tests per frame.
- **Speed radar.** Fixed units on sign gantries and overpasses (the D3 / D4 structures exist): a trigger when
  the player passes at $v > v_\text{lim} + \epsilon$.
- **Reports.** NPC drivers who were provoked (anger state in the traffic layer) "call it in" after 5-15 s, with
  a position error of 50-100 m.
- **Dispatcher** keeps a **last known position** (LKP) $\mathbf p_\text{LKP}$ on the network and an uncertainty
  radius that grows while the player is unseen: $r(t) = r_0 + v_\text{est}\,t$. Search units go to network nodes
  inside that radius.

### 2.3 Steering a pursuer

Three layers, from far to near:

1. **Route** (far): A\* over the network graph (roads, junctions, the N2a ramps) to a target node ahead of the
   LKP. Costs are travel times from the traffic density.
2. **Path following** (mid): **pure pursuit** on the planned lane path. Pick a look-ahead point at distance
   $L_d = \text{clamp}(k\,v, L_\text{min}, L_\text{max})$; with $\alpha$ the angle to it in the car frame,
   $$\kappa = \frac{2\sin\alpha}{L_d},\qquad \delta = \arctan(L\,\kappa)$$
   with wheelbase $L$ and steer angle $\delta$.
3. **Intercept** (near): aim where the player will be. With relative position $\mathbf r$, player velocity
   $\mathbf v_T$ and pursuer speed $s_P$, solve $|\mathbf r + \mathbf v_T t| = s_P t$, a quadratic in $t$, and
   pursue $\mathbf r + \mathbf v_T t^*$ (Reynolds' "pursuit" behaviour). For the terminal phase, use
   **proportional navigation**:
   $$a_\perp = N\,V_c\,\dot\lambda,\qquad N \approx 3\text{–}5$$
   where $\lambda$ is the line-of-sight angle and $V_c$ the closing speed. On a road it only bends the lateral
   target inside the lane bounds. It is not free flight.

Player velocity estimates for the intercept use a small alpha-beta (or Kalman) filter on the observed positions,
so a cop does not "know" your inputs.

```mermaid
stateDiagram-v2
    [*] --> Patrol
    Patrol --> Suspicious: radar trip or report
    Suspicious --> Pursuit: visual contact
    Suspicious --> Patrol: nothing within 20 s
    Pursuit --> Tactic: heat level allows, formation slots free
    Tactic --> Pursuit: tactic done or failed
    Pursuit --> Search: line of sight lost for 3 s
    Search --> Pursuit: reacquired
    Search --> Cooldown: LKP radius searched
    Cooldown --> Patrol: H below level 1
    Pursuit --> Busted: player under 2 m/s for 3 s while boxed
```

### 2.4 Tactics

| Tactic | Geometry | Notes |
|---|---|---|
| **Box-in** | four slots around the player (front, rear, both sides) at gap $g$; each unit does Reynolds "offset pursuit" to its slot | the front unit then decelerates at $-1.5$ m/s² |
| **Rolling roadblock** | 2-3 units abreast ahead, matching speed, then slowing together | needs units routed ahead via a parallel road or service road |
| **PIT** | approach the rear quarter at $\Delta v \approx 2\text{–}5$ m/s, lateral overlap about 1/3 of the length, steer in | needs real contact impulses ([damage-and-physics](../damage-and-physics/README.md)) |
| **Spike strip** | placed at distance $v_\text{player}\,t_\text{setup}$ ahead on the predicted lane path, telegraphed by a unit on the shoulder | a hit scales tire grip down over 2-5 s (a factor on the grip in [Tire.h](../../../src/scene/Entity/Tire.h) / [WetGrip.h](../../../src/scene/Entity/WetGrip.h)) |
| **Ramp roadblock** | parked units across a ramp ahead | the player can still choose another ramp |
| **Helicopter** | follows the LKP from 150 m up, spot light from above | it loses you in the tunnel, under long viaducts and under overpass decks (sky visibility, [SkyVisibility.h](../../../src/utils/light/SkyVisibility.h)) |

Siren lights are an emissive red / blue strobe and, near the player, two of the 32 point lights.

### 2.5 Evasion and cooldown

Hide spots are tagged at bake time: overpass undersides, the tunnel, city-block lots, service roads behind the
sound walls. Standing still in one while unseen speeds the cooldown up (larger $\lambda$). The search spreads over
the network from the LKP in order of travel time, so the player can outthink it.

### 2.6 Fairness and rubber-banding

| Pitfall | Better rule |
|---|---|
| Cops faster than their car allows | same power, grip and drag envelope as the player; at most +5-10 % catch-up at level 4-5, shown on the HUD |
| Spawning in view, teleport cutoffs | spawn only off-screen and at least 400 m away, then drive in |
| Perfect knowledge | cops act on LKP and reports, not the true position |
| Unreadable tactics | telegraph: a radio line, units visibly forming up 3-5 s ahead |
| Endless chase | heat decays when unseen; a hard ceiling on units |

Game theory has a name for the core dynamic: Isaacs' *homicidal chauffeur* problem (a fast pursuer with a wide
turning circle against a slow, agile evader). Give the Porsche the agility edge, not the speed edge.

### 2.7 Plugs and budgets

- A cop is an NPC from the traffic pool with a **police brain** swapped in (state machine on
  [Fsm.h](../../../src/utils/fsm/Fsm.h)). Outside a pursuit it drives with IDM like everyone else.
- Pursuit units within 300 m switch to the player's force model ([Bicycle.h](../../../src/scene/Entity/Bicycle.h),
  [Longitudinal.h](../../../src/scene/Entity/Longitudinal.h)) so their limits are physical. That is at most 8 cars.
- Heat, LKP and units are debug-UI tunables (gated on `SWISH_DEBUG_UI`) and a release HUD element later.
- CPU: 8 pursuers x (path + LOS) is well under 0.2 ms.

### 2.8 Sources

- R. C. Coulter, "Implementation of the Pure Pursuit Path Tracking Algorithm", Carnegie Mellon University
  Robotics Institute, CMU-RI-TR-92-01 (1992).
- C. W. Reynolds, "Steering Behaviors For Autonomous Characters", Game Developers Conference (1999): seek,
  pursuit, offset pursuit, arrival.
- P. Zarchan, *Tactical and Strategic Missile Guidance*, AIAA: proportional navigation.
- R. Isaacs, *Differential Games*, Wiley (1965): the homicidal chauffeur.
- I. Millington, *AI for Games*, CRC Press: steering, pathfinding, state machines, tactical AI.
- Game references (design only, not sources): the heat-level system of *Need for Speed: Most Wanted* (2005) and
  the wanted stars of *Grand Theft Auto*.

## 3. Choices for you

| Choice | Option 1 | Option 2 | Recommendation |
|---|---|---|---|
| **A. Tone** | arcade (NFS: tactics, heat, fast fun) | simulation (real pull-overs, tickets, rare PIT) | **Arcade core** with realistic driving physics for the cops. |
| **B. Cop brain** | a traffic NPC with a swapped brain | separate police entities | **1.** One pool, one renderer path. |
| **C. Detection** | systemic (LOS + radar + reports) | scripted triggers | **Systemic.** It is what makes evasion feel earned. |
| **D. Helicopter** | yes, at level 4 | never | **Later.** It needs an aircraft model and a light from above; strong visuals once the rest works. |

**Smallest first step (1-2 days, after traffic step 1):** one repainted black-and-white Porsche with a strobe.
It spawns behind, off-screen, when the player passes 100 mph, chases with pure pursuit on the lane path, and
shows "BUSTED" when the player stops beside it. Add heat and line of sight next.

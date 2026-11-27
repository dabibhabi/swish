---
status: research (reference material; nothing here is built)
written: 2026-11-26
scope: math / physics / CS foundations for NPC traffic, police pursuit, open world
---

# Traffic AI foundations: the math under NPC traffic and police pursuits

> **In plain words: what this page is.** The textbook behind the traffic plan. It gives the rule a car uses to
> keep its gap, the rule for changing lanes, how a driver's personality becomes numbers, how a car steers along a
> path, and how a police car aims ahead of you. Each part has the equation, real measured values and a link to
> university slides. This is the hardest page in the folder. For the ideas without equations, read the
> [index](../README.md) first, or play with the same maths in the
> [artifact](https://claude.ai/artifact/WcWxoWMYBU3WcESJLV9NUW).

> **Research notes, not a plan.** AI-assisted draft (web search + reading the sources listed in §7). Every
> equation and number is tagged with a source id `[S#]`; check the source before you build on it.
> This page adds depth under the two idea pages, it does not repeat them:
> [npc-traffic-ai](../../../nice-to-have/npc-traffic-ai/README.md) (IDM, MOBIL, personas, Frenet storage, tiers, render
> budget) and [police-pursuit](../../../nice-to-have/police-pursuit/README.md) (heat, LKP, pure pursuit, PN, tactics).
> Units: all AI math is SI (m, s, m/s). Convert to world units (1 m = 1000 WU) only at the pose boundary through
> `util::units` ([Units.h](../../../../src/utils/units/Units.h)), never by retyping `1000`.

## 0. Reading order (best university material first)

| Topic | Start with | Then |
|---|---|---|
| Car-following, stability | TU Delft CIE4821 lectures 9-10 (Knoop) [S6, S7] | Treiber's TU Dresden deck [S5], the Treiber-Kesting book [S3] |
| Fundamental diagram, waves | TU Delft lecture 3 (Hoogendoorn) [S8]; MIT 1.041 L5 (Wu) [S9] | TU Delft macroscopic chapter [S10] |
| Vehicle models, tires | Chalmers Vehicle Dynamics Compendium [S24] | Kong et al. (Berkeley MPC lab) [S25], Polack et al. [S26] |
| Path tracking | UW CSE 478 lecture 13 [S28]; Michigan EECS 498 L10 [S29] | Coulter (CMU) [S30], Snider (CMU) [S31], Stanley [S32] |
| Guidance, pursuit | NPTEL / IISc PN lecture 22 (Ghose) [S35] | Marshall-Broucke-Francis cyclic pursuit (Toronto) [S37] |
| Game AI | Reynolds GDC 99 [S41]; Game AI Pro BT + utility chapters [S43, S44] | Orkin GOAP (MIT Media Lab) [S45], Colledanchise-Ögren (KTH) [S46] |

---

## 1. Car-following and traffic flow

### 1.1 What the models are, in plain words

A car-following model is one function: given my gap $s$ to the car ahead, my speed $v$ and how fast I close on
it, return my acceleration. All the models below differ only in how cautious that function is and whether it is
continuous in time (IDM, OVM) or a step update with a built-in reaction time (Gipps, Krauss).

### 1.2 The four models worth knowing

Notation: gap $s = x_\text{lead} - x - \ell_\text{lead}$ (bumper to bumper), $\Delta v = v - v_\text{lead}$ (positive when closing).

**IDM** [S1, S3]. Already written out in the NPC page §2.2. Two extra facts that matter for Swish:

- *Equilibrium gap* (steady following, $\dot v = 0$, $\Delta v = 0$):
  $$s_e(v) = \frac{s_0 + vT}{\sqrt{1 - (v/v_0)^{\delta}}}$$
  At $v \ll v_0$ this is just $s_0 + vT$: the time-headway rule drivers are taught.
- *Cut-in over-reaction.* If an aggressive NPC cuts in at small $s$ but is *faster* than you, plain IDM still
  brakes hard because $s^*/s$ is large. The **Enhanced IDM / ACC model** [S13] blends in the
  constant-acceleration heuristic (CAH), with $\tilde a = \min(a_\text{lead}, a)$:
  $$a_\text{CAH} = \begin{cases}\dfrac{v^2\,\tilde a}{v_\text{lead}^2 - 2s\tilde a} & v_\text{lead}\,\Delta v \le -2s\tilde a\\[2mm]
  \tilde a - \dfrac{\Delta v^2\,\Theta(\Delta v)}{2s} & \text{otherwise}\end{cases}$$
  $$a_\text{ACC} = \begin{cases} a_\text{IDM} & a_\text{IDM} \ge a_\text{CAH}\\
  (1-c)\,a_\text{IDM} + c\left[a_\text{CAH} + b\tanh\dfrac{a_\text{IDM}-a_\text{CAH}}{b}\right] & \text{otherwise}\end{cases}\qquad c \approx 0.99$$
  **Swish:** use this for every NPC follower, because MOBIL lane changes by aggressive personas *will* create
  small-gap cut-ins every few seconds. Without it, calm drivers behind them stomp the brakes and start fake jams.

**Gipps (1981)** [S14]. A discrete model with reaction time $\tau$ (Gipps used $\tau = 2/3$ s). Next speed is the
minimum of a free-road term and a "can I still stop behind the leader if he brakes at $\hat b$" term:
$$v(t+\tau) = \min\Big\{\, v + 2.5\,a\tau\,(1 - \tfrac{v}{V})\sqrt{0.025 + \tfrac{v}{V}},\;\;
-b\tau + \sqrt{b^2\tau^2 + b\left[2(s - s_0) - v\tau + v_\text{lead}^2/\hat b\right]}\,\Big\}$$
Crash-free by construction. Speeds jump each $\tau$, so it needs interpolation if drawn at 60 Hz.

**Krauss (SUMO default)** [S15, S16]. Gipps-style safe speed plus random "dawdling":
$$v_\text{safe} = v_\text{lead} + \frac{s - v_\text{lead}\,\tau}{\bar v/b + \tau},\quad \bar v = \tfrac{v + v_\text{lead}}{2};\qquad
v' = \max\!\big(0,\; \min(v_\text{max},\, v + a\,\Delta t,\, v_\text{safe}) - \sigma a\,\Delta t\,\eta\big),\ \eta \sim U[0,1]$$
SUMO's default vehicle type: $a = 2.6$ m/s², $b = 4.5$ m/s², emergency decel $9.0$ m/s², $\sigma = 0.5$, $\tau = 1.0$ s,
minGap $2.5$ m, length $5.0$ m [S16]. The $\sigma$ term is a cheap, *stochastic* source of stop-and-go waves; IDM
needs either heterogeneity or a perturbation to show them.

**Optimal Velocity Model (Bando et al. 1995)** [S17]: relax toward a gap-dependent target speed,
$\dot v = \alpha\,[V(s) - v]$, e.g. $V(s) = \tfrac{v_0}{2}[\tanh(s - s_c) + \tanh s_c]$. Simple, but it has no
$\Delta v$ term and crashes for realistic $\alpha$. It is the textbook model for *why* jams form (§1.3), not one
to ship.

### 1.3 Stability: why phantom jams appear, and how to tune them in or out

Write any model as $\dot v = f(s, \Delta v_\ell, v)$ with $\Delta v_\ell = v_\text{lead} - v$ (Wilson's sign
convention: $f_s > 0$, $f_{\Delta v_\ell} > 0$, $f_v < 0$, partial derivatives at equilibrium). Two tests [S6, S3, S18]:

- **Local stability** (one follower settles behind a leader): $f_v - f_{\Delta v_\ell} < 0$ and $f_s > 0$. IDM always passes.
- **String stability** (a disturbance does *not* grow as it travels back through the queue):
  $$\frac{f_v^2}{2} - f_{\Delta v_\ell}\, f_v - f_s \;\ge\; 0$$
  For OVM this becomes $V'(s) \le \alpha/2$: drivers who react slowly (small $\alpha$) to a steep speed-gap
  curve produce waves. For IDM, small $a$ (sluggish acceleration) and small $T$ are destabilising.

**Swish knob:** the stop-and-go waves of the 8 a.m. LIE are a *feature*. Tune the commuter mix so the queue is
string-*unstable* only at high density: a lower $a$ (0.8-1.0 m/s²) for the calm/truck personas does it. The
Sugiyama ring-road experiment [S19] is the reference: 22 cars on a 230 m ring form a jam with no bottleneck.
Test it as a ctest: N IDM agents on a ring, perturb one, assert the speed variance grows (or decays) per settings.

### 1.4 Fundamental diagram: sanity-check the whole road with one plot

Flow $Q$ (veh/h), density $\rho$ (veh/km) and speed $V$ obey $Q = \rho V$ [S8, S9, S10]. From the IDM equilibrium,
with effective length $l_\text{eff} = \ell + s_0$, the congested branch is approximately triangular:
$$Q_\text{max} \approx \frac{1}{T + l_\text{eff}/V_\text{cap}},\qquad c_\text{wave} = -\frac{l_\text{eff}}{T}$$
Worked example ($T = 1.5$ s, $l_\text{eff} = 7$ m, $V_\text{cap} = 30$ m/s): $Q_\text{max} \approx 2077$ veh/h/lane and
$c_\text{wave} \approx -4.7$ m/s $= -17$ km/h. Real freeways show about 1800-2200 veh/h/lane and jam fronts moving
back at about $-15$ km/h [S3, S5], so these persona values are in the right place.
**Swish:** a debug overlay that bins $(\rho, Q)$ per 200 m of `CorridorNetwork` lane is the single best test of
spawn density (time-of-day) and persona mix.

### 1.5 Calibration: what real data says

| Source | What it gives | Numbers |
|---|---|---|
| Kesting & Treiber 2008 [S11] | IDM fitted to 3 German trajectory sets, 3 error measures | $T$ 1.03-1.51 s, $s_0$ 1.0-3.4 m, $a$ 0.96-1.58 m/s², $b$ 0.61-3.73 m/s²; errors 11-29 % |
| same | explicit reaction time | adding $T_r$ up to ~1 s barely changes the fit: drivers *anticipate* to cancel their delay |
| same | variability | **intra**-driver variation (one driver over time) explains much of the error, not inter-driver |
| Kurtc & Treiber [S12] | IDM on reconstructed NGSIM I-80 [S20] | platoon-level calibration |
| highD [S21] | drone trajectories, German highways | 16.5 h, 6 sites, 110 000 vehicles, 5600 complete lane changes |
| traffic-simulation.de [S4] | demo defaults | car $v_0 = 120$ km/h, $T = 1.5$ s, $s_0 = 2$ m, $a = 0.3$, $b = 3.0$; truck $v_0 = 80$ km/h, $T = 1.7$ s, $b = 2.0$; realistic $a$ 0.8-2.5 m/s² |

**Swish takeaway:** the NPC page's persona table ($T$ 0.8 / 1.5 / 1.8 s) sits inside the measured range. Because
intra-driver variation is large, add a slow per-driver drift (an Ornstein-Uhlenbeck wander on $T$ and $v_0$,
time constant ~30 s) rather than only fixed persona values; it reads as "human".

### 1.6 MOBIL: the extra detail

Equations are in the NPC page §2.3. Values from the MOBIL paper's Table 1 [S2]: $p \in [0, 1]$,
$\Delta a_\text{th} = 0.1$ m/s², $b_\text{safe} = 4$ m/s², $\Delta a_\text{bias} = 0.3$ m/s². The paper notes
$\Delta a_\text{bias}$ must exceed $\Delta a_\text{th}$, or nobody returns to the right lane on an empty road, and
that $b_\text{safe}$ must stay well below the ~9 m/s² dry-road maximum. In the asymmetric (keep-right) rule the
old-follower term is dropped for a change to the left, and the new-follower term for a change to the right [S2].
**Cost:** one MOBIL test needs 6 IDM evaluations (me, old follower, new follower, before and after). Run it at
1-2 Hz per agent, staggered, not every frame.

---

## 2. Driver behaviour and personality

### 2.1 Heterogeneity as distributions, not presets

Literature practice [S3, S11, S22]: treat each driver's IDM parameters as random draws. A shippable recipe:

| Parameter | Distribution (per driver, at spawn) | Clamp |
|---|---|---|
| $v_0$ | speed-limit × $\mathcal N(1.10, 0.10)$; aggressive × $\mathcal N(1.30, 0.08)$ | [0.8, 1.6] × limit |
| $T$ | log-normal, median 1.3 s, $\sigma_{\ln} = 0.25$ | [0.6, 2.5] s |
| $a$, $b$ | $\mathcal N(1.2, 0.3)$, $\mathcal N(2.0, 0.4)$ m/s² | [0.5, 3.0], [1.0, 4.0] |
| $p$, $\Delta a_\text{th}$ | Beta(2, 3), $\mathcal N(0.15, 0.05)$ | [0, 1], [0.05, 0.4] |

These are *design* values chosen to land inside the §1.5 calibrated ranges, not fitted values. Persona = a shift of
the distribution means, so a "calm" driver can still be a bit pushy.

### 2.2 Reaction time and distraction

- **Measured brake reaction time** depends mostly on expectation: about 0.7-0.75 s for an expected signal,
  ~1.25 s for an unexpected but common one (brake lights), ~1.5 s for a surprise [S23]. Design codes use up to
  2.5 s. A distracted persona: 1.5-2.0 s.
- **Human Driver Model (HDM)** [S27] wraps any car-following model with (i) a finite reaction time $T'$, evaluating
  $f$ on delayed, interpolated inputs, (ii) estimation errors on $s$ and $\Delta v$ as Wiener processes, and
  (iii) *multi-anticipation*: looking $n_a$ cars ahead. Its main result: anticipation of 2-5 cars keeps traffic
  stable even with $T' \approx 1$ s, matching [S11]'s "drivers compensate" finding.
- **Swish implementation:** a ring buffer of the last ~2 s of the leader's $(s, \Delta v)$ per NPC (at 10 Hz: 20
  samples, 160 B). Distracted = read further back + add OU noise to $s$. Phone-glance events: freeze input for
  1-3 s with Poisson rate ~1/min. This makes "brakes late, drifts" emergent.

### 2.3 Aggression, tailgating and road rage as a small state model

There is no single accepted road-rage equation; build it from the pieces above:

$$\dot m = k_\text{prov}\,P(t) - m/\tau_m,\qquad P(t) = \text{cut-in severity} + \text{tailgate time} + \text{horn/flash events}$$

with anger $m \ge 0$ and calm-down time $\tau_m$ (20-60 s). Map $m$ onto parameters: $T \leftarrow T(1 - 0.5\,\sigma(m))$,
$p \leftarrow p\,(1 - \sigma(m))$, $\Delta a_\text{bias}$ toward the target's lane. Past a threshold the agent
switches persona state to *pursue-the-provoker* and uses the §4 pursuit math on the player, bounded by its own
IDM safety term. Brake-check = a transient negative $v_0$ target for 0.5-1 s when $m$ is high and the follower's
$T_\text{follower} < 0.7$ s. Run it in `swish::fsm` ([Fsm.h](../../../../src/utils/fsm/Fsm.h)).

### 2.4 Interaction-aware and game-theoretic models

- **Game-theoretic lane change** [S38]: a merge is a 2-player, non-zero-sum game between the changer and the new
  follower (yield / don't yield vs. go / wait), solved for equilibrium with incomplete information. For Swish: an
  aggressive persona *doesn't yield* and *forces* gaps; a calm one yields. A 2×2 payoff table per merge is enough.
- **Sadigh et al. (Berkeley / RSS 2016)** [S39]: the robot car plans knowing the human responds. With reward
  $R_H$ learned by inverse RL, it solves the nested problem
  $$u_R^* = \arg\max_{u_R} R_R\big(x, u_R, u_H^*(x, u_R)\big),\qquad u_H^*(x, u_R) = \arg\max_{u_H} R_H(x, u_R, u_H)$$
  and finds that "nudging" into a lane makes the human slow down. That is exactly an aggressive NYC merge, and also
  how a police unit squeezes a car out of a lane. Full nested optimisation is too costly for 200 agents; use it
  for 1-4 "hero" agents near the player, with a short horizon (~1 s) and a few sampled actions.
- **Social Value Orientation (MIT, PNAS 2019)** [S40]: a single angle $\varphi$ weighs own vs. other reward,
  $R = \cos\varphi\,R_\text{self} + \sin\varphi\,R_\text{other}$. That is MOBIL's politeness $p$ in another form
  ($p \approx \tan\varphi$), so personality = one angle drawn per driver.

---

## 3. Vehicle dynamics for NPCs (the hybrid physics hand-off)

### 3.1 Kinematic bicycle (far and mid NPCs)

Kong et al. [S25], centre-of-gravity form, rear-to-CG $l_r$, front-to-CG $l_f$:
$$\beta = \arctan\!\Big(\frac{l_r}{l_f+l_r}\tan\delta\Big),\quad \dot x = v\cos(\psi+\beta),\quad \dot y = v\sin(\psi+\beta),\quad
\dot\psi = \frac{v}{l_r}\sin\beta,\quad \dot v = a$$
Valid while lateral acceleration stays below about $0.5\,\mu g$ [S26] (tires barely slip). Kong et al. found MPC on
the kinematic model matched the dynamic model's tracking at highway-like speeds and works at low speed, where
tire-slip models are singular. Cost: a handful of flops. In Frenet coordinates (what the NPC page stores) the
lateral motion is the minimum-jerk spline and $\delta$ is only needed for drawing the front wheels.

### 3.2 Dynamic bicycle and tires (near NPCs, crashes, PIT)

Linear single-track model [S24, S34], body-frame velocities $v_x, v_y$, yaw rate $r$, cornering stiffness $C_{\alpha}$:
$$m(\dot v_y + v_x r) = F_{yf} + F_{yr},\qquad I_z\dot r = l_f F_{yf} - l_r F_{yr}$$
$$\alpha_f = \delta - \frac{v_y + l_f r}{v_x},\quad \alpha_r = -\frac{v_y - l_r r}{v_x},\quad F_{y\cdot} = C_{\alpha\cdot}\,\alpha_\cdot \;\text{(linear)}$$
Understeer gradient $K = \frac{m}{L}\big(\frac{l_r}{C_{\alpha f}} - \frac{l_f}{C_{\alpha r}}\big)$. Past the linear range,
the **Magic Formula** [S33]: $F = D\sin\{C\arctan[Bx - E(Bx - \arctan Bx)]\}$ with peak $D = \mu F_z$, shape
$C \approx 1.3$-$1.9$, stiffness $B$ set so $BCD$ equals the cornering stiffness, curvature $E \le 1$.
**Swish already has both** ([Bicycle.h](../../../../src/scene/Entity/Bicycle.h) dynamic bicycle;
[TireCurve.h](../../../../src/scene/Entity/TireCurve.h) combined-slip MF with $C = 1.45$; 6-DOF
[RigidChassis.h](../../../../src/scene/Entity/RigidChassis.h) at 240 Hz substeps). Near NPCs should reuse
`Bicycle.h` (cheap), not the full `CarEntity` 6-DOF.

### 3.3 The hand-off (kinematic ⇄ dynamic) without a pop

Promote at ~80 m from the player or on predicted contact; demote when $|a_y| < 0.3\,\mu g$ and no contact for 2 s.
State mapping (kinematic → dynamic): $v_x = v\cos\beta$, $v_y = v\sin\beta$, $r = \dot\psi$; reverse: $v = \|(v_x, v_y)\|$,
and re-project the world pose onto the lane to recover $(s, d)$ with a 0.5 s minimum-jerk blend back to the lane
centre. Match $\beta$ at the switch and the jump is invisible.

### 3.4 Steering a promoted NPC along its lane

| Controller | Law | Good for | Notes |
|---|---|---|---|
| Pure pursuit [S30, S28, S29] | $\delta = \arctan\frac{2L\sin\alpha}{L_d}$ | mid-speed, smooth | cuts corners at small $L_d$ gains; $L_d = k v$, $k \approx 0.5$-$1$ s |
| Stanley [S32, S31] | $\delta = \psi_e + \arctan\frac{k\,e}{k_s + v}$ | precise lane keeping at speed | $e$ = front-axle cross-track error; $k_s$ softens low-speed gain |
| LQR / MPC [S25, S36, S31] | minimise $\sum e^2 + \psi_e^2 + \lambda\delta^2$ over a horizon | police at the limit, PIT approach | MPC on the kinematic model is cheap at 10-20 steps |
| Longitudinal PID | $a = k_p e_v + k_i\!\int e_v + k_d\dot e_v$ | tracking the IDM speed | feed-forward the IDM $\dot v$; PID only fixes the residual |

Snider's CMU comparison [S31] is the most practical read: Stanley tracked best at highway speed, pure pursuit was
most robust to bad paths. **Swish:** Stanley for promoted traffic (lane keeping), pure pursuit for police off-lane.

---

## 4. Pursuit and evasion

### 4.1 Pure pursuit, constant bearing, proportional navigation

Three ways to aim at a moving target, from naive to optimal [S35, S42]:

| Law | Rule | Behaviour |
|---|---|---|
| Pure (tail) pursuit | velocity points at the target | always ends behind it, a "tail chase"; fine for traffic following |
| Constant bearing (parallel navigation) | keep the line-of-sight (LOS) angle fixed: $\dot\lambda = 0$ | collision course; optimal for constant-velocity targets |
| Proportional navigation | $a_\perp = N V_c \dot\lambda$ | drives $\dot\lambda \to 0$, so it converges to constant bearing |

The NPTEL/IISc PN lecture [S35] separates pure PN (acceleration normal to the pursuer's velocity), true PN (normal to the LOS) and
augmented PN ($+\tfrac{N}{2}a_T$, the target's lateral acceleration). For a road car, use augmented PN on the *lane-lateral*
axis only and let IDM own the longitudinal axis; target acceleration comes from the alpha-beta filter in the
pursuit page.

### 4.2 Who wins: the Apollonius circle and the homicidal chauffeur

- **Apollonius circle.** With speed ratio $\gamma = v_E / v_P < 1$, the evader reaches point $X$ first iff
  $|X - E| < \gamma |X - P|$: inside a circle with centre $\frac{E - \gamma^2 P}{1 - \gamma^2}$ and radius
  $\frac{\gamma\,|P - E|}{1 - \gamma^2}$. **Swish:** any network node (exit ramp, hide spot) inside the player's
  Apollonius region is *escapable*; the dispatcher should send units to cut nodes on its boundary. On a road
  network, replace Euclidean distance with travel time (Dijkstra from each unit) and the same test holds.
- **Homicidal chauffeur (Isaacs)** [S47, S48]: a fast car with minimum turn radius $R$ chases a slower but
  holonomic pedestrian (speed ratio $\gamma$), capture radius $\ell$. Capture is guaranteed iff
  $$\frac{\ell}{R} > \sqrt{1-\gamma^2} + \arcsin\gamma - 1$$
  The game-design lesson: a nimble player can always juke a faster but less agile pursuer at close range. In
  Swish both are cars, so turn radius at speed ($R = v^2 / (\mu g)$, 225 m at 150 km/h with $\mu \approx 0.8$)
  is the agility that decides it. Police tactics must therefore come from *numbers and geometry* (§4.3), not speed.

### 4.3 Cooperative capture: box-in as a formation problem

Cyclic pursuit [S37]: agent $i$ chases agent $i{+}1$ rotated by angle $\alpha$, $\dot z_i = k\,e^{j\alpha}(z_{i+1} - z_i)$ in
complex notation. For $n$ agents: $\alpha < \pi/n$ converges to a point (rendezvous), $\alpha = \pi/n$ gives a
stable rotating regular polygon, larger $\alpha$ diverges. A box-in is the rendezvous case *centred on the target*:
each unit tracks a slot offset $\mathbf o_k$ in the player's Frenet frame,
$$\mathbf p_k^\text{goal} = \mathbf p_\text{player} + R(\psi_\text{player})\,\mathbf o_k,\qquad \mathbf o \in \{(+g, 0), (-g, 0), (0, \pm w_\text{lane})\}$$
then shrinks $g$ from ~15 m to ~3 m once all slots are within 2 m. Assign units to slots with the Hungarian
algorithm on travel time ($O(n^3)$, $n \le 4$: free). The survey by Chung, Hollinger and Isler [S49] covers the
graph-search side (how many searchers clear a network), useful for the LKP search phase.

### 4.4 PIT and contact physics

A PIT is a rear-quarter push that creates a yaw impulse on the target. Rigid-body impulse with restitution $e$
(~0.1-0.3 for car bodies), contact normal $\mathbf n$, lever arms $\mathbf r_A, \mathbf r_B$ from each CG:
$$J = \frac{-(1+e)\,\mathbf v_\text{rel}\cdot\mathbf n}{\frac{1}{m_A}+\frac{1}{m_B}+\frac{(\mathbf r_A\times\mathbf n)_z^2}{I_{zA}}+\frac{(\mathbf r_B\times\mathbf n)_z^2}{I_{zB}}},\qquad
\Delta r_B = \frac{(\mathbf r_B\times J\mathbf n)_z}{I_{zB}}$$
A push near the rear bumper (large lever arm, ~2 m) with only 2-5 m/s of relative speed gives a large $\Delta r$; the
rear tires saturate (Magic Formula past peak) and the car spins. Field data: an IADLEST/Michigan State Police study
ran 183 physical PIT trials and NIJ reports that electronic stability control makes the outcome less predictable
[S50]. **Swish:** this needs both cars in dynamic mode (§3.3) and the contact solver from
[damage-and-physics](../../../nice-to-have/damage-and-physics/README.md). Expose $e$ and a "PIT assist" yaw gain as
tunables; ESC on the player's car would be the realistic counter.

### 4.5 Spike strips: deflation model (engineering approximation)

No academic model was found in this search; mark this whole subsection **unverified**. A first-order model: the tire
pressure decays through the punctures as $p(t) = p_0\,e^{-t/\tau_d}$ with $\tau_d$ 3-10 s (strips use hollow spikes
for controlled, not instant, deflation). Map pressure to tire parameters: cornering stiffness
$C_\alpha \propto (p/p_0)^{0.5}$, peak $\mu$ down 20-40 % when flat, rolling radius down ~10-15 %, rolling resistance
up 5-10×. In Swish that is a per-wheel factor on [Tire.h](../../../../src/scene/Entity/Tire.h) /
[TireCurve.h](../../../../src/scene/Entity/TireCurve.h) parameters plus a radius change in the wheel visuals.

---

## 5. Game-AI architecture

### 5.1 Decision layers: pick one per job

| Pattern | Core idea | Use in Swish |
|---|---|---|
| Hierarchical FSM [S51] | states with sub-states; explicit transitions | driver mood (calm / annoyed / raging), police heat states. `swish::fsm` exists already |
| Behaviour tree [S43, S46, S52] | tree of Sequence / Selector / Decorator nodes ticked each update, children return Success / Failure / Running | police unit tactics: *Selector(Busted?, Selector(PIT if overlap, BoxIn if slots, Follow))* |
| Utility AI [S44] | score each action $U_i = \prod_k c_{ik}(x_k)$ with response curves $c \in [0,1]$; pick argmax or weighted random | NPC reactions to a fast player: yield vs. tailgate vs. brake-check, scored from persona, anger, closing speed |
| GOAP [S45] | A* over symbolic world states; actions have preconditions and effects | dispatcher plans ("roadblock at exit 31 needs 2 units there by $t$"); overkill for single cars |
| Steering behaviours [S41] | seek, flee, pursuit, evade, offset pursuit, separation, arrival, all summed as forces | box-in slots (offset pursuit), helicopter follow, NPCs scattering from sirens |

Reynolds' *pursuit* is §4.1's lead pursuit: seek the target's predicted position $\mathbf p_T + \mathbf v_T\,T_p$ with
$T_p = \|\mathbf d\| / c$ [S41]. Orkin's lesson from F.E.A.R. [S45]: a 3-state FSM plus a planner beat a huge FSM.
Isla's Halo 2 BT talk [S52] is the origin of game BTs and covers *impulses* and *stimulus* behaviours, which map
onto "honk heard" or "siren seen" events.

### 5.2 Simulation LOD and bubbles

O'Halloran's multi-tier LOD thesis (Trinity College Dublin) [S53] formalises the tiers the NPC page sketches: full
simulation near the player, reduced update rate in mid range, statistical (density only) far away, with *rules for
consistent promotion* (a far car promoted near the player must have a believable state). Rules for Swish:

- Update rate by tier: tier 0 (< 150 m) every frame; tier 1 (150-1000 m) at 10 Hz, round-robin; tier 2 a density
  field per road segment, updated at 1 Hz with the macroscopic flow law (§1.4).
- Promotion draws a car from the density field and the fundamental diagram's equilibrium speed $V(\rho)$, places it at
  the equilibrium gap $s_e(v)$ (§1.2), off-screen.
- Police are exempt: a pursuing unit is never demoted below tier 1.

### 5.3 Neighbour queries

- **Same-lane leader/follower:** per-lane arrays sorted by $s$ (NPC page): binary search $O(\log n)$, re-sort with
  insertion sort each frame (nearly sorted ⇒ $O(n)$).
- **Cross-lane, junction and police queries:** a uniform spatial hash [S54], cell size ≈ the longest query radius
  (~50 m), key $h = (\lfloor x/c\rfloor p_1 \oplus \lfloor y/c\rfloor p_2 \oplus \lfloor z/c\rfloor p_3) \bmod n$ with Teschner's
  primes $p_1 = 73856093$, $p_2 = 19349663$, $p_3 = 83492791$. Rebuild per frame in $O(n)$; a query touches a few cells.
- **Line of sight** for police: segment tests against coarse occluders in the same hash (pursuit page §2.2).
- **Origin rebase:** key the hash on true-frame double positions (or on network $(piece, s)$), never on render-frame
  floats, so a treadmill rebase ([App.cpp](../../../../src/core/App/App.cpp)) does not invalidate it.

### 5.4 Fixed step, determinism, threads

- **Fixed timestep with accumulator** [S55]: step AI at fixed $h$ (e.g. 1/60 s; physics already uses 1/240 s
  substeps in [RigidChassis.h](../../../../src/scene/Entity/RigidChassis.h)), carry the remainder, interpolate
  poses for drawing with $\alpha = \text{acc}/h$. Required for replays and for comparing tuning runs.
- **Determinism:** one seeded PRNG per agent (seed = spawn id), no `std::unordered_map` iteration order in decisions,
  update agents in a fixed order. Then a pursuit can be replayed from inputs only.
- **Jobs:** agents read last-step state and write next-step state (double buffer), so lanes can be updated in parallel
  without locks. Naughty Dog's fiber-based job system talk [S56] is the reference design; at 200 agents × ~1 µs a
  single thread is enough, so this is open-world-scale work only.

---

## 6. Complexity summary for a frame (200 agents)

| Work | Cost | Budget note |
|---|---|---|
| IDM / ACC per agent | $O(1)$, ~50 flops | 200 × ≈ 10 µs total |
| Leader lookup (sorted lanes) | $O(n)$ re-sort + $O(\log n)$ lookups | negligible |
| MOBIL at 2 Hz | 6 IDM evals per test | ~200 tests/s total |
| Spatial hash rebuild + queries | $O(n)$ | < 50 µs |
| Promoted NPCs (dynamic bicycle, 240 Hz) | ~4 substeps/frame | cap at 8 cars |
| Police BT + utility scoring | $O(\text{nodes})$ per unit | ≤ 8 units |
| Sadigh-style nested planning | samples × horizon | 1-4 hero agents only |

---

## 7. Sources

All URLs were opened (HTTP 200 and title/author checked) on 2026-11-26 unless the *Verified* column says otherwise.
"Bot-blocked" = the publisher returned 403 to automated requests; the record is real (found via search) but the
page itself was not read.

| # | Title | Author(s) | Institution | Year | Type | URL | Verified | Used in |
|---|---|---|---|---|---|---|---|---|
| S1 | Congested Traffic States in Empirical Observations and Microscopic Simulations (IDM) | Treiber, Hennecke, Helbing | TU Dresden / Stuttgart | 2000 | paper | https://arxiv.org/abs/cond-mat/0002177 | yes | 1.2 |
| S2 | General Lane-Changing Model MOBIL for Car-Following Models | Kesting, Treiber, Helbing | TU Dresden | 2007 | paper | https://mtreiber.de/publications/MOBIL_TRB.pdf | yes (Table 1 read) | 1.6 |
| S3 | Traffic Flow Dynamics: Data, Models and Simulation | Treiber, Kesting | TU Dresden | 2013 | book | https://link.springer.com/book/10.1007/978-3-642-32460-4 | yes | 1.2-1.5, 2.1 |
| S4 | traffic-simulation.de, IDM info page | Treiber | TU Dresden | live | notes / demo | https://traffic-simulation.de/info/info_IDM.html | yes (values read) | 1.5 |
| S5 | Traffic Flow: From Experiments to Modeling (slides) | Treiber | TU Dresden | n.d. | slides | https://www.mat.univie.ac.at/~wpi/themedata/Motility_Workshop/Treiber.pdf | yes | 1.3, 1.4 |
| S6 | Traffic Flow Theory and Simulation, L10: Car-following and Stability | V.L. Knoop | TU Delft | 2014 | slides | https://ocw.tudelft.nl/wp-content/uploads/10._Car-following_and_stability_v.2.pdf | yes | 1.3 |
| S7 | Traffic Flow Theory and Simulation, L9: Car-following, the basics | TU Delft OCW | TU Delft | n.d. | slides | https://ocw.tudelft.nl/wp-content/uploads/9._Car-following__the_basics.pdf | yes (HTTP only) | 0, 1.2 |
| S8 | Traffic Flow Theory and Simulation, L3: Fundamental diagram | S.P. Hoogendoorn | TU Delft | n.d. | slides | https://ocw.tudelft.nl/wp-content/uploads/3._Fundamental_diagram.pdf | yes | 1.4 |
| S9 | 1.041/1.200 L5: Macroscopic traffic models / Traffic Flow Theory | Cathy Wu | MIT | 2026 | slides | https://web.mit.edu/1.041/www/lectures/L5-traffic-flow-theory-2026sp.pdf | yes | 1.4 |
| S10 | Chapter 9: Macroscopic traffic flow models | TU Delft OCW | TU Delft | n.d. | notes | https://ocw.tudelft.nl/wp-content/uploads/Chapter-9.-Macroscopic-traffic-flow-models.pdf | yes (HTTP only) | 1.4 |
| S11 | Calibrating Car-Following Models using Trajectory Data: Methodological Study | Kesting, Treiber | TU Dresden | 2008 | paper | https://arxiv.org/abs/0803.4063 | yes (Table 1 read) | 1.5, 2.2 |
| S12 | Calibrating the Local and Platoon Dynamics of Car-following Models on the Reconstructed NGSIM Data | Kurtc, Treiber | TU Dresden | 2016 | paper | https://arxiv.org/abs/1610.03124 | yes | 1.5 |
| S13 | Enhanced Intelligent Driver Model to Access the Impact of Driving Strategies on Traffic Capacity | Kesting, Treiber, Helbing | TU Dresden / ETH Zurich | 2010 | paper | https://arxiv.org/abs/0912.3613 | yes (abstract); CAH formula from memory, check §2 of paper | 1.2 |
| S14 | A behavioural car-following model for computer simulation | P.G. Gipps | CSIRO | 1981 | paper | https://doi.org/10.1016/0191-2615(81)90037-0 | yes (DOI resolves) | 1.2 |
| S15 | Microscopic Modeling of Traffic Flow: Investigation of Collision Free Vehicle Dynamics (PhD) | S. Krauss | DLR / Univ. Cologne | 1998 | thesis | https://sumo.dlr.de/pdf/KraussDiss.pdf | HTTP 200; formula from memory | 1.2 |
| S16 | SUMO: Definition of Vehicles, Vehicle Types, and Routes | DLR | DLR | live | docs | https://sumo.dlr.de/docs/Definition_of_Vehicles,_Vehicle_Types,_and_Routes.html | yes (defaults read) | 1.2 |
| S17 | Dynamical model of traffic congestion and numerical simulation (OVM) | Bando et al. | Aichi / Nagoya | 1995 | paper | https://doi.org/10.1103/PhysRevE.51.1035 | bot-blocked | 1.2, 1.3 |
| S18 | Traffic and Related Self-Driven Many-Particle Systems | D. Helbing | Stuttgart / ETH | 2001 | review | https://arxiv.org/abs/cond-mat/0012229 | yes | 1.3 |
| S19 | Traffic jams without bottlenecks: experimental evidence (ring road) | Sugiyama et al. | Nagoya | 2008 | paper | https://iopscience.iop.org/article/10.1088/1367-2630/10/3/033001 | HTTP 200, title not confirmed (search page served) | 1.3 |
| S20 | NGSIM Vehicle Trajectories and Supporting Data | US DOT FHWA | US DOT | 2006 | dataset | https://data.transportation.gov/Automobiles/Next-Generation-Simulation-NGSIM-Vehicle-Trajector/8ect-6jqj | yes | 1.5 |
| S21 | The highD Dataset | Krajewski et al. | RWTH Aachen (ika) | 2018 | paper / dataset | https://arxiv.org/abs/1810.05642 | yes (abstract read) | 1.5 |
| S22 | Bayesian Calibration of the Intelligent Driver Model | C. Zhang, L. Sun | McGill | 2022 | paper | https://arxiv.org/abs/2210.03571 | yes (HTTP, authors) | 2.1 |
| S23 | Driver reaction time (resource page) | M. Green | Visual Expert | n.d. | notes | https://visualexpert.com/Resources/reactiontime.html | yes (HTTP) | 2.2 |
| S24 | Vehicle Dynamics Compendium | B. Jacobson et al. | Chalmers | 2017 | notes | https://publications.lib.chalmers.se/records/fulltext/253045/253045.pdf | yes (title page read) | 3.2 |
| S25 | Kinematic and Dynamic Vehicle Models for Autonomous Driving Control Design | Kong, Pfeiffer, Schildbach, Borrelli | UC Berkeley (MPC lab) | 2015 | paper | https://doi.org/10.1109/IVS.2015.7225830 (PDF mirror: https://nuhuo08.github.io/control/IV_KinematicMPC_jason.pdf) | DOI resolves; mirror 200 | 3.1, 3.4 |
| S26 | The Kinematic Bicycle Model: a Consistent Model for Planning Feasible Trajectories? | Polack et al. | MINES ParisTech | 2017 | paper | https://hal.science/hal-01520869 | yes | 3.1 |
| S27 | Delays, Inaccuracies and Anticipation in Microscopic Traffic Models (HDM) | Treiber, Kesting, Helbing | TU Dresden | 2006 | paper | https://arxiv.org/abs/cond-mat/0404736 | yes | 2.2 |
| S28 | CSE 478 L13: PID and Pure Pursuit Control | Mavrogiannis (after Choudhury) | Univ. of Washington | 2020 | slides | https://courses.cs.washington.edu/courses/cse478/20wi/site/resources/lec13_pid_pure_pursuit.pdf | yes | 3.4 |
| S29 | EECS 498-6 L10: PID, Pure Pursuit | Autonomous Robotics Lab | Univ. of Michigan | 2009 | slides | https://april.eecs.umich.edu/courses/eecs498_w13/L10.PIDPurePursuit.pdf | yes | 3.4 |
| S30 | Implementation of the Pure Pursuit Path Tracking Algorithm | R.C. Coulter | CMU Robotics Institute | 1992 | report | https://www.ri.cmu.edu/pub_files/pub3/coulter_r_craig_1992_1/coulter_r_craig_1992_1.pdf | yes (HTTP) | 3.4 |
| S31 | Automatic Steering Methods for Autonomous Automobile Path Tracking | J. Snider | CMU Robotics Institute | 2009 | report | https://www.ri.cmu.edu/pub_files/2009/2/Automatic_Steering_Methods_for_Autonomous_Automobile_Path_Tracking.pdf | yes (HTTP) | 3.4 |
| S32 | Stanley: The Robot that Won the DARPA Grand Challenge | Thrun et al. | Stanford | 2006 | paper | http://robots.stanford.edu/papers/thrun.stanley05.pdf | yes (steering law read) | 3.4 |
| S33 | Tire and Vehicle Dynamics, 3rd ed. | H. Pacejka | TU Delft | 2012 | book | https://shop.elsevier.com/books/tire-and-vehicle-dynamics/pacejka/978-0-08-097016-5 | yes | 3.2 |
| S34 | Nonholonomic dynamics and control of road vehicles: moving toward automation | Qin, Zhang, Takács, Stépán, Orosz | Univ. of Michigan / BME Budapest | 2021 | review | https://arxiv.org/abs/2108.02230 | yes (title) | 3.2 |
| S35 | Guidance of Missiles, Module 8 L22: An Introduction to Proportional Navigation | D. Ghose | IISc Bangalore (NPTEL) | 2012 | notes | https://archive.nptel.ac.in/content/storage2/courses/101108054/module8/lecture22.pdf | yes (read) | 4.1 |
| S36 | A Survey of Motion Planning and Control Techniques for Self-driving Urban Vehicles | Paden et al. | MIT | 2016 | survey | https://arxiv.org/abs/1604.07446 | yes | 3.4 |
| S37 | Formations of Vehicles in Cyclic Pursuit | Marshall, Broucke, Francis | Univ. of Toronto | 2004 | paper | https://cs.princeton.edu/courses/archive/fall24/cos597C/bib/marshallFormat.pdf | yes (read; hosted by a Princeton course) | 4.3 |
| S38 | Modeling Lane-Changing Behavior in a Connected Environment: A Game Theory Approach | Talebpour, Mahmassani, Hamdar | Northwestern / GWU | 2015 | paper | https://doi.org/10.1016/j.trpro.2015.06.022 | yes (DOI resolves) | 2.4 |
| S39 | Planning for Autonomous Cars that Leverage Effects on Human Actions | Sadigh, Sastry, Seshia, Dragan | UC Berkeley | 2016 | paper | http://www.roboticsproceedings.org/rss12/p29.pdf | yes (HTTP) | 2.4 |
| S40 | Social behavior for autonomous vehicles (SVO) | Schwarting et al. | MIT | 2019 | paper | https://www.pnas.org/doi/10.1073/pnas.1820676116 | bot-blocked | 2.4 |
| S41 | Steering Behaviors For Autonomous Characters (GDC 99) | C. Reynolds | Sony | 1999 | paper | https://www.red3d.com/cwr/steer/gdc99/ | yes | 4.1, 5.1 |
| S42 | Tactical and Strategic Missile Guidance | P. Zarchan | AIAA | 6th ed. 2012 | book | no URL checked | unverified URL | 4.1 |
| S43 | The Behavior Tree Starter Kit (Game AI Pro ch. 6) | Champandard, Dunstan | AiGameDev | 2013 | book chapter (free) | http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter06_The_Behavior_Tree_Starter_Kit.pdf | yes | 5.1 |
| S44 | An Introduction to Utility Theory (Game AI Pro ch. 9) | D. Graham | (industry) | 2013 | book chapter (free) | http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter09_An_Introduction_to_Utility_Theory.pdf | yes | 5.1 |
| S45 | Three States and a Plan: The A.I. of F.E.A.R. | J. Orkin | Monolith / MIT Media Lab | 2006 | GDC paper | https://pages.cs.wisc.edu/~dyer/cs540/handouts/gdc2006_orkin_jeff_fear.pdf | yes (hosted by a UW-Madison course) | 5.1 |
| S46 | Behavior Trees in Robotics and AI: An Introduction | Colledanchise, Ögren | KTH | 2018 | book (preprint) | https://arxiv.org/abs/1709.00084 | yes | 5.1 |
| S47 | Differential Games | R. Isaacs | RAND | 1965 | book | no URL (Dover reprint) | unverified URL | 4.2 |
| S48 | The Homicidal Chauffeur: A Differential Game | A.W. Merz | Stanford (Aero/Astro) | 1971 | report | https://apps.dtic.mil/sti/pdfs/AD0885270.pdf | bot-blocked; capture condition from memory | 4.2 |
| S49 | Search and pursuit-evasion in mobile robotics: a survey | Chung, Hollinger, Isler | Caltech / USC / Minnesota | 2011 | survey | https://doi.org/10.1007/s10514-011-9241-4 | yes (DOI resolves) | 4.3 |
| S50 | Studying How to Maneuver Suspects to a Stop | NIJ (Michigan State Police, WPSTC) | US DOJ | 2013 | report summary | https://nij.ojp.gov/library/publications/studying-how-maneuver-suspects-stop | yes (HTTP); 183-run figure from search snippet of an IADLEST brief (404 now) | 4.4 |
| S51 | AI for Games, 3rd ed. | Millington | (CRC Press) | 2019 | book | https://www.routledge.com/AI-for-Games-Third-Edition/Millington/p/book/9781138483972 | yes | 5.1 |
| S52 | Handling Complexity in the Halo 2 AI (GDC 2005) | D. Isla | Bungie | 2005 | talk / article | https://www.gamedeveloper.com/programming/gdc-2005-proceeding-handling-complexity-in-the-halo-2-ai | yes | 5.1 |
| S53 | A Multi-tiered Level of Detail System for Game AI (MSc) | P. O'Halloran | Trinity College Dublin | 2016 | thesis | https://publications.scss.tcd.ie/theses/diss/2016/TCD-SCSS-DISSERTATION-2016-055.pdf | yes (HTTP) | 5.2 |
| S54 | Optimized Spatial Hashing for Collision Detection of Deformable Objects | Teschner et al. | Freiburg / ETH Zurich | 2003 | paper | https://matthias-research.github.io/pages/publications/tetraederCollision.pdf | yes (primes read) | 5.3 |
| S55 | Fix Your Timestep! | G. Fiedler | Gaffer On Games | 2004 | article | https://gafferongames.com/post/fix_your_timestep/ | yes | 5.4 |
| S56 | Parallelizing the Naughty Dog Engine Using Fibers (GDC 2015) | C. Gyrling | Naughty Dog | 2015 | talk | https://www.gdcvault.com/play/1022186/Parallelizing-the-Naughty-Dog-Engine | yes | 5.4 |

**Gaps (searched, not found):** no public ETH Zurich vehicle-dynamics slides, no Stanford ME227 notes (the course
page https://web.stanford.edu/class/me227/ exists, notes are not public), no Berkeley CE traffic-flow slides, no
Oxford / Cambridge / Imperial deck on these topics, and no peer-reviewed spike-strip deflation model. The
string-stability inequality in §1.3 is the standard form (Wilson & Ward 2011 review, URL not verified); check it
against Knoop [S6] or the Treiber-Kesting book [S3] chapter on stability before coding a test from it.

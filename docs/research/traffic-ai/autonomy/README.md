---
written: 2026-11-26
status: research (AI-assisted, verify before building on it)
---

# Traffic AI: how real self-driving cars see and predict other cars, and what a game can take from it

Scope: Tesla (public talks, release notes, one patent) and Waymo (published papers and blog posts), read for one question: what helps Swish's NPC traffic and police?
Not covered again here: Waymax, datasets and licences ([simulators/](../simulators/README.md)); IDM, MOBIL, reaction time and pursuit laws ([foundations/](../foundations/README.md)).

> **AI-generated research draft (largely written by Claude, reviewed by nobody yet).** Three labels are kept apart in this file:
> **Fact (sourced)** = read on the cited page on 2026-11-26. **Marketing claim** = a company's own statement that nobody outside checked.
> **Reasoning / speculation** = my own inference or design proposal. All CPU costs are my estimates, not measurements.
> Section 6 says which sources were opened; section 7 lists what could not be verified.

## 1. In plain words

- **A self-driving car has two jobs before it can drive: find the other cars, then guess what they do next.** Engineers call these perception and prediction.
- **Tesla's way of seeing:** eight cameras stitched into one top-down map, like eight security cameras merged into a single floor plan. Later it added a 3D "is this block of space full or empty" grid, like Minecraft blocks around the car.
- **Waymo's way of seeing:** cameras plus lidar (a laser tape measure that spins) plus radar (measures speed, works in fog). Three kinds of eyes that cover each other's weak spots.
- **Predicting is guessing several futures, not one.** "That car will probably stay in lane (70 %), might move left (25 %), might brake hard (5 %)." Each guess comes with a path and a fuzziness that grows with time.
- **The newest systems treat driving like predictive text.** Just as a phone guesses your next word, the network guesses each car's next small move, again and again, for every car at once.
- **A game does not need any of the seeing part.** NPCs can read the true position of every car for free. The useful trick is the opposite: make NPCs know *less*, so they behave like people. People look in one direction, cannot see through trucks, and take about a second to react.
- **The guessing part is useful, in a tiny form.** A police car that aims at where you *will be* in three seconds, with two or three lane guesses, looks smart. This costs a few lines of school-level maths, not a neural network.
- **Human-looking traffic does not need a learned brain.** The research networks are large and need a graphics card. The cheap route is to keep the simple driver equations and fit their numbers to recordings of real drivers.
- **Waymo also published a way to score "does this fake traffic look real?"** We can copy the idea with a small offline script: compare our traffic's gaps, speeds and braking against real highway recordings and get one number.

## 2. Tesla

### 2.1 In plain words

**Detecting.** Each of the eight cameras sees a slice of the world. A network turns all eight pictures into one top-down map centred on the car, so a truck that spans three cameras becomes one truck. A short memory of the last moments lets the car keep track of a vehicle that is briefly hidden. From 2022 the car also builds a coarse 3D grid of "occupied / free" space, which catches odd shapes that no "car" or "person" label fits.

**Predicting.** In the 2021 and 2022 systems, the same network that finds cars also estimates their speed and likely motion, and a separate planner tries out many ego paths against those guesses. Since v12 (2024), Tesla says one network goes straight from camera video to steering and pedals. In that design the "prediction" of other cars is hidden inside the network; there is no public equation for it.

### 2.2 Deep dive

**AI Day 2021 (perception stack).** Source: the talk video, read through a detailed third-party write-up (Kimbo Chen, 2021).

- **Fact (sourced, via write-up):** 8 cameras, 1280 x 960, 12-bit HDR, 36 Hz. Per-camera features come from a RegNet backbone with a BiFPN feature pyramid.
- **Fact (sourced, via write-up):** *HydraNet* = one shared backbone with many task heads (detection, lanes, signs). Shared features are computed once; heads can be fine-tuned separately.
- **Fact (sourced, via write-up):** *Vector space* = a transformer maps image features into a bird's-eye-view (BEV) grid. Each BEV cell has a positional-encoding query; attention between the query and per-camera keys picks which pixels matter for that cell. Images are first rectified to a common virtual camera to remove per-car calibration differences.
- **Fact (sourced, via write-up):** a *feature queue* gives memory: one push about every 27 ms (time-based, helps with occlusion) and one about every 1 m travelled (space-based, keeps lane markings while stopped). A spatial RNN fuses the queue.
- **Reasoning:** the attention step is the standard scaled dot-product form $\text{softmax}(QK^\top/\sqrt{d})\,V$ with $Q$ = BEV-cell queries and $K, V$ = camera features. Tesla has not published its exact layer. *Check the talk.*

**AI Day 2022 (occupancy, lanes, planning).**

- **Fact (sourced, engineering.com report + Tesla patent application US 2024/0185445 A1, priority 2022-09-09, inventors Duan, Desai, Lee, Elluswamy):** camera images around the ego go into a model that predicts, per 3D voxel, whether it is occupied. The result is a dataset that driving software can query. The press report adds that the network estimates the chance that objects are hidden behind others and predicts how objects move.
- **Fact (sourced, Analytics India Magazine):** the *lanes network* has three parts: a vision part (eight cameras), a map part (coarse navigation map: lane counts, intersections) and a *language* part that outputs lane positions and connectivity as tokens.
- **Not verified:** the often-repeated details of the lane "language" (autoregressive decoder, tokens for "continue / fork / merge", spline coefficients) appear only in secondary write-ups I could not trace to a slide. Treat as likely, unconfirmed.
- **Marketing claim:** planner decision time cut "from milliseconds to 100 microseconds" per candidate (reported by engineering.com from the talk). No benchmark method was published.

**FSD v12 and later (end-to-end).**

- **Fact (sourced, release notes as mirrored by Not a Tesla App, v12.3.5, 2024-04-19):** the notes say v12 moves city-street driving to a "single end-to-end neural network".
- **Marketing claim (release notes quoted by Electrek, 2024-01-22):** trained on millions of video clips, replacing over 300k lines of explicit C++. The line count is Tesla's own figure.
- **Fact (sourced, Teslarati report of Ashok Elluswamy's ICCV 2025 talk and X post, 2025-10-24):** inputs are multi-camera video, navigation maps and vehicle kinematics; gradients flow from the control outputs back to the sensor inputs; Tesla also described a learned "neural world simulator" for closed-loop testing and Gaussian-splatting scene reconstruction.
- **Marketing claim (same talk):** the fleet supplies the equivalent of "500 years of driving per day".
- **Reasoning:** an end-to-end planner trained by imitation is, mathematically, a policy $\pi_\theta(a_t \mid o_{\le t})$ fit to maximise the likelihood of human actions. Prediction of other cars is implicit. Nothing in it can be lifted into a game.

**Takeaways for Swish (reasoning).** (1) The BEV idea is what a game already has for free: one top-down, ego-centred frame. Do all NPC reasoning in road coordinates $(s, d)$, never in per-camera views. (2) The feature queue is "object permanence": a police unit that loses sight should keep a decaying belief, not forget instantly. (3) The lane network's output, a lane *graph*, is exactly `CorridorNetwork`.

## 3. Waymo

### 3.1 In plain words

**Detecting.** A Waymo car carries cameras (colour, signs, lights), lidar (exact distance to every surface, day or night) and radar (speed of objects, works in rain). Software fuses them into a list of boxes: "car here, this big, moving this fast", tracked over time with a stable ID.

**Predicting.** The tracked boxes and the map are drawn as simple line segments (lane centre lines, each car's recent path). A network reads these lines and outputs, for each car, a handful of possible future paths with a probability each. Newer models predict all cars together so the futures do not contradict each other, and the newest ones spell out each car's future one small step at a time, like predictive text.

### 3.2 Deep dive

**Sensors and perception.**

- **Fact (sourced, Waymo blog, 2024-08-19):** the 6th-generation Waymo Driver has 13 cameras, 4 lidar, 6 radar and an array of external audio receivers, with overlapping fields of view.
- **Marketing claim (same post):** range "up to 500 metres", lower cost, safety-critical redundancy kept. No test data given.
- **Fact (sourced, Sun et al., CVPR 2020, Waymo Open Dataset):** perception is trained and benchmarked as 2D boxes (camera) and 3D boxes (lidar) with consistent IDs across frames, on 1,150 scenes of 20 s. Consistent IDs across frames is what "tracking" means.
- **Fact (sourced, Waymo blog, 2025-12-09):** Waymo describes its current "Waymo Foundation Model" as a sensor-fusion encoder (camera + lidar + radar over time, outputs objects and semantics), a driving VLM (camera, built on Gemini, for rare situations) and a "world decoder" that outputs predicted behaviour of other road users, maps and trajectories.
- **Reasoning:** the papers below are research. Waymo does not publish which model runs in the car.

**Behaviour prediction: the paper line.**

| Paper (year, venue) | Idea in one line | Game-relevant lesson |
|---|---|---|
| VectorNet (Gao et al., CVPR 2020) | Represent lanes and agent tracks as polylines (vectors); a graph network encodes each polyline, then a global graph models interactions. No rendered images. | Swish's lane arrays are already this representation. |
| MultiPath (Chai et al., CoRL 2019) | Fixed set of $K$ *anchor* trajectories; predict a probability per anchor and a Gaussian offset per waypoint. | The template for transfer (b): few hypotheses, each with a weight and a growing uncertainty. |
| MultiPath++ (Varadarajan et al., 2021, arXiv) | Replaces raster input with polylines and raw agent state; anchors become learned embeddings; ensembles. | Anchors need not be hand-made, but hand-made is fine for a highway. |
| Scene Transformer (Ngiam et al., ICLR 2022) | Predict all agents jointly; a masking scheme lets one model do marginal, joint and goal-conditioned prediction. | Joint futures avoid "both cars take the same gap". IDM + MOBIL gets this for free by simulating forward. |
| Wayformer (Nayakanti et al., 2022, arXiv) | Plain attention encoder-decoder; early fusion of all inputs works best; latent queries keep it cheap. | Simplicity won. No lesson beyond that. |
| MotionLM (Seff et al., ICCV 2023) | Trajectories as discrete motion tokens; autoregressive sampling for all agents. | Rollouts by sampling small steps is what a traffic sim already does. |
| EMMA (Hwang et al., 2024, TMLR) | A multimodal LLM maps camera frames directly to trajectories, objects and road graph, all as text. | None for a game. Camera-only, few frames, no lidar/radar (Waymo's own stated limits). |

**MultiPath equations (Fact, read from the paper, eqs. 1 to 3).** With scene context $x$, anchors $a^k$, and waypoints $s_t$:

$$\pi(a^k \mid x) = \frac{\exp f_k(x)}{\sum_i \exp f_i(x)},\qquad \phi(s_t^k \mid a^k, x) = \mathcal N\big(s_t^k \,\big|\, a_t^k + \mu_t^k(x),\ \Sigma_t^k(x)\big)$$

$$p(s \mid x) = \sum_{k=1}^{K} \pi(a^k \mid x)\prod_{t=1}^{T}\phi(s_t \mid a^k, x)$$

The paper splits uncertainty in two: *intent* (which anchor, e.g. which lane) and *control* (wobble around that anchor). Anchors come from k-means over training trajectories. Training maximises log-likelihood, with the anchor closest to the true future as the target class.

**MotionLM equations (Fact, read from the paper, eqs. 1 to 2).** With $A_t$ = the set of all agents' motion tokens at step $t$ and scene $S$:

$$p_\theta(A_1,\dots,A_T \mid S) = \prod_{t=1}^{T} p_\theta(A_t \mid A_{<t}, S),\qquad p_\theta(A_t \mid A_{<t}, S) = \prod_{n=1}^{N} p_\theta(a_t^n \mid A_{<t}, S)$$

Tokens are quantised $(\Delta x, \Delta y)$ steps, 13 bins per axis, so $13^2 = 169$ tokens, at 2 Hz over 8 s. The paper justifies treating agents as independent within one 0.5 s step by noting that drivers need at least about 500 ms to lift off the accelerator when the car ahead brakes. That is a reaction-time argument inside a Waymo paper, and it supports running NPC decisions at 2 to 10 Hz.

**Data and evaluation.**

- **Fact (sourced, Ettinger et al., 2021):** Waymo Open Motion Dataset (WOMD): over 100,000 scenes of 20 s at 10 Hz, more than 570 hours, over 1,750 km of road, six US cities.
- **Fact (sourced, Gulino et al., 2023):** Waymax is a JAX simulator on accelerators that replays WOMD scenes with controllable agents. Details and licence: [simulators/](../simulators/README.md).
- **Fact (sourced, Montali et al., NeurIPS 2023 Datasets and Benchmarks):** the Waymo Open Sim Agents Challenge (WOSAC) gives 1.1 s of history and asks for 32 simulated futures of 8 s at 10 Hz for every agent. Agents must run closed-loop (autoregressive at 10 Hz).

**The WOSAC realism meta-metric (Fact, read from the paper, section 4.2 and appendix A.6).**

1. For each scenario and each of 9 features, build a histogram from the 32 simulated rollouts. Laplace smoothing with pseudocount 0.1 avoids empty bins.
2. Score the *logged* (real) value under that histogram as a negative log-likelihood, and average over time: $m = \exp\big(-\tfrac{1}{\sum_t v_t}\sum_t v_t\,\text{NLL}_t\big)$, with $v_t$ the validity mask.
3. The 9 features: linear speed, linear acceleration, angular speed, angular acceleration (kinematic); distance to nearest object, collision, time-to-collision (interaction); distance to road edge, road departure (map).
4. Composite over $N$ scenarios and $M = 9$ features:

$$\mathcal M^K = \frac{1}{N}\sum_{i=1}^{N}\sum_{j=1}^{M} w_j\, m^K_{i,j},\qquad \sum_j w_j = 1,\quad K = 32$$

Collision and road-departure weights are 2x the others. Time-to-collision is the time until hitting the followed vehicle assuming constant speeds.

| Agent (2023 test split) | Composite |
|---|---:|
| Random | 0.155 |
| Constant velocity | 0.287 |
| Wayformer, same sample repeated, replan at 10 Hz | 0.338 |
| Wayformer, same sample repeated, replan at 2 Hz | 0.575 |
| Best 2023 entry (MVTE) | 0.645 |
| Logged oracle (real data replayed) | 0.722 |

- **Fact (sourced):** real data itself scores only 0.722, because the metric is a likelihood over a spread, not a match to one path.
- **Fact (sourced, 2025 challenge page):** later editions added a traffic-light-violation feature, a vehicle-only filter for time-to-collision, smoothed speed/acceleration estimates and capsule-shaped collision checks. Earlier leaderboards keep their old scores, so numbers across years do not compare.
- **Fact (sourced):** the paper notes that dataset-level distribution distances (it names Jensen-Shannon and Wasserstein in earlier work) showed "limited sensitivity" in its experiments. That is why WOSAC scores per scenario. Section 4(d) explains why Swish must still use the dataset-level form.

## 4. What transfers to a game

NPCs read the true world state, so the perception stack is not needed. What transfers is (a) the *limits* of perception, as a behaviour feature, (b) a tiny prediction of the player, (c) data-fit motion, (d) a realism score. Everything in this section is **Reasoning / speculation** unless marked. CPU figures are rough estimates for one core; the IDM step itself was budgeted at about 3 microseconds in [simulators/ section 4.1](../simulators/README.md).

### (a) Imperfect awareness for NPCs and police

**Why.** Ground-truth NPCs brake the instant you cut in and police always know where you are. Both look robotic and unfair. Real stacks spend most effort on occlusion and tracking; a game gets human-looking flaws by *removing* knowledge.

**Human numbers (Fact, sourced).**

| Situation | Perception-brake reaction time | Source |
|---|---|---|
| Expected signal | about 0.7 s (0.5 s perceive + 0.2 s move foot) | Green 2000, as summarised by the author |
| Unexpected but common (brake lights) | about 1.25 s | same |
| Surprise (object enters path) | about 1.5 s | same |
| Extra for phone or other mental load | +0.3 s to over 1 s | same |
| Highway design value | 2.5 s (with 11.2 ft/s² deceleration) | TxDOT Roadway Design Manual, AASHTO-based |
| Real rear-end emergencies | braking usually starts under 1 s after looming passes a threshold; mean 0.42 s after the driver first sees $\tau^{-1} \ge 0.2\ \text{s}^{-1}$ (eyes-off cases, 141 of 142 within 1 s) | Markkula et al. 2016, 116 crashes + 241 near-crashes |
| Accelerator release when leader brakes | at least about 0.5 s | cited inside MotionLM |

**Mechanism.**

1. **Reaction delay.** Feed IDM a delayed copy of the leader's gap and speed. This is the ring buffer already proposed in [foundations/ 2.2](../foundations/README.md): persona delay $T'$ drawn from 0.7 to 1.5 s, distracted 1.5 to 2.5 s. Keep $T' <$ the IDM time headway $T$, or add anticipation, or the platoon becomes unstable.
2. **Looming trigger for hard braking.** Markkula's result says emergency braking is tied to visual looming, not to a clock that starts at "hazard onset". Looming is $\tau^{-1} = \dot\theta/\theta$ (Fact, definition from the paper) with $\theta$ the angle the lead car's width $w$ covers. For small angles (my derivation):

$$\theta \approx \frac{w}{s},\qquad \tau^{-1} = \frac{\dot\theta}{\theta} \approx \frac{\Delta v}{s} = \frac{1}{\text{TTC}}$$

   So: an NPC that is not paying attention ignores the leader until $\Delta v / s > 0.2\ \text{s}^{-1}$, then brakes about 0.4 s later, harder when the value is larger. One division per tick.
3. **View cone.** A target is *seen* if it is in range and inside an angle: $\hat f \cdot (p_\text{target} - p) / \lVert p_\text{target} - p\rVert > \cos\alpha$. Suggested design values (not sourced): forward cone $\alpha$ = 60 degrees to 250 m, mirror cone 20 degrees to 80 m, checked only at a persona "mirror glance" rate of 0.2 to 1 Hz. A lane change may only start after a mirror glance in which the gap was seen. Low glance rate = the driver who cuts you off.
4. **Occlusion.** In Frenet coordinates, vehicle $B$ hides target $C$ from observer $A$ when $s_A < s_B < s_C$ and $B$'s lateral interval covers the sight line's lateral position at $s_B$. One interpolation and one interval test per blocker; only trucks and vans need to count as blockers. Police lose the player behind a truck or over a crest.
5. **Attention budget.** Each NPC tracks at most $k$ objects (2 to 4), ranked by looming $\tau^{-1}$. Everything else is unseen. This is a crude form of the "latent query" bottleneck in Wayformer, and it also caps CPU cost.
6. **Belief for police (object permanence).** While unseen, the pursuer keeps a last-seen state and propagates it with the motion model from (b). Position uncertainty grows as $\sigma(t) = \sigma_0 + \sigma_v\,t$. Search radius = $2\sigma$. When $\sigma$ exceeds a threshold the unit switches to "search", which matches the "police only chase what they see" rule in [games/](../games/README.md).

**CPU cost per agent (estimate).** Delay buffer read: about 10 to 20 ns. Looming: one divide. View cone: about 10 ns per candidate, at most 8 candidates from the lane arrays. Occlusion: about 0.1 to 0.5 microseconds per target. Total well under 1 microsecond for ambient NPCs, a few microseconds for police. Memory: 160 bytes per NPC for the 2 s buffer.

### (b) Predicting the player's path (interception and yielding)

**Why.** A police unit that steers at the player's current position always ends in a tail chase ([foundations/ 4.1](../foundations/README.md)). An NPC that yields only after the player is already in its lane looks late. Both need the player's position a few seconds ahead.

**Three motion models, state $(x, y, \theta, v, \omega, a)$ = position, heading, speed, yaw rate, longitudinal acceleration.**

*Constant velocity (CV):*

$$x(t) = x_0 + v\cos\theta_0\, t,\qquad y(t) = y_0 + v\sin\theta_0\, t$$

*Constant turn rate and velocity (CTRV)* (Fact, as given in the ufil documentation, which cites Bar-Shalom et al. 2001 and Schubert et al. 2008):

$$x(t) = x_0 + \frac{v}{\omega}\big[\sin(\theta_0 + \omega t) - \sin\theta_0\big],\qquad y(t) = y_0 + \frac{v}{\omega}\big[\cos\theta_0 - \cos(\theta_0 + \omega t)\big],\qquad \theta(t) = \theta_0 + \omega t$$

*Constant turn rate and acceleration (CTRA).* With $\theta_t = \theta_0 + \omega t$ and $v_t = v_0 + a t$:

$$x(t) = x_0 + \frac{v_t\sin\theta_t - v_0\sin\theta_0}{\omega} + \frac{a\,(\cos\theta_t - \cos\theta_0)}{\omega^2}$$

$$y(t) = y_0 + \frac{-v_t\cos\theta_t + v_0\cos\theta_0}{\omega} + \frac{a\,(\sin\theta_t - \sin\theta_0)}{\omega^2}$$

$$v(t) = v_0 + a t,\qquad \theta(t) = \theta_0 + \omega t,\qquad \omega,\ a\ \text{constant}$$

When $|\omega| < 10^{-4}$ rad/s, use the straight-line limit $x = x_0 + (v_0 t + \tfrac12 a t^2)\cos\theta_0$, $y = y_0 + (v_0 t + \tfrac12 a t^2)\sin\theta_0$. Clamp $v_t \ge 0$ (stop the clock at $t = -v_0/a$ when braking).

> **Check paper.** I derived the CTRA equations by integrating $\dot x = (v_0 + a t)\cos(\theta_0 + \omega t)$ and confirmed them against numerical integration for two test cases on 2026-11-26. I could not open Schubert, Richter and Wanielik (2008), the usual reference. The ufil documentation page shows a different acceleration term, which failed the same numerical check; do not copy it.

**Which model for Swish.**

- On a highway the road curves, so a Cartesian CV prediction leaves the road within seconds. Do CV or constant-acceleration in **Frenet** coordinates instead: $s(t) = s_0 + v_s t + \tfrac12 a_s t^2$, and $d(t)$ from the lane hypothesis below. The road geometry then bends the prediction for free.
- Use Cartesian CTRA only when the player is not following a lane: spinning, crossing the median, on a ramp gore, or inside a PIT manoeuvre. Yaw rate $\omega$ and acceleration $a$ come from the player's physics state, or from the alpha-beta filter in the pursuit notes if the pursuer must "observe" them.

**Multi-hypothesis, in the spirit of MultiPath.** Replace the learned parts with hand-made ones:

- **Anchors** $m \in \{\text{keep},\ \text{left},\ \text{right},\ \text{exit ramp}\}$, optionally times $\{\text{hold},\ \text{brake}\}$: 4 to 8 hypotheses. Each is a target lateral offset $d_m$ reached with a smooth blend over a lane-change time $T_\text{lc}$ of 3 to 5 s.
- **Weights** by a recursive Bayes update on the observed lateral velocity $\dot d_\text{obs}$, once per tick:

$$w_m \leftarrow \frac{\max(\epsilon,\ w_m)\ \mathcal N\big(\dot d_\text{obs};\ \dot d_m,\ \sigma_{\dot d}^2\big)}{\sum_j \max(\epsilon,\ w_j)\ \mathcal N\big(\dot d_\text{obs};\ \dot d_j,\ \sigma_{\dot d}^2\big)}$$

  The floor $\epsilon$ (about 0.02) lets a hypothesis come back. Priors: a turn signal multiplies its side by about 5; a blocked lane multiplies by about 0.1; an upcoming exit raises "exit ramp" as the gore approaches.
- **Spread.** Position uncertainty per hypothesis grows with time, $\sigma_s(t) = \sigma_a t^2/2$ along the road and a fixed fraction of lane width across it. This is MultiPath's "control uncertainty" with a formula instead of a network.
- **Use.** Police: aim proportional navigation at the top hypothesis at time-to-go if $w_\text{top} > 0.6$; otherwise straddle the two best lanes. Roadblock placement: pick the lane set whose summed weight exceeds 0.9. Yielding NPC: if $\sum_m w_m\,[\text{player occupies my lane within my headway}] > 0.3$, treat the player as a virtual leader in IDM. This makes NPCs open a gap *before* the cut-in completes, as attentive drivers do.

**CPU cost (estimate).** CV: about 5 ns per step. CTRA: 4 trig calls, about 50 to 100 ns per step. Full multi-hypothesis: 8 hypotheses x 8 steps (4 s at 2 Hz) = 64 evaluations, about 2 to 5 microseconds. **It is computed once per frame for the player and shared by every NPC and police unit**, so the per-agent cost is one table lookup. Predicting NPCs for each other is not needed: IDM and MOBIL already react to true state.

### (c) Making NPC trajectories look human: learned or data-fit motion vs IDM

**What the research says (Fact, sourced).**

- Learned sim agents are clearly more realistic than naive ones by WOSAC's measure: 0.645 for the best 2023 entry against 0.287 for constant velocity.
- They are fragile in closed loop. The same Wayformer scored 0.575 when replanning at 2 Hz and 0.338 at 10 Hz, because it was trained open-loop.
- The state of the art (MotionLM, and SMART at NeurIPS 2024) is a GPT-style transformer over motion tokens, run on a GPU.
- On the nuPlan planning benchmark, Dauner et al. (CoRL 2023) found learned planners limited in closed loop and showed that simple rule-based priors remain valuable.

**Assessment (Reasoning).**

- **Skip a learned network at runtime.** Swish's GPU is spent on rendering; MoltenVK has no spare inference path; the training data (WOMD) is urban, non-commercial, and has few 100 mph players weaving through traffic. A network would be out of distribution exactly where the game happens. IDM's hard safety term is also a feature: it cannot be argued into a collision.
- **Adapt: keep IDM + MOBIL, fit their numbers and their noise to data.** Three cheap layers on top of the plan in [foundations/ 2.1](../foundations/README.md):
  1. *Parameter distributions* fitted per driver from highD / NGSIM (already planned).
  2. *Action noise with memory.* Real acceleration is not white noise. Add an Ornstein-Uhlenbeck term $\dot\eta = -\eta/\tau_\eta + \sigma_\eta\,\xi(t)$ to the IDM output, with $\tau_\eta$ and $\sigma_\eta$ fitted so the acceleration and jerk histograms match the data. Suggested starting values (not sourced): $\tau_\eta$ 2 to 5 s, $\sigma_\eta$ 0.1 to 0.3 m/s².
  3. *Lane-change shape from data.* Fit the lane-change duration distribution (highD has about 5,600 complete lane changes) and sample $T_\text{lc}$ per manoeuvre instead of one constant.
- **Optional later: a motion-token table without a network.** Quantise real $(\Delta s, \Delta d)$ steps at 2 Hz into a small vocabulary, MotionLM style, and store an empirical transition table conditioned on a coarse context (gap bin, closing-speed bin, lane-change phase). Sampling is one table lookup. This is a Markov chain, not a transformer. I have not seen it evaluated; treat it as an experiment, not a plan.

**CPU cost per agent (estimate).** OU noise: one multiply-add and one random number, about 10 ns. Sampled $T_\text{lc}$: zero at runtime. Token table: about 20 ns per 2 Hz step plus about 100 kB of shared table. A transformer sim agent: not feasible per frame on CPU.

### (d) A cheap WOSAC-like realism score

**Why WOSAC cannot be copied directly.** WOSAC scores each *logged scenario* against 32 re-simulations of that same scenario. Swish's road is procedural; there is no logged scene to replay. So the comparison has to be dataset-level: all gaps Swish produces against all gaps in highD. The WOSAC authors found that form less sensitive, which is acceptable here: the score is a tuning aid and regression alarm, not a leaderboard.

**Which distributions.**

| Feature | Definition | Why | Suggested bins (design values) |
|---|---|---|---|
| Time headway | $\text{THW} = s / v$ to the leader, when a leader is within 150 m | the signature of car-following; fixes IDM $T$ | 0 to 6 s, 0.25 s |
| Speed, normalised | $v / \bar v_\text{lane}$ or $v / v_\text{limit}$ | raw speeds differ (autobahn vs LIE); spread is what matters | 0.5 to 1.5, 0.05 |
| Acceleration | longitudinal $\dot v$ | catches robotic smoothness or twitchiness | -6 to +4 m/s², 0.25 |
| Jerk | $\ddot v$ | comfort; exposes missing noise model | -5 to +5 m/s³, 0.5 |
| Inverse time-to-collision | $\text{TTC}^{-1} = \max(0, \Delta v)/s$ | bounded, unlike TTC; WOSAC's interaction term | 0 to 1 s⁻¹, 0.05 |
| Lane-change rate | changes per vehicle-km (a scalar) | fixes MOBIL threshold and politeness | compare as a ratio |
| Hard gates | collisions and off-road events per vehicle-hour | WOSAC weights these 2x; here they must be zero | not binned |

Sanity anchor (computed from the highD abstract: 5,600 lane changes over 45,000 km): about **0.12 lane changes per vehicle-km**, one per 8 km.

**Which distance.**

- **Jensen-Shannon distance** on fixed-bin histograms $P$ (Swish) and $Q$ (data), with $M = \tfrac12(P+Q)$ (Fact, formula as in the SciPy reference):

$$\text{JSD}(P, Q) = \sqrt{\tfrac12 D_\text{KL}(P\,\Vert\,M) + \tfrac12 D_\text{KL}(Q\,\Vert\,M)}$$

  Symmetric, finite even with empty bins, and with base-2 logs it lies in $[0, 1]$ (the bound is from memory, *check*). Good for a single score.
- **Wasserstein-1** on the raw samples (Fact, CDF form as in the SciPy reference), with $U, V$ the two cumulative distributions:

$$W_1(u, v) = \int_{-\infty}^{+\infty} \lvert U(x) - V(x)\rvert\,dx$$

  It is in the feature's own units ("our headways are 0.3 s too long on average"), so it tells you which way to turn the knob. Unbounded, so poor for a combined score.
- **Histogram likelihood (the WOSAC form).** Build the smoothed Swish histogram $q_j$ (pseudocount 0.1) and score the real samples: $m_j = \exp\big(\tfrac{1}{n}\sum_i \log q_j(x_i)\big)$. Closest to WOSAC, but asymmetric and sensitive to bin width.

**Proposed score.**

$$R = \sum_j w_j\,\big(1 - \text{JSD}_j\big),\qquad \sum_j w_j = 1$$

Equal weights to start; report $W_1$ per feature next to it for tuning; report the hard gates separately and fail the run if they are not zero. Calibrate what "good" means the WOSAC way, with baselines: real data split in two halves against itself (the ceiling, like the logged oracle's 0.722), default-parameter IDM, and constant-speed cars (the floor).

**Against what.** NGSIM US-101 and I-80 first (US freeways, 10 Hz, CC BY-SA 3.0, so the reference histograms can live in the repo; the data is noisy and mostly congested, smooth before differentiating). highD second (clean, free-flow to dense, but German and non-commercial: keep only derived histograms). Compare like with like: bin by density or mean speed before comparing.

**CPU cost.** Zero at runtime. An offline script over a headless run's CSV log. Logging $(t, \text{id}, s, d, v, a, \text{lane})$ at 10 Hz for 500 cars is about 100 kB/s uncompressed.

### Summary table

| Idea | What the player would see | Mechanism | CPU cost per agent (estimate) | Verdict |
|---|---|---|---|---|
| (a) Reaction delay | NPCs brake a beat late; chain reactions ripple back | delayed inputs to IDM, 0.7 to 1.5 s by persona | about 20 ns, 160 B | **copy** (already in foundations 2.2) |
| (a) Looming-triggered braking | distracted drivers react late, then hard | brake when $\Delta v/s > 0.2\ \text{s}^{-1}$, about 0.4 s later | 1 divide | **adapt** (from Markkula 2016) |
| (a) View cone + mirror glance | some drivers cut you off; others wait | dot-product cone, glance rate per persona | about 0.1 microseconds | **adapt** |
| (a) Occlusion + last-seen belief (police) | you can hide behind a truck; cops search where you were heading | Frenet interval test; belief grows $\sigma_0 + \sigma_v t$ | about 1 to 3 microseconds, police only | **adapt** |
| (a) Camera/lidar perception, BEV nets, occupancy nets | nothing | neural networks on sensor data | GPU | **skip** |
| (b) Frenet constant-velocity/acceleration prediction | cops cut you off on curves instead of tailing | $s_0 + v t + \tfrac12 a t^2$ along the lane | about 5 ns per step, shared | **copy** |
| (b) CTRA | cops read your spin or ramp dive correctly | closed-form arc with acceleration | about 0.1 microseconds per step, shared | **adapt** (off-lane cases only) |
| (b) Lane hypotheses (MultiPath spirit) | roadblocks cover the lanes you could reach; NPCs open a gap before you finish the cut-in | 4 to 8 anchors, Bayes weights, growing spread | 2 to 5 microseconds once per frame | **adapt** |
| (b) Learned predictor (Wayformer, MotionLM) | nothing extra | transformer | GPU | **skip** |
| (c) Fitted IDM/MOBIL distributions + OU noise + sampled lane-change time | traffic that is uneven like real traffic | data fit offline, noise at runtime | about 10 ns | **adapt** |
| (c) Motion-token Markov table | possibly more natural speed wobble | empirical transition table at 2 Hz | about 20 ns | **skip for now** (experiment) |
| (c) Learned sim agent at runtime | marginal | GPT-style model | GPU | **skip** |
| (d) Realism score | nothing directly; fewer "that looks wrong" moments | JS distance on 5 histograms + lane-change rate + hard gates | 0 (offline) | **adapt** (dataset-level, not per-scenario) |

## 5. Choices for you

1. **How blind should ambient NPCs be?**
   Options: (A) all-knowing; (B) reaction delay only; (C) delay + looming trigger + mirror glances.
   **Recommended: C**, behind one persona field each, default tuned mild. It is where "distracted" and "aggressive" personas become visible, and it costs nanoseconds.
2. **Do police cheat?**
   Options: (A) always know the player's position; (B) line of sight with occlusion and a decaying last-seen belief; (C) B plus radio sharing between units that currently see the player.
   **Recommended: C.** It matches the "fair police" finding in [games/](../games/README.md) and gives the player a real way to escape.
3. **How do pursuers predict the player?**
   Options: (A) current position; (B) Frenet constant-acceleration, one path; (C) B plus 4 to 8 lane hypotheses, CTRA when off-lane.
   **Recommended: start with B, add C when roadblocks and box-ins are built.** B alone already ends the tail chase.
4. **Learned motion or fitted equations?**
   Options: (A) IDM/MOBIL with hand-set numbers; (B) fitted distributions + OU noise + sampled lane-change time; (C) neural sim agent.
   **Recommended: B.** C is a research project with a licence problem and no CPU path.
5. **Build the realism score, and when?**
   Options: (A) no score, judge by eye; (B) offline JS-distance scorecard against NGSIM, then highD; (C) full per-scenario WOSAC clone.
   **Recommended: B, right after T1 (basic IDM) works**, so every later tuning change has a number. C needs replayable logged scenes Swish does not have.

## 6. Sources

"Opened" = the page was fetched and the listed facts were read on 2026-11-26. "Partly" = page opened but some metadata was not visible. "No" = seen only as a search result.

| # | Source | Year | Opened and checked? | Used for |
|---|---|---|---|---|
| 1 | Tesla, *Tesla AI Day 2021* (video). https://www.youtube.com/watch?v=j0z4FweCy4M | 2021 | Partly: page title confirmed; channel, date and content not readable by the fetch tool | 2.2 anchor for the 2021 talk |
| 2 | Kimbo Chen, *Tesla AI Day - Vision* (blog write-up). https://kimbochen.github.io/blog/2021/11/09/tesla-ai-day-vision.html | 2021 | Yes | HydraNet, vector space, feature queue, camera numbers |
| 3 | Tesla, *Tesla AI Day 2022* (video). https://www.youtube.com/watch?v=ODSJsviD_SU | 2022 | Partly: page title only | 2.2 anchor for the 2022 talk |
| 4 | M. Greenwood, *Tesla AI Day 2022: "Tesla Is Not a Car Company"*, engineering.com. https://www.engineering.com/tesla-ai-day-2022-tesla-is-not-a-car-company/ | 2022 | Yes | occupancy network summary, 100-microsecond claim |
| 5 | M. Pandey, *The Brilliant Language Of Lanes*, Analytics India Magazine. https://analyticsindiamag.com/ai-trends/the-brilliant-language-of-lanes | 2022 | Yes (the fetch reported a June 2022 date, which is before the event; date unreliable) | lanes network three parts |
| 6 | Tesla Inc., US 2024/0185445 A1, *Artificial intelligence modeling techniques for vision-based occupancy determination* (Duan, Desai, Lee, Elluswamy). https://patents.google.com/patent/US20240185445A1/en | 2024 (priority 2022) | Yes (summary and metadata; claims text not read) | occupancy as queryable voxels |
| 7 | Not a Tesla App, *FSD (Supervised) v12.3.5* release notes, update 2024.3.20. https://www.notateslaapp.com/software-updates/version/2024.3.20/release-notes | 2024 | Yes (third-party mirror of Tesla's notes) | v12 end-to-end wording |
| 8 | F. Lambert, *Tesla finally releases FSD v12, its last hope for self-driving*, Electrek. https://electrek.co/?p=345741 | 2024 | Yes | "millions of clips", 300k lines claim |
| 9 | S. Alvarez, *Tesla VP explains why end-to-end AI is the future of self-driving*, Teslarati. https://www.teslarati.com/tesla-vp-explains-why-end-to-end-ai-future-self-driving/ | 2025 | Yes | ICCV 2025 talk: inputs, world simulator, data claim |
| 10 | S. Jeyachandran, *Meet the 6th-generation Waymo Driver*, Waymo blog. https://waymo.com/blog/2024/08/meet-the-6th-generation-waymo-driver/ | 2024 | Yes | sensor counts, range claim |
| 11 | Waymo AI Team, *Demonstrably Safe AI For Autonomous Driving*, Waymo blog. https://waymo.com/blog/2025/12/demonstrably-safe-ai-for-autonomous-driving | 2025 | Yes | Waymo Foundation Model parts |
| 12 | Sun et al., *Scalability in Perception for Autonomous Driving: Waymo Open Dataset*, CVPR 2020. https://arxiv.org/abs/1912.04838 | 2019 | Yes (abstract) | perception benchmark, tracking IDs |
| 13 | Gao, Sun, Zhao, Shen, Anguelov, Li, Schmid, *VectorNet: Encoding HD Maps and Agent Dynamics from Vectorized Representation*, CVPR 2020. https://arxiv.org/abs/2005.04259 | 2020 | Yes (abstract) | polyline representation |
| 14 | Chai, Sapp, Bansal, Anguelov, *MultiPath: Multiple Probabilistic Anchor Trajectory Hypotheses for Behavior Prediction*, CoRL 2019. https://arxiv.org/abs/1910.05449 | 2019 | Yes (abstract + PDF section 3, eqs. 1 to 3) | anchor GMM equations |
| 15 | Varadarajan et al., *MultiPath++: Efficient Information Fusion and Trajectory Aggregation for Behavior Prediction*. https://arxiv.org/abs/2111.14973 | 2021 | Yes (abstract) | learned anchors |
| 16 | Ngiam et al., *Scene Transformer: A unified architecture for predicting multiple agent trajectories*, ICLR 2022. https://arxiv.org/abs/2106.08417 | 2021 | Yes (abstract) | joint prediction, masking |
| 17 | Nayakanti, Al-Rfou, Zhou, Goel, Refaat, Sapp, *Wayformer: Motion Forecasting via Simple & Efficient Attention Networks*. https://arxiv.org/abs/2207.05844 | 2022 | Yes (abstract) | early fusion, latent queries |
| 18 | Seff et al., *MotionLM: Multi-Agent Motion Forecasting as Language Modeling*, ICCV 2023. https://arxiv.org/abs/2309.16534 | 2023 | Yes (abstract + PDF section 3) | factorisation, 169 tokens, 2 Hz, 500 ms remark |
| 19 | Hwang et al., *EMMA: End-to-End Multimodal Model for Autonomous Driving*, TMLR. https://arxiv.org/abs/2410.23262 | 2024 | Yes (abstract) | end-to-end multimodal model |
| 20 | Waymo, *Introducing Waymo's Research on an End-to-End Multimodal Model for Autonomous Driving*. https://waymo.com/blog/2024/10/introducing-emma/ | 2024 | Yes | EMMA limits; research, not deployment |
| 21 | Ettinger et al., *Large Scale Interactive Motion Forecasting for Autonomous Driving: The Waymo Open Motion Dataset*. https://arxiv.org/abs/2104.10133 | 2021 | Yes (abstract) | WOMD numbers |
| 22 | Gulino et al., *Waymax: An Accelerated, Data-Driven Simulator for Large-Scale Autonomous Driving Research*. https://arxiv.org/abs/2310.08710 | 2023 | Yes (abstract) | Waymax one-liner |
| 23 | Montali et al., *The Waymo Open Sim Agents Challenge*, NeurIPS 2023 Datasets and Benchmarks. https://arxiv.org/abs/2305.12032 | 2023 | Yes (abstract + PDF v4: sections 2, 4, 5, appendix A.6, Table 3) | meta-metric recipe, baseline scores |
| 24 | Waymo Open Dataset, *Sim Agents Challenge 2025* page. https://waymo.com/open/challenges/2025/sim-agents/ | 2025 | Yes | 2025 metric changes |
| 25 | Dauner, Hallgarten, Geiger, Chitta, *Parting with Misconceptions about Learning-based Vehicle Motion Planning*, CoRL 2023. https://arxiv.org/abs/2306.07962 | 2023 | Yes (abstract only) | rule-based priors vs learned planners |
| 26 | Wu, Feng, Gao, Kan, *SMART: Scalable Multi-agent Real-time Motion Generation via Next-token Prediction*, NeurIPS 2024. https://arxiv.org/abs/2405.15677 | 2024 | Yes (abstract) | token-based sim agents |
| 27 | M. Green, *Driver Reaction Time* (author's summary of Green 2000, "How Long Does It Take to Stop?", *Transportation Human Factors* 2(3), 195-216). https://visualexpert.com/Resources/reactiontime.html | 2000 / page 2024 | Yes (summary page; journal article not opened) | 0.7 / 1.25 / 1.5 s reaction times |
| 28 | Markkula, Engström, Lodin, Bärgman, Victor, *A farewell to brake reaction times? Kinematics-dependent brake response in naturalistic rear-end emergencies*, Accident Analysis and Prevention 95, 209-226. https://eprints.whiterose.ac.uk/id/eprint/102162/ | 2016 | Yes (accepted-version PDF) | looming threshold 0.2 s⁻¹, 0.42 s |
| 29 | TxDOT, *Roadway Design Manual*, section 4.11.1 Stopping Sight Distance. https://www.txdot.gov/manuals/des/rdw/chapter-4--basic-design-criteria/4-11-sight-distance/4-11-1-stopping-sight-distance.html | current | Yes | 2.5 s design value, 11.2 ft/s² |
| 30 | ufil documentation, *Constant Turn Rate and Velocity* model page. https://bassamlab.github.io/ufil-docs/concept/models/constant_turn_rate_velocity.html | n.d. | Yes | CTRV equations |
| 31 | Schubert, Richter, Wanielik, *Comparison and evaluation of advanced motion models for vehicle tracking*, FUSION 2008 | 2008 | **No** (search listing only; dblp and publisher pages blocked) | standard CTRA reference |
| 32 | Krajewski, Bock, Kloeker, Eckstein, *The highD Dataset*, ITSC 2018. https://arxiv.org/abs/1810.05642 | 2018 | Yes (abstract) | lane-change count, distance |
| 33 | FHWA, *Next Generation Simulation (NGSIM) Vehicle Trajectories and Supporting Data*. https://catalog.data.gov/dataset/next-generation-simulation-ngsim-vehicle-trajectories-and-supporting-data | 2005-2006 data | Yes | sites, 10 Hz, CC BY-SA 3.0 |
| 34 | SciPy reference, `scipy.spatial.distance.jensenshannon`. https://docs.scipy.org/doc/scipy/reference/generated/scipy.spatial.distance.jensenshannon.html | current | Yes | JS distance formula |
| 35 | SciPy reference, `scipy.stats.wasserstein_distance`. https://docs.scipy.org/doc/scipy/reference/generated/scipy.stats.wasserstein_distance.html | current | Yes | Wasserstein-1 CDF form |

## 7. Not verified / gaps

- **Tesla talks themselves.** The fetch tool could confirm only the page titles of the two AI Day videos, not their content, channel or dates. Everything technical about AI Day 2021 comes through one personal blog write-up; AI Day 2022 comes through two press articles and one patent application. No Tesla slide was read directly.
- **"Language of lanes" internals** (autoregressive decoding, token types, spline output) and the **AI Day 2022 planner** ("interaction search", per-candidate timings): found only in secondary pages, one of which had wrong citations. Not confirmed.
- **Tesla's own AI page** (tesla.com/AI) returned HTTP 403. Not read.
- **FSD v12 release notes** were read on a third-party mirror and in a news article, not on a Tesla page. The "300k lines" figure is a company statement.
- **ICCV 2025 talk:** read through one news article. A SlidesLive page titled "Building Foundational Models for Robotics at Tesla" exists but lists a different speaker and NeurIPS 2025, so I did not use it. FSD v13/v14 specifics are not covered.
- **Attention formula in 2.2** is the generic transformer form, not Tesla's published layer.
- **Waymo 5th-generation sensor counts** (29 cameras, 5 lidar) appeared in search snippets only; left out of the text.
- **Waymo production stack.** Which published model, if any, runs in the vehicles is not public.
- **VectorNet, MultiPath++, Scene Transformer, Wayformer, EMMA, SMART, Waymax, WOMD:** abstracts only. Architecture details beyond the abstract were not read. Venue is stated only where the arXiv page states it.
- **Dauner et al. 2023:** abstract only; it does not name IDM. The common claim that its rule-based planner extends IDM was not checked.
- **No WOSAC score for plain IDM agents was found.** Whether IDM beats the constant-velocity baseline (0.287) on that metric is unknown to me.
- **CTRA equations:** derived and numerically checked here, not read from Schubert et al. 2008, which I could not open. The CTRA formula on the ufil documentation page failed the numerical check.
- **Johansson and Rumar (1971)** brake reaction study (0.66 s for alerted drivers, behind the 2.5 s design value): seen in search snippets only; not cited in the text. The AASHTO Green Book itself was not opened; the 2.5 s value is from the TxDOT manual.
- **Green (2000):** numbers come from the author's own web summary, not the journal article.
- **Jensen-Shannon bound** of $[0, 1]$ for base-2 logs is from memory; the SciPy page does not state it.
- **Min-jerk lane-change blend** and all "suggested" numbers in section 4 (cone angles, glance rates, OU parameters, bin edges, weights, thresholds) are design proposals, not sourced values.
- **All CPU costs** are order-of-magnitude estimates. Nothing was measured.
- **highD size discrepancy.** The highD arXiv abstract says 16.5 hours of recordings; [simulators/ 2.5](../simulators/README.md) says 147 h. One of them counts something else (possibly driven hours). Reconcile before quoting.
- **Dataset fit to Swish.** highD is German autobahn, NGSIM is 2005 California in mostly congested flow. Neither is the Long Island Expressway. No LIE trajectory data was looked for.

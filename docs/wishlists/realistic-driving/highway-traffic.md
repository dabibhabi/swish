# Highway traffic that builds its own queues

**Phase 4 experiment.** A car enters a wet Long Island highway behind a slow driver. A second driver wants to merge. A queue grows upstream if cars enter faster than they leave. Those observations test individual decisions and collective behavior separately. Start in dry daylight, then repeat with the same arrivals in rain. [Implementation plan](implementation-plan.md) · [Workbook tasks 29 and 35–38](../../../workbook/README.md)

## Give every vehicle a place on the road

Swish already describes road and ramp endpoints, closed exits, carriageway side and station. The corridor driver maintains a double-precision origin shift for rendering. A vehicle on the bridge overhead can be close in world space while having no reachable connection. Resolve leaders on directed lanes and reachable successors. Convert world units to metres at the simulation boundary and make longitudinal distance increase in the direction of travel on each carriageway. [Network geometry](../../../src/scene/Corridor/CorridorNetwork.h) · [Corridor driver](../../../src/scene/Corridor/CorridorDriver.h) · [Units](../../../src/utils/units/Units.h)

Proposed first fixture: two lanes, one merging ramp and a player-controlled car. Sort IDs in each lane by front-bumper station, using ID to break ties. Sorting costs at most $O(N\log N)$ across $N$ cars. The next entry gives the leader, and binary search by station finds neighbors in an adjacent sorted lane in $O(\log n)$ for $n$ entries. At a lane end, project gaps into the successor's station frame. Subtract the leader's length to obtain bumper clearance. Initially compare each indexed answer against a slow scan on a small fixture. Incremental indexing is worth investigating when the measured sort cost dominates the budget.

```mermaid
graph LR
    A[Fixed tick snapshot] --> B[Order vehicles by lane and station]
    B --> C[Evaluate following and merge proposals]
    C --> D[Reserve conflicting lane changes]
    D --> E[Apply controls and step vehicles]
    E --> F[Record detectors and event log]
    E --> A
```

Read leaders from the same tick. A front-to-back in-place loop would let some drivers react one tick earlier depending on iteration order. Seed driver profiles and spawn schedules separately so adjusting the frequency of impatient drivers preserves the arrival stream. CARLA's shared simulation snapshot and staged decisions offer a precedent. Its deterministic mode requires synchronized execution and a fixed seed. [CARLA Traffic Manager](https://carla.readthedocs.io/en/0.9.15/adv_traffic_manager/)

## Derive the following command

The Intelligent Driver Model takes own speed $v$, bumper gap $s$ and closing speed $\Delta v=v-v_{\rm lead}$. Positive closing speed means the gap is shrinking. Desired clearance includes standstill space $s_0$, time headway $T$ and an allowance for closing on slower traffic. The acceleration command combines a free-road term with a penalty when desired clearance exceeds available space. [Author's IDM description](https://traffic-simulation.de/info/info_IDM.html)

$$
\begin{aligned}
s^*&=s_0+\max\!\left(0,vT+\frac{v\Delta v}{2\sqrt{ab}}\right),\\
a_{\rm cmd}&=a\left[1-(v/v_0)^\delta-(s^*/s)^2\right].
\end{aligned}
$$

Here $a$ and $b$ are positive acceleration and comfortable braking magnitudes in $\mathrm{m/s^2}$. Speeds are in $\mathrm{m/s}$ and gaps in metres. For an illustrative fixture take $a=b=2$, $s_0=2$, $v=20$, $v_0=25$, $T=1.5$, $\delta=4$ and $s=40$. At equal speeds $s^*=32$ and $a_{\rm cmd}=-0.0992\,\mathrm{m/s^2}$. If the leader slows to $18\,\mathrm{m/s}$ with the same gap, $s^*$ grows to $42$ and the request becomes $-1.0242\,\mathrm{m/s^2}$.

With no leader use the free-road term alone. With overlapping bumpers dispatch the overlap to collision handling before evaluating a ratio with $s$ in the denominator. When braking reaches zero speed within a tick, integrate to the stopping time. Log the request alongside achieved acceleration because a driver can request more than the wet tires can deliver.

## Propose a merge, then reserve the gap

Ego gains a new leader. The target follower gains ego as its leader, and the old follower sees the space ego frees. Measure accelerations on the same pre-move snapshot, recomputing the affected leader relationships for the hypothetical move. [MOBIL decision model](https://traffic-simulation.de/info/info_MOBIL.html)

```tikz
\begin{document}
\begin{tikzpicture}[x=1cm,y=1cm]
  \draw (0,0) rectangle (8,2.4);
  \draw[dashed] (0,1.2) -- (8,1.2);
  \node[draw] at (1.2,0.6) {old follower};
  \node[draw] at (3.7,0.6) {ego};
  \node[draw] at (1.4,1.8) {target follower};
  \node[draw] at (6.9,1.8) {leader};
  \draw[->,thick] (4.1,0.7) -- (5.3,1.7);
  \draw[->] (5,2.7) -- (7.8,2.7) node[midway,above] {travel};
\end{tikzpicture}
\end{document}
```

Let $\Delta a_i$ be after-minus-before acceleration for each driver. For the full MOBIL incentive rule with politeness $p$, first require the target follower's prospective acceleration to satisfy $a'_{\rm target}>-b_{\rm safe}$. Then test the benefit against the threshold $a_{\rm th}$.

$$
\Delta a_{\rm ego}+p\big(\Delta a_{\rm old}+\Delta a_{\rm target}\big)>a_{\rm th}.
$$

For example, changes of $+0.8,+0.3,-1.0\,\mathrm{m/s^2}$ with $p=0.3$ give $0.59\,\mathrm{m/s^2}$. This beats an illustrative $0.2$ threshold. The separate safety test still rejects a move that demands excessive braking from the target follower. If two candidates choose the same gap, accept one via a deterministic tie-break and re-evaluate the other next tick. Track occupancy in both lanes while the vehicle straddles the line. A mandatory ramp merge increases route urgency and may require slowing to find a gap.

## Count incidents and impatience

Place a detector upstream and downstream of a blockage. With steady demand of $1{,}800$ vehicles/hour and discharge of $1{,}500$ vehicles/hour, six minutes at those rates adds $30$ vehicles to the segment. Count entries and exits as integers. Defer spawns when there is no room and count the backlog separately. Define the queue tail as the upstream edge of a contiguous slow platoon and record the speed threshold used. A backward-moving queue tail can coexist with every car traveling forward. [FHWA on queue growth and recovery](https://ops.fhwa.dot.gov/publications/fhwahop18013/appa.htm)

$$
N_{\rm end}-N_{\rm start}=N_{\rm entered}-N_{\rm exited}.
$$

Sample bounded preferences once per trip. Give a rare impatient driver a temporary reaction to a perceived cut-off. A proposed impatience variable decays as $I(t+\Delta t)=I(t)e^{-\Delta t/\tau}$ between events. Clamp it after each event and enforce a cooldown. At a time constant of five seconds, an initial $I=1$ falls to about $0.37$ after five seconds. Use it first to increase willingness to pass. Record the trigger, response duration and attempted lane changes. Compare ordinary and aggressive drivers on the same event sequence. Frequency and recovery time are gameplay settings for playtesting.

## Separate wet-road perception from tire response

A cautious driver may request a bigger gap when visibility drops. A wet tire can deliver less braking force regardless of intent. Hold friction constant and increase $T$ to isolate perceived risk. Next hold $T$ constant and run the same straight stop over the same water patch as the player. Compare achieved deceleration across matched vehicle setups. Feed wheel positions into spray once NPC transforms survive rebasing. [Rain and traffic workbook task](../../../workbook/29-rain-traffic-coupling/README.md)

| Fixture | Record | Evidence before advancing |
|---|---|---|
| Lanes passing beneath a bridge | Leader IDs, gap, rebase events | Correct leader survives crossing and rebase in each direction |
| Leader brakes to rest | Speed, gap, requested and delivered force | Finite results and no backward motion at rest |
| Two cars choose one merge gap | Candidate score, safety result, occupant IDs | One winner and both-lane occupancy during crossing |
| Player blocks a lane then clears it | Detector counts, queue tail, recovery time | Counts balance and queue clears when discharge exceeds arrivals |
| Cut-off in rain | Observation, headway and reaction | Only observers react and accepted merges pass safety checks |
| Repeated Mac run | Seed, timestep, vehicle count and CPU time per tick | Replays agree on decisions as vehicle counts scale |

> [!question] Workbook exercise
> Predict who brakes first when a car merges between two equally fast cars. Vary only the gap, then only the target follower's headway. Which trial changes the decision to merge?

> [!hint]- Trace the hypothetical leader
> Compute the target follower's command twice, once behind its old leader and once behind ego. Apply the safety test before computing the incentive score. Record which test rejected a proposal.

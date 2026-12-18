# From a traffic warning to a cinematic pursuit

An officer sees a violation, signals the player, and gives them time and space to stop. Pulling over ends the encounter with a warning. Driving away after a clear opportunity starts a pursuit and a call for backup. The challenge on a wet Long Island highway is to make the escalation readable from inside the cockpit even when spray obscures the mirror. The aggressive tone is a fictional design choice. [Milestone plan](implementation-plan.md) · [Wishlist](wishlist.md)

## The first playable encounter

Begin with one cruiser, one test violation and one stretch of road with a marked pull-over area. Use a visible cue in the mirror and a brief stop request. Start the grace period only after the cue is delivered and the player has a reachable stopping area. Pause the clock while traffic blocks that opportunity. Require low speed and a short dwell in the stopping area before issuing the warning. A standstill in a traffic queue should keep the request active. While fleeing, a later safe stop still ends the encounter.

The diagram tracks the **encounter state**. The pursuit level is a separate integer that controls unit availability. Keeping them separate lets level two return to a warning through the same path as level one.

```mermaid
stateDiagram-v2
    [*] --> Patrol
    Patrol --> Signal: officer observes violation
    Signal --> Warning: safe stop held
    Signal --> Pursuit: opportunity expires and flight observed
    Pursuit --> Warning: safe stop held
    Pursuit --> Search: team loses sight
    Search --> Pursuit: fresh sighting
    Search --> Patrol: search expires
    Warning --> Patrol: warning delivered
```

| Game level | Enter when | Action on entry | Condition that limits it |
|---|---|---|---|
| 0 · Stop request | Officer perceives the test violation | Signal and offer a place to stop | Keep the grace clock paused while pulling over is infeasible |
| 1 · Pursuit | Driver continues away after the opportunity | Start the chase and enqueue one backup request | A unique encounter and level ID makes repeated ticks idempotent |
| 2 · Coordinated pursuit | Continued observed flight crosses a test fixture's escalation threshold | Assign the available backup a supporting role | A unit needs a connected route, a free role and a current radio report |
| 3 · Cinematic pressure | Sustained pursuit reaches the authored high-intensity beat | Cue a short, optional cinematic interaction | Abort when visibility, occupancy or the player's recovery window makes the cue unreadable |

Implement levels zero and one first. Test higher levels with an injected event so tuning the drama never requires changing the traffic-stop rules. On a tick where the player both finishes the stop dwell and reaches the escalation threshold, resolve the stop first. The earlier Swish heist supplies an empty-road harness and steering exercise. This proposal uses the observed violation and warning outcome agreed for the wishlist. [Prior heist](../../../tasks/heist-police-chase.md) · [Workbook tasks 34 and 37](../../../workbook/README.md)

## What can a second officer know?

Give each sighting a witness ID, a road edge, distance along that edge, observation tick and delivery tick. The lead cruiser can receive a sighting through its perception step. Backup sees the report when it arrives. Preserve the original observation time when forwarding. A delayed packet must never overwrite a newer sighting from the same encounter. Crytek describes a related design in which stimuli update an agent's memory over time. [Rich Welsh, *Crytek's Target Tracks Perception System*](https://www.gameaipro.com/GameAIPro/GameAIPro_Chapter31_Crytek%27s_Target_Tracks_Perception_System.pdf)

A proposed search model assigns a memory weight $c$ to the last observation. Let $H>0$ be a tunable half-life in seconds and $t_s$ the observation time. After $H$ seconds the weight halves, and after two half-lives it reaches one quarter.

$$
c(t)=2^{-(t-t_s)/H},\qquad t\geq t_s.
$$

For an illustrative $H=4$ s, a sighting from tick time 10 s that reaches backup at 12 s arrives with weight $2^{-2/4}\approx0.707$. At 18 s it has weight $0.25$ for both units. Those numbers describe a game-design weight. Calibrating a probability would require labeled outcomes. Give the search its own explicit expiry so an exponentially decaying value never keeps an encounter alive indefinitely.

```tikz
\usepackage{tikz}
\begin{document}
\begin{tikzpicture}[x=0.75cm,y=2.1cm]
\draw[->] (0,0) -- (9.7,0) node[below left] {age (s)};
\draw[->] (0,0) -- (0,1.25) node[above] {$c$};
\draw[thick,blue,domain=0:9,samples=31] plot (\x,{exp(-0.1732868*\x)});
\foreach \a/\b in {0/1,2/0.7071,4/0.5,8/0.25} {
  \fill (\a,\b) circle (1.5pt);
  \draw (\a,0) -- (\a,-0.03) node[below] {\a};
}
\node[above right] at (2,0.7071) {radio arrives};
\node[above right] at (8,0.25) {two half-lives};
\end{tikzpicture}
\end{document}
```

*Figure. Confidence decays from the observation time. Delivery at age two seconds preserves the age of the sighting.*

Try a fork in a synthetic road graph. When sight is lost, place both reachable branches in the search set. Give backup a branch to inspect and log which report justified the assignment. Run the fixture twice with identical observations and different hidden player paths. Before either unit receives new evidence, the decisions must match. Stable lane-edge coordinates also let the search survive a rendering-origin shift. [Corridor network](../../../src/scene/Corridor/CorridorNetwork.h) · [Corridor driver](../../../src/scene/Corridor/CorridorDriver.h)

## Implement in slices

1. **Separate observation from control.** A fixed simulation tick snapshots traffic, produces timestamped observations, updates each encounter once, then applies vehicle controls. Unit logic reads its accepted report and local obstacles. This ordering makes reversing the iteration order of two cruisers a meaningful regression test. CARLA batches controls after its decision stages. Swish can begin with a single-threaded implementation of this ordering. [CARLA Traffic Manager](https://carla.readthedocs.io/en/0.9.15/adv_traffic_manager/)
2. **Drive the cruiser through the existing handling model.** Inspect the car update and identify where an NPC could supply steering, throttle and brake commands. Establish a dry tracking run before adding rain, then compare trajectories for the same commands. A cruiser should feel the same water patch as the player. Use the existing police heist's steering exercise and add ordinary traffic obstacles after the empty-road test works. [Car entity](../../../src/scene/Entity/CarEntity.cpp) · [Physics tests](../../../tests/test_car_physics.cpp)
3. **Dispatch through the highway graph.** Start with one already simulated backup car. A bounded queue holds pending reports. Sort by delivery tick and stable ID. Reserve a unit when its request is accepted and release that reservation on warning or search expiry. Two officers calling on the same tick must produce one assignment. Track delivery latency, active units and time spent searching the graph as vehicle count rises. An authored encounter needs only a fixed backup route initially. Introduce graph search when a ramp closure or blocked lane makes that route unreliable.
4. **Stage an optional cinematic contact event.** For the requested PIT-style beat, prototype a telegraphed game event with an authored camera cue, a bounded handling disturbance and a recovery interval. Use the NPC and obstacle occupancy checks to cancel the event in crowded scenes. Compare a missed attempt, a glancing incidental collision and a successful scripted beat. Keep ordinary vehicle contact under the common vehicle collision system. This preserves a consistent response when a civilian car happens to collide during the same scene. [Workbook contact task 34](../../../workbook/README.md)
5. **Make an incident affect traffic.** Begin with a bounded condition indicator, a brief speed penalty and an occupied lane segment. Count each new contact once. Persistent contact over several ticks should yield a single incident. NPC following and merging should produce the queue, and clearing the segment should allow it to discharge. The player's car stays available when the warning ends. [Highway traffic](highway-traffic.md)

## Workbook experiment

> [!question] A cruiser signals a driver in a stationary queue. The radio report is delayed, the lane opens and the player pulls over. Which events should advance the encounter, and which times should appear in the backup log?

> [!hint]- First hint
> Write down the instant of observation, the first available stopping opportunity and the completion of the stop dwell. They can occur on three different ticks.

> [!example]- Worked check
> At simulation time 10 s the officer sees a violation. Until 14 s a stopped vehicle blocks the pull-over area. At 15 s the driver enters the area and remains stationary for the fixture's one-second dwell. The warning fires at 16 s, exactly once. A report delivered at 12 s carries observation time 10 s. A pending report from this encounter that arrives after the warning cannot reopen it.

| Reproducible fixture | Evidence to retain | Pass condition |
|---|---|---|
| Pullover blocked, then available | Cause of each transition and elapsed eligible grace time | No chase during the blockage and exactly one warning on compliance |
| Continued flight and simultaneous requests | Encounter ID, level and assignment log | One level change and one allocated backup per eligible transition |
| Two different hidden paths at a fork | Observation stream and decisions until reacquisition | Matching decisions while the evidence is identical |
| Contact followed by a blocked lane | Condition indicator, incident count and queue length by tick | One bounded effect, queue propagation and discharge after clearance |
| Same seeded encounter on Mac in daylight and at night | Cockpit capture, CPU time per AI tick and frame-time distribution | Player can read the stop and escalation cues in both scenes. Record cost against the measured baseline |

Keep a state machine while these fixtures are small enough to trace on paper. A behavior tree becomes worth prototyping when several simultaneous roles need to interrupt and resume local actions. The underlying encounter transitions and their tests can stay the same.

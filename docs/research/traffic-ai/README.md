---
written: 2026-11-26
updated: 2026-11-26 (round 2: community, autonomy, brainstorm, roadmap, cinematic)
status: research (AI-assisted, verify before building on it)
---

# Swish Traffic Brain: making traffic and police feel alive

Interactive explainer (private artifact): https://claude.ai/artifact/WcWxoWMYBU3WcESJLV9NUW

This is a research and design folder, not a plan. The plan lives in [tasks/todo.md](../../../tasks/todo.md)
("NPC traffic AI": T1-T5, R1-R4, P1-P3, W1-W2) and the idea pages in
[docs/nice-to-have/](../../nice-to-have/README.md). **Nothing in this folder is built yet.**

> **Largely AI-generated (Claude), owner review pending.** Every source table marks what was opened and checked
> versus only found in search. Formulas flagged "from memory" or "check paper" must be checked against the cited
> paper before you code them. Each page keeps three labels apart: **Fact** (sourced), **Community** (players
> report it), **Reasoning** (argument, untested).

## Start here

| You want | Read | Time |
|---|---|---|
| The idea with no maths | [The 5-minute version](#the-5-minute-version) below | 5 min |
| To know what to build next | [roadmap/](roadmap/README.md) | 15 min |
| To see and play with the maths | the [artifact](https://claude.ai/artifact/WcWxoWMYBU3WcESJLV9NUW) | 30 min |
| The ambitious ideas, each with a first step | [brainstorm/](brainstorm/README.md) | 30 min |
| A film look, cameras, replay and sound | [cinematic/](cinematic/README.md) | 25 min |
| Replays, a drone camera that follows police or any driver, a follow-me camera | [replay/](replay/README.md) | 40 min |
| The equations and their sources | [foundations/](foundations/README.md) | 1 h |

## The 5-minute version

**The goal.** Today Swish has one car on an empty expressway. The goal is a road full of drivers who behave like
New Yorkers, then police who chase you fairly, then a way to film it.

**How a fake driver works.** Each car asks two questions, many times a second.

1. *How hard should I press the pedal?* It looks at the car ahead: how far, and how fast the gap is closing.
   Lots of room means speed up. Closing fast means brake. That one rule is called **IDM**. It is enough to make
   real traffic jams appear by themselves, with waves of brake lights and no script.
2. *Should I change lanes?* It asks: would I go faster over there, and how much would I slow down the people
   around me? A polite driver cares about the second part. A rude one does not. That rule is called **MOBIL**,
   and the "how much do I care" number is the driver's **politeness**.

**Why the drivers differ.** A personality is a short list of numbers: how fast you like to go, how close you
follow, how polite you are. A calm commuter, a tailgater, a distracted driver and a truck are four rows in one
table. Give every car slightly different numbers and no two drive alike.

**How 500 cars fit in a frame.** Only the cars near you need real physics. The rest slide along their lane like
beads on a string, which costs almost nothing. When one gets close to you it quietly switches to real physics,
and switches back when it leaves. Every big driving game does this.

**What makes them feel human.** The game knows where everything is. People do not. So the trick is to make each
driver *know less*: they cannot see you in their blind spot, they react a second late, they signal before they
move and sometimes change their mind. Mistakes are what make them look alive.

**How the police stay fair.** A cop can only chase what it can see. Break the line of sight and they drive to
where they last saw you and search from there. They get the same engine and grip as you. They win by working
together: cutting you off at the next ramp, boxing you in.

**How it becomes a film.** Record a drive. Play it back with a "director" that picks camera angles (low and close
when you are fast, from the helicopter when the police arrive). Add the things a real lens does: blur, soft
focus, glowing headlights on a wet road. Add sound. Because a replay does not have to run at full speed, it can
look better than the game does while you play.

## Words you will meet

| Word | Plain meaning |
|---|---|
| **NPC** | a car the computer drives |
| **IDM** | Intelligent Driver Model: the rule for the pedal, from the gap to the car ahead |
| **MOBIL** | the rule for lane changes: my gain against everyone else's loss |
| **Headway** | the gap to the car ahead, measured in seconds of travel. Two seconds is polite; half a second is tailgating |
| **Politeness** | a number from 0 (selfish) to 1 (cares about others as much as itself) |
| **Persona** | a driver type: one row of numbers |
| **Kinematic** | moved along a path by a formula, with no tyres or forces. Cheap |
| **Physics / dynamic** | moved by simulated forces on the tyres. Expensive, and can crash |
| **Hybrid** | kinematic far away, physics near you |
| **Hand-off** | the moment a car switches between the two |
| **Phantom jam** | a jam with no cause: one driver brakes, the next brakes harder, and the wave travels backward |
| **Road coordinates** | "which road, how far along it, which lane", instead of a point in space |
| **Treadmill** | Swish moves the world under the car so numbers stay small; cars stored in road coordinates do not notice |
| **Heat** | how much the police want you, 1 to 5. More heat allows more units and harder tactics |
| **Line of sight** | a straight, unblocked line between a cop and you |
| **Last known position (LKP)** | where the police last saw you. They search from there |
| **View cone** | the wedge a driver or cop can see |
| **Blind spot** | beside and just behind a car, where the mirrors do not reach |
| **Reaction time** | the delay between seeing and acting, about one second for a surprise |
| **Forecast** | a guess at where you will be in a few seconds |
| **Box-in** | four police cars: front, back and both sides |
| **PIT** | a push on the rear corner of a car to spin it |
| **Realism score** | a test that compares the traffic's statistics (gaps, speeds, lane changes) with real roads |
| **Director** | code that chooses the camera shot, or the timing of a traffic event |
| **Tension** | one number for how intense the moment is; it drives traffic, camera and sound together |
| **Pose replay** | a recording of where every car was each frame, to play back later |
| **Depth of field** | soft focus in front of and behind the subject |

## How the pieces fit

```mermaid
graph LR
    NET[Road network: lanes, exits, ramps] --> SPAWN[Spawner: cars appear out of view]
    TOD[Time of day] --> SPAWN
    SPAWN --> POOL[Cars in road coordinates]
    POOL --> SEE[What each driver can see: cones, mirrors, delay]
    PLAYER[You] --> FORE[Forecast of your path]
    FORE --> SEE
    SEE --> BRAIN[Driver brain: IDM pedal, MOBIL lane change, mood]
    BRAIN --> POOL
    POOL --> NEAR{Near you?}
    NEAR -- yes --> PHYS[Real physics, can be hit]
    NEAR -- no --> RAILS[On rails]
    FORE --> COPS[Police: sight, memory, tactics]
    POOL --> COPS
    PHYS --> DRAW[Renderer: cars, lights, wet-road reflections]
    RAILS --> DRAW
    COPS --> DRAW
    POOL --> REC[Pose recording]
    REC --> DIR[Camera director]
    DIR --> DRAW
    BRAIN --> SND[Sound: horns, pass-bys, sirens]
```

## The folders

| Folder | What it answers | Kind |
|---|---|---|
| [roadmap/](roadmap/README.md) | What to build, in what order, how long, and how you know each step is done | plan proposal |
| [brainstorm/](brainstorm/README.md) | Nine ideas ranked: human motion, blind spots, predicting the player, road rage, police memory, a realism score, a drama director. Each with mechanism, cost, risks and a 1-2 day first step | design reasoning |
| [cinematic/](cinematic/README.md) | Traffic as choreography, cameras and replay, look and lens, sound and pacing; a recipe for a 60-second clip | design guide |
| [replay/](replay/README.md) | How Gran Turismo, Project CARS, iRacing, Forza and GTA V's Rockstar Editor do replays; a design for a pose replay, a camera rig that can film any car, a drone mode, a follow-me director and frame export | research + design |
| [community/](community/README.md) | What GTA VI and GTA V players report about traffic and police, and which mods show it can be done | player evidence |
| [autonomy/](autonomy/README.md) | How Tesla and Waymo detect and predict other cars, and what of that helps a game | research survey |
| [games/](games/README.md) | How GTA IV/V/VI, Need for Speed, Driver SF, Forza, Cyberpunk and Watch Dogs do traffic and police | research survey, 33 sources |
| [foundations/](foundations/README.md) | The maths, physics and CS: car-following, lane change, personality, vehicle models, pursuit and evasion; university slides | research survey, 56 sources |
| [simulators/](simulators/README.md) | CARLA, SUMO, highway-env and others; driver datasets and licences; a feasibility path and CPU budget | research survey, 47 sources |
| [HANDOFF_FABLE.md](HANDOFF_FABLE.md) | The prompt that produced community/, autonomy/ and brainstorm/ | record |

## How to make it work: the short path

The full version, with demos and effort, is in [roadmap/](roadmap/README.md).

1. **Groundwork (2-3 days).** Lanes as arrays you can put cars on; many cars drawn from the one Porsche mesh; a
   traffic update that runs with no window.
2. **First traffic (5-8 days).** IDM and MOBIL in C++, about 300-500 lines plus tests. 30 repainted Porsches that
   keep their gaps and brake with red lamps.
3. **Drivers are people (6-10 days).** Personas, blinkers, the forecast, blind spots, moods.
4. **Camera, in parallel.** Photo mode (1-2 days), then the film look, then pose replay.
5. **Police.** One cruiser, then search, then tactics.
6. **Measure.** A headless run on the Arch box that fails on any collision and scores the traffic against real
   road statistics.

Budget (an estimate from [simulators/](simulators/README.md)): about 1 ms of CPU for 1,000 cars on rails.
Drawing the cars and their shadows is the real limit, not thinking for them.

## The maths, one line each

$$\dot v = a\Big[1-\big(\tfrac{v}{v_0}\big)^{4}-\big(\tfrac{s^*}{s}\big)^2\Big],\quad s^* = s_0 + vT + \frac{v\,\Delta v}{2\sqrt{ab}} \qquad\text{(IDM; fitted } T\approx 1.0\text{-}1.5\text{ s)}$$

$$\tilde a_c - a_c + p\,\big[(\tilde a_n - a_n) + (\tilde a_o - a_o)\big] > \Delta a_\text{th},\qquad \tilde a_n \ge -b_\text{safe} \qquad\text{(MOBIL; } p \text{ = politeness)}$$

$$\kappa = \frac{2\sin\alpha}{L_d} \;\text{(pure pursuit)},\qquad a_\perp = N\,V_c\,\dot\lambda \;\text{(proportional navigation for interception)}$$

In words: the first line is the pedal rule, the second is the lane-change rule, the third is how a car steers
along a path and how a police car aims ahead of you.

## Facts to keep in mind

- **No ray tracing.** macOS/MoltenVK has none. Police line of sight is a CPU test; reflections are IBL plus
  screen-space.
- **Tests and runs happen on the Arch box.** The owner does the in-app checks.
- **Units.** The traffic maths runs in metres and seconds. C++ world units are 1 m = 1000 WU; convert once, at the
  pose boundary.
- **GTA VI** released on 2026-11-19. There are no papers or official technical write-ups on its traffic or police.
  What exists is press coverage and player reports, labelled as such in [games/](games/README.md) and
  [community/](community/README.md).
- **Data licences.** highD and exiD may be used to fit numbers but their tracks may not be stored in the repo.
  NGSIM may be redistributed.

**Best university slides to start with:** TU Delft CIE4821 L10 *Car-following and stability* (Knoop) · TU Delft L3
*Fundamental diagram* (Hoogendoorn) · MIT 1.041 L5 *Traffic flow theory* (Wu, 2026) · Treiber, *Traffic Flow: From
Experiments to Modeling* · UW CSE 478 L13 *PID and pure pursuit*. Links are in [foundations/](foundations/README.md).

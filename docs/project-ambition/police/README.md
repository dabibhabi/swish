# Ambition 2: police that hunt like GTA VI

> Largely AI-generated (Claude), 2026-11-27. Back to the [project ambition index](../README.md).
> **Labels.** *Fact*: a primary or checked source. *Reported*: press or a guide. *Community*: players.
> **Guess**: my reasoning about how it probably works. Rockstar has published no code. Nothing here is built.

**Picture version:** [police-dark.pdf](police-dark.pdf) (dark mode, diagrams and code).

This page builds on, and does not repeat:
[what players saw of GTA VI police](../../research/traffic-ai/community/README.md#24-police-dispatch-search-and-escape) ·
[games survey: GTA and Need for Speed](../../research/traffic-ai/games/README.md) ·
[the pursuit idea page: heat, detection, steering, tactics](../../nice-to-have/police-pursuit/README.md) ·
[police memory and search](../../research/traffic-ai/brainstorm/README.md#idea-5-police-memory-and-search) ·
[papers](../papers/README.md#2-police-and-racing-ai-chases).

## In plain words

Older GTA police were a switch: stars on, every cop knows where you are; stars off, they forget you. GTA VI
replaced the switch with **knowledge**. The police know only what someone reported: your car, your clothes,
your face, your weapon, your partner, a camera recording. Each known thing is a lead. Remove a lead (swap the
car, change clothes) and that part of the hunt dies. The area stays "hot" after the chase ends.

That design is good news for Swish: it is mostly bookkeeping, not expensive AI. The hard part is the driving,
and the racing-AI papers cover it.

## What is new since the last research round

| Finding | Label | Source |
|---|---|---|
| Six recognition icons sit under the stars: **appearance, outfit, vehicle, weapon, partner, CCTV**. Each has its own fix; a new outfit clears only the outfit icon | Reported (several guides agree) | [GTABase icons](https://www.gtabase.com/gta-6/articles/gta-6-icons-explained), [GTABase wanted guide](https://www.gtabase.com/articles/gta-6/gta-6-wanted-level-explained-police-system-guide), [Vice](https://www.vice.com/en/article/gta-6-wanted-system-explained/) |
| Heat zones are drawn on the map. Heat cools if you stop committing crimes there; staying inside keeps it from fading | Reported (guides) | [GameLeap](https://www.gameleap.com/articles/gta-6-wanted-level-heat-system-explained), [Engadget](https://www.engadget.com/2320983/gta-6s-cops-will-remember-you-thanks-to-the-heat-system/) |
| Out of sight for 30-60 s is usually enough at one or two stars | Reported (**one** guide; another lists the timers as unconfirmed) | [GTA Boss](https://www.gtaboss.gg/gta-6/guides/gta-6-wanted-system) |
| Guides disagree on what the star colours mean | Reported (conflict) | the guides above |
| Spike strips end a car chase fast; vary the route once roadblocks appear; water and air avoid strips | Reported (guide) | [GTA Boom](https://www.gtaboom.com/how-to-lose-the-cops-in-gta-6-every-way-to-shake-the-police-4ff9) |
| Shooting police tyres slows them; helicopters may back off when fired on | Reported (guide) | [GTABase wanted guide](https://www.gtabase.com/articles/gta-6/gta-6-wanted-level-explained-police-system-guide) |
| No source describes GTA VI police using a PIT manoeuvre or how units coordinate | gap | |
| Racing-AI chapters give the driving layer: stay inside tyre grip, a 1-D "heat line" for where to sit across the road, PID control, honest rubber-banding (no effect near the player) | Fact (read today) | [Game AI Pro ch. 38-42](../papers/README.md#2-police-and-racing-ai-chases) |
| Crytek's perception system: an AI knows only stimuli it sensed, and they age | Fact (read today) | [Game AI Pro ch. 31](../papers/police-and-racing-ai/gameaipro-ch31-crytek-target-tracks-perception.pdf) |

## How it probably works: maths and code guesses

Everything here is a **guess** unless a row above backs it. Code is illustrative C++. Example numbers were
computed today, with made-up but plausible constants; they show the shape, not Rockstar's tuning.

### 1. The wanted level is a set of leads, not a number

Each lead $i$ has a confidence $c_i \in [0,1]$. A report sets it to 1. It fades unless refreshed:

$$ c_i(t) = c_i(t_0)\, 2^{-(t-t_0)/h_i} $$

With a half-life $h$ = 120 s a lead drops under 5 % after 519 s, about 9 minutes. Changing the thing (new
clothes) sets its lead to 0 at once. The hunt's strength is what is left:

$$ K = 1 - \prod_i \big(1 - w_i c_i\big) $$

So one strong lead (your face on CCTV) keeps the hunt alive on its own, and several weak leads add up.

```cpp
// guess: what dispatch knows. Six slots, as in GTA VI's icons.
enum Lead { Appearance, Outfit, Vehicle, Weapon, Partner, Cctv, kLeads };
struct Dispatch {
    float c[kLeads] = {};                       // confidence per lead
    void report(Lead l)          { c[l] = 1.0f; }        // a witness, alarm or camera
    void player_changed(Lead l)  { c[l] = 0.0f; }        // new car, new clothes
    void tick(float dt)          { for (float& x : c) x *= std::exp2(-dt / kHalfLife); }
    float knowledge() const      { float miss = 1; for (int i = 0; i < kLeads; ++i) miss *= 1 - kWeight[i] * c[i];
                                   return 1 - miss; }
};
```

### 2. Being recognised: a meter that fills

*Reported:* a recognition meter fills while an officer has you in view. A simple model: visibility falls with
distance and darkness, and the meter leaks.

$$ \dot R = k \cdot \underbrace{\max\!\big(0,\ 1 - d/d_\text{max}\big)\, L}_{\text{visibility}} \cdot K \;-\; \lambda, \qquad \text{recognised when } R \ge 1 $$

$K$ from section 1 matters: an officer who knows nothing about you ($K=0$) never fills the meter, which matches
the review line that police "drive right past" a calm player. With $k$ = 0.5, $\lambda$ = 0.1, $d_\text{max}$ = 80 m
and $K$ = 1:

| Distance | Light $L$ | Time to recognise |
|---|---|---|
| 10 m | day (1.0) | 3.0 s |
| 40 m | day (1.0) | 6.7 s |
| 40 m | night or rain (0.4) | never (the leak wins) |
| 70 m | day (1.0) | never |

That last column is why ducking, darkness and distance all work with one formula. Swish already has light and
rain values to feed $L$.

### 3. Heat on the map

A zone's heat is a leaky bucket (the existing pursuit page uses the same idea for the player's heat):

$$ \dot H_z = -\frac{H_z}{\tau} + \sum \text{crimes in } z $$

With $\tau$ = 300 s, heat falls to 10 % after 691 s, about 11.5 minutes. While $H_z$ is high, a lead that
matches you is refreshed the moment you are seen there, which is the "going back in the same car restarts it"
behaviour.

### 4. Chasing: aim where the car will be

A cop that steers at where you **are** (pure pursuit) loses to anything faster and wastes speed in curves. A cop
that steers at where you **will be** needs less speed. For a target at $\mathbf p$ with velocity $\mathbf v$
and a chaser at $\mathbf c$ with speed $v_c$, the meeting time $t$ solves

$$ \lVert \mathbf p + \mathbf v t - \mathbf c \rVert = v_c\, t
\;\;\Longrightarrow\;\; (\mathbf v\!\cdot\!\mathbf v - v_c^2)\,t^2 + 2\,(\mathbf p-\mathbf c)\!\cdot\!\mathbf v\; t + \lVert \mathbf p-\mathbf c\rVert^2 = 0 $$

Worked example, computed: you drive east at 45 m/s (100 mph). A cruiser waits 600 m ahead and 300 m to the side.

| Cruiser speed | Aim at where you are | Aim at the meeting point |
|---|---|---|
| 40 m/s (slower than you) | **never catches you** | meets you in 9.0 s, after driving 359 m |
| 50 m/s | 13.3 s | 7.8 s |
| 30 m/s | never | 10.7 s |

A tail chase is the bad case: 200 m behind at 50 m/s against your 45 m/s takes 40 s and 2 km. That is why
games send units **from ahead**: dispatch picks spawn points on roads you are about to reach. On a road network
the straight line becomes distance along the roads, and the meeting point is found on Swish's `NetPos`
graph. The existing pursuit page already proposes proportional navigation for the last seconds.

```cpp
// guess: where to send a unit. Smallest positive root of the quadratic above.
std::optional<float> intercept_time(Vec2 p, Vec2 v, Vec2 c, float vc) {
    Vec2 d = p - c;
    float a = dot(v, v) - vc * vc, b = 2 * dot(d, v), k = dot(d, d);
    if (std::abs(a) < 1e-6f) return b < 0 ? std::optional(-k / b) : std::nullopt;
    float disc = b * b - 4 * a * k;
    if (disc < 0) return std::nullopt;                 // too slow and badly placed: no meeting
    float r = std::sqrt(disc), t0 = (-b - r) / (2 * a), t1 = (-b + r) / (2 * a);
    float t = std::min(t0 > 0 ? t0 : INFINITY, t1 > 0 ? t1 : INFINITY);
    return std::isfinite(t) ? std::optional(t) : std::nullopt;
}
```

### 5. Close work: where to sit across the road

*Fact (Game AI Pro ch. 41):* a 1-D array across the road width; every nearby car writes "heat" into it; the AI
moves to the coolest cell. For a box-in, each police unit is given a **slot** around you (ahead, left, right,
behind) and writes negative heat there, while traffic writes positive heat. No path planner needed.

A box-in that brakes you from 45 m/s at 3 m/s² takes 15 s and 338 m, so it needs a clear stretch that long.
A roadblock needs about 8 s to set up out of your sight: at 45 m/s that is at least 360 m ahead, and further
if you can see that far. These two numbers decide where each tactic is allowed.

### 6. Choosing a tactic

*Fact (Game AI Pro ch. 9):* score each option with curves and pick the best. Inputs: stars, your speed, units
nearby, clear road ahead, traffic density.

```cpp
// guess: each tactic is a product of 0..1 curves. Highest score wins; a cooldown stops flip-flopping.
float box_in    = stars_at_least(2) * units_near(3) * clear_road(340.0f) * slower_than(50.0f);
float roadblock = stars_at_least(3) * unit_ahead_by(360.0f) * out_of_sight();
float follow    = 0.3f;                                     // the fallback
```

### 7. When they lose you

The existing research already has this: a belief that spreads along the road network from the last known
position ([idea 5](../../research/traffic-ai/brainstorm/README.md#idea-5-police-memory-and-search)). One number
to add: after 20 s unseen at 45 m/s the frontier is 1,000 m ahead, and at least 169 m behind (the distance you
need to stop). That is the area units must cover, and why a turn-off right after losing sight works.

## How Swish makes this real

The plan already has P1-P3 in [tasks/todo.md](../../../tasks/todo.md). This page changes none of them. It adds:

| Step in the plan | What this page adds | Budget |
|---|---|---|
| **P1** heat meter + one cruiser with interception | The intercept solver above, on `NetPos` distances. Spawn the cruiser **ahead**, not behind | one quadratic per unit per tick |
| **P2** line of sight, search, cooldown | Six-lead knowledge (section 1), the recognition meter (2), zone heat (3). Feed light and rain into visibility | a dozen floats; a few segment tests per unit |
| **P3** tactics | Slots + a heat line for box-ins (5), utility scores (6), the 338 m and 360 m rules for where tactics may start | a 32-float array per unit |
| fairness | Honest rubber-banding only: pace units far from the player, never change grip or power near them (ch. 42) | none |

**Smallest first slice (1-2 days), needs traffic T1:** one cruiser that spawns 600 m ahead on the LIE when a
debug key is pressed, solves the intercept, and drives to the meeting point. Draw the predicted meeting point
and the cruiser's path as a debug overlay. Pass test: a 40 m/s cruiser reaches a 45 m/s player.

**What to copy, what to avoid.**

- Copy: knowledge as leads the player can remove; recognition that depends on distance and light; heat that
  stays on a place; units sent from ahead.
- Avoid: police who always know where you are; spawning behind the player and hoping; instant-fail spike
  strips; catch-up that changes a car's physics.

**Engine limits.** Police lights are emissive, not spot lights (the player's car already uses 7 of 40 slots).
Line of sight is a CPU segment test against tunnel, overpass and building volumes; no ray tracing is needed.
A swappable car or outfit does not exist in Swish, so the first leads that mean anything are **vehicle**
(paint colour, which the car-look system can change) and **CCTV** (gantry cameras on the expressway).

## Open questions

- No source for how GTA VI units coordinate, or whether they PIT. Group 2 of
  [the Reddit list](../reddit-todo.md) would help.
- All timers and constants above are mine. Only the 30-60 s figure comes from a guide, and only one.
- Whether star colour carries state is disputed between guides.

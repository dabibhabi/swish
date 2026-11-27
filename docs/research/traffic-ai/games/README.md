---
status: research (no code; nothing here is built)
written: 2026-11-26
scope: how shipped games do ambient traffic, NPC driving and police pursuits
---

# How the big games do traffic and police

> **In plain words: what this page is.** A tour of how shipped games put cars on roads and police on your tail:
> GTA, Need for Speed, Driver: San Francisco, Forza and others. For each game it says what is documented, what is
> only fan knowledge, and what Swish should copy or avoid. No maths is needed to read it. New to the topic? Start
> at the [index](../README.md). What players report about GTA VI is in [community/](../community/README.md).

> **AI-assisted research draft.** Sources were found by web search on 2026-11-26 and opened where marked
> "checked". Fan wikis and modding docs are reverse-engineering, not developer statements; they are labelled.
> Read with the design pages this adds to (this page does not repeat them):
> [NPC traffic AI](../../../nice-to-have/npc-traffic-ai/README.md) (IDM, MOBIL, personas, Frenet storage) and
> [police pursuit](../../../nice-to-have/police-pursuit/README.md) (heat, LKP, tactics, fairness).

## 0. The short version

1. **Every big open-world driving game uses two (or three) levels of detail for cars.** Far cars are moved along
   a road spline or path with no physics; near cars get the same physics as the player. Driver: San Francisco
   says so in print. That is the hybrid design Swish already chose.
2. **The road network is a node graph with data on it**: speed, lanes, road class, "no traffic here" flags and a
   traffic-density number. Rockstar's patent describes spawning cars per road link until that density is met.
3. **Personality = parameters**, in every source: preferred speed, willingness to use the wrong side, how much to
   avoid hitting things (Driver SF); acceleration, braking, cornering and skill (Rockstar patent); a bitmask of
   "stop for cars / stop at lights / reckless" (GTA V natives); learned lines and aggression (Forza Drivatar).
4. **Police are perception-based, not omniscient.** GTA V replaced GTA IV's search circle with per-officer view
   cones; NFS uses "seen" to start a pursuit and an out-of-sight cooldown bar to end it. Heat/stars pick which
   units and tactics are allowed, not how strong the physics is.
5. **The good games do not cheat on grip or power** (Driver SF states it as a rule; Forza tunes mass/torque/grip
   only inside a drivable envelope). This matches the fairness table in the pursuit page.

---

## 1. Grand Theft Auto IV / V (Rockstar, RAGE engine)

### In plain words
Cars appear around you, out of sight, on roads that the map marks as traffic roads, in numbers set by the area
and the time of day. Each AI driver has a "style" made of on/off rules: stop for cars, stop at red lights, use
blinkers, swerve, drive the wrong way. When you commit a crime that a cop sees (or a witness phones in), you get
stars; the stars decide how many and which units come. In GTA V you escape by staying out of every officer's
view cone until the flashing stars run out; in GTA IV you had to leave a red circle on the map.

### How it works
- **Road graph (patent, checked).** Take-Two patent family "System and method for virtual navigation in a gaming
  environment" (inventors Simon Parr, David Hynd; priority 2019-04-24): US 2020/0338450 A1, granted US 11,071,916
  B2 (2021-07-27), continuation US 11,684,855 B2 (2023-06-27). It describes:
  - a detailed node/link road graph; nodes carry speed, road class, allowed vehicle types, limits such as tunnels;
    links carry width, camber, length and lane count;
  - a **coarse graph** built from fork nodes (nodes with 2+ links) for long route search (A*/Dijkstra), then
    expanded back into low-level nodes for the car to follow; routes are regenerated after a car has used a set
    number of nodes;
  - a **density value per link**: the game counts cars along the road network (not by radius, so overpasses and
    parallel roads do not distort the count) and spawns more when the count is below the density;
  - **per-vehicle driving characteristics** (acceleration, braking distance, top speed, cornering speed) fitted to
    curves from test data, so a few coefficients cover many cars, surfaces and weather;
  - routes through ambient traffic during chases, and "pushing" ambient cars to clear jams (no detail given).
  The patent does not name a game. Do not assume it shipped as written in GTA V or VI.
- **Vehicle nodes in the files (modding, not official).** GTA V stores path nodes in `.ynd` files (alt:V docs:
  "Path Nodes required for NPCs and calculating GPS routes"); CodeWalker is the community editor. Older games
  (San Andreas) used `nodes*.dat` with vehicle, ped and "navi" nodes (open.mp docs). Field layouts for V are not
  documented in any source found.
- **Population by zone and time (modding, not official).** `popgroups.ymt` lists which models can appear;
  `popcycle.dat` assigns groups to map zones, per two-hour time slot (Traffic Plus+ guide; unverified against
  game files). Script natives scale it live, e.g. `SET_VEHICLE_DENSITY_MULTIPLIER_THIS_FRAME(0..1)`, which must be
  called every frame (LCPDFR native DB, community).
- **Driving styles (reverse-engineered).** `TASK_VEHICLE_DRIVE_WANDER(ped, vehicle, speed, drivingStyle)` means
  "drive randomly with no destination" (citizenfx/natives, checked). `drivingStyle` is a 31-bit mask. The
  community calculator (Vespura, 2017, checked) names these bits; the rest are "unknown":

  | Bit | Name | Bit | Name |
  |---|---|---|---|
  | 0 | stop before vehicles | 8 | use blinkers |
  | 1 | stop before peds | 9 | allow going wrong way |
  | 2 | avoid vehicles | 10 | drive in reverse gear |
  | 3 | avoid empty vehicles | 18 | take shortest path |
  | 4 | avoid peds | 19 | reckless |
  | 5 | avoid objects | 22 | ignore roads |
  | 7 | stop at traffic lights | 24 / 29 | ignore all pathing / avoid highways |

- **Wanted level, GTA V (fan wiki, checked).** Crimes add stars only if police see them or a witness reports them.
  No search radius: each officer and helicopter has a **vision cone** shown on the minimap; while unseen the stars
  flash and the escape timer runs; being seen resets it. Time to escape grows with stars (no exact values
  published). Units: 1 star 1-2 cars; 2 stars 3+; 3 stars 4+ and a helicopter, roadblocks, spike strips;
  4 stars 5+ and 2 helicopters, NOOSE SUVs, riot-van roadblocks; 5 stars unlimited. Agency changes by area
  (LSPD city, sheriff county). Dispatch can be turned off per service with `ENABLE_DISPATCH_SERVICE`.
- **Wanted level, GTA IV (fan wiki).** A red search circle centred on the last-seen point, larger per star; leave
  it and stay out of sight to lose the stars.
- **GTA V as a research platform (papers, checked).** Researchers use GTA V's ambient traffic as free, varied
  driving scenes: Richter et al. "Playing for Data" (ECCV 2016, 25k labelled frames in 49 h by intercepting the
  game's graphics calls); Johnson-Roberson et al. "Driving in the Matrix" (2016/17, vehicle detector trained only
  on GTA V beats real-data training on KITTI); Krähenbühl "Free Supervision from Video Games" (CVPR 2018);
  Hurl et al. PreSIL (2019, 50k frames with LiDAR, notes the in-game raycast treats people as cylinders);
  Martinez "Beyond GTA V" (Princeton 2017, 480k highway images); DeepGTAV (open-source plugin with scenario,
  weather, time and driving-mode control). **None of these papers documents how Rockstar's traffic AI works**;
  they only show it is realistic enough to train perception.

### What Swish should copy / avoid
- **Copy** the density-per-link spawning: put a target density on each `NetPos` piece and per time slot (the TOD
  density decision), count along the network ahead/behind, spawn only out of view.
- **Copy** the bitmask idea for the *rules* half of a persona (stops for lights, uses blinkers, wrong-way ok,
  reckless) next to the IDM/MOBIL *numbers* half. It is cheap to debug in the ImGui panel.
- **Copy** the coarse/fine graph split if routing ever spans the whole LIE + Queens network.
- **Copy** GTA V's vision cones over GTA IV's circle; they make escape feel earned and match the LKP plan.
- **Avoid** "reckless = ignore everything" ambient drivers; GTA's wander AI is famous for absurd swerves. Keep
  NYC aggression inside IDM/MOBIL limits.

## 2. Grand Theft Auto VI (Rockstar, 2026)

### Status (checked)
Released **2026-11-19** on PS5 and Xbox Series X|S after delays from fall 2025 and 2026-05-26 (Variety
2025-11-06; CNN and Deadline launch-sales reports, 2026-11-20). No PC version announced in the sources found.

### What is known about traffic and police
- **No academic papers.** None found. Rockstar has published no technical talk or paper on GTA VI's AI.
- **Patents.** The only traffic patent tied to Rockstar staff is the 2019 navigation family in section 1. No
  2023-2025 Rockstar traffic/AI patent was found. Take-Two/Rockstar have not confirmed it is used in VI
  (Gaming Intelligence, 2026-07-16, checked).
- **Digital Foundry.** Only second-hand reports found: very dense traffic visible far into the distance, the
  driving model placed between IV and V, and the CPU cost of world simulation as the reason for 30 fps on
  consoles. Not checked against DF's own video; treat as reported.
- **Wanted system.** Many fan sites describe witnesses, search zones and evidence/vehicle hiding. All are leaks,
  previews or guesses; no credible review or official text was found. **Unverified.**

### What Swish should copy / avoid
Nothing concrete can be copied from VI yet. The one lesson that is reported consistently: dense, distant traffic
is a CPU budget problem first. That argues for Swish's kinematic far-field agents.

## 3. Need for Speed: police pursuits

### In plain words
Cops drive around; if one sees you doing something illegal, a pursuit starts. Your **heat** level (1-5, or 1-6)
decides which cars, how many, and which tactics: roadblocks, spike strips, heavy SUVs, a helicopter. To escape,
get out of sight until an "evade" bar fills, then survive a **cooldown** while hidden. If you stop or get boxed
in near cops, a "busted" meter fills.

### How it works
- **Most Wanted (2005, Black Box).** Wikibooks guide (community, checked): heat 1 cruisers; 2 adds roadblocks;
  3 light SUVs; 4 state police, heavy SUVs, spike strips, helicopter; 5 federal Corvettes; Black Edition 7 is
  heavy SUVs only. A pursuit starts on visual contact. The status bar shows unit count, backup countdown and an
  **arrest-risk meter** that slides to "Busted" when you are slow near cops and back when they are far or lost.
  After evading, a **cooldown bar** fills while you stay unseen; map **hiding spots** speed it up; higher heat
  means longer cooldowns and helicopter search. **Pursuit breakers** (props that collapse on followers) remove
  close pursuers and respawn after a time.
- **Hot Pursuit (2010, Criterion).** No AI talk found. The only GDC talk is about Autolog (Svensson, GDC 2016).
  Fan observation: cops also attack AI racers, so the chase is three-sided. Not checked further.
- **Rivals (2013, Ghost/Criterion).** No credible technical source found.
- **Heat (2019, Ghost Games).** Interview with producer John Wikberg and designer Yoni Rabinowitz (Gamereactor,
  2019-09-04, checked): heat is "how much cop attention you have around you"; cops patrol mostly at night; heat
  earned at night does not drop when you escape, only at the safehouse; low-heat cops are slower and can be
  outdriven, high-heat cars need tactics. Heat multiplies the reward on banking it (fan wiki).
- **Unbound (2022, Criterion).** Heat 1-5 with new units per level (Explorer at 2, undercover car and helicopter
  at 4, pickup at 5) per a forum repost of Criterion's "Turn Up the Heat" dev post (original not reachable,
  403). A Criterion blog reported by Traxion says spike strips are the most-used cop tool in its Hot Pursuit mode.
- **Talks that exist.** Criterion "Vehicle Feel Masterclass: Balancing Arcade and Sim" (GDC Vault 1025383,
  handling, not AI). A 2024 CCC talk trains a time-trial agent for NFS:MW with deep RL (not developer work).

### What Swish should copy / avoid
- **Copy** the three meters: *evade* (out of sight), *cooldown* (stay hidden, faster in tagged spots),
  *busted* (slow + near cops). They are readable and map onto LKP + line of sight.
- **Copy** heat as a *menu of allowed tactics* per level, plus a per-level unit cap.
- **Copy** the risk/reward hook from Heat: heat raises payout only when banked.
- **Avoid** NFS-style catch-up that reads as cheating; a long list of player complaints exists about it, but no
  developer source quantifies NFS rubber-banding, so this page does not give numbers.
- **Avoid** instant-bust spike strips (MW 2005); scale grip down instead, as the pursuit page proposes.

## 4. Driver: San Francisco (Ubisoft Reflections, 2011): the best primary source

### In plain words
Two kinds of cars. Ordinary traffic runs on looping splines that never cross each other, so traffic cars can
never collide among themselves. "Active" cars (chasers, getaway cars, racers) plan real paths through that
traffic, using the same physics as the player. Far away, even active cars just slide along their path with
physics switched off.

### How it works (Jenner & Ocio Barriales, *Game AI Pro 3* ch. 17, 2017, checked; full text free)
- **Every car owns a "vehicle path"**: its predicted motion for the next couple of seconds, extended about once a
  second before it runs out. Traffic splines, AI planners and even the player (dead reckoning) write paths, so a
  car can switch between civilian and active AI at any time.
- **Three AI LODs**: route spline + lane offset (far); mid-level path (middle); full three-tier planning (near,
  in camera). A separate **simulation LOD**: near cars run full physics and steer to follow the path; far cars
  are removed from physics and placed at their path position for the current time.
- **Road network**: road splines with start/end "extremities", each with connected roads and a cross-section
  (lane count, width and type: with-traffic, oncoming, sidewalk).
- **Routing**: A* on roads; hierarchical A* across the map's three areas joined by bridges; a separate adaptive
  router for getaways (Ocio, AIIDE 2012). Route cost depends on personality (a racer ignores dirt roads; a
  getaway driver avoids roads with cops). An extra virtual node is appended so a car always has road ahead.
- **Mid-level path**: a grid of nodes, one per lane, every few metres over about 100 m ahead. Score all paths to
  the last row (penalty near predicted positions of moving cars, blocked by static obstacles, cost for turning,
  persona cost for oncoming lane or sidewalk), keep the best five. Then a **speed profile**: limit speed at each
  node from the turn angle, and propagate backward with the car's maximum deceleration. One standard way to write
  that pass (our formulation; the chapter gives only a worked example):

  $$v_i^{\max} = \min\!\left(v_\text{desired},\ \sqrt{\frac{a_\text{lat}}{\kappa_i}},\ \sqrt{(v_{i+1}^{\max})^2 + 2\,b\,\Delta s_i}\right)$$

  with path curvature $\kappa_i$, lateral grip limit $a_\text{lat}$, braking $b$ and node spacing $\Delta s_i$.
- **Low-level optimiser**: a static potential field over a road-aligned rectangle (fast marching method; lane type
  and persona set the propagation speed) plus a time-dependent dynamic field around other cars; candidate paths
  are simulated with a cheap 2D car model that shares the engine, drivetrain and tyre code of the real car, driven
  by the same path-following controller (a small state machine) the game uses; the path with the lowest score
  (progress, target speed, no collisions) wins.
- **Rules they set themselves**: no extra power or grip for AI; run asynchronously across threads and frames at
  60 fps; personalities include "likeliness to drive in oncoming traffic / on sidewalks", preferred speed, road
  type preference, "how strongly hitting other vehicles should be avoided".

### What Swish should copy / avoid
- **Copy** "every car owns a short future path" as the single interface between traffic, police brains and the
  renderer. It makes the kinematic-to-physics hand-over (and back) trivial.
- **Copy** the backward speed pass for ramps and the curved Queens roads; IDM alone will not slow for a bend.
- **Copy** the persona-as-cost idea for police and road-rage drivers (shoulder use, wrong-way tolerance).
- **Copy** the shared-physics rule for pursuers within the physics radius.
- **Avoid** the full potential-field optimiser for ambient traffic; Driver used it only for a few active cars.
  For Swish it is a later step for police and road-rage cars only.
- **Avoid** non-crossing looping splines as the traffic model: they cannot merge or change lanes, which the LIE
  needs. Lane-keeping IDM/MOBIL is the right base.

## 5. Other precedents

| Game | What is documented | Lesson for Swish |
|---|---|---|
| **Forza (Drivatar)**, Microsoft Research Cambridge + Turn 10 | Drivatar tunes a standard line-following AI controller to one player's style; lines, speeds and steering ranges are learned per turn type (hairpin, sweeper, chicane, straight). The original pre-generated racing-line segments and switched between them for variety (MSR slides, checked). Cloud-trained since FM5; designers filter bad habits; no direct rubber-banding, mass/torque/grip tweaked within drivable limits (Game Developer, T. Thompson 2021, checked). | Personas could later be *fitted to the owner's own driving* per road segment type. Tune AI pace through physical parameters, never teleporting. |
| **Burnout Revenge / Paradise**, Criterion | Designer diary: much work on traffic patterns because near-misses and crashes depend on them; "traffic checking" (ramming same-direction cars) (GameSpot, 2005/2007). No technical detail. | Traffic placement is a design tool; tune it for drama near the player. |
| **Watch Dogs**, Ubisoft Montreal | Traffic-light hacking was the first working prototype; a hacked light causes a crash that blocks pursuing police (Morin interview as summarised by search; not opened). The GDC talks found cover combat and crowd AI, not traffic. | Let the world (lights, work zones) block cops; a crash pile-up is a free roadblock against pursuers too. |
| **Cyberpunk 2077 2.0**, CD Projekt Red | Official: Heat 1-5 shown in UI; car chases and roadblocks; leave the scene and stay out of sight to escape; MaxTac at 5 stars (cyberpunk.net, 2023-08-31, checked). Press: 4 stars doubles units. No search-phase detail. | A clear heat UI fixed the biggest complaint about the 1.x police (cops spawning behind the player). |
| **City Car Driving**, Forward Development | Official page: traffic density and "aggression" are settings; traffic does not always obey the rules and can hit you; rule-violation scoring; traffic police and broken lights as optional events. | Closest to Swish's sim tone. Expose density and aggression as player settings, and score the player's own violations (feeds heat). |
| **Midtown Madness** (Angel Studios, later Rockstar San Diego) | No technical source found. | Not cited. |

## 6. What this changes in the Swish plan

1. Add a **short future path per car** (Driver SF) as the contract between traffic, police and draw code.
2. Add **density per network piece per time slot** and spawn-by-network-count (Rockstar patent).
3. Split personas into **rule bits** (GTA style flags) and **IDM/MOBIL numbers** (already in the traffic page).
4. Add a **backward curvature speed pass** on ramps and curved roads before IDM (Driver SF).
5. Police: **vision cones + three meters** (evade, cooldown, busted) on top of the planned LKP model (GTA V, NFS).
6. Keep the **no-cheat physics** rule for pursuers; tune with mass/torque/grip only (Driver SF, Forza).

## 7. Sources

Type: paper / talk / patent / doc (official or community) / interview / press. "Checked" = page opened.

| # | Title | Author / org | Year | Type | URL | Supports |
|---|---|---|---|---|---|---|
| 1 | System and method for virtual navigation in a gaming environment (US 11,071,916 B2) | Parr, Hynd / Take-Two | 2019 prio., 2021 grant | patent, checked | https://patents.google.com/patent/US11071916B2/en | road graph data, coarse graph, density per link, per-car traits |
| 2 | Same family, continuation (US 11,684,855 B2) | Parr, Hynd / Take-Two | 2023 | patent, checked | https://patents.google.com/patent/US11684855B2/en | coarse/fine route claims |
| 3 | Rockstar NPC tech patent has people talking about GTA 6 | GameSpot | 2021 | press | https://www.gamespot.com/articles/rockstar-npc-tech-patent-has-people-talking-about-gta-6/1100-6486479/ | patent coverage |
| 4 | GTA VI's smarter NPCs: what the AI evidence actually reveals | Gaming Intelligence | 2026 | press, checked | https://gamingintelligence.ai/news/gta-vi-ai-npcs-november-2026 | no confirmation patent ships in VI |
| 5 | TaskVehicleDriveWander | citizenfx/natives (community) | n/a | doc, checked | https://raw.githubusercontent.com/citizenfx/natives/master/TASK/TaskVehicleDriveWander.md | wander task signature |
| 6 | Driving style calculator | Vespura (community) | 2017 | doc, checked | https://vespura.com/fivem/drivingstyle/ | driving-style bit names |
| 7 | GTA V native DB (vehicle, task) | LCPDFR (community) | n/a | doc | https://www.lcpdfr.com/resources/nativedb/index/vehicle/ | density multiplier, dispatch natives |
| 8 | Game files (.ynd path nodes) | alt:V docs (community) | n/a | doc | https://docs.altv.mp/gta/articles/references/game-files.html | path nodes file |
| 9 | Path nodes (SA nodes*.dat) | open.mp (community) | n/a | doc | https://open.mp/docs/scripting/resources/path-nodes | older node format |
| 10 | The popcycle.dat file | Traffic Plus+ guide (community) | n/a | doc | https://red-ita.gitbook.io/learn-more/popcycle.dat | zones x time-slot population (unverified) |
| 11 | Wanted Level in GTA V | gta.wiki (community) | n/a | doc, checked | https://gta.wiki/wiki/Wanted_Level_in_GTA_V | stars, units, vision cones, GTA IV circle |
| 12 | Playing for Data: Ground Truth from Computer Games | Richter, Vineet, Roth, Koltun | 2016 | paper (ECCV) | https://download.visinf.tu-darmstadt.de/data/from_games/ | GTA V as data source |
| 13 | Driving in the Matrix | Johnson-Roberson et al. | 2016 | paper (arXiv 1610.01983), checked | https://arxiv.org/abs/1610.01983 | GTA V-trained detector |
| 14 | Free Supervision from Video Games | P. Krähenbühl | 2018 | paper (CVPR) | https://openaccess.thecvf.com/content_cvpr_2018/html/Krahenbuhl_Free_Supervision_From_CVPR_2018_paper.html | game data labels |
| 15 | PreSIL dataset | Hurl, Czarnecki, Waslander | 2019 | paper (arXiv 1905.00160) | https://arxiv.org/abs/1905.00160 | GTA V LiDAR, raycast limits |
| 16 | Beyond Grand Theft Auto V for training ... self driving cars | M. A. Martinez II / Princeton | 2017 | paper (arXiv 1712.01397) | https://arxiv.org/abs/1712.01397 | highway images from GTA V |
| 17 | DeepGTAV | aitorzip (GitHub) | n/a | code, checked | https://github.com/aitorzip/DeepGTAV | GTA V research plugin |
| 18 | 'GTA 6' release delayed to November 2026 | Variety | 2025 | press | https://variety.com/2025/gaming/news/gta-6-release-delayed-november-2026-1236571679/ | release date history |
| 19 | GTA VI sales blew past $3 billion in a single day | CNN | 2026 | press | https://www.cnn.com/2026/11/20/media/gta-vi-launch-sales-numbers | released 2026-11-19 |
| 20 | Digital Foundry says GTA VI's CPU demands ... | TweakTown (reporting DF) | 2026 | press | https://www.tweaktown.com/news/114744/digital-foundry-says-gta-vis-cpu-demands-make-a-40-fps-mode-on-ps5-pro-too-difficult/index.html | CPU cost of world sim (second-hand) |
| 21 | Fast Cars, Big City: The AI of Driver San Francisco (Game AI Pro 3, ch. 17) | C. Jenner, S. Ocio Barriales | 2017 | book chapter, checked | https://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter17_The_AI_of_Driver_San_Francisco.pdf | LODs, vehicle paths, routing, speed pass, optimiser, no-cheat rule |
| 22 | Need for Speed: Most Wanted / Pursuit system | Wikibooks (community) | n/a | doc, checked | https://en.wikibooks.org/wiki/Need_for_Speed:_Most_Wanted/Pursuit_system | heat units, meters, cooldown, breakers |
| 23 | "Risk/reward" with cop attention in Need for Speed Heat | Gamereactor (Wikberg, Rabinowitz) | 2019 | interview, checked | https://www.gamereactor.eu/risk-reward-with-cop-attention-in-need-for-speed-heat/ | heat definition, night heat |
| 24 | Beat it. A Retrospective of 'Need for Speed: Hot Pursuit' | J. Svensson / Criterion | 2016 | talk (GDC) | https://gdcvault.com/play/1023289 | exists; Autolog, not AI |
| 25 | Vehicle Feel Masterclass: Balancing Arcade and Sim | M. Harris / Criterion | n/a | talk (GDC) | https://gdcvault.com/play/1025383/Vehicle-Feel-Masterclass-Balancing-Arcade | handling, not AI |
| 26 | Under the Hood: Turn up the Heat (repost) | EA forums | 2022 | doc (official, repost) | https://forums.ea.com/discussions/need-for-speed-unbound-discussion-en/under-the-hood-turn-up-the-heat---risk--reward-in-need-for-speed-unbound/9397803 | Unbound heat units (403, not opened) |
| 27 | Criterion rules out free-roam cop chases in NFS Unbound | Traxion | n/a | press | https://traxion.gg/criterion-rules-out-free-roam-cop-chases-in-need-for-speed-unbound/ | spike strips most used |
| 28 | How Forza's Drivatar actually works | T. Thompson / Game Developer | 2021 | press, checked | https://gamedeveloper.com/design/how-forza-s-drivatar-actually-works | Drivatar structure, no rubber-band |
| 29 | Machine learning in games (Drivatar, TrueSkill slides) | Microsoft Research | ~2011 | talk slides, checked | https://www.microsoft.com/en-us/research/wp-content/uploads/2011/02/jqcandela2011.pdf | racing-line segments, line switching |
| 30 | What's coming in Update 2.0: Revamped Police | CD Projekt Red | 2023 | doc (official), checked | https://cyberpunk.net/en/news/48766/whats-coming-in-update-2-0-revamped-police | heat UI, chases, escape by sight |
| 31 | Burnout Revenge Designer Diary #2 | M. Webster / GameSpot | 2005 | interview | https://www.gamespot.com/articles/burnout-revenge-designer-diary-2/1100-6132331/ | traffic patterns as design |
| 32 | Hack-man: an interview with Watch Dogs' creative director | Game Developer | n/a | interview (not opened) | https://www.gamedeveloper.com/design/hack-man-an-interview-with-i-watch-dogs-i-creative-director | traffic-light hacking vs police |
| 33 | City Car Driving product page | Forward Development | n/a | doc (official) | https://citycardriving.com/products/citycardriving | density/aggression settings, violations |

## 8. Not verified / gaps

- GTA VI police and traffic behaviour: no official text, credible review or DF article was opened. Everything
  about VI's wanted system on fan sites is unverified.
- GTA V exact escape times per star, `.ynd` field layout, `popcycle.dat` slot structure: community only.
- Driving-style preset values (e.g. "normal" = 786603) appear in forums only; not listed in the table.
- NFS Hot Pursuit, Rivals and Unbound cop AI internals: no developer talk or postmortem found.
- No GDC talk on Rockstar traffic AI, Burnout traffic, or Midtown Madness was found.

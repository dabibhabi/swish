# Papers library: the research behind the ambition pages

> Largely AI-generated (Claude), 2026-11-27. Back to the [project ambition index](../README.md).
> **27 free PDFs, about 92 MB, downloaded 2026-11-27** from the authors', publishers' or conference pages linked
> below. They sit in this folder on the Mac but are **not committed** (git-ignored: third-party copyright and size).
> A fresh checkout gets them back from the "Source" links.
>
> **How far each was read.** Every file's title page and page count were checked. The patent, the six racing-AI
> chapters, the camera chapter and the perception chapter were read in part today. The classic papers (IDM, MOBIL,
> Reynolds, Garg and Nayar, Tatarchuk, McGuire, Nanite) are summarised from the existing Swish research pages and
> general knowledge of the work, not re-read today. Check a paper before building on its numbers.

Each row says what the paper gives you, then **how it makes the idea possible in Swish**.

## Read these five first

- [ ] [Driver San Francisco AI](traffic/gameaipro3-ch17-ai-of-driver-san-francisco.pdf) (15 pages): a shipped open-world traffic system, in print
- [ ] [MOBIL](traffic/kesting-2007-mobil-lane-changing.pdf) (18 pages): the lane-change rule Swish plans to use
- [ ] [Heat vision for racing AI](police-and-racing-ai/gameaipro-ch41-heat-vision-racing-ai.pdf) (5 pages): where to put a car across the road
- [ ] [Rubber-banding](police-and-racing-ai/gameaipro-ch42-rubber-banding.pdf) (6 pages): how chases stay close without cheating near you
- [ ] [Tatarchuk rain](rain/tatarchuk-2006-artist-directable-rain.pdf) (42 pages): the full rain-in-a-city recipe

## 1. Traffic (GTA-style ambient cars)

| Paper | Pages | What it gives | How it makes it possible in Swish | Source |
|---|---|---|---|---|
| [Treiber, Hennecke, Helbing 2000: IDM](traffic/treiber-2000-idm-congested-traffic-states.pdf) | 47 | One formula for a car's acceleration from its speed, the gap ahead and the closing speed. Reproduces real jams | The whole of following behaviour for T1: one function per car per step. Five numbers per driver make a persona | [arXiv](https://arxiv.org/abs/cond-mat/0002177) |
| [Kesting, Treiber, Helbing 2007: MOBIL](traffic/kesting-2007-mobil-lane-changing.pdf) | 18 | Change lane only if it is safe for the car behind and the gain beats a threshold; a "politeness" number weighs others | Lane changes that are safe by construction, unlike GTA V's random ones. Politeness is the NYC-aggression dial | [author page](https://mtreiber.de/publications/MOBIL_TRB.pdf) |
| [Driver San Francisco AI (Game AI Pro 3, ch. 17)](traffic/gameaipro3-ch17-ai-of-driver-san-francisco.pdf) | 15 | A shipped city: far cars on rails, near cars with real physics, personality as parameters, no grip cheating | Confirms Swish's hybrid plan (T3). Copy its hand-off between the cheap and the physical car | [gameaipro.com](http://www.gameaipro.com/GameAIPro3/GameAIPro3_Chapter17_The_AI_of_Driver_San_Francisco.pdf) |
| [Take-Two patent US 11,071,916](traffic/take-two-patent-us11071916-virtual-navigation.pdf) | 21 | Rockstar staff's road graph: a coarse graph of junction nodes for long routes, road tags, per-car measured acceleration, braking and cornering tables | Route across the LIE and Queens network on a small junction graph, then expand to lane points. Store per-model speed tables, not one physics for all | [USPTO](https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/11071916) |
| [Reynolds 1999: Steering behaviors](traffic/reynolds-1999-steering-behaviors.pdf) | 21 | Seek, flee, pursue, arrive, avoid, follow a path: small vector rules that combine | The steering layer under IDM and MOBIL: path following and obstacle avoidance for cars leaving their lane | [red3d.com](https://www.red3d.com/cwr/papers/1999/gdc99steer.pdf) |
| [Fray: Context steering (Game AI Pro 2, ch. 18)](traffic/gameaipro2-ch18-context-steering.pdf) | 11 | Each behaviour writes "interest" and "danger" into slots around the car; pick the best free slot. Replaced steering behaviours in F1 2011, 4,000 fewer lines | Fixes the classic failure where "chase" and "avoid" cancel out. Use it for the near-player cars and for police | [gameaipro.com](http://www.gameaipro.com/GameAIPro2/GameAIPro2_Chapter18_Context_Steering_Behavior-Driven_Steering_at_the_Macro_Scale.pdf) |
| [Martel: Steering against complex vehicles, AC Syndicate (Game AI Pro 3, ch. 15)](traffic/gameaipro3-ch15-steering-against-complex-vehicles-ac-syndicate.pdf) | 12 | How **pedestrians** walk round long vehicles (not how the vehicles drive) | Only matters when the open-world idea adds pedestrians | [gameaipro.com](http://www.gameaipro.com/) |
| [Richter et al. 2016: Playing for Data](traffic/richter-2016-playing-for-data-gta5.pdf) | 16 | Researchers train vision systems on GTA V frames | Evidence that GTA V traffic looks real enough to learn from. Says nothing about how the AI works | [arXiv](https://arxiv.org/abs/1608.02192) |

## 2. Police and racing AI (chases)

| Paper | Pages | What it gives | How it makes it possible in Swish | Source |
|---|---|---|---|---|
| [Tomlinson, Melder: Architecture for AI in racing games (Game AI Pro, ch. 38)](police-and-racing-ai/gameaipro-ch38-architecture-ai-racing-games.pdf) | 9 | The layers of a driving AI, and the rule that an AI car must stay inside its tyres' grip | The layer plan for a police car: plan a line, pick a speed for the grip, then steer and brake | [gameaipro.com](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter38_An_Architecture_Overview_for_AI_in_Racing_Games.pdf) |
| [Tomlinson, Melder: Representing a race track (ch. 39)](police-and-racing-ai/gameaipro-ch39-race-track-representation.pdf) | 10 | Track as centre nodes with width; baked hints plus live evaluation of corner speed | Swish's corridor already is this. Add a per-node safe speed so police brake for curves | [gameaipro.com](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter39_Representing_and_Driving_a_Race_Track_for_AI_Controlled_Vehicles.pdf) |
| [Melder, Tomlinson: PID vehicle control (ch. 40)](police-and-racing-ai/gameaipro-ch40-vehicle-control-pid.pdf) | 10 | Steering and throttle as feedback loops, with tuning advice | The controller that turns "be at this point at this speed" into pedal and wheel for a physical police car | [gameaipro.com](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter40_Racing_Vehicle_Control_Systems_using_PID_Controllers.pdf) |
| [Melder: Heat vision (ch. 41)](police-and-racing-ai/gameaipro-ch41-heat-vision-racing-ai.pdf) | 5 | A 1-D "heat line" across the road; every nearby car adds heat; drive to the coolest spot. Passes two cars in one move | Lateral placement for box-ins and for threading traffic: a cruiser wants the slot beside you, traffic adds heat | [gameaipro.com](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter41_The_Heat_Vision_System_for_Racing_AI.pdf) |
| [Melder: Rubber-banding (ch. 42)](police-and-racing-ai/gameaipro-ch42-rubber-banding.pdf) | 6 | Speed far cars up and slow leaders down by distance, with **no effect near the player** so it is never seen | Keeps a chase close without visible cheating. Swish's rule is "no rubber-banding on grip"; this shows the honest version (pace, not physics) | [gameaipro.com](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter42_A_Rubber-Banding_System_for_Gameplay_and_Race_Management.pdf) |
| [Welsh: Crytek target tracks perception (ch. 31)](police-and-racing-ai/gameaipro-ch31-crytek-target-tracks-perception.pdf) | 9 | AI that only knows what it saw or heard; stimuli age and fade | Police that lose you honestly: last-seen position, fading certainty. Matches GTA VI's "dispatch only knows what was reported" | [gameaipro.com](http://www.gameaipro.com/) |
| [Graham: Utility theory (ch. 9)](police-and-racing-ai/gameaipro-ch09-utility-theory.pdf) | 14 | Score each option with a curve and pick the best | Choosing a tactic (follow, box-in, PIT, roadblock) from heat, speed and traffic, with tunable curves | [gameaipro.com](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter09_An_Introduction_to_Utility_Theory.pdf) |
| [Orkin 2006: Three states and a plan (F.E.A.R.)](police-and-racing-ai/orkin-2006-fear-goap-three-states-and-a-plan.pdf) | 18 | Goal-oriented planning; squads that look coordinated from simple rules | Units that appear to cooperate (one blocks, one flanks) without a script per situation | [UW mirror](https://pages.cs.wisc.edu/~dyer/cs540/handouts/gdc2006_orkin_jeff_fear.pdf) |

## 3. Cinematic chases (the Hot Pursuit look)

| Paper | Pages | What it gives | How it makes it possible in Swish | Source |
|---|---|---|---|---|
| [Christie, Olivier 2009: Camera control course](cinematic/christie-2009-camera-control-course.pdf) | 197 | The field's survey: framing rules, keeping targets in view, automatic shot choice and cutting | The theory for a "director" that picks trackside, chase and takedown shots. Read the cinematography and occlusion parts | [SIGGRAPH history](https://history.siggraph.org/wp-content/uploads/2025/07/2009-SA_Courses_Christie_Camera-Control-in-Computer-Graphics.pdf) |
| [Martel: Robust third-person camera (Game AI Pro, ch. 47)](cinematic/gameaipro-ch47-third-person-camera-tips.pdf) | 10 | Practical camera engineering: debug views, collision tests, blending between cameras | The chase-camera fixes (CL-04 choppy turning) and the debug tooling to tune them | [gameaipro.com](http://www.gameaipro.com/GameAIPro/GameAIPro_Chapter47_Tips_and_Tricks_for_a_Robust_Third-Person_Camera_System.pdf) |
| [McGuire et al. 2012: Plausible motion blur](cinematic/mcguire-2012-plausible-motion-blur.pdf) | 8 | Cheap, convincing motion blur from a velocity buffer | Swish already has a velocity buffer. This is the sense of speed in the trailer look | [casual-effects.com](https://casual-effects.com/research/McGuire2012Blur/McGuire12Blur.pdf) |

## 4. Rain (the Project Cars look)

| Paper | Pages | What it gives | How it makes it possible in Swish | Source |
|---|---|---|---|---|
| [Tatarchuk 2006: Artist-directable rain](rain/tatarchuk-2006-artist-directable-rain.pdf) | 42 | The full city-rain recipe: streaks, splashes, wet surfaces, glass droplets, lightning | The checklist behind RN1-RN12 in the workbook | [Advances 2006](https://advances.realtimerendering.com/s2006/Chapter3-Artist-Directable_Real-Time_Rain_Rendering_in_City_Environments.pdf) |
| [Garg, Nayar 2006: Rain streaks](rain/garg-nayar-2006-photorealistic-rain-streaks.pdf) | 7 | What a streak really looks like under a light, measured | Lit streaks (workbook task 07) | [Columbia](https://www.cs.columbia.edu/CAVE/publications/pdfs/Garg_TOG06.pdf) |
| [Garg, Nayar 2007: Vision and rain](rain/garg-nayar-2007-vision-and-rain.pdf) | 25 | The physics of drops and how a camera sees them | Why exposure and distance change how rain reads | [Columbia](https://www.cs.columbia.edu/CAVE/publications/pdfs/Garg_IJCV07.pdf) |
| [Rousseau et al. 2006: Realistic real-time rain](rain/rousseau-2006-realistic-real-time-rain.pdf) | 22 | Each drop as a lens that refracts the scene | Refractive drops on the windshield and side glass (tasks 19, 23) | [DigiPen mirror](https://faculty.digipen.edu/~gherron/references/References/Modeling/Realistic-real-time-rain-rendering.pdf) |
| [Tariq 2007: NVIDIA rain](rain/tariq-2007-nvidia-rain-sdk-whitepaper.pdf) | 10 | Rain as GPU particles lit by point lights, with fog | Lit rain and glow round lamps (tasks 07, 10) | [NVIDIA](https://developer.download.nvidia.com/SDK/10/direct3d/Source/rain/doc/RainSDKWhitePaper.pdf) |

No paper was found on Project Cars' own rain or its LiveTrack system. The closest public write-ups are web pages:
a 2026 developer blog on [wet tracks and puddles](http://www.brownmonster.co.uk/blog/2026/002_puddles/index.html)
and iRacing's [rain development update](https://www.iracing.com/iracing-development-update-february-2024/).

## 5. Performance (how a dense world holds 30 fps)

| Paper | Pages | What it gives | How it makes it possible in Swish | Source |
|---|---|---|---|---|
| [Drazhevskyi 2024: Resource management in 4A Engine](performance/drazhevskyi-2024-4a-engine-resource-management.pdf) | 79 | How Metro Exodus streams and budgets textures, meshes and memory | A model for the treadmill's chunk streaming and a memory budget per chunk | [REAC 2024](https://enginearchitecture.org/downloads/REAC_2024_4A.pdf) |
| [Karis et al. 2021: Nanite](performance/karis-2021-nanite.pdf) | 155 | Clusters of triangles culled and simplified on the GPU | Not buildable on MoltenVK as is, but the **cluster culling and LOD-selection ideas** apply to city blocks and trees | [Advances 2021](https://advances.realtimerendering.com/s2021/Karis_Nanite_SIGGRAPH_Advances_2021_final.pdf) |
| [Schneider 2015: Horizon volumetric clouds](performance/schneider-2015-horizon-volumetric-clouds.pdf) | 99 | Ray-marched clouds inside a 2 ms budget by updating a fraction of pixels per frame | The pattern for any costly effect: spread it over frames and reproject. Swish's sky and god-rays can use it | [Advances 2015](https://www.advances.realtimerendering.com/s2015/The%20Real-time%20Volumetric%20Cloudscapes%20of%20Horizon%20-%20Zero%20Dawn%20-%20ARTR.pdf) |

Not papers, but the best public technical sources on Rockstar's renderer: Adrian Courrèges'
[GTA V graphics study](https://www.adriancourreges.com/blog/2015/11/02/gta-v-graphics-study/) and the Red Dead
Redemption 2 atmosphere talk listed on the [Advances 2019 page](https://advances.realtimerendering.com/s2019/index.htm).
Rockstar has published nothing on GTA VI's technology.

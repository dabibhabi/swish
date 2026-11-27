# Handoff prompt: traffic AI research and brainstorm (for Claude Fable)

Paste everything below the line into a new Claude Fable session opened in `/Users/adminh/Current_Projects/swish`.

---

You are joining **Swish**, my C++20 / Vulkan 1.3 driving sim: a glossy Porsche 911 on a procedural, OSM-baked Long Island Expressway plus the Queens highways (BQE, GCP, Van Wyck, Clearview, Cross Island). It uses deferred PBR, a procedural sky and time of day, rain, and city blocks. Builds and tests run on an Arch Linux box (RTX 3060); the Mac uses MoltenVK, so there is no hardware ray tracing. There is **no NPC traffic yet**. I want GTA-style traffic (drivers that yield to a fast car, tailgate, brake-check, road-rage) and then Need-for-Speed-style police pursuits.

## Read first (do not redo this work)
- `docs/research/traffic-ai/README.md`: the index and short version (IDM, MOBIL, pure pursuit, proportional navigation, the recommended path).
- `docs/research/traffic-ai/games/README.md`: how GTA IV/V, Need for Speed, Driver SF, Forza and Cyberpunk do it. GTA VI released on 2026-11-19, but no technical papers exist yet.
- `docs/research/traffic-ai/foundations/README.md`: the maths, physics and CS, with university slides.
- `docs/research/traffic-ai/simulators/README.md`: CARLA Traffic Manager, SUMO, highway-env, highD/exiD/NGSIM, cost budget.
- `docs/nice-to-have/npc-traffic-ai/README.md` and `docs/nice-to-have/police-pursuit/README.md`.
- `tasks/todo.md`, section "NPC traffic AI": the decisions so far (T1–T5, R1–R4, P1–P3, W1–W2).

**Decisions already made:**
- Hybrid NPCs: kinematic on lane splines far away, full physics within ~60 m or on contact.
- IDM + MOBIL as the base model.
- A realistic NYC personality mix.
- Density follows the time of day.
- NFS-realistic police: heat, line of sight, box-in, roadblocks, PIT, spikes, helicopter, no rubber-banding.
- NPC car models come from Sketchfab, with credits.

## What I want from you

This is mostly **brainstorming and reasoning**. We won't have access to GTA VI's code, Tesla's or Waymo's models, or their data, so use public sources to anchor the ideas, then think hard about how to get the same *feel* cheaply in Swish.

### Part 1: community evidence on GTA VI traffic
1. Search Reddit (r/GTA6, r/GTAV, r/gaming, r/pcgaming, r/GamingLeaksAndRumours), ResetEra, GTAForums, YouTube analyses (Digital Foundry and others) and press for **GTA VI traffic and police detail**. Look for:
   - Lane discipline and turn signals.
   - Reactions to a reckless player: yielding, honking, road rage, crashes, fleeing.
   - Density by time and area.
   - Police dispatch, search and escape behaviour.
   - Pedestrian–vehicle interplay, weather effects on driving.
   - Comparisons with GTA V.
2. Treat threads as **anecdotes, not facts**. Record what players repeatedly observe, quote at most a short phrase per source with a link, and mark single-source claims. Note any GTA V mods that recreate the same behaviours (FiveM, LSPDFR, Realistic Driving / Traffic mods), with links. These show what is achievable in practice.

### Part 2: how real self-driving systems see and predict cars
1. **Tesla:** the public material on the vision stack. That means AI Day 2021/2022 talks (HydraNets, the multi-camera BEV / "vector space", the occupancy network, lane-graph prediction as "language"), and the FSD v12+ end-to-end neural planner and later versions. Use talks, Tesla posts, credible technical write-ups and patents. Mark marketing claims as such.
2. **Waymo:** the published research. That includes the sensor suite (lidar + camera + radar), perception, and behaviour prediction: VectorNet, MultiPath / MultiPath++, Wayformer, MotionLM, Scene Transformer, EMMA, plus the Waymo Open Dataset / Motion Dataset, Waymax and the sim-agents challenge (closed-loop "realistic agents", the WOSAC realism metric).
3. For each, explain in plain words how the car "detects" and "predicts" other cars, then the real technique. Then answer the key question: **what of this is useful for a game?** NPCs already know the true world state, so perception is not needed for realism. But these ideas may still help:
   - Imperfect awareness for NPCs and police: view cones, occlusion, attention, reaction delay.
   - Predicting the player's path for interception and yielding.
   - Making NPC trajectories look human: learned or data-fit motion vs IDM.
   - Evaluating "does our traffic look real": a cheap WOSAC-like metric.

### Part 3: the brainstorm
Generate and rank ideas for Swish:
- **Perception-lite NPC awareness:** mirrors, blind spots, a look-ahead cone, reaction time drawn from human data.
- **Player-intent prediction:** a constant turn-rate and acceleration (CTRA) model plus lane probabilities, for police interception and yielding.
- **Making IDM/MOBIL look human:** jitter, hesitation, late merges, turn signals 2–3 s before a lane change, near-miss braking.
- **Emergent road rage:** an anger state machine from MOBIL frustration, honk and flash cues, brake-check rules, and safety caps so it stays fun.
- **Police "knowledge":** last-known position, search areas, radio sharing, helicopter as the wide sensor. Ground it in the GTA V / NFS findings already in `games/`.
- **A realism metric** we can run headless on the Arch box: distributions of headway, speed and lane-change rate, compared against highD/NGSIM numbers.

For each idea, give:
- What the player sees.
- The mechanism, with equations where real.
- What it costs on the CPU per agent.
- Which Swish system it touches: `CorridorNetwork` lanes, Treadmill/origin rebase, `CarEntity` physics.
- Risks.
- A 1–2 day smallest first step.

## Rules
- Verify every link by opening it. **No invented URLs, paper titles or talk names.** If you can't verify something, say so.
- Keep three labels separate: **fact (sourced)**, **community observation**, **my reasoning / speculation**.
- Respect the facts in the docs: no ray tracing on MoltenVK; tests and runs happen on Arch only; 1 m = 1000 world units in C++.
- Don't write engine code in this session. Research and design only. Don't commit.

## Deliverables (Markdown, same three-layer style as the existing docs: In plain words / Deep dive / Choices for you)
1. `docs/research/traffic-ai/community/README.md`: GTA VI and GTA V threads, videos and mods. A table of observed behaviour, how often it was reported, and source links.
2. `docs/research/traffic-ai/autonomy/README.md`: Tesla and Waymo detection and prediction, plus "what transfers to a game". Include a sources table.
3. `docs/research/traffic-ai/brainstorm/README.md`: the ranked idea list, each with a first step, and a mermaid diagram of how the ideas plug into the planned T1–T5 / P1–P3 steps.
4. A short addition to `docs/research/traffic-ai/README.md` linking the three new pages.
5. In chat: a summary of the 5 most promising ideas and 3 open questions for me.

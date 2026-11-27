---
status: idea (not a commitment, nothing here is built)
written: 2026-11-26
owner: docs-scribe
---

# Open world: leave the expressway

> **Idea, not a plan.** Nothing on this page is built or scheduled. Today the drive is a **guided network**: the
> car is held between the walls of the LIE, the five Queens roads and their ramps. AI-assisted draft; check the
> facts before you build on them. Back to the [nice-to-have index](../README.md).

## 1. In plain words

Take an exit and keep going: the ramp ends at a real Queens street with traffic lights, parked cars, corner
shops and people on the sidewalk. Drive through Flushing or Long Island City at night with windows lit, find your
way back to the BQE, or follow a mission marker across town. The radio plays while you drive. It is the GTA
feeling of a city you can go anywhere in, built from the real map, on top of the expressway Swish already has.

## 2. How it works (rigor)

### 2.1 What exists to build on

| Exists | Where | Open-world use |
|---|---|---|
| Real OSM-based bakes of the LIE and the Queens roads | [tools/lie_corridor.py](../../../tools/lie_corridor.py), [tools/queens_network.py](../../../tools/queens_network.py) | the same pipeline bakes local streets |
| A network with roads, junctions and free-path ramps, and a driver that hands over between pieces | [CorridorNetwork.h](../../../src/scene/Corridor/CorridorNetwork.h), [CorridorDriver.h](../../../src/scene/Corridor/CorridorDriver.h) | local streets become more pieces |
| Cross-street stubs and signals (C3a) | [endless-road.md](../../endless-road.md) | where ramps meet the street grid |
| City blocks by district (VR-10, debug only) | [CorridorCity.h](../../../src/scene/Corridor/CorridorCity.h), [config/city.toml](../../../config/city.toml) | lots to line the new streets |
| Origin rebase, 300 m tiles, per-draw culling | the corridor runtime | streaming in two dimensions |
| Time of day | [TimeOfDay.h](../../../src/scene/TimeOfDay/TimeOfDay.h) | day and night life |

### 2.2 Local streets from OpenStreetMap (offline bake)

1. Clip OSM ways with `highway` in {primary, secondary, tertiary, residential, unclassified, service} to a band
   (say 1 km) around each road in the network.
2. Build a graph: nodes are intersections (ways sharing a node), edges are polylines. Read `lanes`, `width`,
   `oneway`, `maxspeed`, and nodes with `highway=traffic_signals` or `stop`.
3. Width from tags, else a class default (residential about 9 m curb to curb). Heights from the DEM the corridor
   bake already samples.
4. Intersections: polygon from the incoming edge widths (offset curves cut at their pairwise crossings), with
   crosswalks and stop bars.
5. Blocks are the faces of the planar street graph. Fill them with lots and buildings by the existing district
   mix, so facades ([facade.glsl](../../../shaders/common/facade.glsl)) line the streets.
6. Ramp ends are snapped to the street graph so the hand-over is exact, as N2a does for ramps onto roads.

### 2.3 Streaming in two dimensions

Today the corridor is long and thin. A street grid is wide, so stream **cells** (for example 256 m x 256 m),
keyed in true `double` coordinates, around the player. With a load radius $R$ and cell size $c$, about

$$N_\text{cells} \approx \pi \left(\frac{R}{c}\right)^2$$

cells are resident (for $R = 1.2$ km, $c = 256$ m: about 69). A worker thread loads and builds meshes; the
render thread uploads through a staging buffer and frees old buffers only after the frames in flight have
retired (the pattern the VMA RAII handles in [vma-memory.md](../../vma-memory.md) already support). The origin rebase
stays the same idea as today (shift by whole tiles, in double) but in x and z.

```mermaid
graph LR
    OSM[OSM extract + DEM] --> BK[offline bake: streets, intersections, blocks]
    BK --> C[cell files, 256 m]
    P[player true position] --> SM[stream manager: ring of cells]
    C --> SM
    SM --> W[worker: decode + build meshes]
    W --> U[render thread: staging upload, deferred free]
    U --> R[draw lists + culling]
    SM --> N[network: street pieces for the driver and NPCs]
```

### 2.4 Driving off the highway

Two models (see Choice B): keep the **graph-guided** driver (the car belongs to a street piece; curbs are the
walls), or allow **free roam** with collision against curbs, buildings and props on a height field. Free roam is
the GTA feel, but it needs the collision work in [damage-and-physics](../damage-and-physics/README.md).

### 2.5 Districts and day / night life

Districts already pick building mixes. Add: zoning from OSM `landuse` (residential, commercial, industrial),
shop fronts on commercial streets, and a time-of-day curve per district for lit windows, traffic density and
pedestrian count. Example: lit window fraction $f_\text{win}(t) = f_\text{min} + (f_\text{max} - f_\text{min})\,
\sigma\big((t - t_\text{dusk})/w\big)$, falling again after midnight.

### 2.6 Pedestrians (keep it light)

Instanced low-poly figures or impostor cards on the sidewalks only, crossing at crosswalks on the signal. Motion
by the **social force model**: each walker accelerates toward its goal, $\mathbf f = m\,(v_0\mathbf e - \mathbf v)/\tau$,
plus repulsion from other walkers and walls; near a car that is too close or too fast they step back (a strong
repulsion from the car's path). Cap at a few hundred near the player. Collision between the car and people is a
content choice (Choice D).

### 2.7 Radio

A station is a playlist plus short idents and a DJ line, mixed through the audio system in
[presentation](../presentation/README.md). Music needs licences: use your own or royalty-free tracks. A low-pass
filter when the camera is outside the car, and a duck under sirens.

### 2.8 Missions and free roam

A mission is data, not code: a TOML file with a trigger (place, time, heat), objectives (reach a point, deliver
in time, escape the cops, photograph a landmark), fail conditions and rewards. A small runner drives it with the
existing state machine engine ([Fsm.h](../../../src/utils/fsm/Fsm.h)). Free roam is the default; missions are optional.

### 2.9 Budgets and MoltenVK notes

- Memory: cell meshes are small (streets plus extruded blocks); textures are shared atlases. Budget about
  300-500 MB of resident geometry and textures.
- Draws: one draw per material per cell, culled by cell bounds, keeps draw counts near today's.
- Hitches: never build meshes on the render thread. Measure the worst frame, not the average.
- MoltenVK: nothing exotic: staging copies, a transfer on the graphics queue, no sparse resources needed.

### 2.10 Sources

- OpenStreetMap wiki, the `highway`, `lanes`, `width`, `oneway`, `landuse` tag pages.
- Y. I. H. Parish, P. Müller, "Procedural Modeling of Cities", SIGGRAPH (2001): grammar-based street networks
  (for Choice A, option 2).
- D. Helbing, P. Molnár, "Social force model for pedestrian dynamics", *Physical Review E* 51 (1995).
- C. Thorne, "Using a floating origin to improve fidelity and performance of large, distributed virtual
  worlds", International Conference on Cyberworlds (2005).

## 3. Choices for you

| Choice | Option 1 | Option 2 | Recommendation |
|---|---|---|---|
| **A. Street source** | real OSM streets (bake) | procedural grid (Parish and Müller style) | **OSM.** The project's identity is "real LIE and Queens". Procedural only to fill gaps. |
| **B. Freedom** | graph-guided (curbs are walls) | free roam with collision | **Guided first**, free roam later in small areas. |
| **C. Scope** | one neighbourhood (for example around one LIE exit) | all of Queens | **One neighbourhood.** Prove streaming and the ramp hand-over on 1 km². |
| **D. Pedestrians** | none, or ambient on sidewalks, no contact | full interaction | **Ambient, no contact.** It sets the tone and avoids a lot of work. |

**Smallest first step (1-2 days):** bake 1 km² of OSM streets around one LIE exit (flat, no buildings beyond
the existing lot rule), add them as network pieces, and drive off the ramp onto them. No streaming yet: one
static area. It already feels like leaving the expressway.

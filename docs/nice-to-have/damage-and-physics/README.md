---
status: idea (not a commitment, nothing here is built)
written: 2026-11-26
owner: docs-scribe
---

# Damage and physics: dents, dirt, smoke and contact

> **Idea, not a plan.** Nothing on this page is built or scheduled. Today the car is held between the road walls
> (no contact impulses), there are no other cars to hit, and skid output is a boolean in
> [SlipVisuals.h](../../../src/scene/Entity/SlipVisuals.h). AI-assisted draft; check the facts before you build on them.
> Back to the [nice-to-have index](../README.md).

## 1. In plain words

Scrape the median barrier and sparks fly, the car bounces off at the right angle and the door gets a long
scratch. Clip a car in traffic and both of you spin a little; the bumper dents where it hit. Drive through rain
and the paint slowly collects road grime and water streaks that run down the doors; a long dry drive leaves dust.
Lock the brakes and the tires smoke and leave black marks that stay on the road. The glossy Porsche starts to
tell the story of your drive.

## 2. How it works (rigor)

### 2.1 Contact and collision

**Broad phase.** Cars are few (player plus the traffic bubble), so a per-lane sorted list (from the traffic layer)
or a uniform grid of 10 m cells is enough. Walls come from the barrier polylines already baked for the corridor
edges and work zones.

**Narrow phase.** In the road plane a car is an oriented rectangle. Use the separating axis test (four axes for
two boxes) to get the normal $\mathbf n$ and the deepest point; against a wall, test the four corners against the
polyline segment.

**Response.** An impulse with restitution $e$ and Coulomb friction, in 2D (the yaw plane), with
$\mathbf r_a, \mathbf r_b$ from each centre of mass to the contact point and $\times$ the 2D scalar cross product:

$$j = \frac{-(1+e)\,\mathbf v_\text{rel}\cdot\mathbf n}
{\dfrac{1}{m_a}+\dfrac{1}{m_b}+\dfrac{(\mathbf r_a\times\mathbf n)^2}{I_a}+\dfrac{(\mathbf r_b\times\mathbf n)^2}{I_b}},
\qquad \Delta\mathbf v_a = \frac{j\,\mathbf n}{m_a},\quad \Delta\omega_a = \frac{\mathbf r_a\times j\,\mathbf n}{I_a}$$

A wall has $1/m_b = 0$. The tangential impulse is clamped to $\mu_c\,|j|$ (scrape friction, about 0.3-0.5 for
steel barrier on paint). The impulse feeds the player chassis ([RigidChassis.h](../../../src/scene/Entity/RigidChassis.h),
[Bicycle.h](../../../src/scene/Entity/Bicycle.h)) as an external velocity and yaw-rate change at the start of the
physics step.

**NPCs in a crash.** A kinematic traffic car switches to "physics mode" for a few seconds: it gets the
same bicycle model, takes the impulse, then blends back to IDM in its lane (or stops on the shoulder).

### 2.2 Impact energy drives everything else

The energy available for damage is the normal kinetic energy in the reduced mass:

$$E_n = \tfrac12\,\mu\,(\mathbf v_\text{rel}\cdot\mathbf n)^2\,(1-e^2),\qquad \mu = \frac{m_a m_b}{m_a + m_b}$$

$E_n$ picks the dent depth, the scratch length, the sparks count and the sound.

### 2.3 Deformation: dents without rebuilding the GLB

**Recommended: vertex-shader dents.** Keep a small list (say 16) of dent spheres in car-local space in a
uniform buffer: centre $\mathbf c_k$, radius $r_k$, depth $D_k$, direction $\mathbf u_k$ (the impact normal). Each
vertex moves by

$$\boldsymbol\delta(\mathbf x) = \sum_k D_k\,\mathbf u_k\,\max\!\left(0,\,1-\frac{|\mathbf x-\mathbf c_k|^2}{r_k^2}\right)^2$$

with $D_k \propto \sqrt{E_n}$, clamped. The normal is bent by the gradient of the same falloff. The same
displacement must be applied in the G-buffer **and** the shadow and glass passes, or the shadow keeps the old
shape. New dents near an old one merge (the list stays small).

Detachable parts (bumper, hood, mirrors) would use the named-node rig in [car-rig.md](../../car-rig.md): a part
past a damage threshold gets its own rigid body and falls off.

### 2.4 Paint wear: scratches, dirt, rain streaks

The car's GLB UVs are an atlas that may overlap or mirror, so painting into UV space is risky. Use an
**object-space mask volume** instead: a small 3D texture (for example 128 x 48 x 64, RG8) over the car's bounding
box, sampled in [gbuffer.frag](../../../shaders/gbuffer.frag) at the object-space position.

| Channel | Grows from | Decays from | Effect in the G-buffer |
|---|---|---|---|
| dirt | wheel spray on a wet road, lower body first: $\dot g = k\,w\,v\,h(y)$ | heavy rain washes the top | darker albedo, roughness up, clear coat down |
| scratch | contact splats along the contact path | never (until a repair) | bright base metal, clear coat off |
| streaks | rain plus dirt: drips flow downward along the surface | drying | vertical streak pattern modulating dirt |

The **Dusty** finish in the lighting lab ([car-showcase.md](../../car-showcase.md)) already does the
roughness / clear coat / colour mix globally; this makes it local and time-dependent. A compute pass splats into
the volume (a few dispatches per second is plenty).

### 2.5 Tire smoke and skid marks

- **When:** slip power $P_\text{slip} = |F_x\,v_{\text{slip},x}| + |F_y\,v_{\text{slip},y}|$ above a threshold, on
  a dry road. On a wet road the same energy goes to spray instead (the GPU spray already exists in
  [SpraySystem.h](../../../src/renderer/SpraySystem/SpraySystem.h) and [WheelSpray.h](../../../src/renderer/SpraySystem/WheelSpray.h)).
- **Skid marks:** a ring buffer of road-aligned quads per wheel (say 4096 segments total), opacity from
  $P_\text{slip}$, drawn after the G-buffer as a darkening decal on the road albedo and roughness. Oldest segments
  are overwritten. Positions are stored in true coordinates and shifted on rebase.
- **Smoke:** GPU particles in a compute pass like the spray, emission rate $\propto P_\text{slip}$, rising and
  spreading, soft-faded against depth so they do not cut into the road.

```mermaid
graph LR
    C[contact: SAT box vs box or wall] --> I[impulse j, energy E_n]
    I --> PH[chassis: velocity and yaw-rate change]
    I --> DN[dent list UBO]
    I --> SC[scratch splat into mask volume]
    I --> FX[sparks, sound event]
    S[tire slip power] --> SK[skid mark ring buffer]
    S --> SM[smoke particles]
    W[rain and wheel spray] --> DI[dirt and streak growth]
    DN --> G[G-buffer, shadow, glass passes]
    SC --> G
    DI --> G
```

### 2.6 Budgets and MoltenVK notes

- CPU: SAT for 50 car pairs plus walls is microseconds.
- GPU: the dent loop is 16 spheres per vertex on the car only; the mask volume is one 3D sample per car pixel.
- **MoltenVK:** no geometry shaders (Metal has none), so dents and decals are done in the vertex and fragment
  stages. Compute and 3D textures are fine. Avoid float atomics in splats (use plain writes from a small
  dispatch, or integer atomics). Push constants stay 16-byte multiples.

### 2.7 Sources

- D. Baraff, "Physically Based Modeling: Rigid Body Simulation", SIGGRAPH course notes (2001): impulse response.
- C. Ericson, *Real-Time Collision Detection*, Morgan Kaufmann (2005): SAT, broad phases.
- H. B. Pacejka, *Tire and Vehicle Dynamics*: slip, forces, slip power.
- M. Müller et al., "Meshless deformations based on shape matching", SIGGRAPH (2005), and "Position based
  dynamics" (2007): the soft-body route of Choice B, option 3.

## 3. Choices for you

| Choice | Option 1 | Option 2 | Option 3 | Recommendation |
|---|---|---|---|---|
| **A. Does damage matter?** | visual only | affects handling (pull, top speed, a flat) | | **Visual first**, then one handling effect (alignment pull). |
| **B. Deformation** | vertex-shader dent spheres | pre-made damaged mesh swaps | soft-body (node and beam, BeamNG style) | **1.** Works with the GLB; 3 is a different product. |
| **C. Wear storage** | object-space 3D mask | UV-space mask texture | | **3D mask** unless the GLB gets clean, non-overlapping UVs. |
| **D. NPC crashes** | short physics mode, then back to IDM | full physics always | | **1.** Matches the traffic recommendation. |

**Smallest first step (1-2 days):** skid marks. Turn the `skid` flag into an intensity, write road quads into
a ring buffer, darken the road under them. Add sparks on a wall scrape (a short particle burst where the car
is clamped). No collision system needed yet.

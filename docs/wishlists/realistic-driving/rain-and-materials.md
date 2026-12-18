# Rain, pavement and visibility from the driver's seat

On a wet Long Island highway, the player should see which part of the lane is damp, where a wheel rut holds water, and how long the windshield stays clear after a wipe. The first experiment uses one car, one length of pavement and fixed daylight weather on Mac. Extend the same drive into night after those cues survive movement in daylight. [Milestone sequence](implementation-plan.md) · [Tire response](wet-driving.md)

## Reading the current frame

Trace a single road pixel. The G-buffer stores roughness, eligibility for wetting and a road tag containing rut intensity. Lighting combines that rut contribution with the procedural pool mask, flattens the road normal in wet areas and adds ripples on standing water. Screen-space reflections have a separate shader. Physics samples a CPU version of the procedural pool and assumes eligible pavement. The G-buffer rut intensity is absent from that query. Compare the *actual values* in all three consumers before tuning the visual effect. [G-buffer](../../../shaders/gbuffer.frag) · [Lighting](../../../shaders/lighting.frag) · [Reflections](../../../shaders/ssr.frag) · [CPU film proxy](../../../src/scene/Entity/WetGrip.h)

```mermaid
graph LR
    A[Dry pavement textures] --> G[G-buffer material and rut]
    G --> L[Lighting and ripple normals]
    P[Procedural puddle mask] --> L
    P --> S[Screen-space reflections]
    W[Integrated wetness] --> L
    W --> C[CPU tire film proxy]
    H[CPU procedural mask] --> C
    L --> V[Recorded road patch]
    C --> T[Recorded tire sample]
```

A darkening material and a reflective surface layer have different causes. Jensen, Legakis and Dorsey show how liquid within a material and liquid on its surface change its appearance. Use two daylight reference crops of the same pavement, one viewed steeply and one down the lane. Grain should remain readable in damp, rough asphalt. A puddle can reflect bright sky even when the submerged asphalt is dark. Record the reference light direction and exposure alongside the Swish captures. [Rendering of Wet Materials](https://graphics.stanford.edu/~henrik/papers/egwr99/)

## An experiment with one rut

Use a fixed water level within a **local depression** on a short test tile. Let $h(s,u)$ be pavement height and $L$ the local water elevation, both measured in millimeters from a common datum. Here $s$ measures distance along the road and $u$ measures distance across it. Inside the test depression the depth is

$$
d(s,u)=\max(0,L-h(s,u)).
$$

For $L=1$ mm, points with $h=-2,0,2$ mm have water depths of $3,1,0$ mm. The last point may still be damp. This example prescribes the water level for a test. Applying one level to an entire graded highway would flood the downhill end. Give separate depressions local outlets if the experiment expands to multiple tiles.

```tikz
\begin{document}
\begin{tikzpicture}[x=0.85cm,y=0.78cm]
\fill[cyan!30] (1.25,1) -- (2,0) -- (3.4,0) -- (4.2,1) -- cycle;
\draw[thick] (0,1.6) -- (1.25,1) -- (2,0) -- (3.4,0) -- (4.2,1) -- (6,1.5);
\draw[blue,thick] (1.25,1) -- (4.2,1);
\draw[<->] (2.7,0.04) -- (2.7,0.96) node[midway,right] {$d$};
\node at (2.7,1.5) {water level $L$};
\node at (3,-0.6) {wheel rut in cross-section};
\end{tikzpicture}
\end{document}
```

**First implementation.** Sample a common analytic rut at the wheel contacts and at world positions reconstructed by the lighting pass. Convert from Swish's 1,000 world units per meter exactly once at the interface. Log the road station before and after a world rebase. Keep a separate dampness value for the porous substrate. The existing dimensionless film scale requires an explicit conversion or calibration before it can consume depth in millimeters. [Puddle workbook exercise](../../../workbook/14-rain-height-field-puddles/README.md)

**When a tile pays for itself.** A procedural profile is cheap for a fixed storm. A stored depth field becomes useful when two visits to the same place should yield different water because of drainage or traffic. A 256 by 128 tile holding one 16-bit depth channel costs 64 KiB before alignment, mipmaps or duplicate storage. Bilinearly sample the same texel centers on CPU and GPU. Test the last texel of a tile and first texel of its neighbor. Compare the extra frame time with the analytic solution on the same Mac and route before scaling up.

## Give each texture a job

1. Frame a known-width road marking or lane in daylight. Use its geometry to judge aggregate and crack scale. Repeat the shot down the lane where many texels project onto one pixel. Check mip filtering and distant shimmer in motion. Changing image resolution alone cannot correct the physical repeat length.
2. Capture dry albedo, normal and roughness separately. Compare clean asphalt, a repaired patch and painted stripes under identical exposure. When a highlight appears baked into albedo it will remain fixed as the camera moves. When a normal map is too strong, grazing highlights break into moving speckles. Isolate the offending channel before editing the asset. [Material inputs](../../../shaders/gbuffer.frag)
3. Test the water interface at two angles before brightening the entire road. For air and water with refractive indices approximately 1 and 1.33, normal-incidence reflectance is $F_0=((1.33-1)/(1.33+1))^2\approx0.020$. Schlick's smooth-interface approximation at angle $\theta$ from the normal is

$$
F(\theta)\approx F_0+(1-F_0)(1-\cos\theta)^5.
$$

At $\cos\theta=0.2$, the reflected fraction is about $0.34$. Low water roughness sharpens what is reflected. It does not make every road pixel 34 percent brighter. Check the current water and underlying material contributions for double counting against a fixed sky. [Swish lighting](../../../shaders/lighting.frag) · [Wet-surface reference](https://seblagarde.wordpress.com/2013/03/19/water-drop-3a-physically-based-wet-surfaces/)

## Streaks, shelter and the wiper sweep

Record three cockpit clips on the same road, using dry, damp and heavy presets. Let wetness settle and log its value when comparing clips. Enter cover in the heavy preset. Incoming drops should cease under cover while existing water on glass can persist. A wiper should clear only its swept region and leave a visible difference from the unswept corners. The current glass wetness shader projects a blade sweep between previous and current poses. Capture the wetness buffer, blade pose and composed image at the same instant to distinguish a misplaced sweep from weak contrast. Recheck at two frame rates and with the blade parking. Then inspect the same sequence at night with a fixed lamp ahead and compare through-glass contrast and lamp reflection on the asphalt. [Shelter exercise](../../../workbook/13-rain-roof-map/README.md) · [Wiper shader](../../../shaders/windshield_wetness.frag) · [Windshield exercise](../../../workbook/19-rain-windshield/README.md)

## Workbook proof

- Predict where the deepest part of the test rut appears in the cockpit image. Project the four contact locations over that image. Drive slowly across it, repeat after rebasing and compare CPU and shader values using the same coordinate and timestamp.
- Sweep the camera until a reflected object leaves the screen. Inspect the transition to environment reflection. Use that failure case alongside beauty shots so changes to roughness cannot conceal unstable reflections.
- Record Mac resolution, shader configuration, rain state, GPU pass times and run-to-run variation alongside paired daylight captures. Accept the patch when its shape stays fixed to the road, wet materials remain distinguishable and the wiper restores a readable view. Keep evidence from dry daylight, wet daylight, dry night and wet night. [Baseline workbook](../../../workbook/01-gpu-baseline/README.md)

# P6. Lighting

> **Largely AI-generated (Claude), 2026-12-05.** Written from reading the code on that date. Line numbers were
> checked that day and will drift; search for the function name if a line is off. Every formula and number on
> this page was checked by a short Python/SymPy run. Back to [00 prereq](README.md).

**How to read this page:** read Part A (plain words) and Part B (the code walk) first. Part C (rigor) can wait
for a second pass. Part D and "Check yourself" are where you find out if it stuck.

**Goal:** know how the lighting pass turns the G-buffer into a lit HDR colour per pixel: world position from
depth, the sun with its shadow, image-based light from the sky, and the PBR terms that mix them.

`lighting.frag` is 953 lines. **Do not read it all.** Read `main` once for the shape, then only the parts named
below. Everything else (rain, puddles, rect lights, car box, foliage) is a later topic.

---

## Part A: In plain words (layman)

### The analogy: a paint-by-numbers sheet and a painter

Think of a paint-by-numbers sheet. The sheet does not have colours yet. Each cell has notes on it:
"this cell is red plastic", "it faces up", "it is 40 metres away", "it is quite shiny".

The previous pass (P5, the geometry pass) **filled in the notes**. That sheet of notes is the **G-buffer**.

The lighting pass is **the painter**. The painter visits every cell once. For each cell, the painter asks five
questions:

1. **Where is this cell in the world?** The notes say only how far away it is. The painter works out the real
   spot from that distance and the camera.
2. **How much sun lands here?** A cell facing the sun gets a lot. A cell turned away gets none.
3. **Is something blocking the sun?** The painter checks a second sheet, drawn from the sun's point of view.
   That sheet is the **shadow map**. If something sits between the cell and the sun, the cell is in shadow.
4. **How much light comes from the sky?** The whole sky glows, not only the sun. A shadowed cell still gets sky
   light. That is why shadows are dark grey, not black.
5. **How shiny is it?** A shiny cell shows a sharp picture of the sky, like a mirror. A dull cell shows a soft
   blur. Shininess also decides how big and bright the sun's highlight is.

The painter adds these up and writes one colour per cell. The colours can be very bright, brighter than a
screen can show. A later pass (the **tonemapper**) squeezes them into the screen's range. That is like a
photographer choosing an exposure.

### Why do it this way ("deferred")?

Without the notes sheet, the painter would have to light every object while drawing it. Many objects overlap.
The painter would light pixels that a closer object later hides. That is wasted work.

With the notes sheet, the painter lights **each visible pixel exactly once**. The cost depends on the screen
size, not on how many objects there are.

### What goes wrong without each piece

| Piece missing | What you would see |
|---|---|
| World position | No way to aim at the sun or find the shadow. Lighting would be flat. |
| Shadow map | The car never casts a shadow. The underside of a bridge is as bright as the road. |
| Sky light (IBL) | Shadows go pitch black. Everything not facing the sun is black. |
| Shininess terms | The car paint looks like chalk. No reflection of the sky, no sun glint. |
| HDR output + tonemap | The sun's glint and the sky clip to flat white. No bloom, no sense of brightness. |

### The pipeline in one picture

```mermaid
graph LR
    GB["G-buffer (colour, normal, material, depth)"] --> LF["lighting.frag (the painter)"]
    SM["Shadow map (sun's view)"] --> LF
    IBL["Sky textures (IBL)"] --> LF
    CAM["Camera + sun (set 0)"] --> LF
    SP["Look settings (set 4)"] --> LF
    LF --> HDR["HDR image (can be brighter than 1.0)"]
    HDR --> POST["Later passes: SSR, rain, TAA, bloom"]
    POST --> TM["Composite: tonemap to the screen"]
```

### The order inside one frame

The lighting pass sits in the middle of the frame. It can only run once its inputs exist.

```mermaid
sequenceDiagram
    participant Geo as Geometry pass
    participant AO as SSAO + AoBlur
    participant Lit as Lighting pass
    participant Post as SSR, rain, TAA
    participant Fin as HdrFinalize + Composite
    Geo->>AO: G-buffer depth and normals
    Geo->>Lit: G-buffer + shadow atlas
    AO->>Lit: ambient occlusion image
    Lit->>Post: HDR image
    Post->>Fin: HDR image (more effects added)
    Fin->>Fin: exposure, then AgX tonemap to the screen
```

This order comes from [PassList.def](../../src/renderer/Passes/PassList.def): `Geometry`, `Ssao`, `AoBlur`,
`Lighting`, then the effects, then `HdrFinalize` and `Composite`.

---

## Words you need

| Term | Plain meaning | Precise meaning |
|---|---|---|
| G-buffer | The notes sheet | A set of screen-sized images holding per-pixel surface data: albedo, normal, material, depth, clearcoat |
| Deferred shading | Note first, paint later | Rasterise surface attributes once, then light each visible pixel in a separate full-screen pass |
| Albedo | Base colour | Fraction of light a surface reflects diffusely, per RGB channel, in $[0,1]$ |
| Normal ($\mathbf n$) | Which way the surface faces | Unit vector perpendicular to the surface at that point |
| Roughness | How blurry reflections are | Perceptual roughness $r \in [0,1]$; GGX uses $\alpha = r^2$ |
| Metallic | Metal or not | 0 = dielectric (paint, plastic, asphalt), 1 = conductor; blends F0 and kills diffuse |
| F0 | Shine when seen head-on | Fresnel reflectance at normal incidence |
| Fresnel | Things get shinier at a glancing angle | Reflectance as a function of incidence angle, from Maxwell's equations |
| BRDF ($f_r$) | The surface's recipe for bouncing light | Ratio of reflected radiance to incident irradiance, per pair of directions, unit $\mathrm{sr}^{-1}$ |
| Radiance ($L$) | Brightness along one ray | Power per area per solid angle, $\mathrm{W\,m^{-2}\,sr^{-1}}$ (photometric: nits) |
| Irradiance ($E$) | Total light landing on a spot | Power per area arriving from all directions, $\mathrm{W\,m^{-2}}$ (photometric: lux) |
| IBL | Light from a picture of the sky | Image-based lighting: environment cube maps pre-filtered for diffuse and specular use |
| Shadow map | The sun's view of depth | Depth image rendered from the light; compare a point's light-space depth against it |
| CSM | Several shadow maps by distance | Cascaded shadow maps: one shadow map per view-depth range (3 in Swish), packed side by side in one atlas |
| PCF | Soft shadow edge | Percentage-closer filtering: average several depth-compare results |
| AO | Corners get less sky light | Ambient occlusion: fraction of the hemisphere not blocked by nearby geometry |
| HDR | Brighter than white | High dynamic range: half-float values not limited to $[0,1]$ |
| Tonemap | Squeeze to screen range | A curve mapping HDR values to display values (AgX in Swish) |

---

## Read first

- [ ] LearnOpenGL, [PBR theory](https://learnopengl.com/PBR/Theory) and [PBR lighting](https://learnopengl.com/PBR/Lighting).
- [ ] LearnOpenGL, [IBL diffuse irradiance](https://learnopengl.com/PBR/IBL/Diffuse-irradiance) and [IBL specular](https://learnopengl.com/PBR/IBL/Specular-IBL). Skim; know what the three IBL textures are.
- [ ] LearnOpenGL, [Shadow mapping](https://learnopengl.com/Advanced-Lighting/Shadows/Shadow-Mapping), then the [cascaded shadow maps](https://learnopengl.com/Guest-Articles/2021/CSM) guest article.
- [ ] For depth: Google, [Filament PBR document](https://google.github.io/filament/Filament.html), sections 4.1-4.4. This is the reference most engines follow.

## Then read the code

1. The pass, [LightingPass.cpp](../../src/renderer/Passes/LightingPass.cpp), `record` at line 48. It draws one
   full-screen triangle. Find out how with [shaders/fullscreen.vert](../../shaders/fullscreen.vert) (15 lines).
2. The inputs of [shaders/lighting.frag](../../shaders/lighting.frag), lines 23-65: the G-buffer (set 1), the shadow
   map (set 2), IBL (set 3), scene params (set 4). Set 0 is in [shaders/common/camera.glsl](../../shaders/common/camera.glsl).
3. `reconstructWorldPos`, line 138. How a depth value becomes a world position.
4. `ggxSpecular`, line 164. The specular highlight.
5. `cascadePcf3`, line 257. One shadow lookup.
6. `main`, line 310. Read the comment headers (`// ──`) first as a table of contents. Then find: the G-buffer
   reads, the sun term, the shadow, the IBL terms, the final colour written out.

---

## Part B: Guided code walk

### B1. The C++ side: one draw, no vertex buffer

[LightingPass.cpp:48](../../src/renderer/Passes/LightingPass.cpp)

```cpp
    void record(const FrameCtx& c) override {
        const PostProcessManager& pp = *c.res.pp;
        VkClearValue              clear{};
        clear.color = {{0.0f, 0.0f, 0.0f, 1.0f}};

        vkx::RenderScope pass(c.cmd, pp.get_lighting_render_pass(), pp.get_lighting_framebuffer(c.frameIndex),
                              c.renderExtent, clear);

        const Mat4 invView = glm::inverse(c.camera->get_view_matrix());
        const Mat4 invProj = glm::inverse(c.camera->get_projection_matrix());

        m_pipeline.bind_and_record(c.cmd, c.res.cameraUniforms->get_set(c.frameIndex),
                                   pp.get_lighting_set(c.frameIndex), pp.get_shadow_set(c.frameIndex),
                                   c.res.ibl->get_set(), c.res.sceneParams->get_set(c.frameIndex), invView, invProj,
                                   c.renderExtent);
    }
```

- `RenderScope` begins the render pass that writes the HDR image, and ends it when `pass` goes out of scope (RAII).
- The clear colour is black. Every pixel gets overwritten anyway.
- The CPU inverts the view and projection matrices once per frame. The shader needs them to undo the camera.
- `bind_and_record` gets five descriptor sets: camera (0), G-buffer (1), shadow (2), IBL (3), scene params (4).
- The IBL set has no `frameIndex`. The sky textures are baked once, not per frame.

[DeferredLightingPipeline.cpp:66](../../src/renderer/DeferredLightingPipeline/DeferredLightingPipeline.cpp)

```cpp
    LightingPushConstants pc{invView, invProj};
    vkCmdPushConstants(cmd, m_layout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, kLightingPushConstSize, &pc);

    vkCmdDraw(cmd, 3, 1, 0, 0);
```

- The two inverse matrices go in as push constants: 128 bytes, a multiple of 16 (the MoltenVK rule).
- `vkCmdDraw(cmd, 3, 1, 0, 0)`: three vertices, one instance. No vertex buffer is bound.

### B2. The full-screen triangle

[fullscreen.vert:8](../../shaders/fullscreen.vert)

```glsl
void main() {
    // Generate fullscreen triangle from vertex index:
    //   v0 = (-1, -1), uv = (0, 0)
    //   v1 = ( 3, -1), uv = (2, 0)
    //   v2 = (-1,  3), uv = (0, 2)
    fragUV = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
    gl_Position = vec4(fragUV * 2.0 - 1.0, 0.0, 1.0);
}
```

- The vertex index (0, 1, 2) is turned into a UV with bit tricks. Checked: index 0, 1, 2 give UV (0,0), (2,0), (0,2).
- `uv * 2 - 1` maps UV to clip space: (-1,-1), (3,-1), (-1,3).
- That triangle is bigger than the screen. The GPU clips it to the screen square $[-1,1]^2$.
- Inside the screen, `fragUV` runs from 0 to 1. So each pixel gets its own G-buffer coordinate for free.

### B3. The inputs (sets 0-4)

[lighting.frag:23](../../shaders/lighting.frag)

```glsl
layout(set = SET_GBUFFER, binding = BIND_GB_ALBEDO) uniform sampler2D gbAlbedo;
layout(set = SET_GBUFFER, binding = BIND_GB_NORMAL) uniform sampler2D gbNormal;
layout(set = SET_GBUFFER, binding = BIND_GB_MATERIAL) uniform sampler2D gbMaterial;
layout(set = SET_GBUFFER, binding = BIND_GB_DEPTH) uniform sampler2D gbDepth;
```

- Set 1 is the G-buffer from P5. Each is sampled as an ordinary texture at `fragUV`.
- Line 29 adds `gbClearcoatFlake` (binding 4). Line 34 adds `gbAo`, the SSAO result (binding 5).

[lighting.frag:34](../../shaders/lighting.frag)

```glsl
layout(set = SET_GBUFFER, binding = BIND_GB_AO) uniform sampler2D gbAo;
#define AO_DIFFUSE(x) ((x) * ssao)
#define AO_SPEC(x)    ((x) * specAO)
```

- AO multiplies only the **indirect** (sky) terms. The comment above it (lines 31-33) says why: the sun has its own
  shadow map, so darkening it with AO too made sunlit surfaces flat.

[lighting.frag:41](../../shaders/lighting.frag) and [lighting.frag:47](../../shaders/lighting.frag)

```glsl
layout(set = SET_SHADOW, binding = BIND_SHADOW_MAP) uniform sampler2D shadowMap;
```

```glsl
layout(set = SET_IBL, binding = BIND_IBL_IRRADIANCE) uniform samplerCube irradianceMap;
layout(set = SET_IBL, binding = BIND_IBL_PREFILTERED) uniform samplerCube prefilteredMap;
layout(set = SET_IBL, binding = BIND_IBL_BRDF_LUT) uniform sampler2D   brdfLUT;
#define IBL_PREFILTER_MAX_MIP 4.0  // kPrefilterMips - 1
```

- The shadow map is a **plain** `sampler2D`, not `sampler2DShadow`. MoltenVK has no comparison samplers, so the
  shader reads the depth and compares it by hand.
- Set 3 is the three IBL textures, baked by [IBLManager](../../src/renderer/IBLManager/IBLManager.h)
  (`kIrrDim = 32`, `kPrefilterDim = 256`, `kPrefilterMips = 5`, `kBrdfDim = 256`).
- Max mip 4.0 = 5 mips minus 1.

[camera.glsl:15](../../shaders/common/camera.glsl)

```glsl
layout(set = SET_CAMERA, binding = BIND_CAMERA) uniform CameraUBO {
    mat4 view;
    mat4 proj;
    vec4 camPos;
    vec4 sunDir;
    vec4 sunColor;
#if defined(CAMERA_UBO_WEATHER) || defined(CAMERA_UBO_CSM)
    vec4 weather;   // x = clarity (0 overcast .. 1 clear day), y = sky nits, z = pre-exposure, w = metres per WU
#endif
#ifdef CAMERA_UBO_CSM
    mat4 cascadeViewProj[NUM_CASCADES];  // world -> cascade [0,1] clip
    vec4 cascadeSplits;                  // xyz = view-space far distance of cascades 0/1/2
#endif
} camera;
```

- Set 0 binding 0: camera matrices, camera position, sun direction and colour.
- `lighting.frag` defines `CAMERA_UBO_CSM` (line 17), so it also sees `weather`, the 3 cascade matrices and the splits.
- The header comment (line 8) packs extras: `camPos.w` = wetness, `sunDir.w` = sun lux, `sunColor.a` = ambient gain.

[lighting.frag:53](../../shaders/lighting.frag)

```glsl
layout(push_constant) uniform LightingPC {
    mat4 invView;
    mat4 invProj;
} pc;
```

- This matches the `LightingPushConstants pc{invView, invProj}` from B1. Set 4 (lines 65-87) is the long
  `SceneParamsUBO` of look settings; skim the field names only.

### B4. Depth back to a world position

[lighting.frag:138](../../shaders/lighting.frag)

```glsl
vec3 reconstructWorldPos(vec2 uv, float depth) {
    vec4 ndc = vec4(uv * 2.0 - 1.0, depth, 1.0);
    vec4 viewPos = pc.invProj * ndc;
    viewPos /= viewPos.w;
    vec4 worldPos = pc.invView * viewPos;
    return worldPos.xyz;
}
```

- Line 139: UV in $[0,1]$ becomes NDC x,y in $[-1,1]$. The depth is already NDC z (Vulkan depth is $[0,1]$).
- Line 140: undo the projection. The result is in view space but scaled by an unknown $w$.
- Line 141: divide by $w$. This is the step people forget. Part C4 shows why it is needed.
- Line 142: undo the view matrix. Now the point is in world space (in WU; 1 m = 1000 WU).

### B5. The specular lobe

[lighting.frag:164](../../shaders/lighting.frag)

```glsl
vec3 ggxSpecular(float NdotH, float NdotV, float NdotL, float HdotV, float roughness, vec3 F0) {
    float a  = roughness * roughness;
    float a2 = a * a;
    float k  = (roughness + 1.0) * (roughness + 1.0) / 8.0;
    float denom = NdotH * NdotH * (a2 - 1.0) + 1.0;
    float D  = a2 / (PI * denom * denom + 0.0001);
    float G1V = NdotV / (NdotV * (1.0 - k) + k);
    float G1L = NdotL / (NdotL * (1.0 - k) + k);
    float G  = G1V * G1L;
    vec3  F  = F0 + (1.0 - F0) * pow(1.0 - HdotV, 5.0);
    return (D * G * F) / max(4.0 * NdotV * NdotL, 0.001);
}
```

- `a` is GGX $\alpha = r^2$. `a2` is $\alpha^2$.
- `D`: how many microfacets point along the half vector $\mathbf h$. Sharp peak for low roughness.
- `G1V`, `G1L`: how many of those facets are not hidden from the eye and from the light.
- `F`: Schlick Fresnel, evaluated with $\mathbf h \cdot \mathbf v$.
- The return line is Cook-Torrance: $DGF / (4\,\mathbf n\!\cdot\!\mathbf v\;\mathbf n\!\cdot\!\mathbf l)$, with a floor
  on the denominator to avoid division by zero.
- Used by the clearcoat, flake and car-spot lobes. The base sun lobe repeats the same maths inline at
  [lighting.frag:586](../../shaders/lighting.frag)-598.

### B6. Picking a cascade, then one shadow lookup

[lighting.frag:492](../../shaders/lighting.frag)

```glsl
    float viewDepth = -(camera.view * vec4(fragWorldPos, 1.0)).z;
    int   cascade   = NUM_CASCADES - 1;
    for (int i = 0; i < NUM_CASCADES; ++i) {
        if (viewDepth <= camera.cascadeSplits[i]) { cascade = i; break; }
    }
```

- View space looks down $-z$, so the minus sign makes distance positive.
- Take the first cascade whose far split covers this distance. Near pixels get the sharp cascade 0.

[lighting.frag:257](../../shaders/lighting.frag)

```glsl
float cascadePcf3(int cascade, vec3 worldPos, float bias) {
    vec4 lp = camera.cascadeViewProj[cascade] * vec4(worldPos, 1.0);
    vec3 sc = lp.xyz / lp.w;
    sc.xy   = sc.xy * 0.5 + 0.5;
    if (sc.z > 1.0 || any(lessThan(sc.xy, vec2(0.0))) || any(greaterThan(sc.xy, vec2(1.0)))) return 1.0;
    float invN = 1.0 / float(NUM_CASCADES);
    vec2  tx   = 1.0 / vec2(textureSize(shadowMap, 0));
    vec2  uv   = vec2((float(cascade) + sc.x) * invN, sc.y);
    float uMin = float(cascade) * invN + tx.x, uMax = float(cascade + 1) * invN - tx.x;
    float vis  = 0.0;
    for (int y = -1; y <= 1; ++y)
        for (int x = -1; x <= 1; ++x) {
            vec2 suv = uv + vec2(x, y) * tx;
            suv.x    = clamp(suv.x, uMin, uMax);
            vis += (sc.z - bias <= texture(shadowMap, suv).r) ? 1.0 : 0.0;
        }
    return vis / 9.0;
}
```

- Lines 258-260: project the world point with the sun's matrix. Map x,y from $[-1,1]$ to $[0,1]$.
- Line 261: outside the sun's box means "lit". No data there, so assume no blocker.
- Line 264: the atlas holds 3 slices side by side. Slice $c$ covers $u \in [c/3, (c+1)/3]$.
- Line 265 and 270: clamp taps so they never read a neighbour slice.
- Line 271: **the manual compare**. Lit if my depth (minus a small bias) is not beyond the stored blocker depth.
- 9 taps, each 0 or 1, averaged. So `vis` is one of 10 values: 0, 1/9, ..., 1.

**Honest note:** `main` itself does not call `cascadePcf3` for the main shadow. It runs a richer PCSS filter
(lines 516-551: blocker search, then 16 Poisson taps, each blended bilinearly with `textureGather`).
`cascadePcf3` is used at line 559 to blend into the **next** cascade near a split. It is the clearest example
of the same idea, which is why this page uses it.

### B7. `main`: read the notes

[lighting.frag:311](../../shaders/lighting.frag), [lighting.frag:321](../../shaders/lighting.frag)

```glsl
    // ── Read G-Buffer ─────────────────────────────────────────────
    vec3  albedo    = texture(gbAlbedo, fragUV).rgb;
```

```glsl
    vec3  rawNormal = texture(gbNormal, fragUV).rgb;
    vec4  material  = texture(gbMaterial, fragUV);
    float depth     = texture(gbDepth, fragUV).r;
```

[lighting.frag:337](../../shaders/lighting.frag)

```glsl
    if (depth <= 0.0) {  // only the clear value is sky: near 10 WU puts geometry past 100 m below 1e-4
        vec3 viewDir = normalize(reconstructWorldPos(fragUV, 0.5) - camera.camPos.xyz);
        vec3 sky     = textureLod(prefilteredMap, viewDir, 0.0).rgb * SP_IBL_SPECULAR * skyScale;
```

- Swish uses **reverse-Z**: near is depth 1, far is depth 0 ([Camera.cpp:152](../../src/scene/Camera/Camera.cpp)).
  Depth 0 is the clear value, so it means "no surface here: sky". Sky pixels draw the sky and `return` early.

[lighting.frag:368](../../shaders/lighting.frag) and [lighting.frag:480](../../shaders/lighting.frag)

```glsl
    vec3  N         = normalize(rawNormal * 2.0 - 1.0);
    float metallic  = material.r;
    float roughness = material.g;
```

```glsl
    vec3 V = normalize(camera.camPos.xyz - fragWorldPos);
    float NdotV = max(dot(N, V), 0.001);
```

- The normal was stored as $[0,1]$; `* 2 - 1` brings it back to $[-1,1]$.
- `V` points from the surface to the eye. It needs the world position from B4.

### B8. `main`: shadow, F0, the sun

[lighting.frag:561](../../shaders/lighting.frag)

```glsl
    // Shadow floor SP_SHADOW_FLOOR (default 0: the sky fill lights shadows). Works in all weather (no clarity gate).
    // C4: the floor stands in for sky light, so under a roof (a tunnel) it goes with the sky
    float sunShadow = mix(SP_SHADOW_FLOOR * skyVis, 1.0, min(vis, roofSun));
```

- `sunShadow` goes from the floor (in full shadow) to 1 (fully lit).
- The default is `shadowFloor = 0.0f` ([DebugParams.h:159](../../src/debug/DebugParams.h)). So by default the sun is
  fully removed in shadow, and only sky light remains. (The comment said 0.25 until 2026-12-05.)

[lighting.frag:575](../../shaders/lighting.frag) and [lighting.frag:609](../../shaders/lighting.frag)

```glsl
    float dielectricF0 = mix(0.04, 0.02, wetLocal);
    vec3  F0 = mix(vec3(dielectricF0), albedo, metallic);
```

```glsl
    // Energy conservation: diffuse reduces with Fresnel
    vec3 kD = (vec3(1.0) - F_sun) * (1.0 - metallic);
```

- Dry dielectric F0 = 0.04 (glass-like, $n = 1.5$). Wet: 0.02 (water, $n = 1.33$). Part C3 computes both.
- Metals take F0 from the albedo (coloured reflections: gold, copper).
- `kD`: the light the surface reflects at the top is not available for diffuse. Metals get no diffuse.

[lighting.frag:647](../../shaders/lighting.frag)

```glsl
    // Sun (direct) term is shadowed; ambient/sky fill is not (see sunShadow above).
    vec3 ambientIrr = (skyIrr * SP_IBL_DIFFUSE) ;
    vec3  sun_term  = (kD * albedo / PI + specular_sun) * NdotL * sun_radiance;
```

- This is the single-light rendering equation (Part C2): (diffuse BRDF + specular BRDF) $\times \cos\theta \times E$.
- `albedo / PI` is the Lambert BRDF (Part C2 derives the $1/\pi$).
- `sun_radiance` is named radiance, but it holds **illuminance** (lux times tint times pre-exposure, line 625).

### B9. `main`: sky light and the sum

[lighting.frag:621](../../shaders/lighting.frag)

```glsl
    float ssao   = texture(gbAo, fragUV).r;
    float specAO = clamp(pow(NdotV + ssao, exp2(-16.0 * a - 1.0)) - 1.0 + ssao, 0.0, 1.0);
    float ambient      = camera.sunColor.a;
    // Sun illuminance (camera.sunDir.w, lux) times pre-exposure; the tint is sunColor.rgb (L0.6, L1.3).
    vec3  sun_radiance = camera.sunColor.rgb * sunScale;
    vec3  skyIrr     = texture(irradianceMap, N).rgb * (skyScale * skyVis);  // baked-sky diffuse irradiance (set 3)
```

- `irradianceMap` is looked up **by the normal**. It answers "how much sky light lands on a surface facing N".
- `specAO` is a sharper AO for reflections (Lagarde and de Rousiers 2014). Glossy surfaces get a tighter cut.

[lighting.frag:653](../../shaders/lighting.frag) and [lighting.frag:662](../../shaders/lighting.frag)

```glsl
    vec3  F_env   = F0 + (max(vec3(1.0 - roughness), F0) - F0) * pow(1.0 - NdotV, 5.0);
    vec3  kD_amb  = (vec3(1.0) - F_env) * (1.0 - metallic);
```

```glsl
    vec3  lit_color = (AO_DIFFUSE(albedo * ambient * ambientIrr * kD_amb)
                   + sun_term * sunShadow) * coatKeep;
```

- Sky diffuse: albedo times sky irradiance, times AO. **No** $1/\pi$ here. Part C2 explains: the irradiance map
  already stores $E/\pi$.
- Sun: `sun_term * sunShadow`. The shadow multiplies the sun only.
- `coatKeep` removes the share of light the car's clearcoat reflects on top. It is 1 off the car.

[lighting.frag:684](../../shaders/lighting.frag)

```glsl
    vec3  R          = reflect(-V, N);
    vec3  envColor   = textureLod(prefilteredMap, R, roughness * IBL_PREFILTER_MAX_MIP).rgb * (skyScale * skyVis);
    envColor         = mix(envColor, envColor * (1.0 - wetness * 0.45), wetness * 0.9);
    envColor *= carVisS;  // rain P2c: the road under the car does not mirror the sky
    vec2  envBRDF    = texture(brdfLUT, vec2(NdotV, roughness)).rg;
    // Rain P2d: keep the env-specular amount so SSR can SWAP it for the traced hit instead of adding on top.
    vec3 envSpecTerm = coatKeep * AO_SPEC(envColor * (F0 * envBRDF.x + envBRDF.y) * energyComp * SP_IBL_SPECULAR);
    lit_color       += envSpecTerm;
```

- `R` is the mirror direction. The prefiltered cube is read along `R`, at a mip chosen by roughness:
  roughness 0 reads mip 0 (sharp), roughness 1 reads mip 4 (blurry).
- `brdfLUT` returns two numbers (scale, bias). `F0 * scale + bias` is the split-sum (Part C6).
- This is the term that puts the sky's reflection on the car.

### B10. Output, and where it goes next

[lighting.frag:949](../../shaders/lighting.frag)

```glsl
    outColor = vec4(lit_color, envSpecLum);
#else
    outColor = vec4(lit_color, 1.0);
#endif
```

- The debug build stores the reflection's brightness in alpha for SSR. Release writes 1.
- The target is `R16G16B16A16_SFLOAT` (half float). Values above 1 are kept.

[composite.frag:156](../../shaders/composite.frag)

```glsl
    // AgX tone mapping (HDR → LDR)
    vec3 mapped = AgX(hdr);
```

- `HdrFinalize` measures the scene's brightness (auto-exposure). `Composite` applies exposure, then AgX.

---

## Part C: Rigor

### C1. Definitions

- **Radiance** $L(\mathbf x, \omega)$: power per unit projected area per unit solid angle. Photometric unit: nit
  ($\mathrm{cd/m^2}$).
- **Irradiance** $E(\mathbf x) = \int_\Omega L_i(\mathbf x,\omega_i)\,(\mathbf n\cdot\omega_i)\,d\omega_i$. Unit: lux.
- **BRDF** $f_r(\omega_i,\omega_o) = \dfrac{dL_o(\omega_o)}{dE_i(\omega_i)}$. Unit: $\mathrm{sr}^{-1}$.
- **Solid angle** in spherical coordinates: $d\omega = \sin\theta\,d\theta\,d\phi$.

### C2. The rendering equation, one sun, and Lambert

Kajiya's rendering equation, for a point $\mathbf x$ with normal $\mathbf n$, seen from direction $\omega_o$:

$$L_o(\mathbf x,\omega_o) = L_e(\mathbf x,\omega_o) + \int_{\Omega} f_r(\mathbf x,\omega_i,\omega_o)\,L_i(\mathbf x,\omega_i)\,(\mathbf n\cdot\omega_i)\,d\omega_i$$

**Restrict to one directional light.** The sun is so far away that all its rays are parallel. Model its
incoming radiance as a delta in direction $\mathbf l$, scaled so a surface facing it receives illuminance $E_\perp$:

$$L_i(\omega_i) = E_\perp\,\delta(\omega_i - \mathbf l)$$

The delta picks out one direction from the integral (and $L_e = 0$ for a non-emitting surface):

$$L_o(\omega_o) = f_r(\mathbf l,\omega_o)\,E_\perp\,(\mathbf n\cdot\mathbf l)$$

That is exactly line 649: `(kD * albedo / PI + specular_sun) * NdotL * sun_radiance`, with $f_r$ the bracket,
$\mathbf n\cdot\mathbf l$ = `NdotL` (clamped at 0 for back-facing), $E_\perp$ = `sun_radiance`.

*What this means:* for one sun, lighting is "BRDF times how squarely the surface faces the sun times the sun's strength".

**Lambert's $1/\pi$.** A Lambertian surface scatters equally in all directions: $f_r = c$, a constant.
Its **albedo** $\rho$ is the fraction of incoming light it reflects. Light in = $E$. Light out, as exitance, is
the outgoing radiance integrated with the cosine over the hemisphere:

$$M = \int_\Omega L_o\,\cos\theta\,d\omega = c\,E\int_\Omega \cos\theta\,d\omega$$

The hemisphere integral of the cosine:

$$\int_0^{2\pi}\!\!\int_0^{\pi/2}\cos\theta\,\sin\theta\,d\theta\,d\phi = 2\pi\cdot\left[\tfrac12\sin^2\theta\right]_0^{\pi/2} = 2\pi\cdot\tfrac12 = \pi$$

So $M = c\,\pi\,E$. Energy conservation with albedo $\rho$ means $M = \rho E$. Therefore:

$$c\,\pi = \rho \quad\Longrightarrow\quad f_{\text{Lambert}} = \frac{\rho}{\pi}$$

Checked with SymPy: the hemisphere integral is exactly $\pi$; $\int (\rho/\pi)\cos\theta\,d\omega = \rho$.

*What this means:* the $1/\pi$ is there so a white surface ($\rho = 1$) sends out exactly the light it receives, no more.

**Example (computed):** albedo 0.5, sun pre-exposed to 1.0, sun at 60 degrees from the normal
($\cos = 0.5$): $L_o = 0.5/\pi \times 1 \times 0.5 = 0.0796$.

**Why the sky diffuse term has no $1/\pi$.** [ibl_irradiance.frag:49](../../shaders/ibl_irradiance.frag) stores
`PI * irradiance / nrSamples`, where the sum is of $L\cos\theta\sin\theta$ on a uniform $(\theta,\phi)$ grid. The
grid has $N = \frac{2\pi}{\Delta\phi}\cdot\frac{\pi/2}{\Delta\theta}$ cells, so

$$\pi\cdot\frac{1}{N}\sum L\cos\theta\sin\theta \approx \pi\cdot\frac{\Delta\theta\,\Delta\phi}{\pi^2}\sum L\cos\theta\sin\theta \approx \frac{E}{\pi}$$

The map holds $E/\pi$. Then `albedo * skyIrr` is $\rho\,E/\pi$, which is the Lambert result. For a uniform sky
of radiance 1, the exact stored value is 1. **Computed:** the shader's 0.1 rad grid gives 0.98, about 2 % low,
from the coarse step.

### C3. Fresnel: F0 and Schlick

At normal incidence, the Fresnel equations for both polarisations reduce to the same amplitude ratio
$r = \frac{n_1 - n_2}{n_1 + n_2}$. Reflectance is power, the square of the amplitude. With air $n_1 = 1$:

$$F_0 = \left(\frac{n-1}{n+1}\right)^2$$

- $n = 1.5$ (glass, plastic, paint): $F_0 = (0.5/2.5)^2 = 0.2^2 = 0.04$ exactly ($1/25$).
- $n = 1.33$ (water): $F_0 = (0.33/2.33)^2 = 0.0201$. Swish rounds to 0.02 for wet surfaces (line 575).

*What this means:* most non-metals reflect about 4 % of light head-on; that is why `0.04` appears everywhere.

**Schlick's approximation.** We want $F(\theta)$ with three properties: $F(0) = F_0$; $F(90^\circ) = 1$ (everything
is a mirror at grazing angle); flat near 0 and steep near 90 degrees. Write $F = F_0 + (1 - F_0)\,g(\cos\theta)$.
The two end conditions need $g(1) = 0$ and $g(0) = 1$. A power $g(c) = (1-c)^p$ meets both, and a large $p$ keeps
it flat until grazing. Schlick (1994) fitted $p = 5$:

$$F_{\text{Schlick}}(\theta) = F_0 + (1 - F_0)(1 - \cos\theta)^5$$

The exponent is a fit to the exact curve, not derived from it. **Computed** against exact unpolarised Fresnel
for $n = 1.5$:

| Angle | Exact | Schlick |
|---|---|---|
| 0 | 0.0400 | 0.0400 |
| 45 | 0.0502 | 0.0421 |
| 60 | 0.0892 | 0.0700 |
| 80 | 0.3877 | 0.4099 |
| 89 | 0.9042 | 0.9191 |

*What this means:* Schlick is cheap and right at both ends, and a few percent off in between; nobody can see the error.

In a microfacet BRDF the angle is between $\mathbf v$ and the facet normal $\mathbf h$, so Swish uses `HdotV`
(line 595). For the sky term, `F_env` (line 653) uses `NdotV` and replaces the 1 at grazing with
$\max(1 - r, F_0)$: rough surfaces do not reach a full mirror at grazing (the Lagarde "roughness Fresnel" trick).

**Metallic mixing.** Metals have complex refractive indices and high, coloured reflectance; their albedo
texture stores it. So $F_0 = \mathrm{mix}(0.04, \text{albedo}, \text{metallic})$ (line 576), and diffuse is scaled by
$1 - \text{metallic}$ (line 610), because a metal absorbs refracted light almost at once.

### C4. Cook-Torrance and the three factors

The microfacet model treats the surface as many tiny perfect mirrors. Only facets whose normal equals the half
vector $\mathbf h = \frac{\mathbf l + \mathbf v}{\lVert\mathbf l + \mathbf v\rVert}$ reflect $\mathbf l$ into $\mathbf v$.
Counting them, masking them, and weighting by Fresnel gives:

$$f_{\text{spec}}(\mathbf l,\mathbf v) = \frac{D(\mathbf h)\,G(\mathbf l,\mathbf v)\,F(\mathbf v,\mathbf h)}{4\,(\mathbf n\cdot\mathbf l)(\mathbf n\cdot\mathbf v)}$$

The 4 comes from the Jacobian $d\omega_h/d\omega_l = 1/(4\,\mathbf v\cdot\mathbf h)$ of the half-vector change of
variables; the $\mathbf n\cdot\mathbf l$ and $\mathbf n\cdot\mathbf v$ convert facet area to surface area.

**D: GGX / Trowbridge-Reitz.** With $\alpha = r^2$:

$$D(\mathbf h) = \frac{\alpha^2}{\pi\left((\mathbf n\cdot\mathbf h)^2(\alpha^2 - 1) + 1\right)^2}$$

It is normalised so the projected facet area equals the surface area:
$\int_\Omega D(\mathbf h)\,(\mathbf n\cdot\mathbf h)\,d\omega_h = 1$. **Checked** with SymPy (symbolic, any $\alpha$) and
numerically for $\alpha = 0.1, 0.25, 0.5, 1$. Its peak, at $\mathbf n\cdot\mathbf h = 1$, is $1/(\pi\alpha^2)$.

*What this means:* smooth surfaces pack all facets into a tall, thin spike; rough ones spread them out, and the area stays 1.

**G: Smith with Schlick-GGX.** Masking from the eye and shadowing from the light are treated as independent:

$$G = G_1(\mathbf n\cdot\mathbf v)\,G_1(\mathbf n\cdot\mathbf l),\qquad G_1(x) = \frac{x}{x(1-k)+k}$$

For direct light Swish uses Karis's (UE4, 2013) $k = (r+1)^2/8$ (line 167). The BRDF LUT bake
([ibl_brdf.frag:38](../../shaders/ibl_brdf.frag)) sets `a = rough; k = (a * a) / 2.0`, which is $k = r^2/2 = \alpha/2$,
Karis's choice for IBL. **Computed:** $k = 0.125, 0.195, 0.281, 0.5$ for $r = 0, 0.25, 0.5, 1$. Note $G_1(1) = 1$ for any $k$.

**Honest differences in Swish's `ggxSpecular`:**

1. **The `+ 0.0001` in D's denominator** caps the peak for smooth surfaces. At the peak the true denominator is
   $\pi\alpha^4$, which gets tiny. **Computed** peaks, true vs Swish:

   | Roughness $r$ | True $D_{\max}$ | Swish $D_{\max}$ |
   |---|---|---|
   | 0.1 | 3183 | 1.0 |
   | 0.2 | 199 | 14.8 |
   | 0.3 | 39.3 | 26.5 |
   | 0.5 | 5.09 | 5.05 |

   Above roughness 0.5 they agree. Below 0.3 the sun highlight is much dimmer than GGX says. The same guard is at
   lines 587 and 775. I could not tell from the code whether this is meant as a stand-in for the sun's angular
   size (the sun is a disc, not a point) or only a divide-by-zero guard. Treat it as an open question.
2. The denominator floor `max(4 NdotV NdotL, 0.001)` only matters at grazing angles.
3. There is no $\mathbf n\cdot\mathbf l$ clamp inside the function; the caller passes clamped values.

### C5. Diffuse plus specular, energy split

The full BRDF in Swish is

$$f_r = k_D\,\frac{\rho}{\pi} + f_{\text{spec}},\qquad k_D = (1 - F)(1 - \text{metallic})$$

The $(1 - F)$ says: light reflected at the top layer cannot also enter and scatter diffusely. This is the
LearnOpenGL form. It is an approximation: $F$ here uses $\mathbf h\cdot\mathbf v$ for one light direction, not the
hemisphere average a strict derivation would use.

Swish also multiplies specular by `energyComp` (lines 602-607): a single-scatter GGX lobe loses light that bounces
between facets, so rough metals come out dark. The fix tops it up by $1 + F_0\,(1/(A+B) - 1)$, where
$A + B$ comes from the BRDF LUT (Kulla-Conty, as in Filament).

### C6. Split-sum IBL: why three textures

For sky light, the integral has a full environment $L_i(\omega_i)$, not a delta:

$$L_o = \int_\Omega f_r\,L_i\,\cos\theta_i\,d\omega_i$$

**Diffuse part.** $f = \rho/\pi$ is constant, so it comes out of the integral:
$L_o = \frac{\rho}{\pi}\int L_i\cos\theta_i\,d\omega_i = \rho\,\frac{E(\mathbf n)}{\pi}$. $E(\mathbf n)$ depends only on
$\mathbf n$. Bake it for every direction once: **texture 1, the irradiance cube** (32 px per face).

**Specular part.** $f_{\text{spec}}$ depends on $\mathbf v$, $\mathbf n$ and roughness. Too many inputs to bake.
Karis's split-sum approximation splits the integral of a product into a product of integrals:

$$\int_\Omega L_i\,f_{\text{spec}}\cos\theta_i\,d\omega_i \;\approx\; \underbrace{\frac{\int_\Omega L_i\,D\,\cos\theta_i\,d\omega_i}{\int_\Omega D\,\cos\theta_i\,d\omega_i}}_{\text{prefiltered cube}} \cdot \underbrace{\int_\Omega f_{\text{spec}}\cos\theta_i\,d\omega_i}_{\text{BRDF LUT}}$$

- The first factor is the environment blurred by the GGX lobe. Assume $\mathbf n = \mathbf v = \mathbf R$ so it depends
  only on $\mathbf R$ and roughness. One mip per roughness step: **texture 2, the prefiltered cube** (256 px,
  5 mips). Swish picks mip $= 4r$, so $r = 0.25, 0.5, 1$ read mips 1, 2, 4.
- The second factor is the BRDF's total reflectance. Substitute Schlick: $F = F_0 + (1-F_0)F_c$ with
  $F_c = (1 - \mathbf v\cdot\mathbf h)^5$. Rearranged, $F = F_0(1 - F_c) + F_c$ (**checked**: SymPy difference is 0).
  So the integral is linear in $F_0$:

$$\int f_{\text{spec}}\cos\theta_i\,d\omega_i = F_0\underbrace{\int \frac{f_{\text{spec}}}{F}(1-F_c)\cos\theta_i\,d\omega_i}_{A} + \underbrace{\int \frac{f_{\text{spec}}}{F}F_c\cos\theta_i\,d\omega_i}_{B}$$

  $A$ and $B$ depend only on $\mathbf n\cdot\mathbf v$ and roughness. Bake them into a 2D table: **texture 3, the
  BRDF LUT** (256x256, two channels; [ibl_brdf.frag:65](../../shaders/ibl_brdf.frag) accumulates `A` and `B`).

That is line 690: `envColor * (F0 * envBRDF.x + envBRDF.y)`.

*What this means:* one blurry sky per roughness, times one small "how reflective is this angle" table, gives glossy reflections for two texture reads.

### C7. World position from depth

Forward path for a world point $\mathbf p_w$ (homogeneous, $w = 1$):

$$\mathbf c = P\,V\,\mathbf p_w,\qquad \text{ndc} = \mathbf c_{xyz} / c_w,\qquad \text{uv} = \tfrac12(\text{ndc}_{xy} + 1),\qquad \text{depth} = \text{ndc}_z$$

To invert, rebuild $\text{ndc}$ from what the G-buffer has: $\text{ndc} = (2\,\text{uv} - 1,\ \text{depth},\ 1)$.
We know $\mathbf c = c_w\cdot\text{ndc}$ for some unknown $c_w$. Apply $P^{-1}$:

$$P^{-1}\,\text{ndc} = P^{-1}\,\frac{\mathbf c}{c_w} = \frac{1}{c_w}\,V\mathbf p_w = \frac{1}{c_w}\begin{pmatrix}\mathbf p_v \\ 1\end{pmatrix}$$

The result is the view-space point scaled by $1/c_w$. Its fourth component is $1/c_w$. Dividing by the fourth
component removes the unknown scale and gives $(\mathbf p_v, 1)$. Then $V^{-1}$ gives $\mathbf p_w$. That is
lines 139-143 exactly.

**Checked** in NumPy with Swish's reverse-Z projection (`glm::perspective(fov, aspect, far, near)`, near 10 WU,
far 2,000,000 WU for round numbers; Swish uses 2,400,000, y flipped): points at view $z = -10, -1000, -10^5, -2\cdot10^6$ map to depths
$1.0, 0.0100, 9.5\cdot10^{-5}, 0.0$, and reconstruct exactly. So a surface 100 m away has depth below $10^{-4}$, as
the comment at line 337 says. The y flip needs no special handling: it is inside $P$, and $P^{-1}$ undoes it.

*What this means:* depth plus the pixel's position plus the inverse matrices is enough to recover the 3D point, as long as you divide by $w$.

### C8. Shadow test and PCF

Let $\mathbf s = $ the point projected by the cascade's light matrix, with $s_z$ its depth from the sun, and
$z_{\text{map}}(u,v)$ the stored nearest-blocker depth. The visibility is a **step function**:

$$\text{vis}(u,v) = H\big(z_{\text{map}}(u,v) - (s_z - b)\big),\qquad H(x) = \begin{cases}1 & x \ge 0\\ 0 & x < 0\end{cases}$$

$b$ is the bias. Without it, a surface compares against its own stored depth, rounding makes half the texels
fail, and the surface shadows itself in stripes ("shadow acne"). Swish scales $b$ up for grazing sun (line 511).

**PCF** averages the step function over a $3\times3$ texel neighbourhood $\mathcal N$:

$$\text{vis}_{\text{PCF}} = \frac{1}{9}\sum_{(i,j)\in\mathcal N} H\big(z_{\text{map}}(u + i\Delta, v + j\Delta) - (s_z - b)\big)$$

This is a box filter applied to the **visibility**, not to the depths. Averaging depths first, then comparing,
would still give a hard 0/1 edge at a wrong place. Filtering after the compare gives a ramp of 10 levels
($0, \frac19, \ldots, 1$; listed by computation). A comparison sampler would do the compare (and a bilinear
blend of 4 results) in hardware; MoltenVK has none, so line 271 does it in the shader.

**Cascade selection.** View-space distance $d = -(V\mathbf p_w)_z$. Pick the smallest $i$ with $d \le s_i$, the
cascade's far split. Shadow texels are a fixed count per cascade; small cascades near the camera spend them on a
small area, so near shadows are sharp.

*What this means:* the shadow test is a yes/no per texel; PCF is "what fraction of nearby texels say yes".

### C9. Why HDR, and why tonemap later

A noon sun is 100,000 lux. A half float's largest finite value is 65,504 (**checked** with NumPy). So Swish
multiplies every light by `kPreExposure` $= 10^{-5}$ before shading
([Photometry.h:51](../../src/utils/light/Photometry.h)). Noon sun becomes 1.0.

Even then, specular peaks exceed 1. **Computed:** a metal with $F_0 = 0.95$, roughness 0.3, viewed along the
mirror direction ($G = 1$, all dots = 1): Swish's $D = 26.5$ gives $f_{\text{spec}} = 26.5 \times 0.95 / 4 = 6.28$.
That is a pixel 6 times brighter than "white". Clamping to 1 would erase the difference between a glint and a
white wall. So lighting stays linear and unbounded; `HdrFinalize` measures exposure, and `Composite` divides out
the pre-exposure, applies exposure, then AgX maps the result to the display.

*What this means:* the lighting pass computes physical brightness; deciding how it looks on a screen is a separate, later job.

---

## Part D: Intuition, derived

1. **Suppose there were no G-buffer.** Then each object is lit while it is drawn. Hidden pixels get lit and
   thrown away. With many lights, cost is objects times lights. **So** store surface data first, and light each
   visible pixel once: cost is pixels times lights.
2. **Suppose the G-buffer stored no depth.** Then the pass cannot know where the pixel is in 3D. No $\mathbf v$,
   no shadow-map lookup, no fog by distance. Storing a full world position costs 3 floats per pixel. **So** store
   one depth value, and rebuild the position with the inverse matrices (C7).
3. **Suppose there were no sky light.** Then $L_o = f_r E (\mathbf n\cdot\mathbf l)\cdot\text{vis}$, which is 0 in shadow
   and 0 on faces turned from the sun. Real shadows are lit by the blue sky. Integrating the sky per pixel is
   too slow. **So** pre-integrate it: irradiance cube for diffuse, prefiltered cube plus LUT for specular (C6).
4. **Suppose the shadow test were a single compare.** Then each shadow-map texel is either fully lit or fully
   dark, and edges show the texel grid as stair steps. **So** average several compares (PCF), which turns the
   hard step into a ramp (C8). And since MoltenVK has no comparison sampler, do the compares by hand.
5. **Suppose we clamped lighting to $[0,1]$.** Then every highlight above 1 becomes the same white, bloom has
   nothing to find, and exposure changes cannot recover detail. **So** write half-float HDR, and leave the
   squeeze to the tonemapper at the very end (C9).

---

## Write your guess first, then check

1. Why does a full-screen pass draw one triangle and not two?

> [!success]- Answer
> One oversized triangle covers the screen after clipping. Two triangles share a diagonal edge; GPUs shade in
> 2x2 pixel quads, so pixels along that edge are shaded twice (partly wasted). One triangle has no internal edge,
> and needs no vertex buffer ([fullscreen.vert](../../shaders/fullscreen.vert)).

2. The G-buffer does not store world position. How does `reconstructWorldPos` get it back, and which matrix does
   it need?

> [!success]- Answer
> It builds NDC from the pixel UV and the stored depth, multiplies by the inverse projection, divides by $w$, then
> multiplies by the inverse view. It needs `invProj` and `invView`, both pushed as push constants.

3. In PBR, what do **roughness**, **metallic** and **F0** each control? What happens to the highlight as roughness
   goes from 0 to 1?

> [!success]- Answer
> Roughness: how spread out the microfacets are (width of the highlight and blur of reflections). Metallic: metal
> or not; sets F0 from albedo and removes diffuse. F0: reflectance head-on. As roughness rises, the highlight gets
> wider and dimmer; its peak $1/(\pi\alpha^2)$ falls fast, while the total energy stays about the same.

4. What are the three IBL textures (irradiance, prefiltered, BRDF LUT) for? Which one gives the car its reflection?

> [!success]- Answer
> Irradiance cube: sky diffuse, looked up by the normal. Prefiltered cube: the sky blurred per roughness, looked up
> by the reflection vector. BRDF LUT: the scale and bias that turn F0 into the lobe's total reflectance. The
> reflection on the car comes from the prefiltered cube (weighted by the LUT).

5. What does **PCF** do to a shadow edge? Why does Swish do it by hand (CLAUDE.md, "MoltenVK gotchas")?

> [!success]- Answer
> It averages several 0/1 shadow compares, so the edge becomes a soft ramp instead of texel stair steps. MoltenVK
> has no comparison samplers (`sampler2DShadow`), so the shader reads depth as a plain texture and compares.

6. Why is the output HDR (values above 1.0), and which later pass brings it back to the screen's range?

> [!success]- Answer
> Physical light is unbounded: highlights and the sun reach many times "white". The half-float target keeps them.
> `HdrFinalize` measures exposure; `Composite` applies exposure and the AgX tonemap.

7. Where is ambient occlusion applied: to the sun, to the IBL, or both? Why?

> [!success]- Answer
> To the IBL only (`AO_DIFFUSE` on sky diffuse, `AO_SPEC` with `specAO` on sky specular). The sun already has a
> shadow map; applying AO to it too darkened every sunlit surface (comment at lines 31-33).

### New questions (apply the idea)

8. A pixel has depth exactly 0.0. What does `main` do, and why does 0 mean that in Swish?

> [!success]- Answer
> It draws the sky and returns early (line 337). Swish uses reverse-Z: near = 1, far = 0, and the depth buffer is
> cleared to 0. A depth of 0 means no geometry was drawn there.

9. Compute F0 for a dielectric with $n = 2.0$. Is it brighter or dimmer head-on than paint?

> [!success]- Answer
> $((2-1)/(2+1))^2 = 1/9 \approx 0.111$. About 2.8 times paint's 0.04, so brighter.

10. Remove the `viewPos /= viewPos.w;` line. What goes wrong on screen?

> [!success]- Answer
> The position is scaled by $1/c_w$, which varies with distance. World positions shrink toward the camera, so
> shadows, fog and $\mathbf v$ are wrong; far pixels move most. Shadows slide and detach from objects.

11. A white Lambertian wall faces the sun ($\mathbf n\cdot\mathbf l = 1$), sun pre-exposed to 1.0. What `sun_term` do
    you expect, ignoring Fresnel? Why is it not 1?

> [!success]- Answer
> $1/\pi \approx 0.318$. Radiance out is spread over the hemisphere; the $1/\pi$ makes the total exitance equal
> the incoming 1.0. The tonemap exposure is set with this in mind.

12. Set roughness to 0.75. Which prefiltered mip does the specular IBL read?

> [!success]- Answer
> `roughness * IBL_PREFILTER_MAX_MIP` = 0.75 x 4 = mip 3.0.

13. Why must PCF compare first and average second, not average the depths first?

> [!success]- Answer
> Averaging depths across an edge gives a depth that belongs to no surface; one compare against it is still a hard
> 0/1 step, at a wrong spot. Averaging compare results gives the fraction of lit texels: a soft edge.

14. A PCF result is 0.444. How many of the 9 taps were lit?

> [!success]- Answer
> 4 (4/9 = 0.444).

---

## Draw it

For one pixel: arrows from each G-buffer value and each light source into a box "lighting.frag", and the
equation in words: *colour = sun x shadow x (diffuse + specular) + sky diffuse x AO + sky specular x AO*. Then
fix the equation against what `main` really does.

Hints for the fix: the sky terms carry `kD_amb`, `ambient`, `coatKeep` and `specAO`; specular carries
`energyComp`; clearcoat, flake, point lights, car spots and fog are added after.

The input graph to check your drawing against:

```mermaid
graph LR
    ALB["gbAlbedo (set 1 b0)"] --> LF["lighting.frag main"]
    NRM["gbNormal (set 1 b1)"] --> LF
    MAT["gbMaterial (set 1 b2)"] --> LF
    DEP["gbDepth (set 1 b3)"] --> LF
    CC["gbClearcoatFlake (set 1 b4)"] --> LF
    AO["gbAo SSAO (set 1 b5)"] --> LF
    SH["shadowMap CSM atlas (set 2)"] --> LF
    IRR["irradianceMap (set 3 b0)"] --> LF
    PRE["prefilteredMap (set 3 b1)"] --> LF
    LUT["brdfLUT (set 3 b2)"] --> LF
    CAM["CameraUBO + lights (set 0)"] --> LF
    SP["SceneParamsUBO (set 4)"] --> LF
    PC["push constants: invView, invProj"] --> LF
    LF --> HDR["HDR image R16G16B16A16_SFLOAT"]
    HDR --> NEXT["SSR, GodRays, Rain, Glass, TAA"]
    NEXT --> FIN["HdrFinalize: exposure"]
    FIN --> COMP["Composite: AgX tonemap"]
```

## Explain it (out loud, code closed)

- "The lighting pass reads ... and for each pixel computes ..." (name every input and the two kinds of light).
- What is the Fresnel effect, and where can you see it on the car in the game?
- Derive the $1/\pi$ in the Lambert BRDF on paper, in under two minutes.
- Explain why the split-sum needs a 2D table and not just the blurred cube.

> [!question] Interview nugget: Rendering engineer
> "Your car looks too dark in shadow but fine in sun. Name three terms in your lighting shader you would check, in
> order, and how you would isolate each one."

> [!question] Interview nugget: GPU driver / graphics
> "Your platform has no comparison samplers. Write the shadow lookup, then tell me what hardware PCF gives you for
> free that your version does not."

---

## Guided references

Read in this order. Each item says what to read and what question it answers.

1. **LearnOpenGL, [PBR theory](https://learnopengl.com/PBR/Theory).** Read the whole page. Answers: what is a
   microfacet, what are D, F and G, and why the reflectance equation looks like C2.
2. **LearnOpenGL, [PBR lighting](https://learnopengl.com/PBR/Lighting).** Read the shader code section. Answers:
   how `kD`, `F0 = mix(0.04, albedo, metallic)` and the sun term are written; compare with Swish lines 575-649.
3. **LearnOpenGL, [IBL diffuse irradiance](https://learnopengl.com/PBR/IBL/Diffuse-irradiance).** Read the
   convolution section. Answers: why the irradiance map is sampled by the normal, and where the $\pi$ goes
   (compare with [ibl_irradiance.frag](../../shaders/ibl_irradiance.frag)).
4. **LearnOpenGL, [IBL specular](https://learnopengl.com/PBR/IBL/Specular-IBL).** Read "split sum approximation"
   and "BRDF integration map". Answers: C6, why three textures.
5. **LearnOpenGL, [Shadow mapping](https://learnopengl.com/Advanced-Lighting/Shadows/Shadow-Mapping).** Read
   "shadow acne" and "PCF". Answers: why the bias, and what PCF averages.
6. **LearnOpenGL, [CSM guest article](https://learnopengl.com/Guest-Articles/2021/CSM).** Read the cascade
   split and selection parts. Answers: why 3 cascades, and how a pixel picks one.
7. **[Filament PBR document](https://google.github.io/filament/Filament.html), sections 4.1-4.4.** Read the
   standard model, specular D/G/F and the Lambert diffuse. Answers: the exact forms, $\alpha = r^2$, and why Filament
   picks each. Then section 4.7 for the energy compensation in C5, and the IBL chapter for the split-sum details.
8. **[Real-Time Rendering, 4th ed.](https://www.realtimerendering.com/), chapter 9 (Physically Based Shading)
   and chapter 10 (Local Illumination: environment lighting).** Answers: the full derivation of Cook-Torrance,
   the factor 4, Smith masking, and the theory behind prefiltered environment maps. Chapter 7 covers shadows
   and PCF in depth.
9. **[Scratchapixel](https://www.scratchapixel.com/)**, lessons on the rendering equation, radiometry and
   "Mathematics of shading". Answers: radiance vs irradiance, solid angle, and the hemisphere integral in C2.
10. **Giesen, [A trip through the graphics pipeline](https://fgiesen.wordpress.com/2011/07/09/a-trip-through-the-graphics-pipeline-2011-index/)**,
    parts on rasterisation and pixel processing. Answers: why GPUs shade in 2x2 quads (question 1) and where
    the full-screen triangle's cost goes.
11. **[vkguide.dev](https://vkguide.dev/)** and the **[Khronos tutorial](https://docs.vulkan.org/tutorial/latest/00_Introduction.html)**,
    descriptor set and push-constant chapters. Answers: how the five sets and the push constants in B1 reach the
    shader. The [Vulkan Guide on push constants](https://docs.vulkan.org/guide/latest/push_constants.html) is the
    short version.

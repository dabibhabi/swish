# P1. The big picture

> **Largely AI-generated (Claude), 2026-12-05.** Written from reading the code on that date. Every snippet was
> copied from the repo and every number on this page was recomputed in Python. Line numbers will drift; search
> for the quoted text if a line is off. Back to [00 prereq](README.md).

**How to read this page.** Part A is plain words. Read it first, all of it. Part B walks real Swish code. Part C is
the maths; it can wait for a second pass. Part D rebuilds the design from the problem.

**Goal:** before any Vulkan, know what a GPU does to turn triangles into a picture, and what Swish's "deferred"
renderer means.

## Read (about 2-3 hours, spread out)

- [ ] Fabian Giesen, [A trip through the graphics pipeline](https://fgiesen.wordpress.com/2011/07/09/a-trip-through-the-graphics-pipeline-2011-index/), parts 1-3. Skim, do not memorise.
- [ ] NVIDIA, [Life of a triangle](https://developer.nvidia.com/content/life-triangle-nvidias-logical-pipeline). Short; the same story from the hardware side.
- [ ] LearnOpenGL, [Deferred shading](https://learnopengl.com/Advanced-Lighting/Deferred-Shading). The OpenGL code does not matter; the idea does.
- [ ] Swish's own [docs/render-pipeline.md](../../docs/render-pipeline.md). Read it *after* the three above, and mark every word you do not know.

The [Guided references](#guided-references) at the end say which part of each to read, and why.

## Write your guess first, then check

1. What is the job of a **vertex shader**? Of a **fragment shader**? What happens between them?
2. Why does a GPU have thousands of small cores instead of a few big ones like a CPU?
3. What is a **depth buffer** for? What would the car look like without one?
4. "Forward" rendering lights each object as it is drawn. "Deferred" first writes surface data to images, then
   lights every pixel once. Name one advantage and one cost of deferred.
5. The CPU and the GPU run **at the same time**. What does the CPU hand to the GPU, and why can't the CPU just
   wait for each draw to finish?

Write your answers now. The answers are in [Check yourself](#check-yourself), with more questions.

---

## Part A: In plain words (layman)

### The analogy: painting a mural with a huge crew

Picture a giant wall made of small square tiles. Each tile can hold one colour. That wall is the **screen**, and
each tile is a **pixel**. A 1440p screen has 2560 x 1440 tiles: about 3.7 million.

You want the wall to show a street scene: a road, lamps, a red Porsche. Nobody paints it freehand. A crew does it,
in fixed steps, sixty times a second.

- **The foreman** writes the work order. He says: "paint these shapes, with these colours, from this viewpoint".
  He is the **CPU**. He is clever and quick, but he is one person.
- **The crew** is thousands of apprentices. Each one is slow and simple. But there are thousands of them, and
  they all do the same kind of job at once. They are the **GPU**.

Every object in the scene is made of flat triangles. The car body is tens of thousands of them. So the work order is
a long list of triangles, plus instructions on how to colour them.

### Step by step, one triangle

1. **Place the corners.** For each triangle corner, one apprentice works out where it lands on the wall. A corner
   at the back of the car lands somewhere different from where it sits in the 3D world, because of perspective.
   This is the **vertex shader**. It runs once per corner (a corner is a **vertex**).
2. **Join the corners.** Three placed corners make one flat triangle outline on the wall. This is **primitive
   assembly**.
3. **Mark the tiles.** Someone with chalk marks every tile whose centre is inside the outline. Each marked tile is
   a job ticket. This is the **rasteriser**. A job ticket is a **fragment**: "a piece of this triangle that may
   become this pixel".
4. **Paint each tile.** One apprentice per ticket picks the colour for that tile. He may look things up: the paint
   swatch (a **texture**), which way the surface faces, where the lamps are. This is the **fragment shader**.
5. **Check who is in front.** Each tile has a sticky note: "the paint here is from something N metres away". A
   new fragment may paint only if it is closer than the note. Then it updates the note. This is the **depth test**,
   and the sticky notes together are the **depth buffer**.
6. **Mix see-through paint.** Glass and rain are see-through. Their paint is mixed with what is already on the
   tile, instead of replacing it. This is **blending**.

```mermaid
graph LR
    A["Triangles (corners)"] --> B["Vertex shader: place corners"]
    B --> C["Primitive assembly: join corners"]
    C --> D["Rasteriser: mark covered tiles"]
    D --> E["Fragment shader: colour each tile"]
    E --> F["Depth test: closer wins"]
    F --> G["Blending: mix see-through"]
    G --> H["Image on screen"]
```

**What goes wrong without each step:**

- No vertex shader: the corners never move with the camera. The world would not turn when you steer.
- No rasteriser: you know the corners but not which tiles lie inside. Nothing gets filled.
- No depth test: whatever is painted *last* wins. The road, drawn after the car, would paint over the car. You
  would see road through the bonnet.
- No blending: glass would be a solid tinted sheet. You could not see the cabin through it.

### Why thousands of slow workers beat a few fast ones

The wall has millions of tiles. Each tile's job is almost the same as its neighbour's. A few fast painters would
still take ages; thousands of slow ones finish together.

There is a second, sneakier reason. Fetching paint from the store room (reading **memory**) is slow: hundreds of
times slower than one brush stroke. A CPU fights this with big caches and clever guessing, so one worker rarely
waits. A GPU does something simpler. When one apprentice waits for paint, another one, who already has his paint,
works instead. With enough apprentices, someone is always painting. The GPU **hides the wait** with sheer numbers.

So: a CPU is built to finish **one job fast** (low **latency**). A GPU is built to finish **many jobs per second**
(high **throughput**).

Inside the GPU, apprentices march in squads of 32 (the exact number depends on the vendor). A squad all follows
the same instruction at the same moment, each on its own tile. If half the squad needs to do something different,
the squad does both paths, one after the other, with half the members idle each time.

### The foreman does not wait

The foreman writes the whole night's work order, hands it over, and starts on the *next* night's order. He does
not stand and watch. If he did, the crew would sit idle while he writes, and he would sit idle while they paint.
Each would be busy only half the time.

```mermaid
sequenceDiagram
    participant CPU as CPU (foreman)
    participant GPU as GPU (crew)
    CPU->>GPU: work order for frame 1
    Note over GPU: paints frame 1
    CPU->>GPU: work order for frame 2 (written while frame 1 paints)
    Note over GPU: paints frame 2
    CPU->>GPU: work order for frame 3
```

Swish lets the foreman run at most two frames ahead (`MAX_FRAMES_IN_FLIGHT = 2` in
[RendererConfig.h:13](../../src/renderer/RendererConfig.h)). P3 covers how the two keep in step.

### Forward versus deferred: two ways to light the mural

The street has many lamps. Lighting is the expensive part of painting a tile.

**Forward rendering.** Each painter, while painting a tile, works out the light from *every* lamp right then.
Problem: tiles get painted more than once. The road is painted, then the car is painted over part of it. All the
lamp work on the hidden road tiles is wasted. And every painter on every object must think about every lamp.

**Deferred rendering.** Split the job in two crews.

1. The **survey crew** paints no light at all. For each tile it writes a small survey sheet: base colour, which
   way the surface faces, how shiny it is, how far away it is. Overwriting is cheap, because no lamp work happens.
   The stack of survey sheets is the **G-buffer** ("geometry buffer").
2. The **lighting crew** visits each tile **once**. It reads the final survey sheet and works out the light from
   the lamps. Hidden surfaces were already overwritten, so no lamp work is wasted.

The cost: the survey sheets take memory, and each tile holds only **one** sheet. A see-through window needs
*two* surfaces per tile (the glass and what is behind it). It does not fit. So glass, rain and spray are painted
the forward way, on top, after lighting.

### Swish's frame, end to end

```mermaid
graph LR
    S["Scene: road, car, lamps"] --> G["Geometry pass"]
    G --> GB["G-buffer (4 colour images + depth)"]
    GB --> L["Lighting pass"]
    L --> H["HDR image"]
    H --> FW["Forward: rain, spray, glass"]
    FW --> P["Post: TAA, bloom"]
    P --> C["Composite: tone map"]
    C --> SC["Screen"]
```

The real list is longer (shadows, ambient occlusion, reflections, god rays). Part B shows it line by line.

---

## Words you need

| Term | Plain meaning | Precise meaning |
|---|---|---|
| Vertex | a triangle corner | one element of the vertex input; carries position plus attributes (normal, UV) |
| Vertex shader | program that places each corner | programmable stage run once per vertex; must write `gl_Position` (clip space) |
| Primitive assembly | join corners into triangles | groups vertices by topology (`TRIANGLE_LIST` in Swish), then clips and culls |
| Rasteriser | marks which pixels a triangle covers | fixed-function stage; produces a fragment for each sample point inside the primitive |
| Fragment | a job ticket for one pixel | the data for one sample of one primitive: position, depth, interpolated attributes |
| Fragment shader | program that colours each ticket | programmable stage run per fragment; writes colour outputs (one per attachment) |
| Depth buffer | sticky note of distance per pixel | image of depth values; the depth test compares each fragment's depth with it |
| Blending | mixing see-through paint | combining fragment colour with the attachment's colour by a fixed equation |
| Attachment | an image a pass draws into | an image bound as a colour or depth target of a render pass or dynamic rendering |
| G-buffer | stack of survey sheets | several attachments holding per-pixel surface data for a later lighting pass |
| Pass | one crew's job over the whole wall | one recorded step of the frame; in Swish an `IRenderPass` or the geometry producer |
| Latency | how long one job takes | time from issuing an operation to its result |
| Throughput | how many jobs finish per second | completed operations per unit time |
| Warp / SIMD group | a squad that moves in lockstep | 32 (vendor-dependent) threads sharing one instruction stream (SIMT) |
| HDR | colours brighter than "white" allowed | floating-point colour (`R16G16B16A16_SFLOAT` in Swish), tone-mapped later |

---

## Part B: Guided code walk

Read these in order. Open each file next to this page.

### B1. The frame is a list

[PassList.def:12](../../src/renderer/Passes/PassList.def)

```cpp
// ── frame order ──────────────────────────────────────────────────────────────
PRODUCER(Geometry)                        // shadow atlas, G-buffer, G-buffer -> lighting barriers
PASS(Ssao, make_ssao_pass)          // scene depth is DEPTH_STENCIL_READ_ONLY after Geometry
PASS(AoBlur, make_ao_blur_pass)     // before Lighting: lighting.frag applies AO to indirect light only
PASS(Lighting, make_lighting_pass)
PASS(Velocity, make_velocity_pass)  // only records when TAA is on
PASS(Ssr, make_ssr_pass)
PASS(GodRays, make_godrays_pass)
PASS_DEBUG(Dof, make_dof_pass)
PASS(SpraySim, make_spray_sim_pass)
PASS(Rain, make_rain_pass)
PASS(SprayDraw, make_spray_draw_pass)
PASS(Glass, make_glass_pass)
PASS(WindshieldRain, make_windshield_rain_pass)
PASS(Taa, make_taa_pass)  // only records when TAA is on
PASS(HdrFinalize, make_hdr_finalize_pass)
PASS(BloomExtract, make_bloom_extract_pass)
PASS(BloomBlurH, make_bloom_blur_h_pass)
PASS(BloomBlurV, make_bloom_blur_v_pass)
PASS(BloomPyramid, make_bloom_pyramid_pass)  // widens the bloom in place (L4.4); BloomBlurV stays readable
PASS(Composite, make_composite_pass)
PASS_DEBUG(HudOverlay, make_hud_overlay_pass)  // C3b: HUD strip + minimap over the composited swapchain image
```

- This file *is* the frame. Line order is the order the GPU work is recorded (line 1 of the file says so).
- `PRODUCER(Geometry)`: draws the scene twice. Once into the shadow map, once into the G-buffer. This is the
  survey crew.
- `Ssao`, `AoBlur`: read the depth to darken creases (ambient occlusion). They run before `Lighting` because
  lighting uses their result.
- `Lighting`: the lighting crew. One visit per pixel. Output: the HDR image.
- `Ssr`, `GodRays`: reflections and light shafts, worked out from images already on screen.
- `Rain`, `SprayDraw`, `Glass`, `WindshieldRain`: the forward part. These are see-through, so they cannot live in
  the G-buffer. They draw straight onto the lit HDR image.
- `Taa` to `Composite`: post-processing. Smooth jagged edges, add glow (bloom), map HDR to screen colours.
- `PASS_DEBUG` lines exist only in the debug build (`make debug`).

### B2. Recording the list

[Renderer_Record.cpp:29](../../src/renderer/Renderer/Renderer_Record.cpp) calls the registry once:

```cpp
    m_passes.record_all(ctx);
```

[PassRegistry.cpp:54](../../src/renderer/Passes/PassRegistry.cpp) is the release-build loop:

```cpp
    for (const Entry& e : m_entries) e.pass->record(ctx);
```

- The CPU walks the list and each pass *writes commands* into one command buffer. Nothing is drawn yet.
- The finished command buffer is handed to the GPU later (P3). This is the foreman's work order.

### B3. The smallest vertex shader: a triangle that covers the screen

[fullscreen.vert:6](../../shaders/fullscreen.vert)

```cpp 
layout(location = 0) out vec2 fragUV;

void main() {
    // Generate fullscreen triangle from vertex index:
    //   v0 = (-1, -1), uv = (0, 0)
    //   v1 = ( 3, -1), uv = (2, 0)
    //   v2 = (-1,  3), uv = (0, 2)
    fragUV = vec2((gl_VertexIndex << 1) & 2, gl_VertexIndex & 2);
    gl_Position = vec4(fragUV * 2.0 - 1.0, 0.0, 1.0);
}//glsl
```

- No vertex data is read. The shader runs 3 times, with `gl_VertexIndex` = 0, 1, 2.
- Line 13 turns the index into a corner: 0 gives (0,0), 1 gives (2,0), 2 gives (0,2).
- Line 14 maps 0..2 to -1..3. The screen is the square from -1 to +1. So this one big triangle covers the whole
  screen, with spare bits hanging off the edges (clipped away).
- `fragUV` is an *output*. The rasteriser will interpolate it, so each pixel's fragment gets its own UV, from 0 to
  1 across the visible screen. That is how a lighting pass knows which pixel it is on.
- Every "fullscreen" pass (lighting, bloom, composite) uses this. "Visit each pixel once" = "draw this triangle".

### B4. The real vertex shader: placing car corners

[basic.vert:30](../../shaders/basic.vert)

```cpp
    vec4 relPos = push.model * vec4(inPosition, 1.0);              // position relative to the camera
    gl_Position = camera.proj * mat4(mat3(camera.view)) * relPos;  // rotation-only view (eye at origin)

    mat3 normalMatrix = mat3(transpose(inverse(push.model)));  // translation-invariant, unaffected by rebase
    vec3 N = normalize(normalMatrix * inNormal);
    vec3 T = normalize(normalMatrix * inTangent.xyz);
    T = normalize(T - dot(T, N) * N);
    vec3 B = cross(N, T) * inTangent.w;

    fragTBN      = mat3(T, B, N);
    fragNormal   = N;
    fragUV       = inUV;
    fragWorldPos = relPos.xyz + camera.camPos.xyz;  // reconstruct true world pos (gbuffer.frag ignores it; kept correct) 
    // <---glsl-->
```

- Line 30: move the corner from "car space" to "world space, relative to the camera" (`push.model`).
- Line 31: turn the camera, then apply perspective (`camera.proj`). The result is `gl_Position`: where on the wall
  the corner lands. This is the vertex shader's one required job.
- Lines 33-37: turn the surface direction (normal `N`) and the texture directions (`T`, `B`) the same way.
- Lines 39-42: outputs. The rasteriser blends them across the triangle for each fragment.
- Why "relative to the camera"? Far down the road, coordinates reach millions of units. Floats lose precision
  there. P5 covers it.

### B5. The fragment shader writes survey sheets, not colours

[gbuffer.frag:37](../../shaders/gbuffer.frag)

```cpp
layout(location = 0) out vec4 outAlbedo;         // RGB = base color, A = retro / foliage / wet-car flag (see main)
layout(location = 1) out vec4 outNormal;         // RGB = encoded world normal, A = emissive
layout(location = 2) out vec4 outMaterial;       // R = metallic, G = roughness, B = wettable, A = road tag
// R,G = octahedral-encoded flake-perturbed world normal (== N when inactive),
// B = clearcoat lobe strength, A = flake presence mask (0/1). Always-on MRT
// (not SWISH_DEBUG_UI-gated) — see lighting.frag for the BRDF that consumes it.
layout(location = 3) out vec4 outClearcoatFlake;
```

- Four outputs, four images. This is the G-buffer (plus the depth image, written by the depth test itself).
- No lamp is mentioned here. The geometry pass records *what the surface is*, not *how it is lit*.
- The alphas carry extra data: flags in albedo A, emissive strength in normal A (set at lines 152-155).

### B6. The lighting pass reads the survey sheets

[lighting.frag:310](../../shaders/lighting.frag)

```cpp
void main() {
    // ── Read G-Buffer ─────────────────────────────────────────────
    vec3  albedo    = texture(gbAlbedo, fragUV).rgb;
    // Lighting L5 / L8: the two spare G-buffer alphas (see gbuffer.frag).
    float gbLane     = texture(gbAlbedo, fragUV).a;  // 0.5 = retroreflective; else 0.25 x the wet-car amount
    float gbRetro    = step(0.4, gbLane) * step(gbLane, 0.6);  // 1 = retroreflective (lane markings)
    float carWet     = step(gbLane, 0.4) * clamp(gbLane * 4.0, 0.0, 1.0);  // a rain-wet car surface (showcase)
    // VR-11: leaves (gbuffer.frag writes 0.625 + 0.375 x transmission); -1 = not foliage.
    float gbFoliage  = gbLane > 0.6 ? clamp((gbLane - 0.625) / 0.375, 0.0, 1.0) : -1.0;
    float gbEmissive = texture(gbNormal, fragUV).a;  // emissive strength, already pre-exposed
    vec3  emissiveAlbedo = albedo;                   // the surface colour before wet darkening
    vec3  rawNormal = texture(gbNormal, fragUV).rgb;
    vec4  material  = texture(gbMaterial, fragUV);
    float depth     = texture(gbDepth, fragUV).r;
    vec4  ccFlake   = texture(gbClearcoatFlake, fragUV);
```

- `fragUV` comes from `fullscreen.vert` (B3). One fragment per screen pixel.
- Each `texture(...)` reads one survey sheet at this pixel. Five images in, one lit colour out.
- `depth` lets the shader rebuild where this pixel is in the world. No triangle data is needed any more.

### B7. The lamp loop: where deferred pays off

[lighting.frag:736](../../shaders/lighting.frag)

```cpp
    for (uint i = 0u; i < lights.numPointLights.x; ++i) {
        vec3  lPos = lights.pointLights[i].positionRadius.xyz;
        float lRad = lights.pointLights[i].positionRadius.w;
        vec3  lCol = lights.pointLights[i].colorIntensity.rgb;
        float lInt = lights.pointLights[i].colorIntensity.a;

        vec3  toLight = lPos - fragWorldPos;
        float dist    = length(toLight);
        vec3  L_pt    = toLight / max(dist, 0.001);
```

- This loop runs once per pixel, over the lamps. Not once per triangle, not once per hidden surface.
- Swish uploads at most 32 point lamps, the ones nearest the camera
  ([CameraUniforms.cpp:55](../../src/renderer/CameraUniforms/CameraUniforms.cpp), `MAX_POINT_LIGHTS = 32` in
  [SceneTypes.h:128](../../src/scene/SceneTypes.h)), plus up to 40 spot lamps for car lights. Every pixel loops
  over all of them. There is no per-tile light culling.

### B8. Depth test and blending are switches on the pipeline

[Pipeline.h:23](../../src/renderer/Pipeline/Pipeline.h)

```cpp
    bool enableBlending   = false;
    bool additiveBlending = false;  // src=ONE dst=ONE; overrides enableBlending when true

    bool        enableDepthTest  = true;
    bool        enableDepthWrite = true;
    VkCompareOp depthCompareOp   = VK_COMPARE_OP_GREATER;  // reverse-Z (near→1, far→0); shadow pass overrides to LESS
```

- Depth test and blending are not code you write. They are fixed hardware, switched on or off per pipeline.
- Default: opaque. Depth test on, depth write on, blending off.
- `GREATER`: Swish uses **reverse-Z**. Near is 1, far is 0, so "closer" means "bigger". Part C explains why.

[GlassPass.cpp:161](../../src/renderer/GlassPass/GlassPass.cpp) flips the switches for see-through glass:

```cpp
    cfg.cullMode         = VK_CULL_MODE_NONE;  // glass is double-sided
    cfg.enableDepthTest  = true;
    cfg.enableDepthWrite = false;  // glass never writes depth
    cfg.enableBlending   = true;   // SRC_ALPHA / ONE_MINUS_SRC_ALPHA
```

- Depth *test* stays on: glass behind the car body must stay hidden.
- Depth *write* is off: glass must not hide what is behind it.
- Blending on: glass colour mixes with the lit scene already in the HDR image.

---

## Part C: Rigor

### C1. Definitions, in spec terms

- **Graphics pipeline** (Vulkan spec, "Pipelines" chapter): a fixed sequence of stages. Programmable stages run
  shaders (vertex, fragment; optional tessellation and geometry). Fixed-function stages (primitive assembly,
  clipping, rasterization, per-fragment operations, blending) are configured by state, not code.
- **Clip space**: the vertex shader writes $\mathbf{p}_c = (x_c, y_c, z_c, w_c)$. The GPU clips to
  $-w_c \le x_c, y_c \le w_c$ and $0 \le z_c \le w_c$ (Vulkan's depth range). Then it divides:
  $\mathbf{p}_{ndc} = (x_c, y_c, z_c)/w_c$ (normalized device coordinates). The viewport maps $x, y$ to pixels.
- **Fragment**: produced by rasterization for each sample point covered by a primitive. With one sample per pixel,
  the sample sits at the pixel centre.
- **Per-sample operations**: after the fragment shader, the depth test compares the fragment's depth with the
  depth attachment using `depthCompareOp`. If it passes and depth write is on, the attachment is updated.
- **Blending**: combines the fragment's colour (source) with the attachment's colour (destination) by
  $C = f_s \cdot C_s \;\mathrm{op}\; f_d \cdot C_d$, with factors and op set in the pipeline.

### C2. Rasterization: the edge function

**Question.** Given a triangle $A, B, C$ on screen and a pixel centre $P$, is $P$ inside?

**Step 1: a 2D cross product tells "left or right".** For 2D vectors $\mathbf{u}, \mathbf{v}$, define

$$
\mathbf{u} \times \mathbf{v} = u_x v_y - u_y v_x .
$$

This is the $z$ component of the 3D cross product of $(u_x, u_y, 0)$ and $(v_x, v_y, 0)$. It equals
$|\mathbf{u}||\mathbf{v}|\sin\theta$, where $\theta$ is the angle from $\mathbf{u}$ to $\mathbf{v}$. So it is
positive when $\mathbf{v}$ turns counter-clockwise from $\mathbf{u}$, negative when clockwise, zero when parallel.

**Step 2: the edge function.** For the edge from $A$ to $B$:

$$
E_{AB}(P) = (B - A) \times (P - A) = (B_x - A_x)(P_y - A_y) - (B_y - A_y)(P_x - A_x).
$$

$E_{AB}(P) > 0$: $P$ is on the left of the directed line $A \to B$. $< 0$: on the right. $= 0$: on the line.

**Step 3: inside means "same side of all three edges".** A triangle is the intersection of three half-planes. For a
counter-clockwise triangle, the inside is to the left of every edge. So

$$
P \text{ inside } \iff E_{AB}(P) \ge 0,\; E_{BC}(P) \ge 0,\; E_{CA}(P) \ge 0
$$

(for a clockwise triangle all three are $\le 0$). Either way: **inside iff all three have the same sign.** Hardware
breaks ties on an edge with a "top-left rule" so a pixel on a shared edge is drawn by exactly one triangle.

**Step 4: why this is cheap.** $E_{AB}$ is affine in $P$. Step one pixel right ($P_x \to P_x + 1$):

$$
E_{AB}(P_x + 1, P_y) - E_{AB}(P_x, P_y) = -(B_y - A_y) = A_y - B_y ,
$$

a constant. So the rasteriser walks across a row with one add per edge, and tests many pixels in parallel.

**Step 5: the three edges add up to twice the area.** Expand and simplify (checked with sympy):

$$
E_{AB}(P) + E_{BC}(P) + E_{CA}(P) = E_{AB}(C) = 2\,\mathrm{Area}(ABC) \quad \text{(signed, for every } P\text{)}.
$$

Each term $E_{BC}(P)$ is twice the signed area of the small triangle $P B C$. The three small triangles tile $ABC$.

**What this means:** a pixel is inside a triangle when it sits on the same side of all three edges, and that check
is three multiply-adds per pixel.

### C3. Barycentric coordinates and interpolation

Normalise the edge functions by the total:

$$
\lambda_A = \frac{E_{BC}(P)}{2\,\mathrm{Area}}, \quad
\lambda_B = \frac{E_{CA}(P)}{2\,\mathrm{Area}}, \quad
\lambda_C = \frac{E_{AB}(P)}{2\,\mathrm{Area}} .
$$

Note the pairing: vertex $A$'s weight comes from the edge *opposite* $A$. By C2 step 5,
$\lambda_A + \lambda_B + \lambda_C = 1$. Inside the triangle all three are in $[0, 1]$. And
$P = \lambda_A A + \lambda_B B + \lambda_C C$.

**Worked example** (checked in Python). $A = (0,0)$, $B = (4,0)$, $C = (0,4)$, $P = (1,1)$.

- $E_{AB}(P) = (4)(1) - (0)(1) = 4$
- $E_{BC}(P) = (C - B) \times (P - B) = (-4, 4) \times (-3, 1) = (-4)(1) - (4)(-3) = 8$
- $E_{CA}(P) = (A - C) \times (P - C) = (0, -4) \times (1, -3) = (0)(-3) - (-4)(1) = 4$
- Sum $= 16 = 2 \cdot 8$, and the area of $ABC$ is $\tfrac12 \cdot 4 \cdot 4 = 8$. Consistent.
- $\lambda = (8, 4, 4)/16 = (0.5, 0.25, 0.25)$. Check: $0.5(0,0) + 0.25(4,0) + 0.25(0,4) = (1,1) = P$.
- Now $Q = (3,3)$: $E_{AB} = 12$, $E_{BC} = -8$, $E_{CA} = 12$. Mixed signs, so $Q$ is outside (past the
  hypotenuse).

**Interpolating attributes.** Any per-vertex value $f$ (a UV, a normal) gets, in screen space,
$f(P) = \lambda_A f_A + \lambda_B f_B + \lambda_C f_C$. That is how `fragUV` and `fragNormal` reach each fragment.

**Perspective correction.** Screen-space $\lambda$ are not the 3D weights, because the divide by $w$ is not linear.
The fix: $f/w$ and $1/w$ *are* affine in screen space, so interpolate those and divide:

$$
f(P) = \frac{\lambda_A f_A / w_A + \lambda_B f_B / w_B + \lambda_C f_C / w_C}{\lambda_A / w_A + \lambda_B / w_B + \lambda_C / w_C}.
$$

The GPU does this for every shader input by default.

**What this means:** the rasteriser gives each pixel three weights that say "how much of each corner" it is, and
every corner value is blended with those weights.

**Apply it to B3.** The fullscreen triangle has corners $(-1,-1)$, $(3,-1)$, $(-1,3)$. Its long edge is the line
$x + y = 2$. The screen corner $(1,1)$ lies exactly on it, and the other three screen corners are inside. So the
whole $[-1,1]^2$ square is covered, by one triangle, with no diagonal seam.

### C4. The depth test is a per-pixel min (or max)

For one pixel, let fragments $1, \dots, n$ arrive with depths $z_1, \dots, z_n$, starting from the clear value
$z_0$. With compare op `LESS` and depth write on, the stored depth after fragment $k$ is

$$
D_k = \min(D_{k-1}, z_k), \qquad D_0 = z_0 = 1 .
$$

So $D_n = \min(z_0, z_1, \dots, z_n)$, and the stored colour is that of the fragment with the smallest depth.

**Order does not matter.** $\min$ is associative and commutative. So for opaque surfaces (and no exact ties) the
final picture is the same in any draw order. That is why the GPU may run fragments of different triangles in
parallel, and why the CPU need not sort opaque objects back to front.

**Swish uses reverse-Z.** The projection maps near to 1 and far to 0
([Camera.cpp:152](../../src/scene/Camera/Camera.cpp)), the depth image is cleared to 0, and the compare op is
`GREATER`. So $D_n = \max(0, z_1, \dots, z_n)$. Same idea, mirrored. Why: float values are densest near 0, and
perspective depth crowds distant surfaces near the far value. Putting "far" at 0 lines those two up, so distant
barriers stop flickering. The sky check `if (depth <= 0.0)` at
[lighting.frag:337](../../shaders/lighting.frag) is "no surface ever won this pixel".

**Blending is not order-free.** The usual "over" blend is $C = \alpha_s C_s + (1 - \alpha_s) C_d$. Over a black
background, red then green at $\alpha = 0.5$ gives $(0.25, 0.5, 0)$; green then red gives $(0.5, 0.25, 0)$
(computed). Different. So see-through things need an order, and the depth buffer cannot provide it.

**What this means:** opaque drawing is a "keep the nearest" race that any order wins the same way; see-through
drawing is not, which is why glass is handled separately.

### C5. Cost model: forward versus deferred

Let $N$ = screen pixels, $o$ = average overdraw (fragments that reach shading per pixel), $L$ = lights,
$c_\ell$ = cost of one light evaluation, $c_g$ = cost of writing one G-buffer fragment (no lights).

**Forward, single pass, every light per fragment:**

$$
\text{cost}_{fwd} \approx N \cdot o \cdot L \cdot c_\ell .
$$

Every fragment pays for every light, including fragments later hidden.

**Forward, classic multi-pass** (one draw per object per light, added together): the *draw count* is
$\text{objects} \times L$. With 1000 objects and 200 lights, that is 200,000 draw calls per frame. This is the
"O(objects x lights)" the textbooks warn about.

**Deferred:**

$$
\text{cost}_{def} \approx \underbrace{N \cdot o \cdot c_g}_{\text{geometry, once}} + \underbrace{N \cdot L \cdot c_\ell}_{\text{lighting, once per pixel}} .
$$

The overdraw factor has moved off the expensive term.

**Worked example** (computed in Python): 1440p, $L = 200$, $o = 3$.

- $N = 2560 \times 1440 = 3{,}686{,}400$ pixels.
- Forward: $N \cdot o \cdot L = 2{,}211{,}840{,}000$ light evaluations per frame (about 2.2 billion).
- Deferred lighting: $N \cdot L = 737{,}280{,}000$ (about 0.74 billion), plus $N \cdot o = 11{,}059{,}200$ cheap
  G-buffer writes.
- Ratio, counting both terms as equal cost: $\frac{2.21 \times 10^9}{7.37 \times 10^8 + 1.1 \times 10^7} \approx
  2.96$. Deferred does about $3\times$ less lighting work: exactly the overdraw factor, as the formula predicts.

**The price of deferred: memory traffic.** Swish's G-buffer per pixel, from the image formats in
[PostProcessManager_Images.cpp:44](../../src/renderer/PostProcessManager/PostProcessManager_Images.cpp): albedo
RGBA8 (4 B) + normal RGBA16F (8 B) + material RGBA8 (4 B) + clearcoat RGBA8 (4 B) + depth D32 (4 B) = 24 bytes.

- At native 1440p: $24 \times 3{,}686{,}400$ B $\approx 84.4$ MiB per G-buffer.
- But Swish supersamples: `kRenderScale = 2.0` per axis
  ([PostProcessManager.h:229](../../src/renderer/PostProcessManager/PostProcessManager.h)), so it renders
  $4N = 14{,}745{,}600$ pixels and the G-buffer is about 337.5 MiB. Written once and read at least once per frame.
- That bandwidth, plus "one surface per pixel", is what you pay.

(The code creates albedo as `R8G8B8A8_UNORM`. [render-pipeline.md](../../docs/render-pipeline.md) said `_SRGB`
until 2026-12-05: docs drift, so check the code.)

**Real engines go further.** Tiled or clustered shading splits the screen into tiles and lists only the lights that
touch each tile, so the lighting term becomes $N \cdot \bar{L}_{tile}$. Swish does not do this; it caps the list at
32 nearest point lights plus spot lights instead (B7).

**What this means:** deferred removes the overdraw factor from the lighting bill and pays for it in memory.

### C6. Why GPUs need many threads: Little's law

**Little's law** (queueing theory, holds for any stable system):

$$
\text{items in flight} = \text{latency} \times \text{throughput} .
$$

Derivation sketch: watch the system for a long time $T$. Each item spends latency $W$ inside. Throughput
$\lambda$ items arrive per second, so $\lambda T$ items pass through, and together they spend $\lambda T W$
item-seconds inside. Divide by $T$: on average $\lambda W$ items are inside at any moment.

**Example 1: memory** (illustrative round numbers, not a specific GPU). Bandwidth 400 GB/s, latency 500 ns.

$$
400 \times 10^9 \,\tfrac{\text{B}}{\text{s}} \times 500 \times 10^{-9}\,\text{s} = 200{,}000\ \text{B} = 200\ \text{KB in flight}.
$$

In 128-byte cache lines, that is 1562.5, so about 1,560 outstanding loads at every moment just to keep memory
busy. One CPU core tracks a few dozen. A GPU gets there with thousands of threads, each with one or two loads
outstanding.

**Example 2: one scheduler.** Say a load takes 400 cycles, and each warp has 10 cycles of independent arithmetic
before it needs the loaded value. While one warp waits, others must fill $400$ cycles; each fills 10. So
$400 / 10 = 40$ warps must be resident to keep the scheduler busy. Fewer warps (because each uses many registers)
means idle cycles. That is **occupancy**, and P5 onward will meet it.

**SIMT in one paragraph.** The GPU groups threads into warps (NVIDIA: 32 threads; AMD: 32 or 64; Apple calls it a
SIMD-group, 32 threads). One instruction is issued for the whole warp; each thread applies it to its own data. A
branch where threads disagree runs both sides, with a mask switching threads off. Fragment shaders are naturally
SIMT: neighbouring pixels run the same code on different data.

**What this means:** a GPU hides slow memory by keeping enough independent work queued that something is always
ready to run, and Little's law says how much "enough" is.

---

## Part D: Intuition, derived

**1. Suppose there were no depth buffer.** Then the last thing drawn wins each pixel. To get a correct picture the
CPU would have to sort every triangle back to front each frame (painter's algorithm). Interlocking triangles (a
wheel inside its arch) cannot be sorted at all. So we keep one number per pixel and let the hardware keep the
nearest. Because $\min$ ignores order (C4), the GPU is free to run everything in parallel.

**2. Suppose the GPU had a few fast cores, like a CPU.** Then each pixel waits hundreds of cycles for memory with
nothing to switch to, and millions of pixels queue behind a handful of cores. So we want many simple threads, in
lockstep groups to share one instruction decoder, with enough of them in flight to cover memory latency (C6).

**3. Suppose Swish lit in the forward way with many lamps.** Then every hidden fragment would pay for every lamp,
and the bill would scale with overdraw times lamps (C5). The road under the car would be lit, then thrown away.
So we write surface data first (the G-buffer) and light each visible pixel once.

**4. Suppose we put glass in the G-buffer too.** Then the glass would overwrite the cabin's survey sheet, and the
cabin would vanish behind it. One sheet per pixel cannot hold two surfaces, and blending needs an order (C4). So
glass, rain and spray are drawn forward, after lighting, depth-tested against the G-buffer depth but not writing
it (B8).

**5. Suppose the CPU waited for each frame to finish.** Then CPU and GPU take turns and each idles half the time.
So the CPU records the next frame while the GPU draws this one. That overlap needs fences and semaphores to stop
the CPU overwriting data the GPU still reads. That is P3.

---

## Check yourself

**1. What is the job of a vertex shader? Of a fragment shader? What happens between them?**

> [!success]- Answer
> Vertex shader: once per vertex, compute its clip-space position (`gl_Position`) and pass attributes on.
> Fragment shader: once per covered sample, compute the outputs (a colour, or in Swish's G-buffer, surface data).
> Between them: primitive assembly, clipping, perspective divide, viewport mapping and rasterization, which makes
> fragments and interpolates the vertex outputs.

**2. Why does a GPU have thousands of small cores instead of a few big ones like a CPU?**

> [!success]- Answer
> The work is millions of near-identical independent jobs (pixels), so throughput matters more than one job's
> latency. Many threads also hide memory latency: while some wait, others run (Little's law, C6).

**3. What is a depth buffer for? What would the car look like without one?**

> [!success]- Answer
> It keeps, per pixel, the depth of the nearest surface so far, so nearer surfaces win regardless of draw order.
> Without it, whatever was drawn last would show: road or far side panels painted over the near body.

**4. Name one advantage and one cost of deferred.**

> [!success]- Answer
> Advantage: lighting cost is pixels x lights, independent of overdraw and object count. Cost: G-buffer memory and
> bandwidth (24 B/px in Swish, about 337 MiB at its 2x supersampled 1440p), and only one surface per pixel, so no
> transparency and awkward MSAA.

**5. What does the CPU hand to the GPU, and why can't the CPU just wait for each draw to finish?**

> [!success]- Answer
> A recorded command buffer (plus the data it points at: buffers, images, uniforms). If the CPU waited, CPU and GPU
> would take turns and each would idle about half the frame. Swish keeps up to 2 frames in flight.

**6. Triangle $A=(0,0)$, $B=(6,0)$, $C=(0,6)$. Is $P=(2,2)$ inside? Give its barycentrics.**

> [!success]- Answer
> $E_{AB}=6\cdot2-0=12$, $E_{BC}=(-6,6)\times(-4,2)=-12+24=12$, $E_{CA}=(0,-6)\times(2,-4)=0+12=12$. All
> positive, so inside. Total $36 = 2\cdot18$. $\lambda=(12,12,12)/36=(1/3,1/3,1/3)$: $P$ is the centroid.

**7. In `fullscreen.vert`, what `fragUV` does the pixel at the exact screen centre get, and why?**

> [!success]- Answer
> $(0.5, 0.5)$. The centre is NDC $(0,0)$. UV is interpolated linearly from the corners, and the vertex shader
> sets position $= 2\cdot\text{UV}-1$, so UV $= (0+1)/2 = 0.5$ on each axis.

**8. Swish's depth compare op is `GREATER`. What value is the depth image cleared to, and what depth means sky?**

> [!success]- Answer
> Cleared to 0.0 (far, under reverse-Z). A pixel still at 0.0 after the geometry pass had no surface, so it is
> sky; `lighting.frag` tests `depth <= 0.0`.

**9. 1080p, 32 lights, overdraw 2.5. How many light evaluations per frame for forward and for deferred?**

> [!success]- Answer
> $N=1920\cdot1080=2{,}073{,}600$. Forward: $N\cdot2.5\cdot32=165{,}888{,}000$. Deferred: $N\cdot32=66{,}355{,}200$.
> Ratio 2.5, the overdraw.

**10. Glass has depth test on but depth write off. What breaks if write were on? If test were off?**

> [!success]- Answer
> Write on: a rain pass or second glass layer drawn later would be rejected behind the glass. Test off: glass
> behind the car body (the far window) would draw over the body.

**11. A memory system has 600 ns latency and you want 300 GB/s. How many 64-byte loads must be in flight?**

> [!success]- Answer
> $300\times10^9 \times 600\times10^{-9} = 180{,}000$ B; $/64 = 2{,}812.5$, so about 2,800 loads.

**12. Why do `Ssao` and `AoBlur` sit *before* `Lighting` in `PassList.def`, but `Glass` after?**

> [!success]- Answer
> Lighting reads the blurred AO, so AO must exist first (comment on line 15). Glass is forward and see-through: it
> blends over the lit HDR image, so it needs lighting to be done.

---

## Draw it

One picture: triangles go in on the left, a picture on screen comes out on the right. Put the vertex shader,
rasteriser, fragment shader and depth test on it. Then a second row underneath for Swish: geometry pass,
G-buffer images, lighting pass, post-processing, screen.

Extra: draw the C3 worked triangle on squared paper. Shade the three small triangles $PBC$, $PCA$, $PAB$ and check
their areas are 4, 2 and 2.

## Explain it (out loud, code closed)

- "Swish is a deferred renderer. That means ..." (three sentences)
- Why is the work split between a CPU and a GPU, and what goes wrong if one waits for the other all the time?
- How does the rasteriser decide a pixel is inside a triangle, and where do the fragment's UVs come from?
- Why can opaque objects be drawn in any order, but glass cannot?

> [!question] Interview nugget: GPU driver team
> "Your deferred renderer has 200 lights. Why is that cheap here, and what kind of object can a deferred renderer
> not draw well?" (Hint for later: look at which Swish passes are not in the G-buffer.)

> [!question] Interview nugget: HFT / low-latency
> "A GPU hides memory latency with thousands of threads; a CPU core hides it with caches and prefetching. Using
> Little's law, how many cache misses must one core keep in flight to saturate 50 GB/s at 100 ns, and why can't it?"

---

## Guided references

Read in this order. Each item says where to look and what it answers.

1. **Giesen, [A trip through the graphics pipeline](https://fgiesen.wordpress.com/2011/07/09/a-trip-through-the-graphics-pipeline-2011-index/).**
   Parts 1-3 first (the software stack, GPU memory and the command processor, then vertex processing): answers
   "what happens between my draw call and a vertex shader running". Then the triangle setup and rasterization
   part: edge functions in hardware, C2. Then the Z/stencil part and the pixel processing "join phase" part: depth
   test and blending, C4. Use the index page to find each part by its title.
2. **NVIDIA, [Life of a triangle](https://developer.nvidia.com/content/life-triangle-nvidias-logical-pipeline).**
   The whole page. Answers "what are warps and SMs, and where does each pipeline stage run on real silicon".
3. **[Scratchapixel](https://www.scratchapixel.com/).** The lesson on rasterization (in the "rasterization" section).
   Answers C2-C3 again with pictures, including perspective-correct interpolation.
4. **[LearnOpenGL](https://learnopengl.com/), [Deferred shading](https://learnopengl.com/Advanced-Lighting/Deferred-Shading).**
   The whole chapter; skip the OpenGL calls. Answers "what goes in a G-buffer" and "why can't deferred do
   blending". The "Combining deferred rendering with forward rendering" section is exactly Swish's glass and rain.
5. **Akenine-Möller et al., *Real-Time Rendering*, 4th ed. ([site](https://www.realtimerendering.com/)).**
   Chapter 2 (the graphics rendering pipeline): the formal stage list. Chapter 3 (the GPU): latency hiding, SIMT,
   warps (C6). Chapter 20 (efficient shading): forward, deferred, tiled and clustered (C5). Ask the library.
6. **Khronos [Vulkan tutorial](https://docs.vulkan.org/tutorial/latest/00_Introduction.html).** Only the
   introduction and "Overview" for now. Answers "which Vulkan object matches which part of this page". The rest is P2-P4.
7. **[Vulkan spec](https://docs.vulkan.org/spec/latest/index.html), [Pipelines chapter](https://docs.vulkan.org/spec/latest/chapters/pipelines.html).**
   The pipeline diagram near the top. Then, from the spec index, the "Rasterization" chapter (polygon
   rasterization, barycentric interpolation) and "Fragment operations" (depth test). Look up one thing at a time.
8. **CMU 15-418, [Parallel Computer Architecture and Programming](https://www.cs.cmu.edu/afs/cs/academic/class/15418-s24/www/).**
   The early lectures on multi-core and GPU architecture. Answers "why throughput machines look the way they do"
   with Little's-law-style reasoning (C6).
9. **Swish [docs/render-pipeline.md](../../docs/render-pipeline.md), then [docs/realism-features.md](../../docs/realism-features.md).**
   Last. Match each box to a line of `PassList.def`. Write down every mismatch with the code.

Later, not now: [vkguide.dev](https://vkguide.dev/) (P2-P5), Arntzen's
[sync blog](https://themaister.net/blog/2019/08/14/yet-another-blog-explaining-vulkan-synchronization/) (P3-P4),
GPUOpen [RDNA performance guide](https://gpuopen.com/learn/rdna-performance-guide/) (occupancy, after task 01), the
[Filament PBR document](https://google.github.io/filament/Filament.html) (P6).

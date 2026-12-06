# P5. Geometry and the G-buffer

> **Largely AI-generated (Claude), 2026-12-05.** Written from reading the code on that date. Line numbers were
> checked that day and will drift; search for the function name if one is off. Every number on this page was
> computed with a script, not typed from memory. Back to [00 prereq](README.md).

**How to read this page:** read Part A (plain words) and Part B (the code) first. Part C (the maths) can wait for a
second pass. Part D, "Check yourself" and "Explain it" are the test.

**Goal:** follow one triangle of the car from a vertex buffer to four G-buffer images, and know what each image
stores per pixel.

## Read first

- [ ] LearnOpenGL, [Coordinate systems](https://learnopengl.com/Getting-started/Coordinate-Systems) (model, view, projection, clip space).
- [ ] LearnOpenGL, [Normal mapping](https://learnopengl.com/Advanced-Lighting/Normal-Mapping) (what a TBN matrix is).
- [ ] Re-read LearnOpenGL, [Deferred shading](https://learnopengl.com/Advanced-Lighting/Deferred-Shading), the G-buffer part.
- [ ] [GLSL spec](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.4.60.pdf): look up `layout(location = ...)` and `push_constant` when you meet them. Do not read it start to end.

## Then read the code

1. `GeometryProducer::record`, [GeometryProducer.cpp:51](../../src/renderer/GeometryProducer/GeometryProducer.cpp).
   It records the shadow pass, then the G-buffer pass, then the barriers.
2. `GeometryProducer::record_gbuffer`, line 189. Follow it until you reach a `vkCmdDrawIndexed`. (Hint: the draws
   live in [SceneGeometry.cpp](../../src/renderer/SceneGeometry/SceneGeometry.cpp), around line 195.)
3. The vertex shader, [shaders/basic.vert](../../shaders/basic.vert). 43 lines. Every line matters.
4. The fragment shader, [shaders/gbuffer.frag](../../shaders/gbuffer.frag). Read the outputs at lines 37-43 first,
   then `main` at line 84.
5. The vertex layout on the C++ side: [src/renderer/Vertex.h](../../src/renderer/Vertex.h). Match each field to an
   `in` in `basic.vert`.

Skip the shadow pass (`record_shadow`) on the first read.

## Part A: In plain words (layman)

### The analogy: a crime-scene photographer and a lab

Picture a crime scene. A photographer walks in with a camera on a tripod. She does **not** decide how the room
should be lit. She only records facts. For every spot in her photo she writes down four things on four
transparent sheets:

1. **Sheet 1:** what colour the thing is under plain white light (paint colour, not shading).
2. **Sheet 2:** which way the surface faces at that spot (an arrow).
3. **Sheet 3:** what the surface is made of: metal or not, rough or polished, can rain reach it, is it road.
4. **Sheet 4:** special notes for shiny car paint: how strong the clear lacquer is, and where metal flakes sparkle.

She also writes, for each spot, **how far away** it is. That is a fifth sheet, the depth sheet.

Later, a lab (the lighting pass, page P6) takes the five sheets. It puts the sun, the street lamps and the sky
on top and works out the final colour of every spot. The photographer never touched the lights.

This split is called **deferred shading**. "Deferred" means "lighting is put off until later". The five sheets
are the **G-buffer** ("geometry buffer") plus the **depth buffer**.

### What problem does this solve?

The car alone has thousands of triangles. Many of them overlap on screen: the door hides part of the seat, the
seat hides part of the floor. If you lit every triangle as you drew it, you would light the floor, then the seat
over it, then the door over that. Most of that work gets painted over. With many lights, the waste multiplies.

Deferred shading fixes that. The photographer records only the **closest** surface per pixel. The lab lights each
pixel **once**. Overdraw now costs only cheap note-taking, not expensive lighting.

### How does one triangle get onto the sheets?

The car is stored as a long list of corner points, called **vertices**. Each vertex says: where am I, which way do
I face, where am I on the paint texture, and which way the texture's "right" runs. Three vertices make a
**triangle**. A second list, the **index list**, says which three vertices form each triangle, so a corner shared
by six triangles is stored once.

The journey has four stops:

1. **Vertex shader:** a tiny program that runs once per corner. It moves the corner from "car space" into "camera
   space" and then onto the flat screen. This is like the photographer working out where each corner of a box
   lands on her film.
2. **Rasteriser:** fixed hardware. It takes the three screen corners and finds every pixel the triangle covers.
   It blends the corner values (facing, texture position) smoothly across the inside.
3. **Depth test:** for each pixel, hardware compares "how far is this new spot" with "how far is what is already
   there". Only the closer one survives. This is how the door correctly hides the seat.
4. **Fragment shader:** a tiny program that runs once per covered pixel. It reads the paint textures and writes
   the four sheets.

```mermaid
graph LR
    VB["Vertex buffer: position, normal, UV, tangent (48 bytes each)"] --> IB["Index buffer: 3 indices per triangle"]
    IB --> VS["Vertex shader basic.vert: move corner to screen, build TBN"]
    VS --> RS["Rasteriser: find covered pixels, blend corner values"]
    RS --> DT["Depth test: keep the closest surface (GREATER, reverse-Z)"]
    DT --> FS["Fragment shader gbuffer.frag: read textures, fill sheets"]
    FS --> G0["G0 albedo RGBA8: RGB colour, A flags (retro / wet car / foliage)"]
    FS --> G1["G1 normal RGBA16F: RGB facing (N*0.5+0.5), A emissive"]
    FS --> G2["G2 material RGBA8: R metallic, G roughness, B wettable, A road tag"]
    FS --> G3["G3 clearcoat+flake RGBA8: RG flake normal (octahedral), B clearcoat, A flake mask"]
    DT --> D["Depth D32_SFLOAT: 1 = near, 0 = far (sky)"]
```

### What goes wrong without each piece

- **Without the vertex shader's matrices**, every corner stays in car space. The car would be drawn at the screen
  centre at a fixed size, ignoring where the camera is.
- **Without the depth buffer**, the last triangle drawn wins. You would see the seat through the door if the seat
  happened to be drawn later.
- **Without the normal (facing) sheet**, the lab cannot tell which way a spot faces the sun. Everything would be
  equally bright: a flat cut-out.
- **Without the material sheet**, chrome trim and rubber tyres would reflect light the same way.
- **Without the index list**, every shared corner is stored many times. The car needs about four times the memory
  (computed in Part C).

### The order of events in one frame

```mermaid
sequenceDiagram
    participant CPU as CPU (GeometryProducer)
    participant GPU as GPU
    participant L as Lighting pass (P6)
    CPU->>GPU: record_shadow (sun depth map)
    CPU->>GPU: begin G-buffer pass, clear 4 sheets + depth
    loop every visible draw
        CPU->>GPU: bind vertex + index buffer, push model matrix and material
        CPU->>GPU: vkCmdDrawIndexed
    end
    CPU->>GPU: end pass, then barrier (sheets become read-only)
    GPU->>L: lighting reads the 4 sheets + depth
```

## Words you need

| Term | Plain meaning | Precise meaning |
|---|---|---|
| Vertex | A corner point of the mesh | One element of the vertex buffer; here a 48-byte `Vertex` struct |
| Vertex buffer | The list of corners | A `VkBuffer` with `VK_BUFFER_USAGE_VERTEX_BUFFER_BIT`, read by the input assembler |
| Index buffer | Which corners make each triangle | A `VkBuffer` of `uint32` indices; every 3 make a triangle (`TRIANGLE_LIST`) |
| Vertex shader | Program run per corner | Shader stage that must write `gl_Position` (a clip-space `vec4`) |
| Rasteriser | Hardware that finds covered pixels | Fixed-function stage: clipping, divide by `w`, viewport map, coverage, interpolation |
| Fragment | A "candidate pixel" from one triangle | Per-sample input to the fragment shader; it may be discarded or fail the depth test |
| Fragment shader | Program run per covered pixel | Shader stage writing to colour attachments via `layout(location = k) out` |
| Clip space | Corners before the divide | 4D homogeneous coordinates $(x_c, y_c, z_c, w_c)$ output by the vertex shader |
| NDC | Corners after the divide | $(x_c/w_c,\ y_c/w_c,\ z_c/w_c)$; in Vulkan $x,y \in [-1,1]$, $z \in [0,1]$ |
| Depth buffer | "How far" sheet | Depth attachment; here `VK_FORMAT_D32_SFLOAT` (first supported candidate) |
| Reverse-Z | Near is 1, far is 0 | Projection maps near to depth 1, far to 0; clear to 0, compare `GREATER` |
| Normal | Which way a surface faces | Unit vector perpendicular to the surface |
| Tangent, bitangent | The texture's "right" and "up" on the surface | Unit vectors along $\partial P/\partial u$ and $\partial P/\partial v$ |
| TBN | A small rotation from texture space to world | The $3\times3$ matrix with columns $T, B, N$ |
| Push constant | A tiny per-draw note | Up to a small block of bytes written into the command buffer with `vkCmdPushConstants` |
| G-buffer | The sheets | The colour attachments of the geometry pass, read later by lighting |
| MRT | Writing several sheets at once | Multiple render targets: one fragment writes several colour attachments |

## Part B: Guided code walk

### B1. The pass, from the top

[GeometryProducer.cpp:51](../../src/renderer/GeometryProducer/GeometryProducer.cpp)

```cpp
void GeometryProducer::record(const FrameCtx& c) {
    // Sun shadow map first — depth-only from the sun POV, sampled by the lighting pass. Must precede the
    // G-buffer / lighting passes.
    record_shadow(c);
    record_gbuffer(c);
    transition_gbuffer_for_lighting(c);
}
```

- Three steps. Shadow map first (skip it today). Then the G-buffer. Then the barrier.
- "Record" means "write commands into a list". The GPU runs them later (page P4).

### B2. Clearing the sheets

[GeometryProducer.cpp:194](../../src/renderer/GeometryProducer/GeometryProducer.cpp)

```cpp
    std::array<VkClearValue, 5> clear{};
    clear[0].color        = {{0.0f, 0.0f, 0.0f, 0.0f}};  // albedo
    clear[1].color        = {{0.5f, 0.5f, 1.0f, 0.0f}};  // normal (up = 0,0,1 encoded)
    clear[2].color        = {{0.0f, 0.0f, 0.0f, 0.0f}};  // material
    clear[3].color        = {{0.5f, 0.5f, 0.0f, 0.0f}};  // clearcoat+flake (oct-encoded up normal, 0 strength/mask)
    clear[4].depthStencil = {0.0f, 0};                   // reverse-Z: far = 0.0 (sky), near = 1.0; GREATER compare

    vkx::RenderScope pass(cmd, pp.get_gbuffer_render_pass(), pp.get_gbuffer_framebuffer(c.frameIndex), extent,
                          clear.data(), static_cast<uint32_t>(clear.size()));

    m_scenePipeline.bind(cmd, extent, c.res.cameraUniforms->get_set(c.frameIndex));
```

- Five clear values: four sheets plus depth. Each is "blank paper" before drawing.
- Normal clear `(0.5, 0.5, 1.0)` decodes to the vector $(0,0,1)$ (formula in Part C).
- Depth clears to `0.0`. With reverse-Z, 0 means "infinitely far". Any real surface is nearer and wins.
- `RenderScope` begins the render pass now and ends it when `pass` goes out of scope (RAII).
- `bind` selects the pipeline (`basic.vert` + `gbuffer.frag`) and the camera uniform set 0.

### B3. Which draws run

[GeometryProducer.cpp:254](../../src/renderer/GeometryProducer/GeometryProducer.cpp)

```cpp
    MaterialDescriptors& materials = *c.res.materials;
    for_each_static([&](const SceneGeometry& g, const Vec3& offset) {
        g.record_draws(cmd, m_scenePipeline, materials, overrides, cull, offset, sp, paint, flakeScale, flakeJitter,
                       staticEmissive, c.state.preExposure);
    });
    m_dynamic.record_draws(cmd, m_scenePipeline, materials, overrides, cull, Vec3(0.0f), sp, paint, flakeScale,
                           flakeJitter, c.state.preExposure);
```

- First every static mesh (road, chunks, interchanges, corridor). Then `m_dynamic`, which holds the car.
- So our car triangle is drawn by `m_dynamic.record_draws`. Same function, different geometry.

### B4. Binding the corner list and the index list

[SceneGeometry.cpp:118](../../src/renderer/SceneGeometry/SceneGeometry.cpp)

```cpp
    VkBuffer     vbs[] = {m_vertexBuffer.handle()};
    VkDeviceSize off[] = {0};
    vkCmdBindVertexBuffers(cmd, 0, 1, vbs, off);
    vkCmdBindIndexBuffer(cmd, m_indexBuffer.handle(), 0, VK_INDEX_TYPE_UINT32);
```

- One vertex buffer at binding 0, starting at byte 0.
- One index buffer of 32-bit indices. All draws of this mesh share these two buffers.

### B5. Camera-relative model matrix

[SceneGeometry.cpp:134](../../src/renderer/SceneGeometry/SceneGeometry.cpp)

```cpp
        PushConstantData pushData{};
        // Rebase the translation column to camera-relative space in double precision.
        glm::dmat4 dModel = glm::dmat4(dc.model);
        dModel[3]         = glm::dvec4(glm::dvec3(dModel[3]) + dOrigin - dCam, dModel[3].w);
        pushData.model    = glm::mat4(dModel);
```

- `dc.model` places this part of the car in the world.
- Column 3 of a $4\times4$ matrix is the translation. The code subtracts the camera position, in `double`.
- Result: the model matrix moves the part to "position **relative to the camera**". The numbers stay small.
- Why: world coordinates reach about 4.2 million WU. A `float` there has a step of 0.5 WU (0.5 mm). Small numbers
  keep full precision. See Part D.

### B6. Push the per-draw note, then draw

[SceneGeometry.cpp:193](../../src/renderer/SceneGeometry/SceneGeometry.cpp)

```cpp
        vkCmdPushConstants(cmd, layout, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0,
                           sizeof(PushConstantData), &pushData);
        vkCmdDrawIndexed(cmd, dc.indexCount, 1, dc.indexOffset, 0, 0);
```

- `PushConstantData` (in [SceneTypes.h:323](../../src/scene/SceneTypes.h)) is a `Mat4` plus six `Vec4`: 160 bytes.
  Both shaders see it.
- `vkCmdDrawIndexed(cmd, indexCount, instanceCount = 1, firstIndex, vertexOffset = 0, firstInstance = 0)`.
- It reads `indexCount` indices starting at `indexOffset`. Every 3 indices are one triangle.

### B7. The vertex, as the CPU sees it

[Vertex.h:10](../../src/renderer/Vertex.h)

```cpp
struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 uv;
    glm::vec4 tangent;  // xyz = tangent direction, w = bitangent sign (+1 or -1)
```

[Vertex.h:24](../../src/renderer/Vertex.h)

```cpp
    static std::array<VkVertexInputAttributeDescription, 4> getAttributeDescriptions() {
        std::array<VkVertexInputAttributeDescription, 4> attrs{};

        attrs[0].binding  = 0;
        attrs[0].location = 0;
        attrs[0].format   = VK_FORMAT_R32G32B32_SFLOAT;
        attrs[0].offset   = offsetof(Vertex, position);
```

- Sizes: 12 + 12 + 8 + 16 = 48 bytes. Offsets 0, 12, 24, 32. The stride is `sizeof(Vertex)` = 48.
- Each attribute says: "location $k$ in the shader reads this format at this byte offset".
- This table is what tells the GPU how to cut 48 raw bytes into four `in` variables.
- `tangent.w` is a sign, not a direction. It says whether the texture is mirrored on this part.

### B8. The vertex shader inputs and the push block

[basic.vert:3](../../shaders/basic.vert)

```glsl
layout(location = 0) in vec3 inPosition;
layout(location = 1) in vec3 inNormal;
layout(location = 2) in vec2 inUV;
layout(location = 3) in vec4 inTangent;

#include "camera.glsl"

layout(push_constant) uniform PushConstants {
    mat4 model;
    vec4 color;
    vec4 material;   // unused here; declared so vertex/fragment push blocks match
    vec4 paint;       // unused here; clearcoat/flake — see gbuffer.frag
} push;
```

- Locations 0-3 match `attrs[0..3].location` in `Vertex.h`. That is the whole contract.
- `camera.glsl` brings in the camera uniform buffer (set 0): `view`, `proj`, `camPos`, and sun data.
- So the **model** matrix comes from a push constant. **View** and **projection** come from a uniform buffer.
- The vertex shader declares only the first 112 bytes of the 160-byte block. That is allowed; it reads a prefix.

### B9. The position: one line that does the projection

[basic.vert:30](../../shaders/basic.vert)

```glsl
    vec4 relPos = push.model * vec4(inPosition, 1.0);              // position relative to the camera
    gl_Position = camera.proj * mat4(mat3(camera.view)) * relPos;  // rotation-only view (eye at origin)
```

- `vec4(inPosition, 1.0)`: the `1` means "this is a point, so translation applies".
- `push.model` moves the corner to camera-relative world space (B5).
- `mat4(mat3(camera.view))` keeps only the rotation of the view matrix. The camera is already at the origin.
- `camera.proj` is the perspective projection. The result `gl_Position` is in **clip space** (Part C).

### B10. The TBN frame

[basic.vert:33](../../shaders/basic.vert)

```glsl
    mat3 normalMatrix = mat3(transpose(inverse(push.model)));  // translation-invariant, unaffected by rebase
    vec3 N = normalize(normalMatrix * inNormal);
    vec3 T = normalize(normalMatrix * inTangent.xyz);
    T = normalize(T - dot(T, N) * N);
    vec3 B = cross(N, T) * inTangent.w;

    fragTBN      = mat3(T, B, N);
```

- Normals do not transform with `model`. They use the inverse transpose (proof in Part C).
- Line 36 removes any part of $T$ along $N$ (Gram-Schmidt). Now $T \perp N$ exactly.
- $B = N \times T$, flipped by the stored sign for mirrored UVs.
- `mat3(T, B, N)` builds a matrix whose **columns** are $T, B, N$. It goes to the fragment shader.

### B11. The fragment shader outputs

[gbuffer.frag:37](../../shaders/gbuffer.frag)

```glsl
layout(location = 0) out vec4 outAlbedo;         // RGB = base color, A = retro / foliage / wet-car flag (see main)
layout(location = 1) out vec4 outNormal;         // RGB = encoded world normal, A = emissive
layout(location = 2) out vec4 outMaterial;       // R = metallic, G = roughness, B = wettable, A = road tag
// R,G = octahedral-encoded flake-perturbed world normal (== N when inactive),
// B = clearcoat lobe strength, A = flake presence mask (0/1). Always-on MRT
// (not SWISH_DEBUG_UI-gated) — see lighting.frag for the BRDF that consumes it.
layout(location = 3) out vec4 outClearcoatFlake;
```

- `location = k` means "colour attachment $k$" of the render pass. Four outputs, four sheets.
- **The alphas are reused.** See B13: albedo A carries flags and normal A carries emissive strength. (Until
  2026-12-05 these comments said "A = 1" and line 3 said "3 MRT". Comments drift; check them against the code.)

### B12. Reading the textures, and the normal map

[gbuffer.frag:86](../../shaders/gbuffer.frag) (and line 109)

```glsl
    vec4 albedoSample = texture(albedoTex, fragUV);
    if (albedoSample.a < 0.5) discard;

    // ── Sample PBR textures ───────────────────────────────────────
    vec3 albedo     = albedoSample.rgb * push.color.rgb;
```

```glsl
    vec3 N = normalize(fragTBN * normalMap);
```

- `discard` throws away see-through texels (leaves, fences). Nothing is written for that fragment.
- Albedo is the texture colour times a per-draw tint (`push.color`).
- `normalMap` (line 97) is the texture's RGB mapped from $[0,1]$ to $[-1,1]$. It is a direction in texture space.
- `fragTBN * normalMap` rotates it into world space. That is the change of basis in Part C.

### B13. Writing the four sheets

[gbuffer.frag:152](../../shaders/gbuffer.frag)

```glsl
    outAlbedo   = vec4(albedo, retro > 0.5     ? 0.5
                           : foliage >= 0.0 ? 0.625 + 0.375 * clamp(foliage, 0.0, 1.0)
                                            : 0.25 * clamp(push.extra.z, 0.0, 1.0));
    outNormal   = vec4(N * 0.5 + 0.5, emissive);
```

[gbuffer.frag:164](../../shaders/gbuffer.frag)

```glsl
    float roadTag = push.material.w;
    if (roadTag > 0.5)
        roadTag = 0.55 + 0.45 * (push.extra.w > 0.0 ? rutAmount(fragUV.x * push.extra.w, fragUV.y * push.extra.w) : 0.0);
    outMaterial = vec4(push.material.x, roughness, push.material.y, roadTag);
```

[gbuffer.frag:193](../../shaders/gbuffer.frag)

```glsl
    outClearcoatFlake = vec4(octEncode(flakeNormal), clearcoatStrength, flakeMask);
```

- **Albedo A** packs one of three flags in one number: 0.5 = retroreflective road paint; 0.625-1.0 = foliage;
  0-0.25 = how wet the car surface is. The lighting pass tells them apart by range.
- **Normal RGB** is $N \cdot 0.5 + 0.5$, mapping $[-1,1]$ to $[0,1]$. **Normal A** is emissive strength, which can
  exceed 1. That needs a float format, which the normal image has (B14).
- **Material:** R = metalness from the push block, G = roughness, B = wettable (1 = rain can reach it, 0 = car),
  A = road tag (0 = not road; 0.55-1.0 = asphalt plus a wheel-rut amount).
- **Clearcoat+flake:** RG = flake normal squeezed into two numbers (octahedral encoding), B = lacquer strength,
  A = 1 where a metal flake sparkles.
- For the red car paint: `retro = 0`, the draw is "dry" so wettable B = 0, road tag A = 0.

### B14. The octahedral encoder

[oct.glsl:9](../../shaders/common/oct.glsl)

```glsl
vec2 octEncode(vec3 n) {
    n /= (abs(n.x) + abs(n.y) + abs(n.z));
    vec2 enc = n.z >= 0.0 ? n.xy : (1.0 - abs(n.yx)) * sign(n.xy);
    return enc * 0.5 + 0.5;
}
```

- Line 1: scale the vector so $|x|+|y|+|z| = 1$. It now lies on an octahedron (a diamond), not a sphere.
- Line 2: the top half is kept as is. The bottom half is folded outwards into the four corners of the square.
- Line 3: map $[-1,1]$ to $[0,1]$ so it fits a UNORM channel. Math in Part C.

### B15. The actual image formats

[PostProcessManager_Images.cpp:44](../../src/renderer/PostProcessManager/PostProcessManager_Images.cpp)

```cpp
        makeColorImage(m_renderExtent.width, m_renderExtent.height, VK_FORMAT_R8G8B8A8_UNORM, m_gbAlbedoImages[i],
                       m_gbAlbedoViews[i]);
        makeColorImage(m_renderExtent.width, m_renderExtent.height, VK_FORMAT_R16G16B16A16_SFLOAT, m_gbNormalImages[i],
                       m_gbNormalViews[i]);
        makeColorImage(m_renderExtent.width, m_renderExtent.height, VK_FORMAT_R8G8B8A8_UNORM, m_gbMaterialImages[i],
                       m_gbMaterialViews[i]);
        // Clearcoat + flake MRT (always-on) — see get_gbuffer_clearcoat_image.
        makeColorImage(m_renderExtent.width, m_renderExtent.height, VK_FORMAT_R8G8B8A8_UNORM, m_gbClearcoatImages[i],
                       m_gbClearcoatViews[i]);
```

[ResourceManager.cpp:137](../../src/renderer/ResourceManager/ResourceManager.cpp)

```cpp
VkFormat findDepthFormat(VkPhysicalDevice physicalDevice) {
    return findSupportedFormat(physicalDevice,
                               {VK_FORMAT_D32_SFLOAT, VK_FORMAT_D32_SFLOAT_S8_UINT, VK_FORMAT_D24_UNORM_S8_UINT},
                               VK_IMAGE_TILING_OPTIMAL, VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT);
}
```

- Albedo, material, clearcoat: 4 bytes per pixel each (8 bits per channel, $[0,1]$).
- Normal: 8 bytes per pixel (16-bit float per channel).
- Depth: the first supported of the three. `D32_SFLOAT` is listed first; on Apple GPUs it is supported, so Swish
  most likely gets it. The page assumes `D32_SFLOAT` (4 bytes). I did not run the app to confirm.
- These are created once per frame in flight (`PP_MAX_FRAMES = 2`), at the render extent.

### B16. Reverse-Z in the code

[Camera.cpp:151](../../src/scene/Camera/Camera.cpp)

```cpp
Mat4 Camera::get_projection_matrix_unjittered() const {
    // Reverse-Z: swapping near/far in glm::perspective (with GLM_FORCE_DEPTH_ZERO_TO_ONE)
    // maps near→1, far→0. Paired with a 0.0 depth clear + VK_COMPARE_OP_GREATER, this
    // spreads float depth precision almost uniformly across the huge near → kCameraFar range
    // range, killing the distant z-fighting flicker on the barriers. invProj-based
    // reconstructions auto-follow (true inverse); sky-depth tests flip to `< eps`.
    Mat4 proj = glm::perspective(glm::radians(m_fov), m_aspect, m_far, m_near);
    proj[1][1] *= -1.0f;  // Vulkan clip space Y is inverted vs OpenGL
    return proj;
}
```

And the compare op, [Pipeline.h:28](../../src/renderer/Pipeline/Pipeline.h):

```cpp
    VkCompareOp depthCompareOp   = VK_COMPARE_OP_GREATER;  // reverse-Z (near→1, far→0); shadow pass overrides to LESS
```

- Swish **does** use reverse-Z for the main camera: far and near are passed swapped, depth clears to 0, and the
  test is `GREATER`. The shadow map does not (it uses `LESS` and clears to 1).
- `GLM_FORCE_DEPTH_ZERO_TO_ONE` is set in [CMakeLists.txt](../../CMakeLists.txt) (line 206). It makes GLM output
  Vulkan's $[0,1]$ depth range.
- `proj[1][1] *= -1` flips Y, because Vulkan's screen Y points down.
- The main drive camera is set in [AppInit.cpp:325](../../src/core/App/AppInit.cpp): fov 65 degrees, near 10 WU
  (1 cm), far `RoadGeometry::kCameraFar` = 2,400,000 WU (2.4 km).

## Part C: Rigor

### C1. Coordinate spaces and the MVP chain

A point travels through five spaces. Each arrow is a matrix multiply or a fixed step.

$$
\underbrace{p_{\text{obj}}}_{\text{model}} \xrightarrow{M} p_{\text{world}} \xrightarrow{V} p_{\text{view}}
\xrightarrow{P} p_{\text{clip}} \xrightarrow{\div w} p_{\text{ndc}} \xrightarrow{\text{viewport}} p_{\text{window}}
$$

Points use homogeneous coordinates $(x,y,z,1)$. A $4\times4$ matrix can then hold rotation, scale **and**
translation, because the last column multiplies the 1:

$$
\begin{pmatrix} R & t \\ 0 & 1 \end{pmatrix}\begin{pmatrix} p \\ 1 \end{pmatrix} = \begin{pmatrix} Rp + t \\ 1 \end{pmatrix}.
$$

The view matrix is the inverse of the camera's placement. If the camera has rotation $R_c$ and position $c$:

$$
V = \begin{pmatrix} R_c^\top & -R_c^\top c \\ 0 & 1 \end{pmatrix}, \qquad V p_{\text{world}} = R_c^\top (p_{\text{world}} - c).
$$

Swish's shader computes $P \cdot \operatorname{rot}(V) \cdot (M' p)$ where $M'$ already has $c$ subtracted (B5).
Since $R_c^\top(p - c)$ is the same vector, this equals $P V M p$ exactly in real numbers.

**What this means:** the vertex shader is three matrix multiplies; Swish only reorders the subtraction so the
large numbers cancel on the CPU in double precision.

### C2. The perspective projection, from similar triangles

Use a right-handed view space: the camera looks down $-z$. A point at view depth $d = -z_v > 0$ is seen through
a screen at distance 1. By similar triangles, its image on that screen is at

$$
x_{\text{screen}} = \frac{x_v}{d}, \qquad y_{\text{screen}} = \frac{y_v}{d}.
$$

The visible half-height of that screen is $\tan(\theta/2)$, where $\theta$ is the vertical field of view. The
half-width is $a\tan(\theta/2)$, with $a$ the aspect ratio. Divide to map the visible window to $[-1,1]$:

$$
x_{\text{ndc}} = \frac{x_v}{d\, a \tan(\theta/2)}, \qquad y_{\text{ndc}} = \frac{y_v}{d\,\tan(\theta/2)}
\quad(\text{then } y \to -y \text{ for Vulkan}).
$$

A matrix cannot divide. So the matrix outputs the numerators and puts $d$ into $w$; the hardware divides later.
Write $s = 1/\tan(\theta/2)$. GLM's right-handed, zero-to-one `perspective(fovy, a, zN, zF)` is

$$
P(z_N, z_F) = \begin{pmatrix} s/a & 0 & 0 & 0 \\ 0 & s & 0 & 0 \\ 0 & 0 & \frac{z_F}{z_N - z_F} & -\frac{z_F z_N}{z_F - z_N} \\ 0 & 0 & -1 & 0 \end{pmatrix}.
$$

The bottom row gives $w_c = -z_v = d$. Swish calls it as $P(f, n)$ (swapped) and negates $s$ in row 2:

$$
P_{\text{Swish}} = \begin{pmatrix} s/a & 0 & 0 & 0 \\ 0 & -s & 0 & 0 \\ 0 & 0 & \frac{n}{f-n} & \frac{nf}{f-n} \\ 0 & 0 & -1 & 0 \end{pmatrix}.
$$

(Checked with SymPy against GLM's formula: $x_c/w_c = x_v/(d\,a\tan(\theta/2))$ and $y_c/w_c = -y_v/(d\tan(\theta/2))$.)

**What this means:** projection is "divide by distance"; the matrix only sets it up, and $w$ carries the distance.

### C3. Clip space, the divide, and NDC in Vulkan vs OpenGL

The vertex shader writes $(x_c, y_c, z_c, w_c)$ to `gl_Position`. The hardware then:

1. **Clips** against $-w_c \le x_c \le w_c$, $-w_c \le y_c \le w_c$, and (Vulkan) $0 \le z_c \le w_c$. Clipping
   happens before the divide, so points behind the camera ($w_c \le 0$) never get divided.
2. **Divides** by $w_c$: $p_{\text{ndc}} = (x_c, y_c, z_c)/w_c$.
3. **Maps** NDC to pixels with the viewport.

| | OpenGL (default) | Vulkan |
|---|---|---|
| $x_{\text{ndc}}$ | $[-1, 1]$, right is $+$ | $[-1, 1]$, right is $+$ |
| $y_{\text{ndc}}$ | $[-1, 1]$, **up** is $+$ | $[-1, 1]$, **down** is $+$ |
| $z_{\text{ndc}}$ | $[-1, 1]$ | $[0, 1]$ |

That is why Swish sets `GLM_FORCE_DEPTH_ZERO_TO_ONE` (for $z$) and flips `proj[1][1]` (for $y$).

**What this means:** clip space is "screen position times distance"; dividing by $w$ gives the real screen spot.

### C4. Why depth is non-linear, and why reverse-Z fixes it

From $P_{\text{Swish}}$, with $z_v = -d$:

$$
z_c = \frac{n}{f-n}(-d) + \frac{nf}{f-n} = \frac{n(f-d)}{f-n}, \qquad w_c = d,
\qquad \boxed{\ \text{depth}_{\text{rev}}(d) = \frac{n(f-d)}{d(f-n)}\ }.
$$

Check: $\text{depth}(n) = 1$, $\text{depth}(f) = 0$. The standard (non-reversed) mapping is

$$
\text{depth}_{\text{std}}(d) = \frac{f(d-n)}{d(f-n)} = \frac{f}{f-n}\left(1 - \frac{n}{d}\right).
$$

Both are affine in $1/d$. They must be: depth is interpolated linearly in screen space (C5), and only $1/d$ is
linear in screen space. So depth crowds near the camera: half of the whole range is used before $d = 2n$.

**Precision.** A stored depth value can only change in steps of $\varepsilon$ (one unit in the last place). The
smallest distance step at depth $d$ is

$$
\Delta d \approx \frac{\varepsilon(\text{depth})}{\left|\,\mathrm{d}\,\text{depth}/\mathrm{d}d\,\right|},
\qquad \left|\frac{\mathrm{d}\,\text{depth}}{\mathrm{d}d}\right| = \frac{nf}{(f-n)\,d^2}.
$$

The slope falls like $1/d^2$. With the standard mapping, depth values near the far end sit just below 1.0. A
float32 near 1.0 has $\varepsilon = 2^{-24} \approx 6\times10^{-8}$, the same as a 24-bit UNORM. With reverse-Z,
far depths sit near **0**. Floats are dense near 0: $\varepsilon$ shrinks with the value. The two $1/d$-type
effects roughly cancel. Computed for Swish's main camera, $n = 10$ WU, $f = 2.4\times10^6$ WU:

| View distance | Standard, float32 step | Standard, 24-bit UNORM step | Reverse-Z, float32 step |
|---|---|---|---|
| 1 m | 0.006 mm | 0.006 mm | 0.0001 mm |
| 10 m | 0.6 mm | 0.6 mm | 0.001 mm |
| 100 m | 6 cm | 6 cm | 0.007 mm |
| 1 km | 6 m | 6 m | 0.05 mm |
| 2 km | 24 m | 24 m | 0.02 mm |

With standard depth, two barriers 3 m apart at 1 km land in the same depth value: they flicker (z-fighting).
With reverse-Z the step stays a tiny fraction of the distance at every range (the table's ideal values ignore
rounding inside the matrix multiply itself, which adds error of roughly $10^{-7} d$; still far below any
geometry gap).

**What this means:** depth stores $1/\text{distance}$, which wastes precision far away; flipping it so far = 0
lets the float's own fine spacing near 0 pay that back.

### C5. Perspective-correct interpolation

The rasteriser blends corner values across the triangle. Blending in screen space is wrong for 3D surfaces.
Take one edge from clip point 0 to clip point 1, with parameter $t$ along the **3D** edge:

$$
x(t) = (1-t)x_0 + t x_1, \quad w(t) = (1-t)w_0 + t w_1, \quad s(t) = \frac{x(t)}{w(t)}.
$$

The rasteriser walks in **screen** space with parameter $u$: $s = (1-u)\frac{x_0}{w_0} + u\frac{x_1}{w_1}$.
Setting the two equal and solving gives

$$
t = \frac{u\,w_0}{(1-u)w_1 + u\,w_0}.
$$

Substitute into $a(t) = (1-t)a_0 + t a_1$ for any attribute $a$:

$$
a = \frac{(1-u)\frac{a_0}{w_0} + u\frac{a_1}{w_1}}{(1-u)\frac{1}{w_0} + u\frac{1}{w_1}}.
$$

So $a/w$ and $1/w$ are linear in screen space. The hardware interpolates both and divides per pixel. (Checked with
SymPy.) Example: halfway on screen between a corner at $w=1$ with $a=0$ and a corner at $w=3$ with $a=1$, the
correct value is $a = 1/4$, not $1/2$. The near corner covers more screen.

**What this means:** textures do not swim on a road that recedes, because the GPU blends "value over distance"
and "one over distance", then divides.

### C6. Normals need the inverse transpose

A tangent $t$ lies in the surface; the normal satisfies $n^\top t = 0$. After the model matrix (upper $3\times3$
part $A$) the tangent becomes $At$. We want a matrix $G$ with $(Gn)^\top(At) = 0$ for every such pair:

$$
(Gn)^\top (At) = n^\top G^\top A\, t = 0 \quad\Longleftarrow\quad G^\top A = I \quad\Longleftrightarrow\quad G = (A^{-1})^\top.
$$

Example: scale $x$ by 2. Tangent $(1,-1,0)$ with normal $(1,1,0)$. Using $A$: $(2,1,0)\cdot(2,-1,0) = 3 \neq 0$,
broken. Using $(A^{-1})^\top$: $(0.5,1,0)\cdot(2,-1,0) = 0$, correct. For pure rotation, $(A^{-1})^\top = A$.

**What this means:** if the car is ever stretched unevenly, normals stay perpendicular only with the inverse
transpose, which is line 33 of `basic.vert`.

### C7. TBN is a change of basis

A normal map stores a direction $m = (m_x, m_y, m_z)$ in **tangent space**: $x$ along the texture's $u$, $y$
along $v$, $z$ straight out of the surface. In world space those axes are $T$, $B$, $N$. Any vector equals its
coordinates times the basis vectors:

$$
n_{\text{world}} = m_x T + m_y B + m_z N = \begin{pmatrix} | & | & | \\ T & B & N \\ | & | & | \end{pmatrix} m = \text{TBN}\; m.
$$

Gram-Schmidt (line 36) makes $T \perp N$: $T' = \frac{T - (T\cdot N)N}{\lVert T - (T\cdot N)N\rVert}$. Then
$B = (N \times T')\,\sigma$ with $\sigma = \pm1$ from `tangent.w`. With orthonormal columns, TBN is a rotation
(or a reflection when $\sigma = -1$), so it keeps lengths. A flat texel $m = (0,0,1)$ gives back exactly $N$.

**What this means:** the normal map is "tilt relative to this spot of surface", and TBN turns that local tilt into a
world direction.

### C8. Normal storage: what Swish actually does

**Main normal (G1, `R16G16B16A16_SFLOAT`).** Swish stores $N \cdot 0.5 + 0.5$ in RGB and decodes with $2x - 1$
in `lighting.frag` (line 368). This shift is needed for UNORM images. A float image can hold negatives, so here it
is a carried-over convention, not a requirement. Half-float has 10 mantissa bits; in $[0.5, 1)$ its step is
$2^{-11}$. Measured worst-case angle error over 2 million random unit vectors: **0.048 degrees**. Three channels
are spent on a 2-degree-of-freedom quantity; the fourth carries emissive.

**Flake normal (G3, octahedral, 2 x 8 bits).** A unit vector has only two degrees of freedom. Project onto the
octahedron $|x|+|y|+|z| = 1$:

$$
\hat n = \frac{n}{|n_x| + |n_y| + |n_z|}.
$$

The upper half ($\hat n_z \ge 0$) projects straight down onto the square $|x|+|y| \le 1$ as $(\hat n_x, \hat n_y)$.
The lower half is folded into the four outer triangles of $[-1,1]^2$:

$$
e = \begin{cases} (\hat n_x,\ \hat n_y) & \hat n_z \ge 0 \\ \big((1-|\hat n_y|)\operatorname{sgn}\hat n_x,\ (1-|\hat n_x|)\operatorname{sgn}\hat n_y\big) & \hat n_z < 0 \end{cases}
\qquad \text{stored} = 0.5\,e + 0.5.
$$

Decoding (in `oct.glsl`) rebuilds $z = 1 - |e_x| - |e_y|$; if $z < 0$ it unfolds $x, y$ by $t = -z$, then
normalises. Measured with Swish's exact encode/decode: the float round trip is exact to $2\times10^{-6}$ degrees;
after rounding to 8 bits per channel, worst case **0.94 degrees**, mean **0.34 degrees**. (Plain 8-bit XYZ, which
uses 3 channels, gives 0.39 degrees worst case.) Clear value $(0.5, 0.5)$ decodes to $(0,0,1)$.

**What this means:** octahedral encoding fits a direction in two bytes with under one degree of error, good enough
for a flake glint; the main normal gets a full 16-bit float for smooth highlights.

### C9. G-buffer memory and bandwidth at 2560 x 1440

$2560 \times 1440 = 3\,686\,400$ pixels.

| Image | Format | Bytes / pixel | Size |
|---|---|---|---|
| G0 albedo | `R8G8B8A8_UNORM` | 4 | 14.7 MB |
| G1 normal | `R16G16B16A16_SFLOAT` | 8 | 29.5 MB |
| G2 material | `R8G8B8A8_UNORM` | 4 | 14.7 MB |
| G3 clearcoat+flake | `R8G8B8A8_UNORM` | 4 | 14.7 MB |
| Depth | `D32_SFLOAT` (assumed, see B15) | 4 | 14.7 MB |
| **Total** | | **24** | **88.5 MB (84.4 MiB)** |

$$
3\,686\,400 \times 24\ \text{B} = 88\,473\,600\ \text{B}.
$$

Swish keeps two copies (`PP_MAX_FRAMES = 2`): **177 MB**. Minimum traffic per frame is one write plus one read
of every byte. At 60 fps:

$$
88.47\ \text{MB} \times 2 \times 60\ \text{s}^{-1} \approx 10.6\ \text{GB/s}.
$$

That is a floor. Overdraw writes some pixels several times. SSAO and SSR read depth and normals again. Tile-based
GPUs (Apple) may keep some of it on chip, and lossless framebuffer compression can shrink it. The normal image is
a third of the total. Packing it as octahedral 2 x 16-bit plus emissive elsewhere would save 4 bytes per pixel.

**What this means:** the G-buffer is about 88 MB per frame at 1440p, and bandwidth, not maths, is its main cost.

### C10. Index buffers, with numbers

A closed triangle mesh has roughly twice as many triangles as vertices ($T \approx 2V$, from Euler's formula
$V - E + F = 2$ with $E = 3F/2$). Take $T = 100\,000$ triangles, so $V \approx 50\,000$, and a 48-byte vertex:

$$
\text{no indices: } 3T \times 48 = 14.4\ \text{MB}, \qquad
\text{indexed: } V \times 48 + 3T \times 4 = 2.4 + 1.2 = 3.6\ \text{MB}.
$$

That saves **75 percent**. A second win: the GPU can reuse a vertex shader result for a repeated index (the
post-transform cache), so many shared corners are transformed once instead of six times.

**What this means:** each corner is stored and shaded about once, and triangles become cheap 12-byte lists of
three numbers.

## Part D: Intuition, derived

1. **Suppose we lit each triangle as we drew it (forward shading).** Hidden triangles get lit, then painted over.
   With $L$ lights and overdraw $k$, the cost is about $k \times L$ per pixel. **So** record facts first and light
   once per pixel: the G-buffer.
2. **Suppose we had no depth buffer.** Draw order decides visibility. Sorting thousands of triangles every frame is
   slow and fails for triangles that cross. **So** keep one "closest so far" number per pixel and let hardware
   compare: the depth test.
3. **Suppose we did the full $P \cdot V \cdot M \cdot p$ in float32 at 4.2 million WU.** A float there has a step
   of 0.5 WU. Subtracting two such numbers loses the small details: the steering wheel wobbles. **So** subtract
   the camera position in double on the CPU first, and only send small numbers to the GPU (B5, B9).
4. **Suppose we used standard depth with a 2.4 km far plane.** At 1 km the depth step is about 6 m; barriers
   flicker. Moving the near plane out would cut the car's interior. **So** reverse the depth range and use float
   depth: the step at 1 km drops to under a millimetre (C4).
5. **Suppose we stored a world normal in three 8-bit channels.** It wastes a byte, because a direction has only
   two degrees of freedom. **So** for the flake normal, fold the sphere onto a square: octahedral encoding (C8).

## Check yourself

Write your guess first, then open the answer.

1. A vertex has position, normal, UV and tangent. Where are those bytes on the GPU, and what tells the GPU how to
   split them into the four `in` variables?

> [!success]- Answer
> In one device-local `VkBuffer` (the vertex buffer), 48 bytes per vertex, bound at binding 0. The pipeline's
> vertex input state, built from `Vertex::getBindingDescription` (stride 48) and `getAttributeDescriptions`
> (location, format, offset for each of the four), tells the GPU how to cut the bytes.

2. What does `basic.vert` write to `gl_Position`, and which matrices does it multiply? Where do those matrices come
   from (push constant or uniform buffer)?

> [!success]- Answer
> `camera.proj * mat4(mat3(camera.view)) * (push.model * vec4(inPosition, 1))`: a clip-space position. The model
> matrix (already camera-relative) is a push constant. View and projection come from the camera uniform buffer
> (set 0, binding 0).

3. What is an **index buffer**, and why draw with `vkCmdDrawIndexed` instead of repeating vertices?

> [!success]- Answer
> A buffer of `uint32` numbers; each 3 pick the corners of one triangle. Shared corners are stored once (about 75
> percent less memory for a typical closed mesh) and their vertex shader result can be reused from the
> post-transform cache.

4. The fragment shader writes four colours at once (`outAlbedo`, `outNormal`, `outMaterial`, `outClearcoatFlake`).
   What is each one for? Which channel holds roughness? Metallic?

> [!success]- Answer
> Albedo = base colour (+ a flag in A). Normal = world normal (+ emissive in A). Material = R metallic,
> **G roughness**, B wettable, A road tag. Clearcoat+flake = RG flake normal, B clearcoat strength, A flake mask.
> Metallic is `outMaterial.r`.

5. Why does the normal need encoding before it is stored, and what format is the normal image?

> [!success]- Answer
> Normal components are in $[-1,1]$; UNORM images hold only $[0,1]$, hence $N \cdot 0.5 + 0.5$ (and octahedral for
> the flake normal, to fit two 8-bit channels). The main normal image is `R16G16B16A16_SFLOAT`, which could hold
> negatives; the shift is a kept convention there.

6. Depth is not written by `gbuffer.frag`. Who writes it?

> [!success]- Answer
> Fixed-function hardware. The rasteriser interpolates $z_{\text{ndc}}$ per fragment; the depth test
> (`GREATER`, depth write on, from `PipelineConfig`) stores it in the depth attachment if it passes.

7. After this pass, what does the lighting pass know about a pixel, and what has been thrown away?

> [!success]- Answer
> It knows albedo, normal, metalness, roughness, wettable, road tag, clearcoat, flake, flags, emissive and depth
> (from which it rebuilds position with the inverse projection). Lost: everything behind the nearest surface
> (so no transparency here), which object or triangle it came from, UVs, the vertex normal before normal mapping,
> and anything below 8-bit precision in the RGBA8 images.

8. A corner is at view depth $d = 20$ m with $n = 10$ WU and $f = 2.4$ km. What depth value is stored with
   reverse-Z? Is it closer to 0 or 1?

> [!success]- Answer
> $d = 20\,000$ WU. $\text{depth} = \frac{n(f-d)}{d(f-n)} = \frac{10(2\,400\,000 - 20\,000)}{20\,000 \times 2\,399\,990} \approx 4.96\times10^{-4}$.
> Very close to 0: almost all the scene lives near 0, where floats are densest.

9. You swap `GREATER` back to `LESS` but keep the reverse-Z matrix and the 0.0 clear. What do you see?

> [!success]- Answer
> Nothing of the scene. Every fragment has depth $> 0$, and `LESS` against the cleared 0 always fails. The
> G-buffer keeps its clear values and depth stays 0, so the lighting pass treats every pixel as sky.

10. A texture is mapped mirrored on the left door, so `tangent.w = -1` there. What breaks if `basic.vert` ignored
    `inTangent.w`?

> [!success]- Answer
> $B$ would point the wrong way on the mirrored side. Normal-map bumps along $v$ would flip: dents look like
> bumps under the sun on one door only.

11. The car mesh is scaled 2x along its length only. Which line of `basic.vert` keeps its lighting correct?

> [!success]- Answer
> Line 33, `transpose(inverse(push.model))`. Using `push.model` directly would tilt normals off perpendicular
> (C6). The `normalize` calls fix the length, not the direction.

12. Why is the G-buffer cleared to normal $(0.5, 0.5, 1.0)$ and not $(0,0,0)$?

> [!success]- Answer
> $(0.5, 0.5, 1.0)$ decodes to the valid unit vector $(0,0,1)$. $(0,0,0)$ decodes to $(-1,-1,-1)$, which is not
> unit length; `normalize` would turn it into an arbitrary diagonal direction. A valid default keeps any pixel that
> nothing covered well-defined.

## Draw it

One triangle's journey: vertex buffer, vertex shader (with the matrices), rasteriser, fragment shader, four
G-buffer images plus depth. Label each G-buffer image with what its R, G, B and A mean.

Add two small extra drawings:

- The view frustum from the side, with near at 1 cm and far at 2.4 km, and a curve of reverse-Z depth against
  distance.
- The octahedron unfolded onto a square, showing where the lower half folds.

## Explain it (out loud, code closed)

- "A pixel of the red car paint, after the G-buffer pass, is stored as ..." (name every value and which image).
- What is clip space, and why does the GPU divide by `w`?
- Why does Swish subtract the camera position on the CPU, in double, before the vertex shader runs?
- Why is depth stored as roughly $1/d$, and what does reverse-Z change?

> [!question] Interview nugget: Graphics programmer
> "Your G-buffer is four RGBA images at 1440p. Estimate its size in megabytes and the bandwidth to write and read it
> at 60 fps. Which channel would you pack tighter first?"

> [!question] Interview nugget: GPU driver / graphics
> "Why is interpolated depth linear in screen space but texture coordinates are not? What does the hardware
> interpolate instead?"

## Guided references

Read in this order. Each item names the section and the question it answers.

1. **LearnOpenGL, [Coordinate systems](https://learnopengl.com/Getting-started/Coordinate-Systems).** Read the whole
   page. Answers: what model, view, projection and clip space are, with pictures. Ignore the OpenGL $z \in [-1,1]$
   detail; Vulkan uses $[0,1]$.
2. **[Khronos Vulkan tutorial](https://docs.vulkan.org/tutorial/latest/00_Introduction.html), "Vertex buffers"
   chapters (vertex input description, index buffer).** Answers: how `VkVertexInputBindingDescription` and
   `VkVertexInputAttributeDescription` map bytes to shader locations, and how `vkCmdDrawIndexed` works. Compare
   with `Vertex.h`.
3. **[vkguide.dev](https://vkguide.dev/), the chapters on meshes and depth testing.** Answers: the same ideas in a
   modern Vulkan 1.3 style, closer to how Swish records.
4. **Fabian Giesen, [A trip through the graphics pipeline](https://fgiesen.wordpress.com/2011/07/09/a-trip-through-the-graphics-pipeline-2011-index/),
   parts on vertex processing, primitive assembly and rasterisation, and depth.** Answers: what the hardware does
   between `gl_Position` and the fragment shader, including clipping and the post-transform cache.
5. **NVIDIA, [Life of a triangle](https://developer.nvidia.com/content/life-triangle-nvidias-logical-pipeline).**
   Answers: the same journey from one vendor's view. Short.
6. **LearnOpenGL, [Normal mapping](https://learnopengl.com/Advanced-Lighting/Normal-Mapping).** Read "Tangent space"
   and the TBN part. Answers: where T and B come from and why the matrix is a change of basis.
7. **LearnOpenGL, [Deferred shading](https://learnopengl.com/Advanced-Lighting/Deferred-Shading), the G-buffer
   section.** Answers: why deferred, what goes in the G-buffer, and its costs (transparency, bandwidth).
8. **[Scratchapixel](https://www.scratchapixel.com/), the lessons on the perspective projection matrix and on
   rasterisation (perspective-correct interpolation).** Answers: the full derivations of C2 and C5, step by step.
9. **[Vulkan spec](https://docs.vulkan.org/spec/latest/index.html), chapters "Fixed-Function Vertex
   Post-Processing" (clipping, divide, viewport) and "Fragment Operations" (depth test).** Answers: the exact
   rules: clip volume $0 \le z_c \le w_c$, $y$ down. Look things up; do not read it start to end.
10. **[Filament PBR document](https://google.github.io/filament/Filament.html), sections on the standard material
    model and clear coat.** Answers: what metallic, roughness and clearcoat mean physically, so you know why the
    G-buffer carries them. This leads into P6.
11. **[Real-Time Rendering, 4th ed.](https://www.realtimerendering.com/), chapter 4 (transforms, including normal
    transforms and projections) and chapter 20 ("Efficient Shading", which covers deferred shading).** Answers: the textbook version of C1, C2, C6
    and the G-buffer design trade-offs, including normal encodings.
12. **[GPUOpen](https://gpuopen.com/learn/rdna-performance-guide/), RDNA performance guide, the render-target and
    bandwidth parts.** Answers: why G-buffer bandwidth matters and how real GPUs compress render targets.

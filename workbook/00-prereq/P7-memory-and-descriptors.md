# P7. Memory and descriptors

> **Largely AI-generated (Claude), 2026-12-05.** Written from reading the code on that date. Every snippet was
> copied from the repo and every number below was checked by computation. Line numbers drift; search for the
> function name if one is off. Back to [00 prereq](README.md).

**How to read this page:** read Part A (plain words) and Part B (the code walk) first. Part C (rigor) and Part D
(intuition) can wait for a second pass.

**Goal:** follow one value, the camera's view matrix, from a C++ struct to a line of GLSL that reads it. That
path (buffer, memory, descriptor set, binding) is how every piece of data reaches every shader.

## Read first

- [ ] [Vulkan guide: mapping data to shaders](https://docs.vulkan.org/guide/latest/mapping_data_to_shaders.html). The key page.
- [ ] [Vulkan guide: push constants](https://docs.vulkan.org/guide/latest/push_constants.html).
- [ ] [VMA documentation](https://gpuopen-librariesandsdks.github.io/VulkanMemoryAllocator/html/), "Quick start" and "Choosing memory type".
- [ ] Swish's own [docs/vma-memory.md](../../docs/vma-memory.md) and [docs/data-types.md](../../docs/data-types.md).
- [ ] cppreference, [alignas](https://en.cppreference.com/w/cpp/language/alignas). You need it for question 5.

## Then read the code

1. `GpuBuffer`, [GpuResource.h:18](../../src/renderer/GpuResource/GpuResource.h). How a buffer is created with VMA
   (line 24) and freed by the destructor (RAII).
2. `CameraUniforms::init`, [CameraUniforms.cpp:17](../../src/renderer/CameraUniforms/CameraUniforms.cpp). How many
   camera buffers are made, and why that number.
3. `CameraUniforms::update`, line 43. The `memcpy` at line 53 is the moment the CPU writes the GPU's data.
4. The matching GLSL struct, [shaders/common/camera.glsl](../../shaders/common/camera.glsl), and the set and
   binding numbers in [shaders/common/bindings.glsl](../../shaders/common/bindings.glsl) and
   [src/renderer/Bindings.h](../../src/renderer/Bindings.h).
5. Where the descriptor set is bound before a draw: search `get_set(c.frameIndex)` in
   [LightingPass.cpp](../../src/renderer/Passes/LightingPass.cpp).

---

## Part A: In plain words (layman)

### The kitchen whiteboard

Think of a restaurant. The **manager** (the CPU) decides what to cook. The **cook** (the GPU) does the cooking.
They work in different rooms and never talk directly.

The manager writes the day's facts on a **whiteboard**: where the diners sit, where the sun is, how wet the street
is. The cook glances at the whiteboard while cooking. In Swish the "facts" are the camera's position and its two
matrices, the sun, and the weather.

The whiteboard is a **buffer**. The wall space it hangs on is **memory**. The act of writing on it is one
`memcpy`.

### Problem 1: which whiteboard?

The kitchen has many whiteboards: one for the camera, one for the lamps, one for the tunable sliders. The cook's
recipe says "look at board 0, slot 0". Someone must pin a label that says "board 0, slot 0 is *this* whiteboard".

That label is a **descriptor**. A group of labels pinned together is a **descriptor set**. The printed form that
says "a set has a camera slot and a lamps slot" is the **descriptor set layout**. The drawer the labels come from
is the **descriptor pool**.

Without the labels, the cook would not know which board to read. The recipe (shader) only knows numbers.

### Problem 2: the boxes must line up

The manager writes on a printed form with boxes. The cook reads the same form. If the manager writes the sun in
box 9 but the cook reads box 10, the cook reads nonsense. Nothing crashes. The picture is just wrong.

So the C++ struct and the GLSL block must agree on where every value sits, to the byte. The GPU's rule for where
boxes go is called **std140**. Its one surprise: a 3-number value (`vec3`) wants a 4-number box. Swish avoids the
surprise by only using 4-number values (`Vec4`) and 4x4 matrices (`Mat4`).

### Problem 3: do not write while the cook is reading

The cook is slow. When the manager plans tomorrow, the cook may still be cooking today's meal from the board. If
the manager wipes the board now, today's meal comes out half old, half new. In a picture this shows as shaking or
tearing that you cannot reproduce.

The fix: **two whiteboards**. The manager writes on board B while the cook reads board A. Next day they swap. The
manager also waits for a "done" bell (the fence from P3) before touching a board again. Swish has two frames in
flight, so it has two camera boards.

### Problem 4: small notes go by hand

Some facts change for every dish, and they are tiny. Pinning a whole new whiteboard for each dish is slow. So the
manager hands the cook a **sticky note** with the order. That is a **push constant**. It is fast but small: the
standard only promises room for 128 bytes, which is two 4x4 matrices.

### The whole journey

```mermaid
graph LR
    A["Camera (C++ object)"] --> B["CameraUBO struct (400 bytes)"]
    B --> C["memcpy (every frame)"]
    C --> D["GpuBuffer for frame slot 0 or 1"]
    D --> E["descriptor set 0, binding 0 (written once at startup)"]
    E --> F["vkCmdBindDescriptorSets (every frame)"]
    F --> G["camera.glsl block"]
    G --> H["lighting.frag reads camera.view"]
```

What happens once and what happens every frame:

```mermaid
sequenceDiagram
    participant CPU as CPU (manager)
    participant Mem as Mapped buffer (whiteboard)
    participant GPU as GPU (cook)
    Note over CPU,GPU: Startup, once
    CPU->>Mem: create 2 buffers, map them forever
    CPU->>CPU: create layout, pool, 2 sets, point set i at buffer i
    Note over CPU,GPU: Every frame N (slot k = N mod 2)
    CPU->>CPU: wait on fence k (frame N-2 is done)
    CPU->>Mem: memcpy CameraUBO into buffer k
    CPU->>GPU: record: bind set k, draw, then vkQueueSubmit
    GPU->>Mem: shader reads camera.view from buffer k
```

What goes wrong without each piece:

| Without | What breaks |
|---|---|
| a buffer | the GPU has nowhere to read the data from |
| a descriptor set | the shader's `set = 0, binding = 0` points at nothing |
| matching layout (std140) | values land in the wrong place; the image is wrong, no error |
| one buffer per frame in flight | the CPU overwrites data the GPU is still reading |
| persistent mapping | a map and unmap call every frame, for no gain |

---

## Words you need

| Term | Plain meaning | Precise meaning |
|---|---|---|
| Buffer (`VkBuffer`) | a whiteboard | a handle to a linear byte range, with usage flags; it owns no memory itself |
| Device memory (`VkDeviceMemory`) | wall space for whiteboards | an allocation from one memory type of one heap |
| VMA | the building manager who hands out wall space | a library that sub-allocates big `VkDeviceMemory` blocks and binds buffers to them |
| Memory heap | a room | a physical pool of memory (VRAM, or system RAM), listed by `vkGetPhysicalDeviceMemoryProperties` |
| Memory type | a kind of wall in a room | a heap index plus property flags (`DEVICE_LOCAL`, `HOST_VISIBLE`, ...) |
| Mapped pointer | a window from the manager's room to the whiteboard | a CPU address, from `vkMapMemory`, that aliases device memory |
| UBO | the camera's whiteboard | a buffer bound as `VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER`, read-only in shaders |
| std140 | the rule for where boxes go on the form | the GLSL standard uniform block layout (base alignment and stride rules) |
| Descriptor | one label | an opaque record that tells the GPU where one resource is |
| Descriptor set layout | the printed form | the type: binding number, descriptor type, count and shader stages for each slot |
| Descriptor set | a filled-in form | an instance of a layout, allocated from a pool and filled by `vkUpdateDescriptorSets` |
| Descriptor pool | the drawer of blank forms | an allocator with fixed capacity (`maxSets`, counts per descriptor type) |
| Pipeline layout | the recipe's list of forms it needs | the ordered set layouts plus push-constant ranges a pipeline uses |
| Push constant | a sticky note | a small block of bytes written into the command buffer by `vkCmdPushConstants` |
| Frame in flight | a meal still cooking | a submitted frame whose fence has not signalled yet |

---

## Part B: Guided code walk

Follow the view matrix in the order the data travels. Open each file beside this page.

### B1. The struct both sides agree on

[SceneTypes.h:78](../../src/scene/SceneTypes.h)

```cpp
static constexpr uint32_t NUM_CASCADES = 3;

struct CameraUBO {
    Mat4 view;
    Mat4 proj;
    Vec4 camPos;    // xyz = camera world position, w = wetness (set_wetness)
    Vec4 sunDir;    // xyz = normalized sun direction, w = sun illuminance (lux)
    Vec4 sunColor;  // rgb = sun tint, a = ambient gain
    Vec4
        weather;  // x = clarity (0 overcast .. 1 clear day), y = sky scale (cd/m²), z = pre-exposure, w = metres per WU

    Mat4 cascadeViewProj[NUM_CASCADES];
    Vec4 cascadeSplits;
};
```

- Every member is a `Mat4` (64 bytes) or a `Vec4` (16 bytes). There is no `Vec3` and no lone `float`.
- That choice makes the C++ layout equal the std140 layout with zero padding. Part C proves it.
- `camPos.w` is not a position. It carries wetness. Spare `w` lanes are reused, and the comment says which.
- `view` is first, so it sits at byte 0. `proj` follows at byte 64.
- There is no `static_assert` on `sizeof(CameraUBO)`. I compiled the struct: it is 400 bytes (Part C).

### B2. The GLSL side of the same struct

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

- `uniform CameraUBO { ... }` is a uniform block. Vulkan GLSL defaults uniform blocks to std140.
- Same names, same order, same types as the C++ struct. The order is what matters; names are for humans.
- The `#if` lines let a shader read only a **prefix** of the struct. A shader that reads less still sees the
  first bytes in the same place, so that is safe.
- `} camera;` names the block instance. Shaders write `camera.view`.

### B3. The numbers 0 and 0 come from one file

[bindings.glsl:8](../../shaders/common/bindings.glsl)

```c
/* set 0: per-frame camera + lights (geometry / lighting passes) */
#define SET_CAMERA 0
#define BIND_CAMERA 0
#define BIND_LIGHTS 1
```

[Bindings.h:22](../../src/renderer/Bindings.h)

```cpp
inline constexpr uint32_t kSetCamera  = SET_CAMERA;
inline constexpr uint32_t kBindCamera = BIND_CAMERA;
inline constexpr uint32_t kBindLights = BIND_LIGHTS;
```

- The GLSL file is plain `#define` lines, so C++ can `#include` it too (Bindings.h line 19).
- C++ and GLSL therefore cannot disagree on "set 0, binding 0". One source of truth.
- Note: `CameraUniforms::createLayout` (B6) still types the literals `0` and `1`, not `kBindCamera`. They agree today.

### B4. How a buffer is made: the VMA flags

[GpuResource.h:128](../../src/renderer/GpuResource/GpuResource.h)

```cpp
inline GpuBuffer hostVisibleBuffer(VmaAllocator allocator, VkDeviceSize size, VkBufferUsageFlags usage) {
    VkBufferCreateInfo bi{};
    bi.sType       = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    bi.size        = size;
    bi.usage       = usage;
    bi.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    VmaAllocationCreateInfo ai{};
    ai.usage = VMA_MEMORY_USAGE_AUTO;
    ai.flags = VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT | VMA_ALLOCATION_CREATE_MAPPED_BIT;
    return GpuBuffer(allocator, bi, ai);
}
```

- `bi` describes the buffer: its size and what it is for (`UNIFORM_BUFFER_BIT` for the camera).
- `EXCLUSIVE`: one queue family owns it. Swish draws on one graphics queue.
- `ai` describes the memory. It does not name a Vulkan memory type. It states needs, and VMA picks.
- `VMA_MEMORY_USAGE_AUTO`: let VMA choose from the buffer usage and the flags.
- `HOST_ACCESS_SEQUENTIAL_WRITE`: "the CPU will write this in order and never read it back". VMA must pick a
  `HOST_VISIBLE` type. It may pick an uncached, write-combined one, which is fast for `memcpy`.
- `MAPPED_BIT`: map it once now and keep the pointer forever. That is **persistent mapping**.
- Neither flag asks for `HOST_COHERENT`. Part C explains why that matters.

### B5. The RAII wrapper around that allocation

[GpuResource.h:22](../../src/renderer/GpuResource/GpuResource.h)

```cpp
    GpuBuffer(VmaAllocator allocator, const VkBufferCreateInfo& bufferInfo, const VmaAllocationCreateInfo& allocInfo)
        : m_allocator(allocator) {
        vmaCreateBuffer(m_allocator, &bufferInfo, &allocInfo, &m_buffer, &m_allocation, &m_info);
    }

    ~GpuBuffer() { reset(); }
```

[GpuResource.h:43](../../src/renderer/GpuResource/GpuResource.h)

```cpp
    void*    mapped() const { return m_info.pMappedData; }
    explicit operator bool() const { return m_buffer != VK_NULL_HANDLE; }

    void reset() {
        if (m_buffer != VK_NULL_HANDLE) vmaDestroyBuffer(m_allocator, m_buffer, m_allocation);
        m_buffer     = VK_NULL_HANDLE;
        m_allocation = nullptr;
        m_info       = {};
    }
```

- `vmaCreateBuffer` does three Vulkan jobs in one call: create the `VkBuffer`, find or carve memory, bind them.
- `m_info.pMappedData` is the persistent CPU pointer, filled because of `MAPPED_BIT`.
- The destructor calls `reset()`, which calls `vmaDestroyBuffer`. That frees the buffer and its sub-allocation.
- Copying is deleted (lines 37-38); moving is allowed. One owner per GPU buffer, so no double free.
- The return value of `vmaCreateBuffer` is not checked. A failed allocation leaves `m_buffer` null.

### B6. Startup: the layout (the type)

[CameraUniforms.cpp:129](../../src/renderer/CameraUniforms/CameraUniforms.cpp)

```cpp
void CameraUniforms::createLayout(VkDevice device) {
    std::array<VkDescriptorSetLayoutBinding, 2> bindings{};
    bindings[0].binding         = 0;
    bindings[0].descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    bindings[0].descriptorCount = 1;
    bindings[0].stageFlags      = VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT;

    bindings[1].binding         = 1;
    bindings[1].descriptorType  = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER;
    bindings[1].descriptorCount = 1;
    bindings[1].stageFlags      = VK_SHADER_STAGE_FRAGMENT_BIT;
```

- The layout says "slot 0 holds one uniform buffer, seen by vertex and fragment shaders".
- Slot 1 is the lights UBO, fragment only.
- No buffer is named here. A layout is a shape, like a C++ `struct` declaration.

### B7. Startup: the buffers, one per frame in flight

[CameraUniforms.cpp:148](../../src/renderer/CameraUniforms/CameraUniforms.cpp)

```cpp
void CameraUniforms::createBuffers(VmaAllocator allocator) {
    m_cameraBuffers.resize(m_frames);
    m_lightsBuffers.resize(m_frames);

    const VkDeviceSize cameraSize = sizeof(CameraUBO);
    const VkDeviceSize lightsSize = sizeof(LightsUBO);

    for (uint32_t i = 0; i < m_frames; i++) {
        // Host-visible + persistently mapped (VMA) — write via .mapped().
        m_cameraBuffers[i] = gpu::hostVisibleBuffer(allocator, cameraSize, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT);
        m_lightsBuffers[i] = gpu::hostVisibleBuffer(allocator, lightsSize, VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT);
    }
}
```

- `m_frames` is `framesInFlight`, passed to `init` (line 20). It is `MAX_FRAMES_IN_FLIGHT = 2`
  ([RendererConfig.h:13](../../src/renderer/RendererConfig.h)).
- So there are 2 camera buffers of 400 bytes and 2 lights buffers of 4688 bytes.
- The buffer size is `sizeof` the C++ struct. If the struct grows, the buffer grows with it.

### B8. Startup: the pool, the sets, and pointing each set at its buffer

[CameraUniforms.cpp:162](../../src/renderer/CameraUniforms/CameraUniforms.cpp)

```cpp
void CameraUniforms::createDescriptors(VkDevice device) {
    m_pool =
        vkx::make_pool(device, {.maxSets = m_frames, .uniformBuffers = m_frames * 2});  // camera + lights per frame

    m_sets.resize(m_frames);
    vkx::allocate_sets(device, m_pool, m_setLayout, m_sets);

    for (uint32_t i = 0; i < m_frames; i++) {
        VkDescriptorBufferInfo cameraInfo{m_cameraBuffers[i].handle(), 0, sizeof(CameraUBO)};
        VkDescriptorBufferInfo lightsInfo{m_lightsBuffers[i].handle(), 0, sizeof(LightsUBO)};
```

- The pool is sized exactly: 2 sets, and 2 x 2 = 4 uniform-buffer descriptors.
- `allocate_sets` ([Descriptors.h:124](../../src/utils/vulkan/Descriptors.h)) takes 2 sets of the same layout in one call.
- `cameraInfo` says "buffer i, from byte 0, 400 bytes long". Set i points at buffer i.
- The loop ends with `vkUpdateDescriptorSets` at line 188. That writes the labels **once**. They never change,
  because the buffers never move. Only the bytes inside them change.

### B9. Every frame: wait, then write

[Renderer_Frame.cpp:27](../../src/renderer/Renderer/Renderer_Frame.cpp)

```cpp
void Renderer::drawFrame(float deltaTime) {
    m_syncObjects->waitForFence(m_device->getDevice(), m_currentFrame);
```

[CameraUniforms.cpp:43](../../src/renderer/CameraUniforms/CameraUniforms.cpp)

```cpp
void CameraUniforms::update(uint32_t frameIndex, const Camera& camera) {
    CameraUBO ubo{};
    ubo.view     = camera.get_view_matrix();
    ubo.proj     = camera.get_projection_matrix();
    ubo.camPos   = Vec4(camera.get_position(), 1.0f);
    ubo.sunDir   = m_sunDir;
    ubo.sunColor = m_sunColor;
    ubo.weather  = Vec4(m_clarity, m_skyNits, m_preExposure, util::units::to_m(1.0f));
    for (uint32_t c = 0; c < NUM_CASCADES; ++c) ubo.cascadeViewProj[c] = m_cascadeVP[c];
    ubo.cascadeSplits = m_cascadeSplits;
    std::memcpy(m_cameraBuffers[frameIndex].mapped(), &ubo, sizeof(ubo));
```

- Line 28 of the frame waits for this slot's fence. After it, the frame that last used this slot is finished.
- `update` is called at [Renderer_Frame.cpp:150](../../src/renderer/Renderer/Renderer_Frame.cpp) with
  `m_currentFrame`, so `frameIndex` is the same slot that was just waited on.
- The struct is built on the CPU stack first, then copied in one `memcpy` of 400 bytes.
- Building on the stack then copying is deliberate. Mapped memory may be uncached; many small scattered writes
  into it are slow, one sequential copy is fast. That matches `HOST_ACCESS_SEQUENTIAL_WRITE`.
- After `memcpy` the camera is "on the whiteboard". The GPU has not read it yet.
- `set_wetness` (line 192, called at frame line 162) then patches `camPos.w` in place, through the same pointer.

### B10. Every frame: bind the set for this slot

[LightingPass.cpp:59](../../src/renderer/Passes/LightingPass.cpp)

```cpp
        m_pipeline.bind_and_record(c.cmd, c.res.cameraUniforms->get_set(c.frameIndex),
                                   pp.get_lighting_set(c.frameIndex), pp.get_shadow_set(c.frameIndex),
                                   c.res.ibl->get_set(), c.res.sceneParams->get_set(c.frameIndex), invView, invProj,
                                   c.renderExtent);
```

[DeferredLightingPipeline.cpp:60](../../src/renderer/DeferredLightingPipeline/DeferredLightingPipeline.cpp)

```cpp
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_layout, 0, 1, &cameraSet, 0, nullptr);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_layout, 1, 1, &gbufferSet, 0, nullptr);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_layout, 2, 1, &shadowSet, 0, nullptr);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_layout, 3, 1, &iblSet, 0, nullptr);
    vkCmdBindDescriptorSets(cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, m_layout, 4, 1, &sceneParamsSet, 0, nullptr);

    LightingPushConstants pc{invView, invProj};
    vkCmdPushConstants(cmd, m_layout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, kLightingPushConstSize, &pc);
```

- `get_set(c.frameIndex)` returns `m_sets[frameIndex]` (CameraUniforms.h line 71). Slot k binds set k, which
  points at buffer k.
- `vkCmdBindDescriptorSets(..., 0, 1, &cameraSet, ...)`: "starting at set number 0, bind 1 set". This is a command
  recorded into the command buffer. It runs on the GPU later, after submit.
- `IBL` is set 3 and uses `get_set()` with no frame index. The IBL cubes are not rewritten per frame, so one set
  is enough.
- The push constants carry `invView` and `invProj`: two `Mat4`, 128 bytes.

### B11. The shader reads it

[lighting.frag:14](../../shaders/lighting.frag)

```glsl
#define NUM_CASCADES 3

// ── Camera + Lights (same UBOs as scene pass, set 0) ──────────────
#define CAMERA_UBO_CSM
#include "camera.glsl"
```

[lighting.frag:492](../../shaders/lighting.frag)

```glsl
    float viewDepth = -(camera.view * vec4(fragWorldPos, 1.0)).z;
```

- `CAMERA_UBO_CSM` asks for the full struct, all 400 bytes, including the cascade matrices.
- `NUM_CASCADES 3` must equal the C++ constant. Here the GLSL repeats the number by hand; the comment at line 11
  says so.
- Line 492 is the end of the journey: `camera.view` moves a world point into view space to pick a shadow cascade.

### B12. Push constants: the 16-byte rule, enforced at compile time

[PushConstants.h:37](../../src/utils/vulkan/PushConstants.h)

```cpp
template <class P>
constexpr VkPushConstantRange push_range(VkShaderStageFlags stages, uint32_t offset = 0) {
    static_assert(std::is_trivially_copyable_v<P>, "push constant block must be trivially copyable");
    static_assert(sizeof(P) % kPushConstantAlign == 0,
                  "push constant block size must be a multiple of 16 bytes (MoltenVK); pad the struct");
    return VkPushConstantRange{stages, offset, static_cast<uint32_t>(sizeof(P))};
}
```

[DeferredLightingPipeline.cpp:13](../../src/renderer/DeferredLightingPipeline/DeferredLightingPipeline.cpp)

```cpp
// Push constants are invView + invProj (two mat4 = 128 bytes), fragment-only.
constexpr uint32_t kLightingPushConstSize = 128;

struct LightingPushConstants {
    Mat4 invView;
    Mat4 invProj;
};
static_assert(sizeof(LightingPushConstants) == kLightingPushConstSize,
              "LightingPushConstants size must match push-const range");
```

- `push_range<T>` builds the range from `sizeof(T)`, so the size cannot be mistyped.
- A struct that is not a 16-byte multiple fails to compile. You find the bug at build time, not as a wrong image.
- `trivially_copyable` matters because the bytes are copied raw into the command buffer.
- The lighting block is exactly 128 bytes: the guaranteed minimum (Part C).

### B13. Teardown

[CameraUniforms.cpp:26](../../src/renderer/CameraUniforms/CameraUniforms.cpp)

```cpp
void CameraUniforms::cleanup(VkDevice device) {
    // GpuBuffer is RAII (VMA): clearing the vectors frees the buffers +
    // sub-allocations and unmaps the persistent mapping — no manual loop.
    m_cameraBuffers.clear();
    m_lightsBuffers.clear();
    m_frames = 0;
```

- `clear()` runs each `GpuBuffer` destructor, which frees it.
- `Renderer::cleanup` calls `wait_for_idle()` (`vkDeviceWaitIdle`) first, at
  [Renderer.cpp:124](../../src/renderer/Renderer/Renderer.cpp). So no frame still reads these buffers.
- The pool and the layout are destroyed by hand below (lines 33-40). Destroying the pool frees its sets.

---

## Part C: Rigor

### C1. Heaps, types and property flags

The device reports its memory with `vkGetPhysicalDeviceMemoryProperties`: up to 16 **heaps** and up to 32
**memory types**. Each type names one heap and a set of `VkMemoryPropertyFlags`. The flags that matter here
(spec, chapter "Memory Allocation", section "Device Memory"):

| Flag | Meaning |
|---|---|
| `DEVICE_LOCAL` | most efficient for device access |
| `HOST_VISIBLE` | can be mapped with `vkMapMemory` for host access |
| `HOST_COHERENT` | host writes and device writes become visible without explicit flush or invalidate |
| `HOST_CACHED` | host reads go through the CPU cache (fast reads; may not be coherent) |

A buffer picks a type in two steps. `vkGetBufferMemoryRequirements` gives a bitmask $R$ of allowed types. The app
wants a set of flags $P$. A type $t$ is valid when

$$
t \in R \quad\text{and}\quad \text{flags}(t) \supseteq P .
$$

VMA runs this search for you. For Swish's UBO, $P \supseteq \{\texttt{HOST\_VISIBLE}\}$ (forced by
`HOST_ACCESS_SEQUENTIAL_WRITE`). `DEVICE_LOCAL` is preferred when a type has both flags (unified memory, or a
resizable BAR). `HOST_COHERENT` is **not** in $P$.

**What this means:** the code asks for "CPU can write it", and leaves the exact kind of memory to VMA.

**Which type Swish actually gets is not verified at runtime.** On Apple silicon, MoltenVK's host-visible memory
is, to my knowledge, the unified "shared" kind, flagged `DEVICE_LOCAL | HOST_VISIBLE | HOST_COHERENT`. On a
desktop Linux GPU (the Arch box) host-visible types are usually coherent too. I could not check the Arch GPU's
list from here. Run `vulkaninfo` and read "memoryTypes" to see yours.

### C2. Persistent mapping

`vkMapMemory` returns a host pointer $p$ for a range of a `HOST_VISIBLE` allocation. The mapping stays valid until
`vkUnmapMemory` or until the memory is freed. Mapping costs a driver call, and mapping an allocation that is
already mapped is invalid. So one map at creation, kept for the buffer's life, is both simpler and cheaper.
VMA does this for `MAPPED_BIT` and stores $p$ in `VmaAllocationInfo::pMappedData`.

**What this means:** the CPU keeps a permanent window onto the buffer, and each frame is just a `memcpy`.

### C3. Visibility: why the GPU sees the new bytes

Two separate questions: does the write leave the CPU's cache, and does the GPU's read come after it?

**Step 1: availability to the host domain.** For `HOST_COHERENT` memory, host writes are available to the host
memory domain automatically. For non-coherent memory they are not. You must call `vkFlushMappedMemoryRanges` (or
VMA's `vmaFlushAllocation`) on the written range. The spec ("Memory Allocation" chapter, section "Host Access to
Device Memory Objects") says the flush makes host writes available to the host memory domain.

**Step 2: ordering with the GPU read.** The spec section "Host Write Ordering Guarantees" (chapter
"Synchronization and Cache Control") says: a queue submission defines a memory dependency with prior host
operations. Its first access scope includes all host writes to mappable device memory that are available to the
host domain. Its second scope covers the submitted commands.

Chain them:

$$
\underbrace{\texttt{memcpy}}_{\text{host write}}
\;\xrightarrow{\text{coherent, or flush}}\;
\text{available to host domain}
\;\xrightarrow{\texttt{vkQueueSubmit}}\;
\text{visible to the commands in that submit}.
$$

In Swish the `memcpy` (frame line 150) happens before `vkQueueSubmit` (frame line 95, called at line 166). No
barrier with `VK_ACCESS_HOST_WRITE_BIT` is needed; the submit itself is the barrier.

**What this means:** write before you submit, and on coherent memory the GPU is guaranteed to see the write.

**A real caveat in Swish.** No file under `src/` calls `vmaFlushAllocation` or `vkFlushMappedMemoryRanges` (I
grepped). So Swish is correct only if VMA picked a coherent type. VMA's own docs warn that `AUTO` with
`HOST_ACCESS_SEQUENTIAL_WRITE` may return non-coherent memory. `vmaFlushAllocation` is a no-op on coherent
memory, so adding it after the `memcpy` would cost nothing and remove the assumption. This is not a bug on the
two machines Swish runs on today, as far as I know, but it is an unchecked assumption.

### C4. The race with one buffer, proved on the P3 timeline

Let $F$ be frames in flight and $B$ the number of camera buffers. Frame $n$ uses fence slot $n \bmod F$ and
buffer $n \bmod B$. In Swish $F = B = 2$.

At the start of frame $N$, line 28 waits on fence slot $N \bmod F$. That fence was last signalled by frame $N-F$.
A fence signalled by `vkQueueSubmit` covers its own batch and all commands earlier in submission order (spec,
"Fences"). So after the wait:

$$
\text{every frame } n \le N - F \text{ has finished on the GPU.}
$$

Frame $N$ writes buffer $b = N \bmod B$. The last earlier frame that read buffer $b$ is $N-B$. The write is safe
exactly when that reader has finished:

$$
N - B \le N - F \iff B \ge F .
$$

With $B = 1$ and $F = 2$: the last reader is frame $N-1$, and only frame $N-2$ is known finished. Frame $N-1$ may
still be running its lighting pass while the CPU `memcpy`s frame $N$'s camera over it.

```mermaid
sequenceDiagram
    participant CPU
    participant Buf as Single camera buffer
    participant GPU
    CPU->>Buf: frame N-1: memcpy camera(N-1)
    CPU->>GPU: submit frame N-1
    CPU->>CPU: frame N: wait fence of N-2 (already done)
    GPU->>Buf: frame N-1 lighting starts reading
    CPU->>Buf: frame N: memcpy camera(N) over it
    GPU->>Buf: frame N-1 lighting reads the rest: mixed bytes
```

The GPU can then read `view` from frame $N-1$ and `proj` from frame $N$: a torn matrix pair. With $B = 2$ frame
$N$ writes the other buffer, whose last reader was frame $N-2$, which the fence proved done.

**What this means:** you need at least as many copies of per-frame data as frames in flight.

### C5. std140, derived

The rules are in the GLSL spec, section 7.6.2.2 "Standard Uniform Block Layout". Vulkan restates them in the
spec's "Shader Interfaces" chapter, section "Offset and Stride Assignment". Let $N = 4$ bytes (one `float`).
Each type has a **base alignment** $a$ and a **size** $s$:

| Type | $a$ | $s$ | Rule |
|---|---|---|---|
| `float`, `int`, `uint` | $N = 4$ | 4 | scalar |
| `vec2` | $2N = 8$ | 8 | 2-vector |
| `vec3` | $4N = 16$ | 12 | 3- and 4-vectors both align to $4N$ |
| `vec4` | $4N = 16$ | 16 | |
| `T[k]` | $\lceil a_T \rceil_{16}$ | $k \cdot \text{stride}$, stride $= \lceil s_T \rceil_{16}$ | arrays round to 16 |
| `mat4` (column-major) | 16 | 64 | an array of 4 `vec4` columns |
| `struct` | $\lceil \max a_i \rceil_{16}$ | padded to a multiple of its alignment | |

Here $\lceil x \rceil_{m} = m \lceil x/m \rceil$ rounds $x$ up to a multiple of $m$. Members are placed in order.
Member $i$ starts at the first aligned offset after member $i-1$ ends:

$$
o_0 = 0, \qquad o_i = \left\lceil o_{i-1} + s_{i-1} \right\rceil_{a_i}.
$$

**The camera UBO, by hand.** Every $a_i = 16$, and every $s_i$ is a multiple of 16. So each rounding does
nothing, and each offset is just the running sum of sizes:

| Member | Type | $a$ | $s$ | Offset $o_i$ | Ends at |
|---|---|---|---|---|---|
| `view` | `mat4` | 16 | 64 | 0 | 64 |
| `proj` | `mat4` | 16 | 64 | 64 | 128 |
| `camPos` | `vec4` | 16 | 16 | 128 | 144 |
| `sunDir` | `vec4` | 16 | 16 | 144 | 160 |
| `sunColor` | `vec4` | 16 | 16 | 160 | 176 |
| `weather` | `vec4` | 16 | 16 | 176 | 192 |
| `cascadeViewProj[3]` | `mat4[3]` | 16 | $3 \cdot 64 = 192$ | 192 | 384 |
| `cascadeSplits` | `vec4` | 16 | 16 | 384 | 400 |

Total:

$$
2 \cdot 64 + 4 \cdot 16 + 3 \cdot 64 + 16 = 128 + 64 + 192 + 16 = 400 \text{ bytes}.
$$

The prefixes in `camera.glsl` end at 176 bytes (no define), 192 (`CAMERA_UBO_WEATHER`) and 400 (`CAMERA_UBO_CSM`).

**Checked against the C++.** There is no `static_assert` on `CameraUBO`. I compiled a small program against
`src/scene/SceneTypes.h` and printed `offsetof` for each member and `sizeof`. The output matched the table exactly:
0, 64, 128, 144, 160, 176, 192, 384, and `sizeof = 400`. One more fact from that run: `alignof(CameraUBO) = 4`.
GLM's types are only 4-byte aligned in C++. The layouts match because every size is a multiple of 16, not because
C++ aligns to 16.

**What this means:** with only `Vec4` and `Mat4`, the C++ layout and std140 agree with no padding at all.

### C6. Why `vec3` is a trap

C++ (`glm::vec3`) has $a = 4$, $s = 12$. std140 `vec3` has $a = 16$, $s = 12$. Same size, different alignment.
Work three cases with the recurrence:

1. `vec3 p; float r;` std140: $o_p = 0$, $o_r = \lceil 12 \rceil_4 = 12$. C++: also 12. **They agree.** This
   case is safe, which is why the trap stays hidden.
2. `float r; vec3 p;` std140: $o_p = \lceil 4 \rceil_{16} = 16$. C++: $o_p = 4$. **12 bytes apart.**
3. `vec3 a; vec3 b;` std140: $o_b = \lceil 12 \rceil_{16} = 16$. C++: 12. **4 bytes apart.**

Arrays are worse. `vec3 v[k]` has stride 16 in std140 and 12 in C++. Element $j$ drifts by $4j$ bytes.

Note: until 2026-12-05, [docs/data-types.md](../../docs/data-types.md) claimed `vec3 position; float intensity;`
puts `intensity` at offset 16. By the rules above it lands at 12 (case 1). The doc now uses a failing case.

**Where Swish pads.** `LightsUBO` stores each count as `glm::uvec4 numPointLights; // x = count, yzw = 0`
([SceneTypes.h:156](../../src/scene/SceneTypes.h)). A lone `uint` would need only 4 bytes, but the next member is
an array of structs that aligns to 16 anyway. Using a full `uvec4` makes the padding explicit. Point lights pack
`xyz` + radius into one `Vec4` for the same reason.

**What this means:** never put a `vec3` in a UBO; put the fourth lane to work instead.

### C7. Layout, set, pool: type, instance, allocator

- A **descriptor set layout** $L$ is a type: a list of (binding, descriptor type, count, stages).
- A **descriptor set** $S$ is an instance of $L$. Its contents are written by `vkUpdateDescriptorSets`.
- A **descriptor pool** is a fixed-capacity allocator. Allocating $k$ sets of a layout with $u$ uniform-buffer
  slots needs $k \le \texttt{maxSets}$ and $k \cdot u \le$ the pool's uniform-buffer count.

For `CameraUniforms`: $k = 2$, $u = 2$ (camera and lights). So $\texttt{maxSets} = 2$ and the count is
$2 \cdot 2 = 4$. That is exactly `{.maxSets = m_frames, .uniformBuffers = m_frames * 2}`.

A **pipeline layout** is the ordered list $(L_0, L_1, \ldots)$ plus push-constant ranges. A shader's
`layout(set = i, binding = j)` refers to binding $j$ of $L_i$.

**What this means:** the layout is decided once, the sets are filled once, and per frame you only choose which set to bind.

### C8. Binding frequency and set order

The spec section "Pipeline Layout Compatibility" ("Resource Descriptors" chapter) gives the rule. When you bind
set $i$ with a new pipeline layout, sets $0..i-1$ stay valid if the layouts agree up to $i$. Sets with a higher
number than a changed one may be disturbed. So the usual order is: rarely-changing data in low set numbers,
often-changing data in high ones. A cost ladder, cheapest change last:

| Level | Changes | Typical cost |
|---|---|---|
| set 0 | once per frame (camera, lights) | one bind per frame |
| set 1..n | per pass or per material | one bind per change |
| push constants | per draw | bytes written into the command buffer; no descriptor, no memory |

In Swish the lighting pass is a single full-screen draw, so it rebinds all five sets every frame anyway
(B10). The order there is by meaning, not strictly by frequency: set 3 (IBL) changes less often than set 1
(G-buffer, per frame). For one draw this costs nothing measurable. The ordering matters in the geometry pass, which
issues many draws.

**What this means:** put what changes least at set 0, and what changes per draw in push constants.

### C9. Push constant limits

`VkPhysicalDeviceLimits::maxPushConstantsSize` must be at least 128 bytes (spec, "Limits" chapter, "Limit
Requirements" table). One `mat4` is $16 \cdot 4 = 64$ bytes, so the guarantee is exactly two matrices:

$$
2 \times 64 = 128 \text{ bytes}.
$$

The lighting pass uses exactly that: `invView` and `invProj`. Other Swish blocks are larger: `PushConstantData` is
160 bytes (I compiled it), and the `PushConstants.h` header notes `SsrParams` at 224 bytes. Both exceed the
guarantee. They work only because the real device reports a larger limit. The header says that limit "has NOT
been verified" on the target machine.

The 16-byte rule is a Swish rule for MoltenVK, from `CLAUDE.md`. The Vulkan spec itself only requires push-constant
`offset` and `size` to be multiples of 4. MoltenVK maps push constants onto Metal's small inline buffers, and
Swish saw silent misbehaviour with non-16 sizes there. I did not find the MoltenVK source that explains the exact
cause; treat the rule as observed, not as a spec rule.

**What this means:** push constants are tiny, and in Swish their size must be a multiple of 16.

### C10. Sizes in perspective

`maxUniformBufferRange` (the largest UBO range one descriptor may cover) must be at least 16384 bytes. The camera
UBO is 400 bytes and the lights UBO is 4688 (compiled). Both fit. Per frame Swish writes $400 + 4688 = 5088$
bytes of uniforms; at 60 frames per second that is

$$
5088 \times 60 = 305\,280 \text{ bytes/s} \approx 0.3 \text{ MB/s},
$$

which is negligible next to memory bandwidth in the tens of GB/s.

**What this means:** the uniform upload is not a performance problem; correctness (layout, races) is the whole game.

---

## Part D: Intuition, derived

**1. Suppose there were no descriptors.** The shader says `camera.view`. The GPU needs an address. Hard-coding
addresses in SPIR-V would mean recompiling the shader every time a buffer moves or a frame slot changes. So we
need an indirection the CPU can fill in: the descriptor. Grouping several of them, so one call switches them all,
gives the descriptor set.

**2. Suppose sets had no layout.** Then the pipeline could not be compiled ahead of time. The driver would not
know whether binding 0 is a buffer or an image until draw time. So the type (layout) is fixed when the pipeline is
built, and only the instance (set) is chosen at draw time. Same reason C++ has types: the compiler plans memory
from them.

**3. Suppose there was one camera buffer.** The CPU runs ahead of the GPU by up to one frame (that is the point
of P3). So the CPU writes frame $N$ while the GPU may read frame $N-1$ (C4). Then the image tears. So there is one
buffer per frame in flight, and one set per buffer, chosen by `frameIndex`.

**4. Suppose we mapped and unmapped every frame.** Two extra driver calls, and nothing gained: the bytes reach the
GPU through the submit either way (C3). So map once, keep the pointer, and write with one `memcpy`.

**5. Suppose we put tiny per-draw data in a UBO.** Each draw would need its own buffer region and its own set (or
dynamic offset). For a few matrices that is all overhead. So Vulkan offers push constants: the bytes ride inside
the command buffer itself. The price is a small size budget (C9).

---

## Write your guess first, then check

Write your answer before opening each callout.

1. What is the difference between a `VkBuffer` and the `VkDeviceMemory` behind it? What does VMA do for you?

> [!success]- Answer
> A `VkBuffer` is a handle with a size and usage; it holds no bytes. `VkDeviceMemory` is the actual allocation.
> You must bind one to the other. VMA allocates large blocks, sub-allocates from them, picks the memory type and
> binds, all in `vmaCreateBuffer`. That avoids one `vkAllocateMemory` per resource (drivers cap that count).

2. "Host-visible" vs "device-local" memory: which one is the camera buffer, and why?

> [!success]- Answer
> It is created `HOST_VISIBLE` (via `HOST_ACCESS_SEQUENTIAL_WRITE` + `MAPPED`, [GpuResource.h:136](../../src/renderer/GpuResource/GpuResource.h)),
> because the CPU rewrites it every frame. It may also be `DEVICE_LOCAL` if the device has such a type (Apple
> silicon does). It is 400 bytes, so a staging copy into pure device memory would cost more than it saves.

3. Why is there one camera buffer **per frame in flight**? Link this to P3: what would go wrong with only one?

> [!success]- Answer
> The fence at frame start only proves frame $N-2$ is done. With one buffer, frame $N$'s `memcpy` can overwrite
> data that frame $N-1$'s GPU work is still reading: a torn or wrong camera. You need $B \ge F$ (C4).

4. What is a **descriptor set**, a **descriptor set layout** and a **descriptor pool**? Which one is like a type,
   which like a value, which like an allocator?

> [!success]- Answer
> Layout = type (the slots and their kinds). Set = value (an instance whose slots point at real buffers). Pool =
> allocator (fixed capacity of sets and descriptors).

5. A UBO struct in C++ must match its GLSL struct byte for byte. What is std140 layout, and why does a `vec3`
   cause trouble? Find a place where Swish pads.

> [!success]- Answer
> std140 is the GLSL standard uniform layout: scalars align to 4, `vec2` to 8, `vec3`/`vec4` to 16, arrays and
> structs round to 16. `vec3` is 12 bytes but aligns to 16, while `glm::vec3` aligns to 4, so a member after a
> scalar, or a second `vec3`, lands at a different offset (C6). Swish pads counts to `uvec4` in `LightsUBO` and
> packs `xyz` + a scalar into one `Vec4`.

6. Push constants vs uniform buffers: when does Swish use each? Why must a push-constant block be a multiple of
   16 bytes on MoltenVK (CLAUDE.md)?

> [!success]- Answer
> UBOs hold per-frame data shared by many draws (camera, lights, tunables). Push constants hold small data that
> changes per draw or per pass (lighting's `invView`/`invProj`, per-draw `PushConstantData`). The 16-byte rule is
> a Swish observation on MoltenVK: other sizes misbehave silently. Vulkan itself only requires multiples of 4.

7. Who frees the camera buffers, and when? What happens if they are freed while a frame still uses them?

> [!success]- Answer
> `CameraUniforms::cleanup` clears the vectors; each `GpuBuffer` destructor calls `vmaDestroyBuffer`.
> `Renderer::cleanup` calls `vkDeviceWaitIdle` first. Freeing earlier would be a use-after-free on the GPU:
> undefined behaviour, often a device-lost error or garbage reads. The validation layers report it.

8. You add `float fogDensity;` right after `weather` in both the C++ struct and `camera.glsl`. What offset does
   `cascadeViewProj` get in each? Does the shadow still work?

> [!success]- Answer
> `fogDensity` sits at 192 in both. C++: `cascadeViewProj` follows at 196 (GLM aligns to 4). std140: a `mat4`
> array aligns to 16, so it starts at 208. The shader reads every cascade matrix 12 bytes off: shadows break, no
> error. Fix: put the value in a spare lane, or add a `Vec4`.

9. Why is `vkUpdateDescriptorSets` called only at startup, when the camera changes every frame?

> [!success]- Answer
> The descriptor points at the buffer, not at its contents. The buffers never move, so the pointers never change.
> Only the bytes inside change, and `memcpy` handles that.

10. The lighting pass gets the view matrix twice: `camera.view` in set 0 and `invView` in push constants. Why
    might that be?

> [!success]- Answer
> The UBO holds `view`; the shader also needs its inverse to rebuild world positions from depth. Inverting a
> matrix per pixel is wasteful, so the CPU inverts it once per frame (LightingPass.cpp line 56) and sends it as a
> push constant. It could also have been a UBO field; the push constant avoids changing the shared struct.

11. Suppose `MAX_FRAMES_IN_FLIGHT` becomes 3. What must change in `CameraUniforms`, and what is the pool size?

> [!success]- Answer
> Nothing in the code: `m_frames` comes from `framesInFlight`. It makes 3 camera buffers, 3 lights buffers and 3
> sets. The pool becomes `maxSets = 3`, `uniformBuffers = 6`.

12. VMA chose a non-coherent memory type on some new GPU. What breaks, and what one call fixes it?

> [!success]- Answer
> The `memcpy` may sit in the CPU cache and never reach memory before the GPU reads it: stale or partial
> camera data. Call `vmaFlushAllocation(allocator, allocation, 0, VK_WHOLE_SIZE)` after the `memcpy` and before
> submit. It is a no-op on coherent memory.

13. Using the recurrence $o_i = \lceil o_{i-1}+s_{i-1}\rceil_{a_i}$, where does `vec2 b` go in
    `float a; vec2 b; vec3 c;`, and where does `c` go?

> [!success]- Answer
> $o_a = 0$. $o_b = \lceil 4 \rceil_8 = 8$. $o_c = \lceil 8+8 \rceil_{16} = 16$. Size ends at 28, and the block
> rounds to 32.

## Draw it

The view matrix's journey: `Camera` (C++) -> `CameraUBO` struct -> `memcpy` into a mapped `GpuBuffer` for frame
N -> descriptor set 0, binding 0 -> `vkCmdBindDescriptorSets` -> `camera.glsl` -> a line in `lighting.frag` that
uses it. Mark which steps happen once at startup and which every frame.

Reference version (draw yours first, then compare):

```mermaid
graph LR
    subgraph Startup["Startup (once)"]
        S1["vmaCreateBuffer x2, mapped"] --> S2["layout, pool, 2 sets"]
        S2 --> S3["vkUpdateDescriptorSets: set k to buffer k"]
    end
    subgraph PerFrame["Every frame N, slot k"]
        P0["wait fence k"] --> P1["Camera"]
        P1 --> P2["CameraUBO on stack"]
        P2 --> P3["memcpy into buffer k"]
        P3 --> P4["vkCmdBindDescriptorSets set k as set 0"]
        P4 --> P5["vkQueueSubmit"]
        P5 --> P6["camera.glsl block"]
        P6 --> P7["lighting.frag line 492: camera.view"]
    end
    S3 --> P4
```

## Explain it (out loud, code closed)

- "To get a new number into a shader, I would ..." (every step, from C++ to GLSL).
- Why does every per-frame GPU resource come in `MAX_FRAMES_IN_FLIGHT` copies?
- Why does a `memcpy` before `vkQueueSubmit` need no barrier, and when would it need a flush?
- Work the std140 offset of any member of `CameraUBO` aloud, from the rules.

> [!question] Interview nugget: Low-level / HFT
> "You `memcpy` into memory the GPU reads. What guarantees the GPU sees the new bytes and not stale ones? What is
> host-coherent memory, and what would you do without it?"

> [!question] Interview nugget: GPU driver
> "Why does `vec3` in a uniform block take 16 bytes of alignment, and how would you lay out an array of 3-vectors
> so the CPU and GPU agree?"

---

## Guided references

Read in this order. Each item says what to read and which question it answers.

1. **Vulkan Guide, [Mapping data to shaders](https://docs.vulkan.org/guide/latest/mapping_data_to_shaders.html).**
   Read the "Descriptors" and "Push Constants" parts. Answers: how does `layout(set, binding)` in GLSL connect to a
   `VkDescriptorSet`?
2. **Khronos Vulkan Tutorial, [introduction](https://docs.vulkan.org/tutorial/latest/00_Introduction.html).** Go
   to the "Uniform buffers" chapters (descriptor layout and buffer; descriptor pool and sets). Answers: what is the
   minimal code for one UBO, end to end? Compare each step with B4-B10.
3. **[vkguide.dev](https://vkguide.dev/).** Read its chapter on descriptor sets and buffers. Answers: how do real
   engines organise sets by frequency (C8)?
4. **[VMA documentation](https://gpuopen-librariesandsdks.github.io/VulkanMemoryAllocator/html/).** Read "Quick
   start", "Choosing memory type", "Memory mapping" (persistent mapping, cache flush and invalidate) and the
   "Recommended usage patterns" uniform-buffer case. Answers: what does `AUTO` + `SEQUENTIAL_WRITE` pick, and when
   must I flush (C3)?
5. **Vulkan spec, [Memory Allocation](https://docs.vulkan.org/spec/latest/chapters/memory.html).** Read "Device
   Memory" (heaps, types, property flags) and "Host Access to Device Memory Objects". Answers: what exactly does
   `HOST_COHERENT` promise?
6. **Vulkan spec, [Synchronization and Cache Control](https://docs.vulkan.org/spec/latest/chapters/synchronization.html).**
   Read "Host Write Ordering Guarantees" and "Fences". Answers: why is the submit enough for host writes, and why
   does the fence prove all earlier frames done (C4)?
7. **Vulkan spec, [Resource Descriptors](https://docs.vulkan.org/spec/latest/chapters/descriptorsets.html).**
   Read "Descriptor Set Layout", "Descriptor Pools", "Pipeline Layouts", "Pipeline Layout Compatibility" and "Push
   Constant Updates". Answers: the precise rules behind C7 and C8.
8. **Vulkan spec, [Shader Interfaces](https://docs.vulkan.org/spec/latest/chapters/interfaces.html).** Read
   "Offset and Stride Assignment". Then the **[GLSL 4.60 spec](https://registry.khronos.org/OpenGL/specs/gl/GLSLangSpec.4.60.pdf)**
   section 7.6.2.2 "Standard Uniform Block Layout". Answers: the exact std140 rules used in C5 and C6.
9. **Vulkan Guide, [Push constants](https://docs.vulkan.org/guide/latest/push_constants.html).** Answers: how
   offsets and stage ranges work, and why the 128-byte floor exists.
10. **Swish: [docs/vma-memory.md](../../docs/vma-memory.md), then [docs/data-types.md](../../docs/data-types.md).**
    Answers: which Swish resources use which VMA helper, and the house rule "only `Vec4`/`Mat4` in GPU structs".
11. **Real-Time Rendering, 4th ed. ([site](https://www.realtimerendering.com/)), chapter 23 "Graphics Hardware".**
    Optional. Answers: why GPU memory is split into kinds at all (bandwidth, caches, unified vs discrete).
12. **[GPUOpen: Vulkan barriers explained](https://gpuopen.com/learn/vulkan-barriers-explained/).** Optional,
    after P3. Answers: what "available" and "visible" mean in the memory model used in C3.

When P7 is ticked, the prereq is done. Go back to the [workbook index](../README.md) and start task 01.

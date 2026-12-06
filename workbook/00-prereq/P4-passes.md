# P4. Command buffer and the pass list

> **Largely AI-generated (Claude), 2026-12-05.** Written from reading the code on that date. Line numbers were
> checked that day and will drift; search for the function name if one is off. Back to [00 prereq](README.md).

**How to read this page:** read Part A and "Words you need" first, then walk the code in Part B. Part C (rigor) and
Part D can wait for a second pass, a week later.

**Goal:** see that one Swish frame is an ordered list of passes recorded into one command buffer, know what a
pass is, and know why barriers sit between passes.

## Read first

- [ ] [Vulkan spec: command buffers](https://docs.vulkan.org/spec/latest/chapters/cmdbuffers.html), the introduction only (recording, submission, lifecycle).
- [ ] vkguide.dev, the chapter on drawing and render passes / dynamic rendering.
- [ ] GPUOpen, [Vulkan barriers explained](https://gpuopen.com/learn/vulkan-barriers-explained/).
- [ ] Swish's [docs/RECIPES.md](../../docs/RECIPES.md), the "add a render pass" recipe. It shows the shape of a pass.

## Then read the code

1. `Renderer::recordCommandBuffer`, [Renderer_Record.cpp:11](../../src/renderer/Renderer/Renderer_Record.cpp). Short. Note it
   only begins recording, builds a `FrameCtx`, calls `record_all`, and ends recording.
2. [PassList.def](../../src/renderer/Passes/PassList.def). **This file is the frame.** Each line is one pass, in order.
3. `IRenderPass`, [IRenderPass.h:118](../../src/renderer/Passes/IRenderPass.h). The interface every pass implements.
   Read `FrameCtx` and `PassInitCtx` above it in the same file.
4. `PassRegistry::record_all`, [PassRegistry.cpp:42](../../src/renderer/Passes/PassRegistry.cpp). How the list is walked.
5. One small pass, start to finish: [CompositePass.cpp](../../src/renderer/Passes/CompositePass.cpp) (the last pass,
   which writes the swapchain image).

---

## Part A: In plain words (layman)

### The kitchen

Think of a restaurant kitchen at dinner time.

- The **head chef** is the CPU. The chef does not cook. The chef writes **order tickets**.
- The **line cooks** are the GPU. They cook fast, many dishes at once, but only what a ticket says.
- One **meal** is one frame: one picture on the screen.
- A **ticket** is a command buffer: a written list of steps for one meal.
- A **station** is a pass: one step of the meal, such as "grill the meat" or "plate the dish".

The chef writes the whole ticket first. Then the chef hands it to the line. Writing the ticket is fast and cooks
nothing. This is **recording**. The line cooks the ticket later, while the chef already writes the next ticket.
This is **execution**. The two happen at different times, on different hardware.

```mermaid
sequenceDiagram
    participant CPU as CPU (head chef)
    participant CB as Command buffer (ticket)
    participant GPU as GPU (line cooks)
    CPU->>CB: begin recording (blank ticket)
    CPU->>CB: write step 1: Geometry
    CPU->>CB: write step 2 to 19: Ssao ... Composite
    CPU->>CB: end recording
    CPU->>GPU: submit the ticket
    Note over CPU: chef starts the next ticket now
    GPU->>GPU: cook step 1, step 2, ... later
    GPU-->>CPU: fence: "meal done"
```

### Why a fixed list of stations

Swish makes one picture in about 19 steps. First it draws the scene into a few "notes" images (the G-buffer).
Then it lights them. Then it adds rain, glass and blur. Last, it makes the final screen image.

The order matters. You cannot plate a steak before you grill it. In Swish, the lighting step reads the notes that
the geometry step wrote. If lighting ran first, it would read empty notes, and the screen would be black.

So Swish keeps **one written list** of the steps, in order: `PassList.def`. Each line is one station. The line
order is the cooking order. Nothing else decides the order.

```mermaid
graph LR
    G["Geometry: draw the scene into notes"] --> L["Lighting: light the notes"]
    L --> F["Rain, spray, glass: add on top"]
    F --> T["TAA: smooth jagged edges"]
    T --> B["Bloom: glow around bright spots"]
    B --> C["Composite: final screen image"]
```

### Why the cooks need "hand-over" rules

Line cooks work in parallel. A fast cook may start the next station before the last one is done. That is good
for speed. It is bad when station 2 needs the plate from station 1.

A **barrier** is the hand-over rule on the ticket: "station 2 waits until station 1 has finished this plate, and
the plate is passed across." Without it, the cook at station 2 grabs a half-done plate.

There is a second problem. Each cook keeps a small tray of ingredients at their own station (a **cache**). A
finished plate may sit on station 1's tray, not on the shared counter. Station 2 looks at the shared counter and
sees the old plate. So the hand-over has two parts:

1. **Wait**: station 2 does not start before station 1 ends.
2. **Pass it across**: station 1 puts the plate on the counter, and station 2 looks at the counter, not its own
   old tray.

### Why plates change shape

A plate for grilling is not the plate for serving. The GPU stores an image in different arrangements for
different jobs: one for drawing into it, one for reading it in a shader, one for showing it on screen. This
arrangement is the **image layout**. The barrier also says "change this plate from grilling to serving".

### What goes wrong without each piece

| Missing piece | What you would see |
|---|---|
| The fixed order | A black screen, or last frame's picture mixed in |
| The "wait" part of a barrier | Flickering patches, random per frame, often only on one GPU brand |
| The "pass it across" part | Stale tiles: old data in some screen squares |
| The layout change | Garbage colours, or the validation layer shouts about a layout mismatch |

---

## Words you need

| Term | Plain meaning | Precise meaning |
|---|---|---|
| Command buffer | The ticket | A `VkCommandBuffer`: an object that stores recorded GPU commands until it is submitted |
| Recording | Writing the ticket | Calling `vkCmd*` between `vkBeginCommandBuffer` and `vkEndCommandBuffer`. The GPU does nothing yet |
| Execution | Cooking the ticket | The GPU runs the commands after `vkQueueSubmit`, in submission order, with overlap allowed |
| Pass | A station | In Swish, an `IRenderPass`: one step of the frame that records some commands |
| Render pass | Swish's word for a station uses the same name, take care | A `VkRenderPass` instance: a region `vkCmdBeginRenderPass`..`vkCmdEndRenderPass` drawing into fixed attachments |
| Dynamic rendering | A render pass without a pre-built object | `vkCmdBeginRendering` (Vulkan 1.3): attachments given at record time, no `VkRenderPass`/`VkFramebuffer` |
| Attachment | The plate you draw onto | An image bound as a colour or depth target of a render pass |
| Load op / store op | "Wipe the plate first?" / "Keep the result?" | What happens to attachment contents at render-pass begin (`CLEAR`, `LOAD`, `DONT_CARE`) and end (`STORE`, `DONT_CARE`) |
| Image layout | The plate's shape | A `VkImageLayout`: how the image's memory is arranged for one kind of access |
| Barrier | The hand-over rule | `vkCmdPipelineBarrier`: an execution dependency plus a memory dependency, plus an optional layout transition |
| Hazard | A clash between two stations | Two accesses to the same memory, at least one a write, with no ordering between them |
| X-macro | One list, read several ways | A `.def` file of macro calls, `#include`d many times with different macro definitions |

> [!warning] Two meanings of "pass"
> Swish's `IRenderPass` is a **step of the frame**. Vulkan's `VkRenderPass` is a **drawing region with fixed
> attachments**. One Swish pass may use zero, one or several Vulkan render passes. `HdrFinalize` uses none (it only
> blits and barriers). `Geometry` uses two (shadow atlas, then G-buffer).

---

## Part B: Guided code walk

### B1. The frame is one function call

[Renderer_Record.cpp:11](../../src/renderer/Renderer/Renderer_Record.cpp)

```cpp
void Renderer::recordCommandBuffer(uint32_t frameIndex, uint32_t imageIndex) {
    m_commandManager->beginRecording(frameIndex);
    VkCommandBuffer cmd = m_commandManager->getBuffer(frameIndex);

    // SSAA: the whole offscreen chain runs at the render extent; only the
    // composite pass outputs at the swap extent (downsampling the HDR).
    const FrameCtx ctx{cmd,
                       frameIndex,
                       imageIndex,
                       m_postProcess->get_render_extent(),
                       m_postProcess->get_swap_extent(),
                       m_images,
                       m_passRes,
                       m_camera.get(),
                       m_frameState,
                       tune(),
                       m_weather.sun_dir()};

    m_passes.record_all(ctx);
```

- `beginRecording(frameIndex)`: take a blank ticket. There is one command buffer per frame in flight (two).
- `FrameCtx ctx{...}`: pack everything a pass may look at into one read-only bag.
- `m_passes.record_all(ctx)`: every pass writes its steps onto the ticket, in list order.
- Line 45, `endRecording(frameIndex)`: the ticket is closed. Still nothing has been drawn.

Who calls it? [Renderer_Frame.cpp:164](../../src/renderer/Renderer/Renderer_Frame.cpp) calls
`recordCommandBuffer`, then line 166 calls `submitFrame`. **Submit is where execution starts.**

### B2. What a pass may read while recording

[IRenderPass.h:104](../../src/renderer/Passes/IRenderPass.h)

```cpp
struct FrameCtx {
    VkCommandBuffer      cmd;
    uint32_t             frameIndex;
    uint32_t             imageIndex;
    VkExtent2D           renderExtent;  // SSAA: the whole offscreen chain
    VkExtent2D           swapExtent;    // composite output
    const ImageRegistry& images;
    const PassResources& res;
    const Camera*        camera;
    const FrameState&    state;
    const DebugParams&   tune;
    Vec3                 sunDir;
};
```

- `cmd`: the ticket to write on.
- `frameIndex`: which of the two frame slots (0 or 1). Picks the right copy of per-frame images.
- `imageIndex`: which swapchain image the screen gave us. Only Composite and HudOverlay need it.
- `images`: look up a named image, for example `c.images.image(Img::Hdr, f)`.
- `state`: CPU values earlier passes published (wetness, exposure). Note it is `const`: `record()` reads, never writes.

### B3. The interface every pass implements

[IRenderPass.h:118](../../src/renderer/Passes/IRenderPass.h)

```cpp
class IRenderPass {
public:
    virtual ~IRenderPass() = default;


    virtual const char* name() const = 0;

    virtual void init(const PassInitCtx& ctx) = 0;

    virtual void onResize(const PassInitCtx& ctx) { (void)ctx; }

    virtual void beginFrame(const FrameUpdate& u) { (void)u; }

    virtual void update(const FrameUpdate& u) { (void)u; }

    virtual void record(const FrameCtx& ctx) = 0;

    virtual void declare(PassDeclaration& d) const { (void)d; }

    virtual void cleanup(VkDevice device) = 0;
};
```

- `init`: once at startup. Build pipelines and render passes.
- `onResize`: after the window size changes. Rebuild what depends on size.
- `beginFrame`, `update`: every frame, CPU only, before recording. They may write `FrameState`.
- `record`: every frame. Write commands onto the ticket.
- `declare`: say which named images this pass reads and writes. Documentation that a validator checks.
- `cleanup`: once at shutdown, in reverse list order.
- `= 0` means every pass must write it. The others have empty defaults.

```mermaid
graph LR
    F["factory: make_x_pass()"] --> I["init (startup)"]
    I --> BF["beginFrame (CPU)"]
    BF --> U["update (CPU)"]
    U --> R["record (writes cmd)"]
    R -->|"next frame"| BF
    R -->|"window resized"| OR["onResize"]
    OR --> BF
    R -->|"shutdown"| C["cleanup (reverse order)"]
    F -.->|"any time, no GPU"| D["declare"]
```

The callers: `init_all` at [Renderer.cpp:252](../../src/renderer/Renderer/Renderer.cpp), `resize_all` at line 257,
`begin_frame` at [Renderer_Frame.cpp:138](../../src/renderer/Renderer/Renderer_Frame.cpp), `update` at line 159.

### B4. The list itself

[PassList.def:13](../../src/renderer/Passes/PassList.def)

```cpp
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

- This is not C++ code by itself. It is a list of macro calls. It means nothing until someone defines `PASS`.
- `PRODUCER`: the Renderer owns the geometry producer, so the list borrows it instead of building it.
- `PASS`: built in every build. `PASS_DEBUG`: built only with `SWISH_DEBUG_UI`.
- Count: 1 producer + 18 `PASS` + 2 `PASS_DEBUG`. Release has 19 entries; debug has 21.
- A test pins this order: [test_renderer_PassRegistry.cpp:125](../../tests/utils/test_renderer_PassRegistry.cpp).

### B5. One list, read three ways (the X-macro)

[PassList.cpp:8](../../src/renderer/Passes/PassList.cpp)

```cpp
#define PRODUCER(Name)
#define PASS(Name, Factory) std::unique_ptr<IRenderPass> Factory();
#ifdef SWISH_DEBUG_UI
#define PASS_DEBUG(Name, Factory) std::unique_ptr<IRenderPass> Factory();
#else
#define PASS_DEBUG(Name, Factory)
#endif
#include "renderer/Passes/PassList.def"
#undef PRODUCER
#undef PASS
#undef PASS_DEBUG
```

First reading: every line becomes a **function declaration**. Expand one line by hand:

```cpp
// in PassList.def:
PASS(Ssao, make_ssao_pass)
// after the preprocessor, with the definition above:
std::unique_ptr<IRenderPass> make_ssao_pass();
```

[PassList.cpp:21](../../src/renderer/Passes/PassList.cpp)

```cpp
PassRegistry make_pass_registry(IRenderPass* geometry) {
    PassRegistry r;
#define PRODUCER(Name) \
    if (geometry) r.add_borrowed(geometry);
#define PASS(Name, Factory) r.add(Factory());
#ifdef SWISH_DEBUG_UI
#define PASS_DEBUG(Name, Factory) r.add(Factory());
#else
#define PASS_DEBUG(Name, Factory)
#endif
#include "renderer/Passes/PassList.def"
```

Second reading: every line becomes **"build it and append it"**. The same line again:

```cpp
PASS(Ssao, make_ssao_pass)
// becomes:
r.add(make_ssao_pass());
```

And in a release build, `PASS_DEBUG(Dof, make_dof_pass)` becomes **nothing at all**. The Dof pass does not exist
in the release binary. That is how release output stays byte-identical.

The third reading, at [PassList.cpp:42](../../src/renderer/Passes/PassList.cpp), turns each line into
`add(*make_ssao_pass());` to collect the `declare()` results for the validator.

### B6. Walking the list

[PassRegistry.cpp:42](../../src/renderer/Passes/PassRegistry.cpp)

```cpp
void PassRegistry::record_all(const FrameCtx& ctx) const {
#ifdef SWISH_DEBUG_UI
    if (m_observer) {
        m_observer->on_record_begin(ctx.cmd, ctx.frameIndex);
        std::size_t i = 0;
        for (const Entry& e : m_entries) {
            e.pass->record(ctx);
            m_observer->on_pass_recorded(ctx.cmd, ctx.frameIndex, i++);
        }
        return;
    }
#endif
    for (const Entry& e : m_entries) e.pass->record(ctx);
}
```

- The last line is the whole release frame: a `for` loop over the list.
- The debug part adds an observer between passes (the GPU profiler puts timestamps there).
- `m_entries` is in the order `add` was called, which is the order of `PassList.def`.

### B7. A whole pass: Composite

[CompositePass.cpp:15](../../src/renderer/Passes/CompositePass.cpp)

```cpp
class CompositePass final : public FullscreenPass<PostProcessParams> {
public:
    const char* name() const override { return "Composite"; }
#ifdef SWISH_DEBUG_UI
    // Shader hot-reload (S5): the pipeline is owned by PostProcessManager, which waits for the device and swaps it.
    static void rebuild(PostProcessManager& pm) { pm.rebuild_composite_pipeline(); }
#endif
    void declare(PassDeclaration& d) const override {
        // The kCompositeInputs list (PassInputs.h); the swapchain image it writes is not an `Img`.
        d.read({Img::Hdr, Img::AoBlur, Img::BloomBlurV, Img::Ssr, Img::Godrays});
    }

protected:
    void describe(const FrameCtx& c, FullscreenDraw& d, PostProcessParams& pp) const override {
        const PostProcessManager& pm = *c.res.pp;
        d.renderPass                 = pm.get_composite_render_pass();
        d.framebuffer                = pm.get_composite_framebuffer(c.imageIndex);
        d.extent                     = c.swapExtent;
        d.clear                      = clear_color(0.0f, 0.0f, 0.0f, 1.0f);
        d.pipeline                   = pm.get_composite_pipeline();
        d.layout                     = pm.get_composite_layout();
        d.sets[0]                    = pm.get_composite_set(c.frameIndex);
```

- It reads five images. It writes the swapchain image, which is not an `Img`, so `declare` lists no write.
- `describe` only fills in **what** to draw. It records nothing itself.
- `framebuffer(c.imageIndex)`: the target is the swapchain image the screen handed out this frame.
- `extent = c.swapExtent`: the only pass at window size. Everything before runs at the (larger) SSAA size.

The **how** lives in the shared base class, [FullscreenPass.h:54](../../src/renderer/Passes/FullscreenPass.h):

```cpp
    void record(const FrameCtx& c) final {
        FullscreenDraw d{};
        Push           p{};
        describe(c, d, p);
        before(c);
        {
            vkx::RenderScope scope(c.cmd, d.renderPass, d.framebuffer, d.extent, d.clear);
            vkCmdBindPipeline(c.cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, d.pipeline);
            vkx::set_viewport_scissor(c.cmd, d.extent);
            vkCmdBindDescriptorSets(c.cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, d.layout, 0, d.setCount, d.sets.data(), 0,
                                    nullptr);
            if constexpr (!std::is_empty_v<Push>)
                vkCmdPushConstants(c.cmd, d.layout, VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof(Push), &p);
            vkCmdDraw(c.cmd, 3, 1, 0, 0);
        }
        after(c);
    }
```

- `before(c)`: barriers this pass needs first. Composite needs none (earlier passes left its inputs readable).
- `RenderScope`: its constructor calls `vkCmdBeginRenderPass`; its destructor, at the `}`, calls `vkCmdEndRenderPass`.
- `vkCmdDraw(c.cmd, 3, ...)`: one triangle of 3 vertices that covers the whole screen. Each pixel runs the shader once.
- `after(c)`: barriers this pass leaves behind for later passes.

### B8. Load and store ops: the composite render pass

[PostProcessManager_Passes.cpp:28](../../src/renderer/PostProcessManager/PostProcessManager_Passes.cpp) and line 41:

```cpp
        vkx::ColorPassDesc d;
        d.color = {.format = colorFormat, .load = VK_ATTACHMENT_LOAD_OP_CLEAR, .final = finalLayout};
```

```cpp
    m_compositeRenderPass = makePass(swapchainFormat, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, false);
```

- `LOAD_OP_CLEAR`: wipe the plate at render-pass begin. Composite overwrites every pixel, so the old contents do
  not matter.
- The store op is not set here, so it keeps the default from [RenderPass.h:46](../../src/utils/vulkan/RenderPass.h):
  `STORE`. The result must survive, because the screen shows it.
- `final = PRESENT_SRC_KHR`: when the render pass ends, the image is left in the layout the screen needs. The
  render pass does that layout change for you.

Compare the forward passes (rain, spray, glass), [ForwardPass.h:23](../../src/renderer/Passes/ForwardPass.h):

```cpp
    vkx::ColorPassDesc d;
    d.color = {.format  = VK_FORMAT_R16G16B16A16_SFLOAT,
               .load    = VK_ATTACHMENT_LOAD_OP_LOAD,
               .initial = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
               .final   = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL};
```

- `LOAD_OP_LOAD`: keep what is on the plate. Rain draws **on top of** the lit scene, so clearing would erase it.

> [!note] Classic render passes or dynamic rendering?
> Almost all of Swish uses **classic `VkRenderPass` objects**. Only `TaaPass` has a dynamic-rendering path
> (`vkCmdBeginRendering`), used when the device supports it; see the table in
> [src/renderer/README.md](../../src/renderer/README.md) ("Vulkan 1.3 path"). `SWISH_CLASSIC_VULKAN=1` forces TAA
> back onto the classic path ([Device.cpp:83](../../src/renderer/Pipeline/Device/Device.cpp)).

### B9. A barrier between passes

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

[GeometryProducer.cpp:267](../../src/renderer/GeometryProducer/GeometryProducer.cpp)

```cpp
void GeometryProducer::transition_gbuffer_for_lighting(const FrameCtx& c) const {
    const uint32_t f = c.frameIndex;
    for (Img id : {Img::GbAlbedo, Img::GbNormal, Img::GbMaterial, Img::GbClearcoat})
        vkx::image_barrier<VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL>(
            c.cmd, c.images.image(id, f), VK_IMAGE_ASPECT_COLOR_BIT);
    vkx::image_barrier<VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
                       VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL>(c.cmd, c.images.image(Img::HdrDepth, f),
                                                                        VK_IMAGE_ASPECT_DEPTH_BIT);
}
```

- The writer records the barrier, at the end of its own work. Swish calls this **eager** barriers. There is no
  tracker that adds them for you ([IRenderPass.h:15](../../src/renderer/Passes/IRenderPass.h)).
- Four colour images: "was a drawing target, becomes a shader input".
- Depth: "was a depth target, becomes read-only depth". Read-only depth can still be used for depth tests, so the
  forward passes can test against it while shaders sample it.
- The old and new layouts are **template arguments**. A pair with no table row does not compile.

Where the stage and access masks come from, [Barrier.h:123](../../src/utils/vulkan/Barrier.h):

```cpp
inline constexpr std::array<Row, 14> kTable{{
    // Written by a colour pass, sampled by a later fragment shader (18 sites).
    {COLOR_L, READ_L, masks(COLOR, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT, FRAG, VK_ACCESS_2_SHADER_READ_BIT)},
    // Sampled, then re-rendered (2 sites: hdr before the forward and SSR passes).
    {READ_L, COLOR_L, masks(FRAG, VK_ACCESS_2_SHADER_READ_BIT, COLOR, VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT)},
    // Depth written, then sampled read-only (1 site: hdr depth after G-buffer).
    {DEPTH_L, DEPTHRO, masks(LATE, VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT, FRAG, VK_ACCESS_2_SHADER_READ_BIT)},
```

Read the first row as a sentence: "for an image going from colour-target to shader-read, wait for the
**colour-output stage** to finish its **colour writes**, then let the **fragment-shader stage** do its **shader
reads**." That is the whole barrier: who waits for whom, and which data must be passed across.

### B10. A pass that borrows an image and gives it back

[SsrPass.cpp:68](../../src/renderer/Passes/SsrPass.cpp)

```cpp
    // Lit HDR -> readable.
    void before(const FrameCtx& c) const override {
        vkx::image_barrier<VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL>(
            c.cmd, c.images.image(Img::Hdr, c.frameIndex), VK_IMAGE_ASPECT_COLOR_BIT);
    }

    // Restore HDR for the forward passes; SSR image -> readable for the composite.
    void after(const FrameCtx& c) const override {
        vkx::image_barrier<VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL, VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL>(
            c.cmd, c.images.image(Img::Hdr, c.frameIndex), VK_IMAGE_ASPECT_COLOR_BIT);
        vkx::image_barrier<VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL>(
            c.cmd, c.images.image(Img::Ssr, c.frameIndex), VK_IMAGE_ASPECT_COLOR_BIT);
    }
```

- SSR needs to sample the lit HDR image, so it flips HDR to "readable" first.
- Afterwards it flips HDR back to "drawing target", because rain will draw on it next.
- So the **layout of HDR between passes is a contract**: "between passes, HDR is a colour target, until
  HdrFinalize". Every pass that touches HDR must leave it that way. Hold on to this; Part C uses it.

### B11. The pass that ends the HDR chain

[HdrFinalizePass.cpp:66](../../src/renderer/Passes/HdrFinalizePass.cpp)

```cpp
    void record(const FrameCtx& c) override {
        m_slotPreExposure[c.frameIndex] = c.state.preExposure;  // what this slot's readback will have been shaded with
        if (c.tune.autoExposure) {
            // Blits the lit HDR down to 1x1 (average) for auto-exposure, then leaves the HDR in SHADER_READ
            // (so it replaces the barrier below).
            record_luminance_pyramid(c);
            return;
        }
        vkx::image_barrier<VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL>(
            c.cmd, c.images.image(Img::Hdr, c.frameIndex), VK_IMAGE_ASPECT_COLOR_BIT);
    }
```

- Both branches end with HDR in `SHADER_READ_ONLY`. Bloom and Composite rely on that.
- It declares `read(Hdr)` and `write(Lum)`. It does **not** declare a write of HDR, yet it changes HDR's layout.
  Keep this in mind for the "Check yourself" questions.

### B12. The pass table (who reads and writes what)

From each pass's `declare()`, checked in code on 2026-12-05. Items in *italics* are not `Img` names and are not
declared; I added them from reading the code.

| # | Pass | Reads | Writes | Source |
|---|---|---|---|---|
| 0 | Geometry | (scene meshes) | GbAlbedo, GbNormal, GbMaterial, GbClearcoat, HdrDepth, *shadow atlas* | [GeometryProducer.h:30](../../src/renderer/GeometryProducer/GeometryProducer.h) |
| 1 | Ssao | HdrDepth | Ao | [SsaoPasses.cpp:25](../../src/renderer/Passes/SsaoPasses.cpp) |
| 2 | AoBlur | Ao | AoBlur | [SsaoPasses.cpp:55](../../src/renderer/Passes/SsaoPasses.cpp) |
| 3 | Lighting | 4 G-buffer images, HdrDepth, AoBlur, *shadow atlas* | Hdr | [LightingPass.cpp:24](../../src/renderer/Passes/LightingPass.cpp) |
| 4 | Velocity | HdrDepth | Velocity (only when TAA is on) | [VelocityPass.h:47](../../src/renderer/VelocityPass/VelocityPass.h) |
| 5 | Ssr | 4 G-buffer images, HdrDepth, Hdr | Ssr | [SsrPass.cpp:23](../../src/renderer/Passes/SsrPass.cpp) |
| 6 | GodRays | HdrDepth, Hdr | Godrays | [GodRaysPass.cpp:22](../../src/renderer/Passes/GodRaysPass.cpp) |
| - | Dof (debug) | Hdr, HdrDepth | Hdr | [DofPass.h:43](../../src/renderer/DofPass/DofPass.h) |
| 7 | SpraySim | *particle buffer* | *particle buffer* | no `declare()`; a compute pass. Uncertain: exact buffer reads not checked |
| 8 | Rain | Hdr, HdrDepth | Hdr | [RainSystem.h:65](../../src/renderer/RainSystem/RainSystem.h) |
| 9 | SprayDraw | Hdr, HdrDepth, *particle buffer* | Hdr | [SpraySystem.cpp:445](../../src/renderer/SpraySystem/SpraySystem.cpp) |
| 10 | Glass | Hdr, HdrDepth | Hdr | [GlassPass.h:38](../../src/renderer/GlassPass/GlassPass.h) |
| 11 | WindshieldRain | Hdr, HdrDepth | Hdr | [WindshieldRainPass.h:56](../../src/renderer/WindshieldRainPass/WindshieldRainPass.h) |
| 12 | Taa | Hdr, HdrDepth, Velocity | Hdr | [TaaPass.h:47](../../src/renderer/TaaPass/TaaPass.h) |
| 13 | HdrFinalize | Hdr | Hdr (its layout change), Lum | [HdrFinalizePass.cpp:29](../../src/renderer/Passes/HdrFinalizePass.cpp) |
| 14 | BloomExtract | Hdr | BloomExtract | [BloomPasses.cpp:24](../../src/renderer/Passes/BloomPasses.cpp) |
| 15 | BloomBlurH | BloomExtract | BloomBlurH | [BloomPasses.cpp:57](../../src/renderer/Passes/BloomPasses.cpp) |
| 16 | BloomBlurV | BloomBlurH | BloomBlurV | [BloomPasses.cpp:57](../../src/renderer/Passes/BloomPasses.cpp) |
| 17 | BloomPyramid | BloomBlurV | BloomBlurV | [BloomPyramidPass.cpp:41](../../src/renderer/Passes/BloomPyramidPass.cpp) |
| 18 | Composite | Hdr, AoBlur, BloomBlurV, Ssr, Godrays | *swapchain image* | [CompositePass.cpp:22](../../src/renderer/Passes/CompositePass.cpp) |
| - | HudOverlay (debug) | *swapchain image* | *swapchain image* | no `declare()`; LOAD pass over Composite's framebuffer |

### B13. The frame as a graph

Arrows go from a writer to a later pass that must come after it. Solid arrows: the later pass reads what the
earlier one wrote. Dashed arrows: the later pass overwrites what the earlier one read. Release build only.

```mermaid
graph LR
    Geo["Geometry"] -->|"HdrDepth"| Ssao
    Ssao -->|"Ao"| AoBlur
    AoBlur -->|"AoBlur"| Lighting
    Geo -->|"G-buffer, HdrDepth, shadow atlas"| Lighting
    Geo -->|"HdrDepth"| Velocity
    Lighting -->|"Hdr"| Ssr
    Lighting -->|"Hdr"| GodRays
    Ssr -.->|"Hdr (overwrite after read)"| Rain
    GodRays -.->|"Hdr (overwrite after read)"| Rain
    Rain -->|"Hdr"| SprayDraw
    SpraySim -->|"particles"| SprayDraw
    SprayDraw -->|"Hdr"| Glass
    Glass -->|"Hdr"| Windshield["WindshieldRain"]
    Windshield -->|"Hdr"| Taa
    Velocity -->|"Velocity"| Taa
    Taa -->|"Hdr"| HdrFinalize
    HdrFinalize -->|"Hdr (now readable)"| BloomExtract
    BloomExtract -->|"BloomExtract"| BloomBlurH
    BloomBlurH -->|"BloomBlurH"| BloomBlurV
    BloomBlurV -->|"BloomBlurV"| BloomPyramid
    BloomPyramid -->|"BloomBlurV"| Composite
    HdrFinalize -->|"Hdr (now readable)"| Composite
    AoBlur -->|"AoBlur"| Composite
    Ssr -->|"Ssr"| Composite
    GodRays -->|"Godrays"| Composite
```

---

## Part C: Rigor

### C1. Recording versus execution, in spec terms

A command buffer has five states: *initial*, *recording*, *executable*, *pending*, *invalid*.
`vkBeginCommandBuffer` moves it from initial to recording. `vkEndCommandBuffer` moves it to executable.
`vkQueueSubmit` moves it to pending. When the GPU finishes, it leaves pending (Swish waits on a fence for that).

Commands in one submission start in **submission order**, but the spec does not promise they **finish** in that
order. Without an explicit dependency, two commands may overlap or even complete in reverse.

What this means: the list order is the order commands are *issued*, not a guarantee that one finishes before the
next starts.

### C2. The frame as a directed acyclic graph

Let the passes be $p_1, \dots, p_n$ in list order. For each pass let $R_i$ be its set of read resources and $W_i$
its set of written resources. For $i < j$ define three hazards:

$$
\text{RAW}(i,j) \iff W_i \cap R_j \neq \varnothing, \quad
\text{WAR}(i,j) \iff R_i \cap W_j \neq \varnothing, \quad
\text{WAW}(i,j) \iff W_i \cap W_j \neq \varnothing .
$$

- **RAW** (read after write): $j$ must see $i$'s result. Lighting reads the G-buffer that Geometry wrote.
- **WAR** (write after read): $j$ must not overwrite data before $i$ has read it. Rain draws on HDR after SSR sampled it.
- **WAW** (write after write): the final value must be $j$'s, not $i$'s.

Two reads never conflict: $R_i \cap R_j \neq \varnothing$ alone is safe.

Define the conflict relation and the edge set:

$$
C(i,j) \iff \text{RAW}(i,j) \lor \text{WAR}(i,j) \lor \text{WAW}(i,j), \qquad
E = \{(i,j) : i<j,\ C(i,j)\}.
$$

$E$ only has edges from earlier to later passes, so the graph $(V,E)$ has no cycle. It is a DAG.

**Claim.** An order $\sigma$ of the passes gives the same result as the list order if it keeps every edge:
$(i,j)\in E \Rightarrow \sigma(i) < \sigma(j)$. Such a $\sigma$ is a **topological sort** (a linear extension) of the DAG.

**Why.** Swap two adjacent passes $a, b$ with no conflict. Then $W_a \cap R_b = R_a \cap W_b = W_a \cap W_b =
\varnothing$. Every value $b$ reads is untouched by $a$, and the reverse. Their writes go to different places. So
the memory after "$a$ then $b$" equals the memory after "$b$ then $a$". Any topological sort can be reached from
the list order by such adjacent swaps (bubble sort on $\sigma$ only ever swaps two passes that are out of
$\sigma$-order, and those cannot share an edge). Each swap keeps the result, so the whole reordering does too.

What this means: you may reorder passes freely, as long as no arrow in the graph points backwards.

**When can two passes change relative order?** Exactly when neither reaches the other through the edges (they are
*incomparable* in the transitive closure). A direct conflict is not needed: Ssao and Velocity share no image they
write, but you still cannot put Velocity first and Ssao fourth, because Ssao must stay before AoBlur.

### C3. The numbers for Swish (computed)

I built $R_i$ and $W_i$ for the 19 release entries from the table in B12 (with the shadow atlas, particle buffer
and swapchain image added as extra resources), then counted with a short Python script.

| Quantity | Value |
|---|---|
| Passes $n$ | 19 |
| All orders, $n!$ | $121\,645\,100\,408\,832\,000 \approx 1.2\times10^{17}$ |
| Pairs $\binom{19}{2}$ | 171 |
| Pairs with a hazard (edges in $E$) | 67 (41 RAW only, 10 WAR only, 6 RAW+WAW, 10 RAW+WAR+WAW) |
| Edges after removing implied ones (transitive reduction) | 20 |
| Pairs that are incomparable (may change relative order) | 23 |
| Valid orders if HdrFinalize declares only a read of HDR (the code before 2026-12-05) | 1044 |
| Valid orders with HdrFinalize's layout change declared as a write of HDR (the code today) | 174 |

What this means: out of about $10^{17}$ orders, only about a thousand are legal by the declarations, and fewer
still once layouts count. The list in `PassList.def` is one of them.

The gap between the two counts matters. `declare()` lists images, not layouts. Until 2026-12-05 HdrFinalize
changed HDR's layout but declared only a read. By those declarations, HdrFinalize could move after BloomExtract.
In the real code that breaks: BloomExtract would sample HDR while it is still a colour target. **A layout
transition is a write**, so HdrFinalize now declares one. Even 174 is an upper bound: other passes (SSR, GodRays)
also change HDR's layout and restore it, which the model ignores.

### C4. A barrier, precisely

A pipeline barrier between command sets $A$ (before it) and $B$ (after it) carries

$$
\big(\,S_{\text{src}},\ A_{\text{src}}\,\big) \;\longrightarrow\; \big(\,S_{\text{dst}},\ A_{\text{dst}}\,\big)
\quad\text{plus, for an image,}\quad L_{\text{old}} \to L_{\text{new}},
$$

where $S$ are pipeline-stage masks and $A$ are access masks.

**Execution dependency.** The *first synchronization scope* is the work in $A$ at stages $S_{\text{src}}$. The
*second synchronization scope* is the work in $B$ at stages $S_{\text{dst}}$. The guarantee: every operation in the
first scope completes before any operation in the second scope starts.

**Memory dependency.** On top of that, writes in the first *access scope* ($A_{\text{src}}$ at $S_{\text{src}}$)
are made **available** (flushed out of the writer's cache to a shared level). Then they are made **visible** to the
second access scope ($A_{\text{dst}}$ at $S_{\text{dst}}$), meaning the reader's cache is invalidated so it fetches
fresh data.

**Layout transition.** For an image barrier, the transition happens after the availability operation and before
the visibility operation. It reads and writes the image memory itself.

### C5. Why both dependencies are needed (a small cache model)

Model a GPU as units with private, non-coherent caches over one shared memory $M$. A writer unit $w$ (colour
output) writes value $v$ to address $x$ at time $t_w$. The new value sits in $w$'s cache. $M[x]$ still holds the old
value $v_0$. A reader unit $r$ (fragment shader, through its texture cache) reads $x$ at time $t_r$.

The read returns $v$ only if all four events happen in this order:

$$
t_w \;<\; t_{\text{avail}} \;<\; t_{\text{vis}} \;<\; t_r .
$$

- Drop the **execution** dependency: nothing forces $t_w < t_r$. The reader may run while the writer is still
  writing. You read a half-finished image.
- Drop the **memory** dependency: $t_w < t_r$ holds, but no flush and no invalidate happen. $M[x] = v_0$, or the
  reader's cache still holds an old line. You read stale data.
- Keep both: the chain holds, and $r$ reads $v$.

What this means: "the writer finished" and "the reader can see the result" are two different facts, and a barrier
must promise both.

**WAR needs only half.** In a write-after-read, the earlier access is a read. A read leaves no dirty cache lines,
so there is nothing to flush. Only the execution order matters: $t_{\text{read}} < t_{\text{write}}$. That is why
a pure WAR barrier may use an empty source access mask (Swish's `kAfterTransferUndefToXferDst` in `Barrier.h` waits on `TRANSFER` with source access `0`, for exactly
this case). Swish's
`READ_L -> XDST_L` row names the read anyway; that is harmless. Its layout change is a write, so the new writer
still needs the visibility half.

### C6. Why a layout transition exists

A layout is a memory arrangement. Hardware may keep a colour target compressed (for example in tiles with
metadata) because the colour unit understands that form. The texture unit may need a different form. The
transition is the conversion. If you skip it, the reader decodes bytes in the wrong form.

`UNDEFINED` as the old layout means "I do not care about the old contents". The driver may then skip the
conversion and the old data is lost. Swish's G-buffer render pass starts each attachment from `UNDEFINED` and
clears it, because every pixel is redrawn each frame.

### C7. How much data one barrier hands over (computed)

The G-buffer at an example size of $1920 \times 1080$, assuming depth is `D32_SFLOAT` (the first choice in
`findDepthFormat`):

$$
\underbrace{4}_{\text{albedo}} + \underbrace{8}_{\text{normal RGBA16F}} + \underbrace{4}_{\text{material}}
+ \underbrace{4}_{\text{clearcoat}} + \underbrace{4}_{\text{depth}} = 24\ \text{bytes per pixel},
$$

$$
1920 \cdot 1080 \cdot 24 = 49\,766\,400\ \text{bytes} \approx 47.5\ \text{MiB per frame slot},\qquad
\times 2\ \text{slots} \approx 94.9\ \text{MiB}.
$$

What this means: the barrier after Geometry hands about 47 MiB from the colour units to the texture units. That
does not fit in any cache, so it must travel through shared memory, which is exactly what the availability and
visibility operations arrange.

Swish's real render extent is larger than the window (SSAA), so the real number is bigger. I did not check the
exact SSAA factor for this page.

### C8. The X-macro, as a rule

Let the list be the token sequence $\ell_1, \dots, \ell_m$, each $\ell_k = \texttt{PASS}(N_k, F_k)$. A *reading*
is a choice of macro body $\beta$. Including the list under $\beta$ produces $\beta(N_1,F_1)\,\beta(N_2,F_2)\cdots$.
Swish uses three bodies over the same list:

$$
\beta_{\text{decl}}(N,F) = \texttt{unique\_ptr<IRenderPass> } F\texttt{();}\quad
\beta_{\text{reg}}(N,F) = \texttt{r.add(}F\texttt{());}\quad
\beta_{\text{decl2}}(N,F) = \texttt{add(*}F\texttt{());}
$$

and in release, $\beta(N,F) = \varepsilon$ (empty) for every `PASS_DEBUG` line.

What this means: there is one list and three outputs, so the outputs cannot disagree on order or membership.

---

## Part D: Intuition, derived

1. **Suppose the CPU called the GPU directly, one draw at a time.** Each call would cross from CPU to GPU and wait.
   The GPU would idle between calls, the CPU would idle during them. **So** we write all commands into a buffer
   first (cheap), and hand over the buffer once.
2. **Suppose each pass called the next one itself.** The frame order would be spread over 19 files. Moving a pass
   would mean editing two others, and nobody could see the whole frame. **So** the order lives in one file,
   `PassList.def`, and a test pins it.
3. **Suppose the list existed in three copies** (factory declarations, the registry, the validator input). One day
   someone adds a pass to two of them. **So** one `.def` file is expanded three ways (the X-macro).
4. **Suppose there were no barriers.** The GPU overlaps work for speed. Lighting would start while Geometry still
   writes, and read stale cache lines. **So** each writer records a barrier that both orders the work and passes
   the data across caches.
5. **Suppose debug passes were behind an `if (debugEnabled)`.** The release binary would still contain them, and
   their render passes and pipelines. The output could drift from what shipped. **So** `PASS_DEBUG` makes the line
   vanish at compile time in release.

---

## Write your guess first, then check

Write your guess before opening each answer.

1. What is the difference between *recording* a command and the GPU *executing* it? When does each happen?

> [!success]- Answer
> Recording writes the command into the command buffer, on the CPU, inside `recordCommandBuffer`
> ([Renderer_Frame.cpp:164](../../src/renderer/Renderer/Renderer_Frame.cpp)). Execution is the GPU running it,
> after `submitFrame` (line 166) and usually while the CPU is already preparing the next frame.

2. `PassList.def` is an "X-macro". What does `#include`-ing it with different `PASS(...)` definitions achieve?
   (Look at `PassList.cpp`.)

> [!success]- Answer
> One list, several outputs: factory declarations, the registry build in order, and the list of declarations for
> the validator. They can never disagree, because they come from the same lines.

3. Which methods of `IRenderPass` run once at startup, which on resize, and which every frame?

> [!success]- Answer
> Startup: `init`. Resize: `onResize`. Every frame: `beginFrame`, `update` (CPU) and `record`. Shutdown:
> `cleanup`, in reverse list order. `declare` can run any time; it touches no GPU state.

4. Pick three passes in the list and say, for each: what image does it read, what image does it write?

> [!success]- Answer
> See the table in B12. For example: Ssao reads HdrDepth, writes Ao. Lighting reads the G-buffer, HdrDepth and
> AoBlur, writes Hdr. BloomBlurH reads BloomExtract, writes BloomBlurH.

5. Why must SSAO come before Lighting, and TAA before HdrFinalize? What would you see if two were swapped?

> [!success]- Answer
> Lighting reads AoBlur (RAW, via AoBlur after Ssao). Swapped, Lighting would use last frame's AO or the white
> start-up image: ambient occlusion would lag or vanish. HdrFinalize reads HDR to meter exposure and leaves it
> readable; TAA writes HDR as a colour target. Swapped, exposure would meter the un-smoothed image, and TAA would
> find HDR in the wrong layout (the validation layer reports it).

6. What is an **image layout**, and why does an image need a barrier when one pass writes it and the next reads it?
   Find one example: `transition_gbuffer_for_lighting`, [GeometryProducer.cpp:267](../../src/renderer/GeometryProducer/GeometryProducer.cpp).

> [!success]- Answer
> A layout is how the image's memory is arranged for one kind of use. The barrier orders the write before the read,
> flushes and invalidates caches, and converts the layout. In the example, four G-buffer images go colour-target to
> shader-read, and depth goes depth-target to read-only depth.

7. What is the difference between `PASS` and `PASS_DEBUG`, and why does the release build care?

> [!success]- Answer
> `PASS` is built in every build. `PASS_DEBUG` expands to nothing unless `SWISH_DEBUG_UI` is defined. Release
> output must stay byte-identical, so debug-only passes (Dof, HudOverlay) must not exist there at all.

8. Can Ssr and GodRays swap places in the list?

> [!success]- Answer
> Yes. Both read Hdr and HdrDepth, and they write different images (Ssr, Godrays). No RAW, WAR or WAW between them.
> Each also restores HDR's layout in `after()`, so the layout contract holds either way.

9. Until 2026-12-05, HdrFinalize declared `read(Hdr)` and `write(Lum)` only. By those declarations, may it move
   after BloomExtract? May it in the real code? Why does it now also declare `write(Hdr)`?

> [!success]- Answer
> By those declarations, yes: HdrFinalize reads Hdr and writes Lum; BloomExtract reads Hdr and writes BloomExtract.
> No hazard. In the real code, no: HdrFinalize is the pass that moves HDR to `SHADER_READ_ONLY`. That layout change
> is a write the old declaration hid. Declaring `write(Hdr)` makes the RAW edge to BloomExtract and Composite visible.

10. Name every hazard between Rain and SprayDraw.

> [!success]- Answer
> All three, on Hdr. RAW: SprayDraw reads what Rain drew. WAR: SprayDraw writes Hdr that Rain read. WAW: both
> write Hdr, and the final pixels must have the spray on top.

11. The depth row in `kTable` uses `LATE_FRAGMENT_TESTS` as its source stage. Why not only `EARLY_FRAGMENT_TESTS`?

> [!success]- Answer
> Depth can be written in the late tests (for example when a shader discards or writes depth). An execution
> dependency on early tests only would not wait for those writes, so the reader could see incomplete depth.

12. Composite's render pass clears its target and ends in `PRESENT_SRC_KHR`. Why each?

> [!success]- Answer
> Clear: Composite writes every pixel, so old contents are useless; clearing (or not loading) avoids reading them.
> `PRESENT_SRC_KHR`: the presentation engine needs that layout, and the render pass's final layout does the
> transition for free.

13. Expand `PASS_DEBUG(Dof, make_dof_pass)` by hand inside `make_pass_registry`, once for debug and once for release.

> [!success]- Answer
> Debug: `r.add(make_dof_pass());`. Release: nothing (an empty expansion).

14. Why does a pure write-after-read need only an execution dependency?

> [!success]- Answer
> The earlier access is a read, so no cache holds dirty data to flush. Only the order matters: the read must end
> before the write starts.

## Draw it

A vertical list of every pass in `PassList.def`. Next to each, the images it reads (left) and writes (right).
Draw arrows from each writer to its readers. You have drawn the frame graph.

Then compare with the graph in B13. Mark in a second colour the arrow that only a layout change creates (HdrFinalize to
BloomExtract and Composite). It was missing from the declarations until 2026-12-05.

## Explain it (out loud, code closed)

- "One Swish frame is ..." (name the first pass, the last pass, and three in between, in order, with what each one
  makes).
- What would break if a pass read an image without a barrier after the pass that wrote it?
- Why is a barrier two dependencies, not one? Use the words "available" and "visible".

> [!question] Interview nugget: Game engine team
> "Your passes are recorded in a fixed list. How would you let the engine reorder or skip passes automatically,
> and what information would each pass need to declare?" (Swish has a first step at this: `declare()` and
> `PassDeclaration.h`.)

> [!question] Interview nugget: GPU driver team
> "A write-after-read hazard: what is the minimum barrier, and what changes if the image also needs a layout
> transition?"

---

## Guided references

Read in this order. Each item says where to look and what question it answers.

1. **Khronos Vulkan tutorial**, [docs.vulkan.org/tutorial](https://docs.vulkan.org/tutorial/latest/00_Introduction.html).
   In "Drawing a triangle", read the "Render passes" and "Command buffers" chapters. *Answers:* what a render pass,
   framebuffer and command buffer are, in the smallest possible program.
2. **Vulkan spec, command buffers**, [chapter](https://docs.vulkan.org/spec/latest/chapters/cmdbuffers.html).
   Read the introduction and "Command Buffer Lifecycle". *Answers:* the five states in C1, and what "submission
   order" promises.
3. **vkguide.dev**, [root](https://vkguide.dev/). Read the early chapter that sets up the render loop and dynamic
   rendering. *Answers:* how the same frame looks without `VkRenderPass` objects (Swish's TAA path).
4. **Giesen, "A trip through the graphics pipeline"**,
   [index](https://fgiesen.wordpress.com/2011/07/09/a-trip-through-the-graphics-pipeline-2011-index/). Parts 1-3.
   *Answers:* why the GPU overlaps work and why it has many caches, the root of every barrier.
5. **Vulkan guide, synchronization**, [page](https://docs.vulkan.org/guide/latest/synchronization.html).
   *Answers:* execution vs memory dependencies in plain words, before the spec.
6. **Arntzen, "Yet another blog explaining Vulkan synchronization"**,
   [post](https://themaister.net/blog/2019/08/14/yet-another-blog-explaining-vulkan-synchronization/). Read it
   twice. *Answers:* availability and visibility (C4, C5), and why WAR needs only an execution dependency.
7. **GPUOpen, "Vulkan barriers explained"**, [article](https://gpuopen.com/learn/vulkan-barriers-explained/).
   *Answers:* what stage and access masks mean to real hardware, and the cost of over-wide masks.
8. **Vulkan spec, synchronization**, [chapter](https://docs.vulkan.org/spec/latest/chapters/synchronization.html).
   Read "Execution and Memory Dependencies" and "Image Layout Transitions". *Answers:* the exact wording behind C4.
9. **Khronos synchronization examples**,
   [wiki](https://github.com/KhronosGroup/Vulkan-Docs/wiki/Synchronization-Examples). *Answers:* the correct masks
   for "colour write then sample", to check against Swish's `kTable`.
10. **Vulkan spec, render pass**, [chapter](https://docs.vulkan.org/spec/latest/chapters/renderpass.html), and the
    [dynamic rendering proposal](https://docs.vulkan.org/features/latest/features/proposals/VK_KHR_dynamic_rendering.html).
    Look up load and store ops and `initialLayout` / `finalLayout`. *Answers:* B8, and why dynamic rendering needs
    explicit barriers instead.
11. **LearnOpenGL**, [root](https://learnopengl.com/), "Advanced Lighting" then "Deferred Shading". *Answers:* why a
    deferred renderer has a geometry pass and a lighting pass at all.
12. **Real-Time Rendering, 4th ed.**, [site](https://www.realtimerendering.com/). The graphics hardware chapter
    (chapter 23; check the contents page). *Answers:* caches, compression and why layouts exist (C6).
13. **RenderDoc**, [docs](https://renderdoc.org/docs/index.html). Capture one Swish frame on the Arch machine.
    *Answers:* see the list of passes, each barrier and each image, in the order of B13.
14. **Swish's own docs, last**: [docs/RECIPES.md](../../docs/RECIPES.md) ("add a render pass") and
    [docs/render-pipeline.md](../../docs/render-pipeline.md). *Answers:* how a new pass is added here. If they
    disagree with the code, the code is right.

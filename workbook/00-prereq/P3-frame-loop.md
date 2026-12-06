# P3. The frame loop

> **Largely AI-generated (Claude), 2026-12-05.** Written from the code on that date. Every snippet was copied from
> the files and every number below was checked with a small Python script. Line numbers drift; if one is off,
> search for the function name. Back to [00 prereq](README.md).

**How to read this page:** read Part A and "Words you need" first. Then do Part B with the code open. Part C
(rigor) and Part D can wait for a second pass, after P4.

**Goal:** understand `Renderer::drawFrame` line by line: how the CPU and GPU hand work to each other without
either one waiting too long or touching something the other is still using. This is the most asked-about topic
in GPU interviews.

**One idea to hold:** the CPU and the GPU are two workers running at the same time. The CPU writes command lists;
the GPU executes them later. Nearly every line of `drawFrame` answers one of three questions: *is the GPU done
with this yet?*, *can I use this image yet?*, *can I show this yet?*

## Read first

- [ ] Khronos tutorial, the "Rendering and presentation" chapter (frames in flight, fences, semaphores).
- [ ] [Vulkan guide: synchronization](https://docs.vulkan.org/guide/latest/synchronization.html), the first sections only.
- [ ] Hans-Kristian Arntzen, [Yet another blog explaining Vulkan synchronization](https://themaister.net/blog/2019/08/14/yet-another-blog-explaining-vulkan-synchronization/). Read once now; read again after P4.
- [ ] [Vulkan guide: swapchain semaphore reuse](https://docs.vulkan.org/guide/latest/swapchain_semaphore_reuse.html). This explains a choice in `SyncObjects` that confuses everyone.

The full reading order, with what each source answers, is in [Guided references](#guided-references) at the end.

---

## Part A: In plain words (layman)

### The restaurant

Think of a small restaurant. It has three workers.

- **The chef writes order tickets.** That is the CPU. A ticket says exactly what to cook, step by step.
- **The cook line cooks from tickets.** That is the GPU. It is fast, but it only follows tickets.
- **The waiter carries plates to the table.** That is the *presentation engine*: the part of the system that puts
  a finished picture on your screen.

One plated dish is one **frame**: one picture on the screen. Swish wants about 60 dishes per second.

### Clipboards

Tickets hang on clipboards. Swish has exactly **two clipboards**. The chef writes a ticket on clipboard 0, hands
it to the cook line, then writes the next ticket on clipboard 1.

Now the chef wants to write a third ticket. Both clipboards are with the cooks. The chef must wait until the cooks
hand clipboard 0 back. Only then can the chef wipe it and write on it again.

Why not just write on clipboard 0 while the cooks still read it? Because the cooks would read half an old ticket
and half a new one. They would cook nonsense. In graphics, this shows as flicker, a torn picture, or a crash.

The "hand the clipboard back" signal is a **fence**. It is the only signal in this story that the chef hears.

### Plates

The dish goes on a plate. The restaurant owns only a few plates (Swish usually gets three). Before cooking, someone
must ask the waiter for a free plate. That request is **acquire**. The waiter may say "wait, all plates are on
tables". Then the cooks wait for a plate.

### Bells between the kitchen and the waiter

The waiter and the cooks talk with small bells. The chef never hears these bells. They are **semaphores**.

- Bell 1, *plate ready* (`imageAvailable`): the waiter rings it when a free plate is on the pass. The cooks wait
  for it before they put food on the plate.
- Bell 2, *food done* (`renderFinished`): the cooks ring it when the dish is finished. The waiter waits for it before
  carrying the plate out.

The chef does not stand and wait for either bell. The chef just writes "wait for bell 1" on the ticket and moves on.
That is why the chef can work ahead.

### The loop, once

```mermaid
graph LR
    A["Wait for clipboard back (fence)"] --> B["Ask for a plate (acquire)"]
    B --> C["Wipe clipboard (reset)"]
    C --> D["Write today's numbers (camera UBO)"]
    D --> E["Write the ticket (record)"]
    E --> F["Hand ticket to cooks (submit)"]
    F --> G["Tell waiter to serve when done (present)"]
    G --> H["Next clipboard (currentFrame + 1)"]
    H --> A
```

### What goes wrong without each piece

| Remove this | What happens |
|---|---|
| The clipboard wait (fence) | The chef overwrites a ticket the cooks are still reading. Garbage frames. |
| Two clipboards (use one) | The chef stands idle while the cooks cook, then the cooks stand idle while the chef writes. Slow. |
| Many clipboards (say five) | The chef runs far ahead. Your steering input waits in a long queue of tickets. The game feels laggy. |
| The plate-ready bell | The cooks paint onto a plate still on a customer's table. A torn picture. |
| The food-done bell | The waiter serves a half-cooked dish. A half-drawn picture. |

Two clipboards is the compromise: the chef and the cooks work at the same time, and the queue stays short.

---

## Words you need

| Term | Plain meaning | Precise meaning |
|---|---|---|
| Frame | One picture on screen | One iteration of `drawFrame`: one command buffer, one present |
| Frame in flight | A ticket the cooks have but have not finished | A submitted command buffer whose fence is not yet signalled |
| `MAX_FRAMES_IN_FLIGHT` | Number of clipboards | Size of every per-frame ring; `= 2` ([RendererConfig.h:13](../../src/renderer/RendererConfig.h)) |
| `m_currentFrame` | Which clipboard the chef uses now | Frame slot index, `0 .. MAX_FRAMES_IN_FLIGHT-1` |
| Swapchain | The restaurant's plates | A set of images owned by the presentation engine, lent to the app one at a time |
| `imageIndex` | Which plate we got | The index `vkAcquireNextImageKHR` returns; set by the driver, not by us |
| Fence | "Clipboard is back" signal the chef can hear | `VkFence`: signalled by the GPU when a queue submission finishes; waited by the host (CPU) |
| Semaphore (binary) | A bell between kitchen and waiter | `VkSemaphore`: signalled and waited by queue operations; orders GPU work, the host never waits on it here |
| Acquire | Ask for a free plate | `vkAcquireNextImageKHR`: returns an image index; signals a semaphore when the image is really free |
| Submit | Hand the ticket to the cooks | `vkQueueSubmit`: queues command buffers with wait semaphores, signal semaphores and a fence |
| Present | Tell the waiter to serve | `vkQueuePresentKHR`: queues the image for display after its wait semaphores signal |
| Stage mask | "Which steps of cooking must wait for the bell" | `pWaitDstStageMask`: pipeline stages that a semaphore wait blocks |
| UBO | The numbers written at the top of the ticket | Uniform buffer: small buffer of per-frame values (camera matrices) read by shaders |

---

## Part B: Guided code walk

Open [Renderer_Frame.cpp](../../src/renderer/Renderer/Renderer_Frame.cpp) next to this page. On the first pass,
**skip every `#ifdef SWISH_DEBUG_UI` block**; they are tools, not the frame.

Find these, in order:

| Line | Call | Owner |
|---|---|---|
| 28 | `waitForFence` | [SyncObjects.cpp:53](../../src/renderer/SyncObjects/SyncObjects.cpp) |
| 62 | `vkAcquireNextImageKHR` | inside the `acquireImage` lambda |
| 122 | `resetFence`, `resetBuffer` | after a successful acquire |
| 164 | `recordCommandBuffer` | P4 |
| 95 | `vkQueueSubmit` | inside `submitFrame` |
| 108 | `vkQueuePresentKHR` | inside `presentFrame` |
| 175 | `m_currentFrame = (m_currentFrame + 1) % MAX_FRAMES_IN_FLIGHT` | the end |

Note the trick: the lambdas are *defined* first and *called* near the bottom. Read the bottom half to see the
order things really happen.

### B0. Before `drawFrame`: input is read first

[App.cpp:114](../../src/core/App/App.cpp)

```cpp
        poll_events();
        process_key_bindings();
        m_camera_ctl.poll_input(m_window->getHandle(), m_renderer->get_camera(), dt, m_cursor_captured, debug_edit);
        update_car(dt, debug_edit);
        update_camera(dt, debug_edit);

        m_renderer->drawFrame(dt);
```

- The main loop reads keys and moves the car and camera.
- Only then does it call `drawFrame`.
- Remember this order. It matters for input lag in Part C: input is read *before* the fence wait.

### B1. How many clipboards

[RendererConfig.h:11](../../src/renderer/RendererConfig.h)

```cpp
// Frames the CPU may record ahead of the GPU: sizes every per-frame ring (UBOs, descriptor sets,
// framebuffers, sync objects, command buffers). Changing it needs a renderer-wide review.
static constexpr u32 MAX_FRAMES_IN_FLIGHT = 2;
```

- One constant sizes every per-frame array: command buffers, UBOs, fences, `imageAvailable` semaphores.
- "Ring" means the index wraps around: 0, 1, 0, 1, ...

### B2. Creating the sync objects

[SyncObjects.cpp:20](../../src/renderer/SyncObjects/SyncObjects.cpp)

```cpp
void SyncObjects::init(VkDevice device, uint32_t framesInFlight, uint32_t swapchainImageCount) {
    m_imageAvailable.resize(framesInFlight);
    m_inFlightFences.resize(framesInFlight);

    VkFenceCreateInfo fenceInfo{};
    fenceInfo.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fenceInfo.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    for (uint32_t i = 0; i < framesInFlight; i++) {
        m_imageAvailable[i] = createBinarySemaphore(device);
        VK_CHECK(vkCreateFence(device, &fenceInfo, nullptr, &m_inFlightFences[i]));
    }

    m_renderFinished.resize(swapchainImageCount);
    for (uint32_t i = 0; i < swapchainImageCount; i++) { m_renderFinished[i] = createBinarySemaphore(device); }
}
```

- Two arrays are sized by `framesInFlight` (2): `imageAvailable` and the fences.
- One array is sized by `swapchainImageCount` (usually 3): `renderFinished`. Two different sizes on purpose. Part C
  explains why.
- `VK_FENCE_CREATE_SIGNALED_BIT`: each fence starts "already signalled". So the very first wait returns at once.
  Without it, frame 0 would wait forever for a GPU job that never existed.

The header comment [SyncObjects.h:20](../../src/renderer/SyncObjects/SyncObjects.h) states the reason for the
per-image array:

```cpp
// renderFinished must be indexed by image, not by frame-in-flight slot, to
// satisfy VUID-vkQueueSubmit-pSignalSemaphores-00067. A binary semaphore
// waited on by vkQueuePresentKHR cannot be re-signaled until the presentation
// engine has consumed it, and the engine can hold an image across more than
// one CPU frame (MAILBOX in particular). Indexing by image ties the
// semaphore's lifetime to the resource being waited on.
```

### B3. Step 1: wait for the clipboard

[Renderer_Frame.cpp:27](../../src/renderer/Renderer/Renderer_Frame.cpp)

```cpp
void Renderer::drawFrame(float deltaTime) {
    m_syncObjects->waitForFence(m_device->getDevice(), m_currentFrame);
```

[SyncObjects.cpp:53](../../src/renderer/SyncObjects/SyncObjects.cpp)

```cpp
void SyncObjects::waitForFence(VkDevice device, uint32_t frameIndex) {
    // E3: a frame's fence normally signals in milliseconds; 5 s means the GPU hung (or MoltenVK lost the device).
    // Fail loudly instead of freezing the app forever.
    constexpr uint64_t kFenceTimeoutNs = 5'000'000'000ull;
    const VkResult     r = vkWaitForFences(device, 1, &m_inFlightFences[frameIndex], VK_TRUE, kFenceTimeoutNs);
    if (r == VK_TIMEOUT) throw std::runtime_error("SyncObjects: in-flight fence not signalled after 5 s (GPU hang?)");
    VK_CHECK(r);
}
```

- The CPU blocks here until the GPU finishes the frame that last used this slot. With two slots, that is the frame
  from two iterations ago (frame N-2).
- `5'000'000'000ull` is 5 seconds in nanoseconds. A healthy frame takes milliseconds. Five seconds means the GPU hung.
- On timeout it throws. A crash with a message beats a frozen window.

### B4. Step 2: ask for a plate

[Renderer_Frame.cpp:57](../../src/renderer/Renderer/Renderer_Frame.cpp)

```cpp
    auto acquireImage = [&]() -> std::optional<uint32_t> {
        uint32_t idx;
        // E3: 5 s instead of forever. A timeout (window occluded, display asleep, compositor stall) skips this frame;
        // the fence is only reset after a successful acquire, so the next frame's wait still passes.
        constexpr uint64_t kAcquireTimeoutNs = 5'000'000'000ull;
        VkResult r = vkAcquireNextImageKHR(m_device->getDevice(), m_swapchain->getSwapchain(), kAcquireTimeoutNs,
                                           m_syncObjects->getImageAvailable(m_currentFrame), VK_NULL_HANDLE, &idx);
        if (vkx::is_out_of_date(r)) {
            recreateSwapchain();
            return std::nullopt;
        }
        if (r == VK_TIMEOUT || r == VK_NOT_READY) {
            static bool logged = false;
            if (!logged)
                std::cerr << "[Renderer] swapchain acquire timed out (5 s); skipping frames until it returns\n";
            logged = true;
            return std::nullopt;
        }
        if (!vkx::is_presentable(r)) throw std::runtime_error("failed to acquire swap chain image!");
        return idx;
    };
```

- `vkAcquireNextImageKHR` returns `idx`: which plate we got. The driver chooses it, not us.
- The fourth argument is `getImageAvailable(m_currentFrame)`. The driver will ring this bell when the plate is truly
  free. The call can return *before* the plate is free. That is why there is a bell at all.
- The fifth argument, `VK_NULL_HANDLE`, is "no fence". Swish never makes the CPU wait for the plate.
- Out of date (window resized): rebuild the swapchain and skip this frame.
- Timeout: log once, skip this frame. Note the comment: the fence was *not* reset yet, so it is still signalled.
- `std::optional`: either a plate number or "no plate this time".

### B5. Step 3: wipe the clipboard

[Renderer_Frame.cpp:119](../../src/renderer/Renderer/Renderer_Frame.cpp)

```cpp
    auto imageIndex = acquireImage();
    if (!imageIndex) return;

    m_syncObjects->resetFence(m_device->getDevice(), m_currentFrame);
    m_commandManager->resetBuffer(m_currentFrame);
```

- Here the lambda is finally *called*.
- No image: return early. Note this also skips line 175, so `m_currentFrame` does not advance. The next call
  retries the same slot, whose fence is still signalled.
- Only after a good acquire: reset the fence to "unsignalled", and clear this slot's command buffer.
- `resetBuffer` is one line, [CommandManager.cpp:41](../../src/renderer/CommandManager/CommandManager.cpp):
  `vkResetCommandBuffer(m_buffers[frameIndex], 0)`. It is safe only because the fence wait proved the GPU is done
  with this buffer.

### B6. Step 4: write this frame's numbers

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

- Called from [Renderer_Frame.cpp:150](../../src/renderer/Renderer/Renderer_Frame.cpp) as
  `m_cameraUniforms->update(m_currentFrame, *m_camera);`.
- `m_cameraBuffers[frameIndex]`: one camera buffer *per slot*. The CPU writes slot 1's buffer while the GPU may
  still read slot 0's.
- `memcpy` into `.mapped()`: a plain CPU write into memory the GPU can read. No Vulkan call. Nothing stops a bad
  write except the fence wait from B3.

### B7. Step 5: record, then submit

[Renderer_Frame.cpp:79](../../src/renderer/Renderer/Renderer_Frame.cpp)

```cpp
    auto submitFrame = [&](uint32_t imageIndex) {
        VkSemaphore          waitSems[]   = {m_syncObjects->getImageAvailable(m_currentFrame)};
        VkSemaphore          signalSems[] = {m_syncObjects->getRenderFinished(imageIndex)};
        VkPipelineStageFlags waitStages[] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT |
                                             VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT};
        VkCommandBuffer      cmdBufs[]    = {m_commandManager->getBuffer(m_currentFrame)};

        auto si                 = vkx::makeSubmitInfo();
        si.waitSemaphoreCount   = 1;
        si.pWaitSemaphores      = waitSems;
        si.pWaitDstStageMask    = waitStages;
        si.commandBufferCount   = 1;
        si.pCommandBuffers      = cmdBufs;
        si.signalSemaphoreCount = 1;
        si.pSignalSemaphores    = signalSems;

        VK_CHECK(vkQueueSubmit(m_device->getGraphicsQueue(), 1, &si, m_syncObjects->getInFlightFence(m_currentFrame)));
    };
```

- **Wait** on `imageAvailable[m_currentFrame]`: the plate bell from acquire.
- **But only at** `waitStages`: colour output and early depth tests. Work before those stages (vertex shaders,
  compute, copies) may start before the plate is free. Part C has the details.
- **Signal** `renderFinished[imageIndex]`: indexed by the *plate*, not the clipboard.
- **Fence** `inFlightFence[m_currentFrame]`: the GPU signals it when this whole submission is done. Next time
  this slot comes round, B3 waits on it.
- Recording happens just before, at line 164: `recordCommandBuffer(m_currentFrame, *imageIndex);` (P4 covers it).

### B8. Step 6: present, and handle a changed window

[Renderer_Frame.cpp:98](../../src/renderer/Renderer/Renderer_Frame.cpp)

```cpp
    auto presentFrame = [&](uint32_t imageIndex) -> VkResult {
        VkSemaphore    waitSems[] = {m_syncObjects->getRenderFinished(imageIndex)};
        VkSwapchainKHR scs[]      = {m_swapchain->getSwapchain()};

        auto pi               = vkx::makePresentInfo();
        pi.waitSemaphoreCount = 1;
        pi.pWaitSemaphores    = waitSems;
        pi.swapchainCount     = 1;
        pi.pSwapchains        = scs;
        pi.pImageIndices      = &imageIndex;
        return vkQueuePresentKHR(m_device->getPresentQueue(), &pi);
    };

    auto handlePresent = [&](VkResult r) {
        if (vkx::swapchain_needs_recreation(r) || m_window->wasResized()) {
            recreateSwapchain();  // clears the window's resize flag
        } else if (!vkx::is_success(r)) {
            throw std::runtime_error("failed to present swap chain image!");
        }
    };
```

- Present waits on `renderFinished[imageIndex]`, the bell that submit rings. The CPU does not wait.
- `vkQueuePresentKHR` returns quickly. The real "show it" happens later, at the display's refresh.
- If the swapchain is out of date or suboptimal, or the window was resized, rebuild it.

### B9. Step 7: next clipboard

[Renderer_Frame.cpp:164](../../src/renderer/Renderer/Renderer_Frame.cpp)

```cpp
    recordCommandBuffer(m_currentFrame, *imageIndex);

    submitFrame(*imageIndex);
    handlePresent(presentFrame(*imageIndex));

#ifdef SWISH_DEBUG_UI
    // The controls window has its own swapchain, so presenting it never covers
    // the scene or interrupts the simulation frame above.
    m_debugUI.present();
#endif

    m_currentFrame = (m_currentFrame + 1) % MAX_FRAMES_IN_FLIGHT;
}
```

- The real order: record, submit, present, advance the slot.
- `% MAX_FRAMES_IN_FLIGHT` makes the slot go 0, 1, 0, 1.

### B10. Rebuilding the swapchain

[Renderer.cpp:210](../../src/renderer/Renderer/Renderer.cpp)

```cpp
void Renderer::recreateSwapchain() {
    assert(m_window && "recreateSwapchain before init(), m_window set to init");
    int width = 0, height = 0;
    m_window->getFramebufferSize(&width, &height);
    while ((width == 0 || height == 0) && !m_window->shouldClose()) {
        m_window->waitEvents();
        m_window->getFramebufferSize(&width, &height);
    }

    if (m_window->shouldClose()) return;

    wait_for_idle();

    m_swapchain->cleanup(m_device->getDevice());
```

- A minimised window has size 0 x 0. The loop sleeps until it is restored.
- `wait_for_idle()` calls `vkDeviceWaitIdle` ([Renderer.cpp:202](../../src/renderer/Renderer/Renderer.cpp)). It waits
  for *all* GPU work. Only then is it safe to destroy images that frames in flight may still use.
- A few lines later it calls `recreateRenderFinishedSemaphores`: the image count may change, so the per-image
  semaphores are rebuilt.

### One frame, in order

```mermaid
graph LR
    W["waitForFence(slot)"] --> A["acquire: signal imageAvailable[slot]"]
    A -->|"out of date"| R["recreateSwapchain"]
    A -->|"timeout"| X["return, slot unchanged"]
    A -->|"ok, imageIndex"| Z["resetFence + resetBuffer"]
    Z --> U["CPU updates: camera UBO[slot]"]
    U --> Rec["recordCommandBuffer"]
    Rec --> S["submit: wait imageAvailable[slot], signal renderFinished[image], fence[slot]"]
    S --> P["present: wait renderFinished[image]"]
    P --> H["handlePresent"]
    H --> N["slot = (slot + 1) % 2"]
```

---

## Part C: Rigor

### C1. Definitions (spec terms)

- **Queue operation.** Work the device does in order of submission: a batch of command buffers, a semaphore signal
  or wait, a present.
- **Fence.** A host-visible binary object. A queue submission may name one fence. The fence becomes signalled
  when every command in that submission has completed, including its semaphore signal operations.
  `vkWaitForFences` blocks the host until that happens. `vkResetFences` sets it back to unsignalled.
  It is a CPU-visible *completion* signal.
- **Binary semaphore.** A device-side object with two states. A *signal operation* sets it; a *wait operation*
  consumes it and sets it back to unsignalled. It orders GPU work against other GPU work (or the presentation
  engine). The host cannot wait on a binary semaphore.
- **Execution dependency.** "Operations in the first scope happen before operations in the second scope." A
  semaphore signal's first scope is everything submitted before it. A semaphore wait's second scope is the
  listed stages (`pWaitDstStageMask`) of the commands submitted after it, and every stage logically later.
- **Memory dependency.** An execution dependency that also makes writes *available* and *visible*. Semaphore
  signal/wait pairs and fence waits include memory dependencies over all device memory.
- **Host write ordering.** Host writes to mapped memory done before `vkQueueSubmit` are visible to that
  submission's commands, if the memory is host-coherent (or was flushed).

### C2. The happens-before chain of one frame

Write $\to$ for "happens before". Let frame $k$ use slot $s = k \bmod N$ and image $i$. Let $f_s$ be the fence,
$A_s$ = `imageAvailable[s]`, $R_i$ = `renderFinished[i]`.

$$
\begin{aligned}
&\text{GPU done}(k-N) \to \text{signal}(f_s) \to \text{hostWait}(f_s) && \text{(B3)}\\
&\to \text{acquire}(k,\ \text{signals } A_s \text{ when } i \text{ is free}) && \text{(B4)}\\
&\to \text{reset}(f_s),\ \text{reset}(\text{cmd}_s),\ \text{hostWrite}(\text{UBO}_s) && \text{(B5, B6)}\\
&\to \text{submit}_k:\ \text{wait}(A_s)\ @\ \text{stages } W \to \text{execute}(\text{cmd}_s) \to \text{signal}(R_i),\ \text{signal}(f_s) && \text{(B7)}\\
&\to \text{present}_k:\ \text{wait}(R_i) \to \text{display}(i) && \text{(B8)}
\end{aligned}
$$

The CPU edges are *program order* on one thread. The GPU edges are *semaphore* edges. The two links between them
are the submit call (CPU to GPU) and the fence (GPU to CPU).

**What this means:** every arrow is either "same thread, earlier line" or a named sync object; there is no edge that
relies on luck or timing.

### C3. Invariant: the CPU is at most $N$ frames ahead

Let $S(t)$ = frames submitted by time $t$. Let $C(t)$ = frames whose GPU work has completed. Claim:

$$
0 \le S(t) - C(t) \le N \quad \text{for all } t.
$$

Proof by induction on the frame number $k$ (counting only frames that reach submit):

1. Frame $k$ uses slot $s = k \bmod N$. Before it submits, it waits on $f_s$ (B3).
2. The last submission that named $f_s$ is frame $k-N$ (the previous user of slot $s$). If $k < N$, no submission
   named it, and $f_s$ is signalled at creation (`VK_FENCE_CREATE_SIGNALED_BIT`).
3. The fence is reset (B5) only after the wait, and only on the path that then submits. A skipped frame returns
   before the reset and does not advance the slot. So between frame $k-N$'s submit and frame $k$'s wait, nothing
   else resets or signals $f_s$.
4. So the wait returns only when frame $k-N$ is complete: $C \ge k-N+1$ when frame $k$ is submitted, and then
   $S = k+1$.
5. Hence $S - C \le (k+1) - (k-N+1) = N$.

**What this means:** with two slots, at most two frames are ever queued or running on the GPU; the CPU cannot
run further ahead.

### C4. No per-frame resource is written while the GPU reads it

Take a per-slot resource $X_s$: the command buffer `cmd_s` or the camera buffer `UBO_s`.

- The GPU reads $X_s$ only during the execution of frames $j$ with $j \equiv s \pmod N$.
- The CPU writes $X_s$ in frame $k$ only after $\text{hostWait}(f_s)$, which follows the completion of frame $k-N$
  (C3, step 4).
- Frames $j < k-N$ with the same slot completed even earlier: by the same argument, frame $k-N$ itself waited on
  $f_s$, which proved frame $k-2N$ complete, and so on down (induction).
- Frames $j > k$ with the same slot are not submitted yet.

So the GPU reads of $X_s$ by other frames all happen before the write, or after the submit that follows it:

$$
\text{GPU reads}(X_s, k-N) \to \text{signal}(f_s) \to \text{hostWait}(f_s) \to \text{hostWrite}(X_s, k) \to \text{submit}_k \to \text{GPU reads}(X_s, k).
$$

**What this means:** the fence is exactly the proof that the clipboard is back before the chef writes on it.

One honest caveat. The camera buffer is created with `VMA_MEMORY_USAGE_AUTO` and
`HOST_ACCESS_SEQUENTIAL_WRITE` ([GpuResource.h:127](../../src/renderer/GpuResource/GpuResource.h)), and the code
never calls a flush. That is correct only if the chosen memory type is `HOST_COHERENT`. On Apple GPUs it is in
practice. I did not verify the memory type chosen on the Arch GPU.

### C5. Why `imageAvailable` is per slot and `renderFinished` is per image

A binary semaphore may only be signalled when it is unsignalled and has no pending wait. So before reuse, we must
*know* its last wait has executed.

- $A_s$ is waited by $\text{submit}_k$. That wait is part of the submission that signals $f_s$. When we wait $f_s$
  in frame $k+N$, the wait on $A_s$ has executed. So $A_s$ is free to reuse in frame $k+N$'s acquire. Per slot
  works. (We cannot index it per image: we do not know $i$ until acquire returns, and acquire needs the semaphore.)
- $R_i$ is waited by $\text{present}_k$. Present has no fence here, so the CPU never learns when that wait
  executed. If $R$ were per slot, frame $k+N$ could signal $R_s$ while the presentation engine still holds an
  unconsumed wait on it. That is the validation error `VUID-vkQueueSubmit-pSignalSemaphores-00067` named in
  [SyncObjects.h:20](../../src/renderer/SyncObjects/SyncObjects.h).
- Per image fixes it. Acquire returns image $i$ again only after the engine is done with its last present of $i$.
  That present's wait on $R_i$ must have executed by then. So the next signal of $R_i$ is safe.

**What this means:** reuse a semaphore only when some event you already wait on proves its last wait is done; for
`imageAvailable` that event is the fence, for `renderFinished` it is getting the same image back.

### C6. Why the fence reset comes after acquire

Suppose the order were wait, reset, acquire. Acquire times out (B4) and the frame returns. Now $f_s$ is
unsignalled, but no submission names it. Two frames later the loop waits on $f_s$ again. Nothing will ever signal
it. The 5 s timeout fires and the app throws "GPU hang?" though the GPU is fine.

With the real order (wait, acquire, reset), a skipped frame leaves $f_s$ signalled. The retry passes the wait.

**What this means:** reset a fence only on the path that is guaranteed to submit work that signals it again.

### C7. The stage mask: what can start before the image is ready

`waitStages` is `COLOR_ATTACHMENT_OUTPUT | EARLY_FRAGMENT_TESTS`. A semaphore wait blocks only those stages, and
stages logically after them, for the commands in this submission. Stages logically *before* them in the graphics
pipeline (vertex input, vertex shader), and stages not in that pipeline (compute, transfer), may run early.

So the GPU may start vertex work, compute work and copies of frame $k$ while the swapchain image is still on
screen. It may not write colour, or run early depth tests, until the acquire semaphore signals.

Two notes. First, `COLOR_ATTACHMENT_OUTPUT` is the classic choice: the image is first written at that stage.
Second, adding `EARLY_FRAGMENT_TESTS` also holds back depth testing in *every* pass of the frame, including the
G-buffer pass that never touches the swapchain image. That costs some overlap. I believe it is inherited from the
Khronos tutorial's depth-buffer chapter; I did not find a Swish comment that explains it, so treat the reason as
unknown.

**What this means:** the stage mask says "wait at the plating step, not at the door", so prep work can begin
before the plate arrives.

### C8. Throughput: why one slot serialises

Let $c$ = CPU time per frame (update + record), $g$ = GPU time per frame. Ignore vsync for now.

With $N = 1$: frame $k$'s CPU work starts only after frame $k-1$'s GPU work ends, and the GPU starts only after the
submit. Nothing overlaps:

$$
P_1 = c + g.
$$

With $N \ge 2$: the CPU records frame $k$ while the GPU runs frame $k-1$. In steady state the slower worker sets
the pace and the other one waits:

$$
P_{N\ge 2} = \max(c, g).
$$

Example, checked by simulation: $c = 8$ ms, $g = 12$ ms.

- $N = 1$: $P = 20$ ms, so $1000/20 = 50$ frames per second.
- $N = 2$: $P = \max(8, 12) = 12$ ms, so $1000/12 \approx 83.3$ frames per second.
- $N = 3$: still 12 ms. A third slot buys no throughput once the GPU is the bottleneck.

Now add vsync. Swish uses `VK_PRESENT_MODE_FIFO_KHR` ([Swapchain.cpp:127](../../src/renderer/Swapchain/Swapchain.cpp)),
so at most one new image per refresh. At 60 Hz the refresh period is $T = 1000/60 \approx 16.67$ ms. With $N=2$,
$P = 12$ ms $< T$, so every refresh gets a new frame: a steady 60. With $N=1$, $P = 20$ ms $> T$, so some refreshes
repeat the old frame (visible judder).

**What this means:** a second slot turns "add the two times" into "take the larger time"; a third slot adds nothing
if the GPU is already busy all the time.

### C9. Latency: input-to-photon, a simple model

This is a model, not a measurement. Assumptions: steady state; the fence wait is the only thing that throttles the
loop (the GPU is the bottleneck, or $N=1$); acquire never blocks; present cost is zero.

Swish samples input at the top of the loop, *before* the fence wait (B0). Let $E_k$ = time the GPU finishes
frame $k$, $P$ = loop period. In steady state:

1. Iteration $k$ starts right after iteration $k-1$ submits. Iteration $k-1$ waited for $E_{(k-1)-N}$ and then
   recorded for $c$. So input is sampled at $s_k = E_{k-1-N} + c$.
2. The GPU finishes one frame per period, so $E_k = E_{k-1-N} + (N+1)P$.
3. Subtract:

$$
L_{\text{render}} = E_k - s_k = (N+1)\,P - c.
$$

Check: for $N=1$, $P = c+g$, so $L = 2(c+g) - c = c + 2g$. For $N \ge 2$ and GPU-bound, $P = g$, so
$L = (N+1)g - c$. Both match a step-by-step event simulation exactly ($c=8, g=12$: 32, 28, 40 ms for $N = 1, 2, 3$).

Then the display adds $D$: the wait for the next refresh plus scanout to your pixel. A rough range is
$0 \le D \lesssim T$ (it can be more if present images queue up). Total:

$$
L \approx (N+1)\,P - c + D.
$$

Numbers at 60 Hz, assuming the loop runs at exactly $P = T = 16.67$ ms and $c = 5$ ms:

| $N$ | $(N+1)T - c$ | plus $D = T$ |
|---|---|---|
| 1 | 28.3 ms | 45.0 ms |
| 2 | 45.0 ms | 61.7 ms |
| 3 | 61.7 ms | 78.3 ms |

Each extra slot costs one full frame period of lag, about 16.7 ms at 60 Hz.

A side result: if input were sampled *after* the fence wait, the simulation gives $L = N \cdot g$ for $N\ge2$
(24 ms instead of 28 ms in the example), and $c + g$ for $N=1$. Sampling late saves $g - c$ here. This is the idea
behind "late latching" in VR. Swish does not do it.

Two honest limits. First, when the GPU is light and FIFO vsync is the limit, the throttle moves from the fence to
acquire: the swapchain queue (about 3 images) sets the depth, not $N$. Second, the display term depends on the OS
compositor, which this model ignores.

**What this means:** lag is roughly "frames in the queue plus one, times frame time"; more slots make it smoother
under load but every slot adds a frame of lag.

### C10. The ring-buffer view (HFT nugget)

The frame slots are a bounded single-producer, single-consumer ring buffer:

| Ring buffer | Frame loop |
|---|---|
| Producer thread | CPU (records frames) |
| Consumer thread | GPU queue (executes frames) |
| Capacity | $N$ = `MAX_FRAMES_IN_FLIGHT` |
| Write index | `m_currentFrame` |
| "Slot is free" flag | fence `f_s` signalled |
| Producer blocks when full | `waitForFence` |
| Publish (release store) | `vkQueueSubmit` |
| Consume complete (release) | GPU signals the fence |

The invariant $S - C \le N$ (C3) is exactly "the producer never laps the consumer". If it did, the producer would
overwrite a slot the consumer is still reading. In HFT that is a corrupted market-data message. Here it is a
corrupted command buffer or camera matrix.

**What this means:** if you understand a lock-free SPSC queue, you already understand frames in flight.

### The timeline, three frames, $N = 2$

```mermaid
sequenceDiagram
    participant CPU
    participant GPU as GPU queue
    participant PE as Presentation engine
    Note over CPU: frame 0, slot 0 (fence 0 starts signalled)
    CPU->>PE: acquire, give me an image
    PE-->>GPU: signal imageAvailable[0] when image 0 is free
    CPU->>GPU: submit cmd[0], wait imageAvailable[0], signal renderFinished[0] + fence 0
    CPU->>PE: present image 0, wait renderFinished[0]
    Note over CPU: frame 1, slot 1 (fence 1 starts signalled)
    CPU->>PE: acquire
    PE-->>GPU: signal imageAvailable[1] when image 1 is free
    GPU-->>PE: frame 0 done, signal renderFinished[0]
    GPU-->>CPU: signal fence 0
    CPU->>GPU: submit cmd[1], signal renderFinished[1] + fence 1
    CPU->>PE: present image 1, wait renderFinished[1]
    PE->>PE: show image 0 at next refresh
    Note over CPU: frame 2, slot 0 again
    CPU->>CPU: wait fence 0 (already signalled, passes)
    CPU->>PE: acquire
    PE-->>GPU: signal imageAvailable[0] when image 2 is free
    GPU-->>PE: frame 1 done, signal renderFinished[1]
    GPU-->>CPU: signal fence 1
    CPU->>GPU: submit cmd[0], signal renderFinished[2] + fence 0
    CPU->>PE: present image 2, wait renderFinished[2]
```

Note in frame 2: the slot is 0 again, but the image is 2. Slot and image are different counters.

---

## Part D: Intuition, derived

1. **Suppose there were no fence.** The CPU would reset `cmd[0]` while the GPU is still executing it. Vulkan says
   resetting a pending command buffer is invalid; in practice you get garbage or a device loss. **So we need a
   signal the CPU can wait on: a fence.**
2. **Suppose only one slot, with a fence.** Now it is safe, but the CPU waits for the GPU to finish everything before
   it starts the next frame. Frame time is $c + g$. **So we need a second slot, so the CPU can fill one while the GPU
   reads the other.**
3. **Suppose two slots but one shared camera buffer.** The CPU writes frame $k$'s camera while the GPU still reads
   frame $k-1$'s. The picture uses a mix of two cameras. **So every resource the CPU writes per frame needs one copy
   per slot.** That is why `MAX_FRAMES_IN_FLIGHT` sizes every ring.
4. **Suppose the CPU waited for the swapchain image with a fence.** It would block until the image leaves the
   screen, even though most of the frame (shadows, G-buffer vertex work) does not need that image. **So the image
   handoff uses a GPU-side semaphore, with a stage mask, and the CPU never waits on it.**
5. **Suppose `renderFinished` were per slot.** The CPU cannot see when present consumed it. A fast loop could
   re-signal it too early. **So it must be tied to the thing whose reuse we *can* observe: the image index.**

---

## Check yourself

Write your guess first. Then open the answer.

1. What is a **fence**? Who signals it, who waits on it?

> [!success]- Answer
> A host-visible completion signal. The GPU signals it when the submission that names it finishes. The CPU waits on
> it with `vkWaitForFences` (B3) and resets it with `vkResetFences` (B5).

2. What is a **semaphore**? Who signals it, who waits on it? Why can't the CPU wait on one here?

> [!success]- Answer
> A binary semaphore orders queue operations. Acquire (presentation engine) or a submit signals it; a submit or a
> present waits on it. These are binary semaphores; the host has no wait call for them. (Timeline semaphores can be
> waited by the host, but Swish does not use them here.)

3. Name the semaphore that `vkAcquireNextImageKHR` signals, and the one `vkQueuePresentKHR` waits on.

> [!success]- Answer
> Acquire signals `imageAvailable[m_currentFrame]`. Present waits on `renderFinished[imageIndex]`.

4. `m_currentFrame` and `imageIndex` are different numbers. What does each one count? Why is `imageAvailable`
   indexed by `m_currentFrame` but `renderFinished` by `imageIndex`?

> [!success]- Answer
> `m_currentFrame` is our slot (0 or 1), chosen by us. `imageIndex` is the swapchain image (often 0 to 2), chosen by
> the driver. `imageAvailable` is needed before we know the image, and the slot fence proves its last wait ran.
> `renderFinished` is waited by present, which has no fence; only getting the same image back proves that wait ran (C5).

5. The fence is reset *after* the acquire, not before. What would go wrong if it were reset before and the
   acquire then timed out? (The comment at line 59 is a clue.)

> [!success]- Answer
> The fence would be unsignalled with no submit to signal it. The next wait on that slot would block for 5 s and
> throw "GPU hang?" (C6).

6. `waitStages` in `submitFrame` is `COLOR_ATTACHMENT_OUTPUT | EARLY_FRAGMENT_TESTS`. What does that let the GPU
   start before the swapchain image is ready?

> [!success]- Answer
> Everything before those stages: vertex input and vertex shading, plus compute and transfer work. Colour writes and
> early depth tests wait for the semaphore (C7).

7. What breaks if you delete the `waitForFence` line? Predict first, then reason about the command buffer.

> [!success]- Answer
> The CPU could reset and re-record `cmd[s]` and overwrite `UBO[s]` while the GPU still executes them. Resetting a
> pending command buffer is invalid; validation layers report it, and without them you get corrupt frames or a lost
> device. Also the fence would be reset while possibly unsignalled, and the CPU could run unbounded frames ahead.

8. When is `recreateSwapchain` called, and why must no frame be in flight when it runs?

> [!success]- Answer
> When acquire returns out of date, when present returns out of date or suboptimal, or when the window was resized
> (B4, B8); also from the debug SSAA button. Frames in flight may still read the old swapchain images and their
> views; destroying them under the GPU is invalid. So it calls `vkDeviceWaitIdle` first (B10).

9. The GPU takes 14 ms per frame, the CPU 9 ms. What is the frame time with $N=1$ and with $N=2$? Does $N=2$ hold
   60 Hz?

> [!success]- Answer
> $N=1$: $9 + 14 = 23$ ms. $N=2$: $\max(9, 14) = 14$ ms. Yes: $14 < 16.67$ ms, so FIFO vsync shows a new frame each
> refresh.

10. Someone sets `MAX_FRAMES_IN_FLIGHT = 3` to "fix stutter". Using C9, what do they pay?

> [!success]- Answer
> About one extra frame period of input lag: roughly 16.7 ms at 60 Hz in the model. Throughput gains nothing if the
> GPU is already the bottleneck.

11. Acquire times out three frames in a row. What is `m_currentFrame` after those three calls, and why is the next
    successful frame safe?

> [!success]- Answer
> Unchanged: the early `return` skips line 175. The fence of that slot was never reset, so it is still signalled,
> and the next wait passes at once.

12. Why does `SyncObjects::init` create fences with `VK_FENCE_CREATE_SIGNALED_BIT`?

> [!success]- Answer
> The first $N$ frames wait on fences that no submission has named yet. Created signalled, those waits pass
> immediately. Created unsignalled, frame 0 would block until the 5 s timeout and throw.

13. In the ring-buffer view, which line is the "producer blocks when the buffer is full" check?

> [!success]- Answer
> `waitForFence` at [Renderer_Frame.cpp:28](../../src/renderer/Renderer/Renderer_Frame.cpp).

---

## Draw it

A timeline with two rows, **CPU** and **GPU**, three frames wide, with `MAX_FRAMES_IN_FLIGHT = 2`. Mark every
wait, signal, submit and present. Use arrows for "signals", and a bar for "waits". Then mark the moment the CPU
blocks on frame N-2's fence.

Then draw it a second time with $c = 8$ ms and $g = 12$ ms to scale. Measure the period. It should be 12 ms.
Draw it a third time with $N = 1$. The period should be 20 ms.

## Explain it (out loud, code closed)

- Walk through one frame from `waitForFence` to `m_currentFrame + 1`, naming every sync object.
- Why two frames in flight, not one or five? What does each extra frame buy, and what does it cost?
- Prove, in four sentences, that the CPU never writes `UBO[s]` while the GPU reads it.
- Explain why `renderFinished` has 3 entries and `imageAvailable` has 2.

> [!question] Interview nugget: GPU driver team (NVIDIA, AMD, Apple)
> "A user says your game has 50 ms of input lag at 60 fps. Using your frame loop, where does that lag come from,
> and which number would you change?"

> [!question] Interview nugget: HFT / low-latency
> "A fence is a CPU-GPU handshake; a ring buffer of N slots is the same pattern between two CPU threads. What
> goes wrong if the producer laps the consumer?"

> [!question] Interview nugget: graphics engine team
> "Your input is read before the fence wait. Move it after. How much latency do you save, and when do you save
> nothing?"

The later workbook tasks [08](../08-frame-loop-and-fences/README.md) and [45 (planned)](../README.md) change
this code. Do not start them until this page is ticked.

---

## Guided references

Read in this order. Each item says where to look and what it answers.

1. **Khronos Vulkan tutorial**, [docs.vulkan.org/tutorial](https://docs.vulkan.org/tutorial/latest/00_Introduction.html).
   Read the "Drawing" chapters: "Rendering and presentation", then "Frames in flight". Answers: what fences and
   semaphores are, and why the tutorial ends with two frames in flight. Swish's loop is this code, grown up.
2. **Vulkan guide, synchronization**, [docs.vulkan.org/guide/latest/synchronization.html](https://docs.vulkan.org/guide/latest/synchronization.html).
   Read the first sections, up to the overview of fences and semaphores. Answers: which object to use for
   CPU-GPU versus GPU-GPU ordering (C1).
3. **Vulkan guide, swapchain semaphore reuse**, [docs.vulkan.org/guide/latest/swapchain_semaphore_reuse.html](https://docs.vulkan.org/guide/latest/swapchain_semaphore_reuse.html).
   Read all of it; it is short. Answers: why `renderFinished` is per image (C5).
4. **Vulkan guide, WSI**, [docs.vulkan.org/guide/latest/wsi.html](https://docs.vulkan.org/guide/latest/wsi.html).
   Read the parts on present modes and swapchain recreation. Answers: what FIFO means and when a swapchain goes out
   of date (B8, B10).
5. **Arntzen, Yet another blog explaining Vulkan synchronization**,
   [themaister.net](https://themaister.net/blog/2019/08/14/yet-another-blog-explaining-vulkan-synchronization/).
   Read the sections on execution dependencies, semaphores and `pWaitDstStageMask`. Answers: what the stage mask
   really lets run early (C7). Read it again after P4.
6. **Vulkan spec, synchronization chapter**, [docs.vulkan.org/spec/latest/chapters/synchronization.html](https://docs.vulkan.org/spec/latest/chapters/synchronization.html).
   Look up only "Fences", "Semaphores" and "Semaphore Waiting". Answers: the exact rules behind C1 and C3. Do not
   read it front to back.
7. **vkguide.dev**, [vkguide.dev](https://vkguide.dev/). Read the chapter that builds the main render loop with
   per-frame data. Answers: how a modern engine groups per-frame resources into one struct (Swish uses parallel
   arrays instead).
8. **Khronos synchronization examples**, [GitHub wiki](https://github.com/KhronosGroup/Vulkan-Docs/wiki/Synchronization-Examples).
   Find the swapchain image acquire and present example. Answers: the standard stage mask for the acquire wait,
   to compare with Swish's (C7).
9. **Preshing, An introduction to lock-free programming**,
   [preshing.com](https://preshing.com/20120612/an-introduction-to-lock-free-programming/), then
   [acquire and release semantics](https://preshing.com/20120913/acquire-and-release-semantics/). Answers: the CPU
   side of the ring-buffer analogy (C10).
10. **Real-Time Rendering, 4th ed.**, [realtimerendering.com](https://www.realtimerendering.com/). Chapter 23,
    "Graphics Hardware", and the parts of chapter 18 ("Pipeline Optimization") on CPU/GPU parallelism. Answers:
    why throughput is set by the slowest stage (C8). Ask the library for the book.
11. **Swish's own notes**: the frame section of [src/renderer/README.md](../../src/renderer/README.md). Read last.
    If it disagrees with the code, the code is right; write the mismatch down.

# 08. Frame loop order and fences

> **Kind:** 🧱 frame correctness · **Effort:** 1 day (estimate) · **Needs:** 02 (validation build) ·
> **Audit ids:** VK-21, VK-05, VK-06
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `Renderer_Frame.cpp` at line 119 and list every call between the fence reset (122) and the submit (166)
> - [ ] **Measure:** save a one-minute validation log and count the `Semaphore`, `Fence` and `AcquireNextImage` lines
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** a frame loop where nothing that can throw sits between the fence reset and the submit, plus safe resize
> - [ ] **Done-check:** a test throw at frame 100 no longer leaves an unsignalled fence
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

Every frame the program does the same five things: wait for an old frame to finish, borrow a screen image, write
down the drawing commands, hand them to the graphics card, and show the image. A **fence** is the "this frame is
finished" flag. A **semaphore** is the same kind of flag, but only the graphics card reads it.

Think of a restaurant with two order pads (`MAX_FRAMES_IN_FLIGHT = 2`). The waiter may not reuse a pad until the
kitchen rings the bell for it. Today the waiter silences the bell *before* writing the order. If he drops the pad
on the way to the kitchen, the bell never rings and he waits for ever.

This task puts the steps in the safe order, and makes resizing the window (even down to nothing) harmless.

## Why it matters

All three audit findings were checked against the code on 2026-11-26 and **all three are still open**.

- **VK-21.** The fence is reset 44 lines before the submit. Any exception in between leaves the fence unsignalled
  and the image-available semaphore signalled with nobody waiting on it. Today nothing catches exceptions
  (`main` has no `try`), so a throw ends the program. The hang becomes real the day someone adds a `catch` so a
  bad preset does not kill a session. The loop is also wrong on paper either way.
- **VK-21, second part.** The submit waits for the screen image at `EARLY_FRAGMENT_TESTS` as well as
  `COLOR_ATTACHMENT_OUTPUT`. Only the last pass touches the screen image, and it has no depth. The extra stage
  makes the shadow and G-buffer passes wait for the display for no reason.
- **VK-05.** Bloom is a quarter of the render size, AO and god-rays a half. Integer division gives 0 for a window
  under 4 pixels. A zero-sized image is illegal and crashes.
- **VK-06.** The camera's aspect ratio is set once at scene start. Resize or go fullscreen and the picture is
  stretched.

## What exists today

| File | What is there now |
|---|---|
| [`Renderer_Frame.cpp:28`](../../src/renderer/Renderer/Renderer_Frame.cpp) | `waitForFence` for this frame slot. First line of `drawFrame`. |
| [`Renderer_Frame.cpp:57-77`](../../src/renderer/Renderer/Renderer_Frame.cpp) | `acquireImage` lambda. `vkAcquireNextImageKHR` at line 62 with a 5 s timeout (line 61). Out-of-date recreates the swapchain; a timeout skips the frame. |
| [`Renderer_Frame.cpp:79-96`](../../src/renderer/Renderer/Renderer_Frame.cpp) | `submitFrame`. Wait stages at 82-83 (includes `EARLY_FRAGMENT_TESTS`). `vkQueueSubmit` at 95. Signals `getRenderFinished(imageIndex)`. |
| [`Renderer_Frame.cpp:98-117`](../../src/renderer/Renderer/Renderer_Frame.cpp) | `presentFrame` (`vkQueuePresentKHR` at 108) and `handlePresent`. The only `wasResized()` check is at 112, after a whole frame was drawn. |
| [`Renderer_Frame.cpp:119-166`](../../src/renderer/Renderer/Renderer_Frame.cpp) | The body. Acquire 119, **fence reset 122**, command buffer reset 123, debug UI 128, `apply_debug_params` 130, pass CPU work 138 and 159, record 164, submit 166. |
| [`Renderer.cpp:56-58`](../../src/renderer/Renderer/Renderer.cpp) | `init` reads the framebuffer size and creates the swapchain. No wait if the window starts at 0 x 0. |
| [`Renderer.cpp:217-245`](../../src/renderer/Renderer/Renderer.cpp) | `recreateSwapchain`. Waits while the size is zero (221-224), waits for idle, rebuilds the swapchain, the per-image semaphores (237) and the post chain (240-243). Does not touch the camera. |
| [`SyncObjects.h:9-26`](../../src/renderer/SyncObjects/SyncObjects.h) | Explains the two sizes: fence and image-available per frame slot, render-finished **per swapchain image**. This part is already right. |
| [`SyncObjects.cpp:53-64`](../../src/renderer/SyncObjects/SyncObjects.cpp) | `waitForFence` throws after 5 s. `resetFence`. |
| [`RendererConfig.h:13`](../../src/renderer/RendererConfig.h) | `MAX_FRAMES_IN_FLIGHT = 2`. |
| [`PostProcessManager.cpp:28-30, 80-82`](../../src/renderer/PostProcessManager/PostProcessManager.cpp) | The `/ 4` and `/ 2` extents, typed twice (init and recreate). Line 84: recreate ignores `swapchainFormat`. |
| [`AppInit.cpp:313, 373, 410`](../../src/core/App/AppInit.cpp) | `aspect = width / height` with no guard, then `set_perspective`. |
| [`Camera.h:50-59`](../../src/scene/Camera/Camera.h) | `set_perspective`, `get_fov`, `get_aspect`, `get_near`, `get_far`. |

## Measure first

1. With the validation build from task 02, run for a minute and save the log. Count lines that mention
   `Semaphore`, `Fence` or `AcquireNextImage`.
2. Add one temporary line after the fence reset: `throw std::runtime_error("test");` on frame 100. Note what
   happens (expected today: the program terminates). **Remove it afterwards.**
3. Drag the window to a wide strip, then to full screen. Take a window screenshot of each. Is a round wheel
   still round?
4. Make the window as small as the window manager allows (a Hyprland window rule can force it). Crash or not?

Prediction: "after moving the reset, a throw at frame 100 leaves the fence ___ and the semaphore ___".

## Your task

1. Put the frame in the canonical order: wait, acquire, do all work that can fail, reset the fence, submit,
   present. Nothing that can throw may sit between the fence reset and the submit.
2. Decide what happens to the acquired image and its semaphore if recording throws. Write that decision down
   in a comment.
3. Check for a pending resize before acquiring, not only after presenting.
4. Wait for the screen image at the one stage that needs it.
5. Make every derived extent at least 1 x 1, from one function, and make `init` survive a 0 x 0 window.
6. Update the camera's aspect ratio whenever the swapchain is recreated. Guard the three divisions in `AppInit`.
7. Add a unit test for the pure helpers (extent clamp, aspect).

The order to reach:

```mermaid
sequenceDiagram
    participant CPU as CPU (drawFrame)
    participant GPU as GPU queue
    participant WSI as Swapchain
    CPU->>GPU: wait fence[slot] (frame N-2 done)
    CPU->>WSI: acquire image, signals imageAvailable[slot]
    Note over CPU: update UBOs, record commands (may throw)
    CPU->>CPU: reset fence[slot] (point of no return)
    CPU->>GPU: submit: wait imageAvailable[slot], signal renderFinished[image] and fence[slot]
    CPU->>WSI: present: wait renderFinished[image]
    Note over CPU: slot = (slot + 1) % MAX_FRAMES_IN_FLIGHT
```

Fences and image-available are counted per **frame slot**, because the CPU needs them before it knows which
image it will get. Render-finished is counted per **swapchain image**, because the display may hold an image,
and its semaphore, for longer than one CPU frame. Swish already does this ([`SyncObjects.h:20-26`](../../src/renderer/SyncObjects/SyncObjects.h)).

## Done when

- [ ] `resetFence` is the last statement before `submitFrame`, and a comment says why
- [ ] the temporary throw at frame 100 no longer leaves an unsignalled fence (log the fence status with
      `vkGetFenceStatus` in your test code, then remove the test code)
- [ ] the validation log from step 1 has no new lines; ideally fewer
- [ ] a 16:9 and a 21:9 window screenshot show round wheels
- [ ] the smallest window you can make does not crash; minimise and restore works
- [ ] a new test, for example `"derived extents never reach zero"`, passes in `make test` and `make test-debug`
- [ ] rain 0 looks the same as before at the default window size (screenshot with `scripts/arch/snap.sh`)
- [ ] no shader changed, so `tests/golden/release_spv.sha256` still matches. If it does not, something else
      changed. Never regenerate a golden to make this pass (see [`tests/golden/README.md`](../../tests/golden/README.md))

## Think about it first

1. Between line 119 and line 166, which calls can throw? Which of them need the image index?
2. After a successful acquire, what state is the image-available semaphore in? What may you legally do with a
   binary semaphore in that state?
3. Why are there two fences but (usually) three render-finished semaphores?
4. `submitFrame` waits at `COLOR_ATTACHMENT_OUTPUT`. Which part of the composite render pass must also name
   that stage, so the image's layout change waits too?
5. If `vkQueueSubmit` itself fails after the fence was reset, can you recover? Should you try?

> [!question] Interview nugget: NVIDIA, AMD
> "Why are fences counted per frame in flight but render-finished semaphores per swapchain image?" You only feel that asymmetry after you have read the present path yourself.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - `Renderer::drawFrame`, [`Renderer_Frame.cpp:119-166`](../../src/renderer/Renderer/Renderer_Frame.cpp).
> - `submitFrame` wait stages, lines 82-83.
> - `handlePresent`, line 112, for the resize flag. `Window::wasResized` in
>   [`Window.h:38`](../../src/core/Window/Window.h).
> - `Renderer::recreateSwapchain`, [`Renderer.cpp:217`](../../src/renderer/Renderer/Renderer.cpp), and `init`
>   at 56-58.
> - The composite pass dependency: `makePass` in
>   [`PostProcessManager_Passes.cpp:19-36`](../../src/renderer/PostProcessManager/PostProcessManager_Passes.cpp).
> - Extents: [`PostProcessManager.cpp:28-30`](../../src/renderer/PostProcessManager/PostProcessManager.cpp) and
>   80-82. `scaleExtent` at 201.

> [!hint]- Hint 2: the approach
>
> Work in this order, one change at a time.
>
> 1. Move the fence reset down to just above the submit. That alone fixes the "waits for ever" half.
> 2. Now think about the other half. After acquire, you hold an image and a signalled semaphore. If recording
>    throws you cannot simply try again next frame: acquiring with a semaphore that is already signalled is not
>    allowed. The cheap recovery is to throw the swapchain away. `recreateSwapchain` already waits for idle and
>    rebuilds; destroying the swapchain gives back the image. The semaphore for that frame slot must be rebuilt
>    too. `SyncObjects` has no call for that yet, so you add one.
> 3. Add the early resize check between the fence wait and the acquire. Nothing is acquired yet, so returning is
>    free.
> 4. Narrow the wait stage. Confirm the composite pass's external dependency names the same stage (it does today).
> 5. Write one small function that turns a render size and a divisor into a size that is never zero. Call it from
>    both places in `PostProcessManager`. Loop on `waitEvents` in `init` the way `recreateSwapchain` does.
> 6. In `recreateSwapchain`, after the new swapchain exists, give the camera the new aspect and keep its other
>    three values.

> [!hint]- Hint 3: a snippet for the hard part
>
> The hard part is the window between acquire and submit. A sketch of the shape:
>
> ```cpp
> auto imageIndex = acquireImage();
> if (!imageIndex) return;  // fence untouched: next frame's wait still passes
>
> try {
>     m_commandManager->resetBuffer(m_currentFrame);  // safe: this slot's fence was waited above
>     // ... debug UI, apply_debug_params, pass CPU work, camera UBO ...
>     recordCommandBuffer(m_currentFrame, *imageIndex);
> } catch (...) {
>     // We hold an acquired image and a signalled imageAvailable semaphore, and will not submit.
>     // Drop both, leave the fence signalled, and let the caller decide what to do with the error.
>     abandon_acquired_frame();  // you write this: see the Solution
>     throw;
> }
>
> // Point of no return. Nothing between these two lines may throw.
> m_syncObjects->resetFence(m_device->getDevice(), m_currentFrame);
> submitFrame(*imageIndex);
> ```

> [!question] Interview nugget: AMD, Google
> "You acquired an image, then recording threw. Can you just acquire again next frame with the same semaphore? Why not?" Pasted code hides this case; you only meet it if you broke the loop yourself.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> Not compiled, not run. `abandon_acquired_frame`, `recreateImageAvailable`, `derived_dim` and `aspect_ratio`
> are new names; none exists today.
>
> **1. The loop** (`Renderer_Frame.cpp`). Hint 3 is the body. Add the early resize check and narrow the stage:
>
> ```cpp
>     // after waitForFence and the existing SWISH_DEBUG_UI block (SSAA apply, hot reload, profiler collect):
>     // Resize seen by the window: rebuild now, while nothing is acquired and no frame of this slot is in flight.
>     if (m_window->wasResized()) {
>         recreateSwapchain();  // clears the flag
>         return;
>     }
>
>     // submitFrame: only the composite (and HUD) pass writes the swapchain image, and only as a colour attachment.
>     VkPipelineStageFlags waitStages[] = {VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT};
> ```
>
> Why move the reset and not the work: the CPU work could run before the acquire, but it advances state
> (auto-exposure, TAA jitter, an ImGui frame) for a frame that may then be skipped. One moved line is smaller.
>
> **2. Recovery** (`Renderer.cpp` and `SyncObjects`):
>
> ```cpp
> // SyncObjects.cpp: a binary semaphore that was signalled and never waited on cannot be reused. Replace it.
> void SyncObjects::recreateImageAvailable(VkDevice device, uint32_t frameIndex) {
>     vkDestroySemaphore(device, m_imageAvailable[frameIndex], nullptr);
>     m_imageAvailable[frameIndex] = createBinarySemaphore(device);
> }
>
> // Renderer.cpp
> void Renderer::abandon_acquired_frame() {
>     recreateSwapchain();  // waits for idle, destroys the swapchain (which returns the acquired image), rebuilds
>     m_syncObjects->recreateImageAvailable(m_device->getDevice(), m_currentFrame);
> }
> ```
>
> `recreateSwapchain` returns early if the window is closing (line 226); that is fine, shutdown follows. If
> `vkQueueSubmit` fails after the reset, the device is almost certainly lost. Treat that as fatal; do not add
> recovery for it.
>
> **3. Extents and aspect** (pure helpers, `RendererConfig.h`; `<algorithm>` for `std::max`):
>
> ```cpp
> // A divided render-target dimension that is never zero (VUID-VkImageCreateInfo-extent-00944).
> [[nodiscard]] constexpr u32 derived_dim(u32 full, u32 divisor) noexcept { return std::max(1u, full / divisor); }
>
> // Width over height, safe for a minimised (0-high) window.
> [[nodiscard]] constexpr float aspect_ratio(u32 width, u32 height) noexcept {
>     return static_cast<float>(width) / static_cast<float>(std::max(1u, height));
> }
>
> // PostProcessManager.cpp: one private function, called from init() and recreate().
> void PostProcessManager::computeExtents(VkExtent2D swap) {
>     m_swapExtent    = swap;
>     m_renderExtent  = scaleExtent(swap);
>     m_bloomExtent   = {derived_dim(m_renderExtent.width, 4), derived_dim(m_renderExtent.height, 4)};
>     m_aoExtent      = {derived_dim(m_renderExtent.width, 2), derived_dim(m_renderExtent.height, 2)};
>     m_godraysExtent = m_aoExtent;
> }
>
> // Renderer::recreateSwapchain, after m_swapchain->init(...):
> if (m_camera) {
>     const VkExtent2D e = m_swapchain->getExtent();
>     // Keep fov/near/far as they are now (the cockpit FOV kick changes fov every frame).
>     m_camera->set_perspective(m_camera->get_fov(), aspect_ratio(e.width, e.height), m_camera->get_near(),
>                               m_camera->get_far());
> }
> ```
>
> In `Renderer::init`, copy the `while (width == 0 || height == 0)` loop from `recreateSwapchain` above the
> `m_swapchain->init` call. In `AppInit.cpp` replace the three divisions with `aspect_ratio(...)`.
>
> **4. Test** (append to `tests/utils/test_renderer_RendererConfig.cpp`):
>
> ```cpp
> static_assert(derived_dim(3, 4) == 1 && derived_dim(1920, 4) == 480);
>
> TEST_CASE("derived extents never reach zero", "[renderer]") {
>     for (u32 v = 0; v < 9; ++v) CHECK(derived_dim(v, 4) >= 1);
>     CHECK(aspect_ratio(1920, 0) == 1920.0f);  // finite, not inf
>     CHECK(aspect_ratio(1600, 900) > 1.77f);
> }
> ```
>
> Not done here: VK-06 part 3 (a changed swapchain *format* on a monitor move). The cheap guard is to remember the
> format in `PostProcessManager` and throw a clear error if `recreate` sees a different one.

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| A. Move the reset to just before submit, recover by recreating the swapchain | Two small edits. State only advances for frames that are drawn | Recovery is heavy (a full recreate), but it is the rare path | Now. This is what the Solution uses |
| B. Do all CPU work before the acquire | Shrinks the risky window to recording only | Auto-exposure, jitter and ImGui advance for frames that are then skipped; larger diff | If acquire failures are common on your display |
| C. Leave the order, wrap the frame in `catch` and call `vkDeviceWaitIdle` plus recreate fences | No reordering | Fixes the symptom; the reset is still in the wrong place for the next reader | Never as the only fix |

A is chosen because it has the least code and unblocks task 09, which needs a frame loop you can trust before
you read sync-validation output.

## Pattern in play

**State machine with a point of no return.** Each frame slot is either *idle* (fence signalled) or *in flight*
(fence reset, submit made). The fix makes the transition atomic from the program's point of view: do everything
that can fail, then flip the state and submit with nothing in between. The same commit-last idea appears in
`recreateSwapchain` (wait, then destroy, then rebuild). The extent helper practises **single source of truth**:
one function instead of two copies, as with `Tunables.def` and `RoadParams.h`. See
[`docs/DESIGN_PATTERNS.md`](../../docs/DESIGN_PATTERNS.md).

## Pitfalls

- Narrowing the wait stage is only safe while every pass that touches the swapchain image chains from
  `COLOR_ATTACHMENT_OUTPUT`. Check the HUD overlay pass and the frame-capture copy in the debug build.
- `set_perspective` overwrites the FOV. Pass the current one back in, or the cockpit FOV kick jumps on resize.
- `std::max(1u, x / 4)` hides a zero swap extent; it does not make a 0 x 0 swapchain legal. The wait loop is
  still needed.

## Resources

- **Fundamentals (read before any summary):** [Vulkan guide: synchronization](https://docs.vulkan.org/guide/latest/synchronization.html), [guide: WSI](https://docs.vulkan.org/guide/latest/wsi.html), [vkWaitForFences](https://docs.vulkan.org/refpages/latest/refpages/source/vkWaitForFences.html), [vkAcquireNextImageKHR](https://docs.vulkan.org/refpages/latest/refpages/source/vkAcquireNextImageKHR.html)
- Audit: [VK-21](../../docs/audit/vulkan-and-gpu/README.md#21-rendererdrawframe-resets-fence-before-throwing-work-and-stalls-geometry-on-swapchain-acquire),
  [VK-05](../../docs/audit/vulkan-and-gpu/README.md#5-small-window-resizes-create-zero-pixel-images-and-crash),
  [VK-06](../../docs/audit/vulkan-and-gpu/README.md#6-window-resize-never-updates-camera-aspect-ratio-or-swapchain-format)
  (search [the file](../../docs/audit/vulkan-and-gpu/README.md) for the id if an anchor does not jump).
- Vulkan Guide, swapchain semaphore reuse: <https://docs.vulkan.org/guide/latest/swapchain_semaphore_reuse.html>
  (the link `SyncObjects.h` cites).
- Khronos synchronisation examples, the swapchain section:
  <https://github.com/KhronosGroup/Vulkan-Docs/wiki/Synchronization-Examples>
- Vulkan specification, chapters "Synchronization and Cache Control" (fences, semaphores) and "Window System
  Integration": <https://docs.vulkan.org/spec/latest/index.html>

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)

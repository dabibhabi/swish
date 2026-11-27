# 11. One one-time-submit helper

> **Kind:** 🔌 plumbing · **Effort:** 0.5 day (estimate) · **Needs:** nothing (02 helps you check the result) ·
> **Audit ids:** VK-17
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `SpraySystem.cpp` at line 260 and `IBLManager.cpp` at line 51; list what each copy checks and what it skips
> - [ ] **Measure:** count `ONE_TIME_SUBMIT` and `vkAllocateCommandBuffers` lines in `src` (today 8 and 10), and run `make test`
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** one RAII helper in `src/utils/vulkan/` that all eight copies use
> - [ ] **Done-check:** `grep -rn "ONE_TIME_SUBMIT" src` prints one line, inside the new helper
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

Most GPU work in Swish happens every frame. A few jobs happen once: upload a texture, zero a buffer, clear an
image at start-up. For those the code asks for a small "note pad" (a command buffer), writes the job on it, hands
it to the GPU, waits until the GPU is done, and throws the pad away.

It is like sending one registered letter: get an envelope, write, seal, post, wait for the receipt, bin the
envelope. Swish has that routine typed out by hand eight times. In three of the copies nobody checks whether the
post office accepted the letter. This task writes the routine once and makes every site use it.

## Why it matters

Finding VK-17 was checked against the code on 2026-11-26 and is **still open**. There are **eight** copies in
**seven** files (the audit says seven copies; `ResourceManager.cpp` holds two). Three copies ignore every
`VkResult`: if the allocation or the submit fails, the app carries on with a command buffer that never ran, and
the symptom appears much later as a black texture or a validation error somewhere else. A texture upload also
does three separate submit-and-wait round trips where one would do. Nothing on screen changes with this task. The
gain is less code, one place to fix, and failures that stop at the line that caused them.

## What exists today

| File | What is there now |
|---|---|
| [`ResourceManager.cpp:13-71`](../../src/renderer/ResourceManager/ResourceManager.cpp) | `transitionImageLayout`. Copy 1. All calls in `VK_CHECK`. Also builds its own barrier by hand (lines 29-59) for two layout pairs |
| [`ResourceManager.cpp:73-119`](../../src/renderer/ResourceManager/ResourceManager.cpp) | `copyBufferToImage`. Copy 2. Checked |
| [`SceneGeometry.cpp:32-62`](../../src/renderer/SceneGeometry/SceneGeometry.cpp) | Mesh upload (two buffer copies). Copy 3. **No `VK_CHECK` on any call** |
| [`SpraySystem.cpp:260-287`](../../src/renderer/SpraySystem/SpraySystem.cpp) | Zero the particle buffer. Copy 4. **Unchecked** |
| [`TaaPass.cpp:306-333`](../../src/renderer/TaaPass/TaaPass.cpp) | `primeHistory`. Copy 5. **Unchecked** |
| [`IBLManager.cpp:51-75`](../../src/renderer/IBLManager/IBLManager.cpp) | `beginOneTime` / `endOneTime`, a local pair of free functions. Copy 6. Checked. Used four times (lines 438-445, 518-538, 546-567, 574-595) |
| [`WindshieldRainPass.cpp:543-575`](../../src/renderer/WindshieldRainPass/WindshieldRainPass.cpp) | `clearWetnessImages`. Copy 7. Checked |
| [`PostProcessManager_Images.cpp:235-292`](../../src/renderer/PostProcessManager/PostProcessManager_Images.cpp) | `primeAOTexture`. Copy 8. Checked |
| [`TextureManager.cpp:174-182`](../../src/renderer/TextureManager/TextureManager.cpp) | A texture upload: transition, copy, transition. Three submits and three `vkQueueWaitIdle` per texture |
| [`IBLManager.cpp:386-391`](../../src/renderer/IBLManager/IBLManager.cpp) | The same three-call sequence for the HDRI |
| [`Barrier.h:138-140`](../../src/utils/vulkan/Barrier.h) | The barrier table already has both rows `transitionImageLayout` hand-builds |
| [`RenderScope.h:42-67`](../../src/utils/vulkan/RenderScope.h) | The RAII shape already used for render passes: constructor begins, destructor ends, copy deleted |
| [`Check.h`](../../src/utils/vulkan/Check.h) | `VK_CHECK(expr)` throws with file, line and the result name |
| [`CommandManager.cpp:13-26`](../../src/renderer/CommandManager/CommandManager.cpp) | The shared pool (created with `RESET_COMMAND_BUFFER`) and the per-frame buffers. **Not** a one-time site; leave it |
| [`DebugUI.cpp:174`](../../src/debug/DebugUI.cpp) | The controls window's own frame buffers. Not a one-time site either |

## Measure first

- `grep -rn "ONE_TIME_SUBMIT" src | wc -l` and `grep -rn "vkAllocateCommandBuffers" src | wc -l`. Write both
  numbers down (today: 8 and 10).
- `make test` and `make test-debug` green. This is your "before".
- Time to the first frame over three runs (a stopwatch is fine). Uploads do three waits per texture today.
- If task 02 is done: save a validation log of start-up plus one resize. It should not gain a line.
- Prediction to write down: how many lines the diff removes. The audit says about 95.

## Your task

1. Add one RAII helper in `src/utils/vulkan/` that owns the whole routine: allocate, begin, hand out the command
   buffer, end, submit, wait, free. Every Vulkan result is checked.
2. Replace all eight copies. Delete `beginOneTime` / `endOneTime` from `IBLManager.cpp`.
3. Make the three unchecked sites checked (they become so for free).
4. Optional, same task: make a texture upload one submit instead of three, and let `transitionImageLayout` use
   the shared barrier table.
5. Add the file header in the house style and a line in `src/utils/vulkan/README.md`.

## Done when

- [ ] `grep -rn "ONE_TIME_SUBMIT" src` prints one line, inside the new helper
- [ ] `grep -rn "vkAllocateCommandBuffers" src` prints three lines: the helper, `CommandManager.cpp`, `DebugUI.cpp`
- [ ] `make test` and `make test-debug` pass, including a new small test for the helper's type rules
- [ ] the app starts, textures and the sky are correct, and a window resize works (TAA and windshield re-prime)
- [ ] rain 0 looks the same as before; rain 1.0 too (`scripts/arch/snap.sh`, one shot each)
- [ ] no shader changed, so `tests/golden/release_spv.sha256` still matches. Do not regenerate goldens (see
      [`tests/golden/README.md`](../../tests/golden/README.md))
- [ ] the validation log (task 02) has no new message
- [ ] a changelog entry in `docs/changelog/2026-11.md` with the file table

## Think about it first

1. A destructor runs during stack unwinding when an exception is thrown. Should the destructor submit the
   commands? What happens if the lambda that records them threw half way?
2. `VK_CHECK` throws. Why is a throwing destructor a problem, and what does that say about where "submit" lives?
3. `vkQueueWaitIdle` waits for *everything* on the queue, including frames in flight. A fence waits only for
   your submit. Which one do the callers rely on today? Look at `IBLManager.cpp:515` before answering.
4. The pool has `RESET_COMMAND_BUFFER` and is shared with the frame command buffers. Is it safe to allocate from
   it while a frame is being recorded? Who else touches the pool, and from which thread?
5. Three copies do not check results. If you add checks, which start-up failure that is silent today becomes a
   thrown exception? Is that better?

> [!question] Interview nugget: Bloomberg, Anthropic
> "What happens if a destructor throws while another exception is unwinding the stack? What is a destructor's default exception spec?" You remember this answer once your own `submit()` has tried to live in a destructor.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - The eight copies: the first eight rows of "What exists today".
> - The RAII shape to copy: [`RenderScope.h:42-67`](../../src/utils/vulkan/RenderScope.h).
> - The header comment style and the error macro: [`Check.h:1-18`](../../src/utils/vulkan/Check.h).
> - The audit's suggested signature: [VK-17](../../docs/audit/vulkan-and-gpu/README.md), search for `submit_immediate`.
> - Barrier rows for the upload: [`Barrier.h:138-140`](../../src/utils/vulkan/Barrier.h); `SubresourceSpan` at lines 86-91.
> - The typed-C++ plan for the same helper: chapter 17 in
>   [`docs/tutorials/typed-cpp/00-index.md`](../../docs/tutorials/typed-cpp/00-index.md) (the M3 table) and the M3
>   list in [`tasks/todo.md`](../../tasks/todo.md) ("Ch17 `OneTimeSubmit`").

> [!hint]- Hint 2: the approach
>
> Split the routine into what can fail and what cannot.
>
> 1. Constructor: allocate and begin. Both can fail, both may throw. Nothing is leaked if they do, as long as a
>    failed begin frees the buffer.
> 2. An explicit `submit()`: end, submit, wait. These can fail, so they must not live in the destructor.
> 3. Destructor: free the buffer. It cannot fail. If `submit()` was never called (an exception passed through),
>    the commands are simply dropped. That is what you want: half a job should not run.
> 4. Add a tiny lambda wrapper on top for the common case, so call sites are three lines.
> 5. Convert the sites one file at a time, starting with a checked one (`WindshieldRainPass`) so behaviour is
>    identical. Build and run after each. Do the three unchecked sites last and watch for a new throw.
> 6. Only then merge the three texture-upload submits into one.
>
> Keep `vkQueueWaitIdle` in this task. Changing the wait to a fence is a behaviour change; see Alternatives.

> [!hint]- Hint 3: a snippet for the hard part
>
> The hard part is the split between `submit()` and the destructor:
>
> ```cpp
> // End, submit and wait. Throws on failure, so it is a member, not the destructor.
> void submit() {
>     VK_CHECK(vkEndCommandBuffer(m_cmd));
>     VkSubmitInfo si{};
>     si.sType              = VK_STRUCTURE_TYPE_SUBMIT_INFO;
>     si.commandBufferCount = 1;
>     si.pCommandBuffers    = &m_cmd;
>     VK_CHECK(vkQueueSubmit(m_queue, 1, &si, VK_NULL_HANDLE));
>     VK_CHECK(vkQueueWaitIdle(m_queue));
> }
>
> // Never throws. Not submitted (an exception is unwinding)? The commands are dropped, not half-run.
> ~OneTimeSubmit() { vkFreeCommandBuffers(m_device, m_pool, 1, &m_cmd); }
> ```

> [!question] Interview nugget: NVIDIA, AMD
> "`vkQueueWaitIdle` or a fence after a one-time submit: what does each wait for, and when does the difference hurt?" Answering needs the IBL call site you read yourself, not a summary of it.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> Not compiled, not run. Written from reading the eight sites.
>
> **1. `src/utils/vulkan/OneTimeSubmit.h`** (add the file header block in the style of `RenderScope.h`):
>
> ```cpp
> #pragma once
>
> #include "Check.h"
>
> #include <vulkan/vulkan.h>
>
> #include <utility>
>
> namespace swish::vkx {
>
> class OneTimeSubmit {
> public:
>     OneTimeSubmit(VkDevice device, VkCommandPool pool, VkQueue queue)
>         : m_device(device), m_pool(pool), m_queue(queue) {
>         VkCommandBufferAllocateInfo ai{};
>         ai.sType              = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
>         ai.level              = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
>         ai.commandPool        = pool;
>         ai.commandBufferCount = 1;
>         VK_CHECK(vkAllocateCommandBuffers(device, &ai, &m_cmd));
>
>         VkCommandBufferBeginInfo bi{};
>         bi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
>         bi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;
>         if (const VkResult r = vkBeginCommandBuffer(m_cmd, &bi); r != VK_SUCCESS) {
>             vkFreeCommandBuffers(device, pool, 1, &m_cmd);  // the destructor does not run when a constructor throws
>             VK_CHECK(r);
>         }
>     }
>
>     ~OneTimeSubmit() { vkFreeCommandBuffers(m_device, m_pool, 1, &m_cmd); }
>
>     OneTimeSubmit(const OneTimeSubmit&)            = delete;
>     OneTimeSubmit& operator=(const OneTimeSubmit&) = delete;
>
>     [[nodiscard]] VkCommandBuffer cmd() const { return m_cmd; }
>
>     void submit();  // body: Hint 3
>
> private:
>     VkDevice        m_device;
>     VkCommandPool   m_pool;
>     VkQueue         m_queue;
>     VkCommandBuffer m_cmd = VK_NULL_HANDLE;
> };
>
> // The common case: record with a lambda, then run it and wait.
> template <typename Fn>
> void submit_immediate(VkDevice device, VkCommandPool pool, VkQueue queue, Fn&& record) {
>     OneTimeSubmit once(device, pool, queue);
>     std::forward<Fn>(record)(once.cmd());
>     once.submit();
> }
>
> }  // namespace swish::vkx
> ```
>
> Reasons:
>
> - A `class`, not a `struct`: it owns a resource and keeps a pairing invariant (owner rule in `CLAUDE.md`).
> - Deleted copy also deletes move. That is what `RenderScope` does. Nobody needs to move one.
> - `submit()` is explicit because it throws. The lambda wrapper hides it for normal use.
> - `vkQueueWaitIdle` is kept so behaviour is the same as all eight copies.
> - Check that `VK_CHECK` accepts a variable and not only a call expression; read the macro in `Check.h`.
>
> **2. A call site** (`SpraySystem.cpp:260-287` becomes):
>
> ```cpp
> // Zero the buffer once so every particle starts dead (life = 0).
> vkx::submit_immediate(s.device, s.commandPool, s.graphicsQueue, [&](VkCommandBuffer cmd) {
>     vkCmdFillBuffer(cmd, m_particleBuffer.handle(), 0, VK_WHOLE_SIZE, 0);
> });
> ```
>
> `IBLManager.cpp` has long bodies between begin and end. There the class reads better than a lambda:
>
> ```cpp
> vkx::OneTimeSubmit once(m_device, m_svc.commandPool, m_svc.graphicsQueue);
> VkCommandBuffer    cmd = once.cmd();
> // ... the existing recording code, unchanged ...
> once.submit();  // where endOneTime(...) was
> ```
>
> **3. Optional: one submit per texture** (`TextureManager.cpp:174-182`):
>
> ```cpp
> vkx::submit_immediate(m_device, m_commandPool, m_graphicsQueue, [&](VkCommandBuffer cmd) {
>     const vkx::SubresourceSpan mips{0, levels, 0, 1};
>     vkx::image_barrier<VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL>(
>         cmd, tex.image.handle(), VK_IMAGE_ASPECT_COLOR_BIT, mips);
>     resource::record_buffer_to_image(cmd, staging.handle(), tex.image.handle(), w, h, levels);
>     vkx::image_barrier<VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL>(
>         cmd, tex.image.handle(), VK_IMAGE_ASPECT_COLOR_BIT, mips);
> });
> ```
>
> `record_buffer_to_image` does not exist yet. It is lines 89-107 of `ResourceManager.cpp` moved into a function
> that takes a `VkCommandBuffer`. The span overload of `image_barrier` is used this way at `IBLManager.cpp:505`;
> check the argument order there. With this, `transitionImageLayout` has no callers and can be deleted, which
> removes the duplicate barrier logic the audit also lists.
>
> **4. Test** (`tests/utils/test_vulkan_OneTimeSubmit.cpp`). No device exists in the unit tests, so pin the type rules:
>
> ```cpp
> #include "utils/vulkan/OneTimeSubmit.h"
>
> #include <type_traits>
>
> static_assert(!std::is_copy_constructible_v<swish::vkx::OneTimeSubmit>);
> static_assert(!std::is_move_constructible_v<swish::vkx::OneTimeSubmit>);
> static_assert(!std::is_default_constructible_v<swish::vkx::OneTimeSubmit>);
> ```
>
> Check how the other `test_vulkan_*.cpp` files are registered.

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| A. RAII class with explicit `submit()`, plus a lambda wrapper (the Solution) | Exception-safe; fits long bodies (IBL) and short ones; matches `RenderScope` | Two ways to call it | Now |
| B. Lambda function only (`submit_immediate`, the audit's sketch) | Smallest; cannot forget `submit()` | Long recording code ends up inside a lambda; early `return` means something different there | If you convert IBL's bodies to functions anyway |
| C. Two free functions, `begin_one_time` / `end_one_time` (what `IBLManager` has) | No new concept | Leaks the buffer if recording throws; easy to forget the second call | Not recommended; it is the bug shape RAII removes |
| D. Wait on a fence, not `vkQueueWaitIdle` | Waits only for this job; needed if uploads ever run while frames are in flight | Behaviour change; callers that relied on "queue is idle" (IBL bake) must be found first | Later, with task 08 (frame loop and fences) |

The Solution uses A. It costs half a day, changes no behaviour, and is the exact helper that typed-C++ chapter 17
plans, so that chapter becomes "explain what you already built". It does not unblock anything directly; task 12
uses the same "one helper in `vkx`, then roll out" routine.

## Pattern in play

**RAII (resource acquisition is initialisation).** The constructor takes the resource, the destructor gives it
back, so no path can forget. Swish already does this for render passes (`vkx::RenderScope`), for GPU memory
(`GpuBuffer`, `GpuImage`) and for shader modules (`DeviceHandle`). The extra lesson here is the limit of the
pattern: work that can fail (`submit`) does not belong in a destructor. See
[`docs/DESIGN_PATTERNS.md`](../../docs/DESIGN_PATTERNS.md), sections 1 and 4 (RAII handle), and tutorial chapter
[11, RAII ownership](../../docs/tutorials/typed-cpp/11-raii-ownership.md).

## Pitfalls

- Submitting from the destructor. It looks neat and it terminates the program when `VK_CHECK` throws during
  unwinding.
- Forgetting `once.submit()` with the class form. The commands are silently dropped. The lambda wrapper avoids
  this; prefer it.
- Converting the three unchecked sites first. If one of them was failing quietly, you will not know whether the
  new throw is your bug or an old one.
- Merging the upload into one submit and leaving `levels` out of the barrier span. Mips above 0 then stay in
  the wrong layout.
- Touching `CommandManager.cpp:26` or `DebugUI.cpp:174`. Those allocate long-lived frame buffers.

## Resources

- **Fundamentals (read before any summary):** [RAII](https://en.cppreference.com/w/cpp/language/raii), [destructor](https://en.cppreference.com/w/cpp/language/destructor), [spec: command buffers](https://docs.vulkan.org/spec/latest/chapters/cmdbuffers.html), [vkQueueSubmit](https://docs.vulkan.org/refpages/latest/refpages/source/vkQueueSubmit.html)
- Audit: [VK-17](../../docs/audit/vulkan-and-gpu/README.md#17-deduplicate-7-copies-of-immediate-command-buffer-submission-and-transitionimagelayout)
  and VK-09 (unchecked calls) in [`docs/audit/vulkan-and-gpu/README.md`](../../docs/audit/vulkan-and-gpu/README.md).
  Search for the id if the anchor does not jump.
- Vulkan specification, "Command Buffers" (allocation, recording, submission): <https://docs.vulkan.org/spec/latest/chapters/cmdbuffers.html>
- Typed-C++ tutorial index, chapter 17 (`vkx::OneTimeSubmit`, not written yet):
  [`docs/tutorials/typed-cpp/00-index.md`](../../docs/tutorials/typed-cpp/00-index.md); plan line in
  [`tasks/todo.md`](../../tasks/todo.md), the M3 renderer section.
- In the repo: [`src/utils/vulkan/README.md`](../../src/utils/vulkan/README.md),
  [`src/utils/README.md`](../../src/utils/README.md) (how to add a helper),
  [`docs/DESIGN_PATTERNS.md`](../../docs/DESIGN_PATTERNS.md).

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)

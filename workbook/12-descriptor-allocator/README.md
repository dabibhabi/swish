# 12. One descriptor allocator

> **Kind:** 🔌 plumbing · **Effort:** 1-2 days (estimate) · **Needs:** 11 (same "one helper, then roll out" routine) ·
> **Audit ids:** none of its own; it touches the pool that VK-19 is about
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `DofPass.cpp` at line 204 and `PostProcessManager_Descriptors.cpp` at line 72; note how each sizes its pool
> - [ ] **Measure:** count `make_pool|vkCreateDescriptorPool` lines in `src` (today 17) and save a validation log of start, three resizes and a material change
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** one growable descriptor allocator owned by `Renderer`, used by every renderer subsystem
> - [ ] **Done-check:** twenty window resizes and the pool count does not grow
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

A shader cannot see a texture or a buffer directly. It sees a **descriptor set**: a small card that says "slot 0
is this image, slot 1 is that buffer". Cards are handed out from a **descriptor pool**, a box with a fixed number
of blank cards that you must size in advance.

Today every subsystem buys its own box and counts by hand how many cards it will need. It is like eleven people
in one office each keeping a private stapler box with exactly the staples they counted. When someone needs one
more, their box is empty even though the office has plenty. This task puts one supply cupboard in the renderer.
Everyone asks the cupboard for a card. When a box runs out, the cupboard opens another.

## Why it matters

Nothing is broken on screen today. The cost is in every future change. Add one sampler to a post-process pass
and you must also find and edit a hand-counted pool size, or start-up fails with `VK_ERROR_OUT_OF_POOL_MEMORY`.
`RainSystem.cpp:367-369` carries a comment about exactly that bug. `PostProcessManager` sizes its pool to
"20 sets / 48 samplers for headroom" from a five-line arithmetic comment. The workbook index makes task 13 (roof
map) depend on this one, and later rain work is likely to add sets too. With one allocator a new set is one line;
without it, it is another pool.

## What exists today

The brief's list was checked on 2026-11-26. It is right: **nine** `vkx::make_pool` calls and **two** raw
`vkCreateDescriptorPool` calls in `src/renderer/`. There are **three more** raw pools in `src/debug/`.

| File | What is there now |
|---|---|
| [`Descriptors.h:80-107`](../../src/utils/vulkan/Descriptors.h) | `PoolSizes` (max sets, samplers, uniform buffers, storage buffers) and `make_pool`. No free-descriptor-set flag |
| [`Descriptors.h:112-133`](../../src/utils/vulkan/Descriptors.h) | `allocate_set` / `allocate_sets`. Both `VK_CHECK` the result, so exhaustion is a thrown exception |
| [`RainSystem.cpp:367-375`](../../src/renderer/RainSystem/RainSystem.cpp) | Pool for near and far sets: `2 * MAX_FRAMES_IN_FLIGHT` sets and uniform buffers. The comment records a past out-of-pool bug |
| [`SpraySystem.cpp:313-315`](../../src/renderer/SpraySystem/SpraySystem.cpp) | Compute pool: one set per frame, uniform and storage buffers |
| [`SpraySystem.cpp:399`](../../src/renderer/SpraySystem/SpraySystem.cpp) | Draw pool: `maxSets = 1`, one storage buffer. A whole pool for one set |
| [`TaaPass.cpp:251-252`](../../src/renderer/TaaPass/TaaPass.cpp) | One set per frame, four samplers each |
| [`TaaPass.cpp:168-183`](../../src/renderer/TaaPass/TaaPass.cpp) | `recreate` (resize): keeps the sets and **rewrites** them (`writeDescriptors`, line 181). The pattern to copy |
| [`WindshieldRainPass.cpp:610-615`](../../src/renderer/WindshieldRainPass/WindshieldRainPass.cpp) | `MAX_FRAMES_IN_FLIGHT + 1` sets: per-frame sets plus one wetness set |
| [`BloomPyramidPass.cpp:61-65`](../../src/renderer/Passes/BloomPyramidPass.cpp) | `3 * kLevels` sets, created in `init`, destroyed in `cleanup` (line 143), kept across resize |
| [`CameraUniforms.cpp:164-167`](../../src/renderer/CameraUniforms/CameraUniforms.cpp) | One set per frame, two uniform buffers each |
| [`DofPass.cpp:208-209`](../../src/renderer/DofPass/DofPass.cpp) | One set per frame, two samplers each |
| [`PostProcessManager_Descriptors.cpp:72-79`](../../src/renderer/PostProcessManager/PostProcessManager_Descriptors.cpp) | `maxSets = 20`, 48 samplers, with the hand count in the comment (17 sets, 33 or 35 samplers) |
| [`PostProcessManager.cpp:70-75`](../../src/renderer/PostProcessManager/PostProcessManager.cpp) | `recreate` calls `destroyDescriptors()`: on every resize the pool is destroyed and all sets are allocated again |
| [`IBLManager.cpp:249-268`](../../src/renderer/IBLManager/IBLManager.cpp) | Raw pool, `maxSets = 3`, five samplers, and a local `alloc` lambda that repeats `vkx::allocate_set` |
| [`MaterialDescriptors.cpp:126-152`](../../src/renderer/MaterialDescriptors/MaterialDescriptors.cpp) | `rebuild`: destroys the pool, makes a new raw one (`MAT_COUNT` sets), allocates again. Called from `Renderer_State.cpp:71`. Audit VK-19 says this can destroy sets a frame in flight still uses |
| [`RendererServices.h:9-23`](../../src/renderer/Renderer/RendererServices.h) | The handle bundle passed to subsystems. Device, pool, queue, allocator, pipeline cache. No descriptor source |
| [`SceneParamsUniform.cpp:104-105`](../../src/debug/SceneParamsUniform.cpp) | Raw pool for the set-4 UBO. Lives in `src/debug/` but release binds set 4 too |
| [`HudOverlay.cpp:181-185`](../../src/debug/HudOverlay.cpp), [`DebugUI.cpp:206-210`](../../src/debug/DebugUI.cpp) | Raw pools with `FREE_DESCRIPTOR_SET_BIT`. The second one is ImGui's (1000 sets). Leave both alone |

Every set in the renderer today is **persistent**: allocated once, rewritten when its images change. No code
allocates a set per frame.

## Measure first

- `grep -rnE "make_pool|vkCreateDescriptorPool" src | wc -l`. Today: 17 (9 + 2 in the renderer, 3 in `debug`,
  2 lines of the definition in `Descriptors.h`, 1 mention in `src/utils/vulkan/README.md`).
- Validation log from task 02 for: start, resize three times, change a material in the debug UI (that calls
  `MaterialDescriptors::rebuild`). Save it.
- Add up, on paper, the sets and descriptors per type across the eleven renderer pools. That sum is what one
  pool must hold. Prediction to write down: the total number of sets (it is under 60).
- Screenshots at rain 0 and rain 1.0 with `scripts/arch/snap.sh`. They must not change.

## Your task

1. Write one growable descriptor allocator in `src/utils/vulkan/`. It hands out sets for a layout and opens a
   new pool when the current one is exhausted.
2. Let `Renderer` own one instance and pass it to subsystems through `RendererServices`.
3. Move the renderer subsystems onto it, one at a time. Each one loses its pool member, its `make_pool` call
   and its `vkDestroyDescriptorPool` line.
4. Make resize correct: a subsystem keeps its sets and rewrites them. It must not allocate again on every resize.
5. Decide what to do about per-frame (transient) sets, and write the decision down. Building it now is optional.
   Leave the ImGui pool and the HUD pool alone, and say why in the changelog.

## Done when

- [ ] `grep -rn "make_pool" src/renderer` prints nothing; `vkCreateDescriptorPool` appears only in
      `Descriptors.h` and `src/debug/`
- [ ] the allocator exposes its pool count; at start-up it is 1. With the per-pool size temp-forced tiny (for
      example 2 sets) the app still starts and the count is above 1. **Revert the temp force afterwards**
- [ ] resize the window twenty times: the pool count does not grow
- [ ] `make test` and `make test-debug` pass, with a new test for the pure part of the allocator
- [ ] the validation log has no new message, including after a material change in the debug UI
- [ ] rain 0 looks the same as before; rain 1.0 too
- [ ] no shader changed, so `tests/golden/release_spv.sha256` still matches. Do not regenerate goldens (see
      [`tests/golden/README.md`](../../tests/golden/README.md))
- [ ] changelog entry with the file table

## Think about it first

1. A descriptor set does not depend on the window size. What inside it does? What is the cheapest correct thing
   to do on resize?
2. `vkAllocateDescriptorSets` can fail with `VK_ERROR_OUT_OF_POOL_MEMORY` or `VK_ERROR_FRAGMENTED_POOL`. Which
   failures should make the allocator open a new pool, and which should still throw?
3. A per-frame set must stay alive until the GPU has finished the frame that used it. With two frames in flight,
   when is it safe to reset the pool it came from?
4. `MaterialDescriptors::rebuild` runs while frames may be in flight. If the sets are kept and only rewritten,
   is the VK-19 problem gone? (Hint: may you update a set that a pending command buffer uses?)

> [!question] Interview nugget: MongoDB, Cockroach Labs
> "Your pool allocator has no per-object free. What happens on exhaustion, who frees, and how do you stop a resize from leaking?" A designer gets this follow-up; someone who pasted the class does not see it coming.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - The building blocks you will reuse: [`Descriptors.h:80-133`](../../src/utils/vulkan/Descriptors.h).
> - Where the handle travels: [`RendererServices.h`](../../src/renderer/Renderer/RendererServices.h). The pipeline
>   cache (line 22) is the precedent for "owned by one object, passed in the bundle".
> - The smallest subsystem to convert first: [`DofPass.cpp:204-210`](../../src/renderer/DofPass/DofPass.cpp),
>   with its pool destroy at line 146.
> - The hardest one: [`PostProcessManager_Descriptors.cpp:72-158`](../../src/renderer/PostProcessManager/PostProcessManager_Descriptors.cpp)
>   and `recreate` in [`PostProcessManager.cpp:70-75`](../../src/renderer/PostProcessManager/PostProcessManager.cpp).
> - The "keep and rewrite" example: [`TaaPass.cpp:168-183`](../../src/renderer/TaaPass/TaaPass.cpp).

> [!hint]- Hint 2: the approach
>
> The allocator is a list of pools and an index of the one in use.
>
> 1. `allocate(layout)`: try the current pool. On "out of pool memory" or "fragmented pool", move to the next
>    pool, creating it if there is none, and try once more. Any other error, or a second failure, throws.
> 2. Every pool has the same fixed capacity, chosen once (a `PoolSizes`). Pick it from your "Measure first" sum
>    so that normal start-up uses one pool.
> 3. There is no `free(set)`. Persistent sets live until `cleanup()` destroys every pool. That is why subsystems
>    must stop re-allocating on resize: they would leak sets into the allocator on each resize.
> 4. Order of work: allocator and test, then `Renderer` owns it and `RendererServices` carries a pointer, then
>    `DofPass`, then the other per-frame passes, then `IBLManager`, then `PostProcessManager` (split its
>    "allocate" from its "write" first), then `MaterialDescriptors` last.
> 5. Per-frame sets: a second allocator instance per frame slot, with a `reset()` that calls
>    `vkResetDescriptorPool` on its pools at the start of that slot's frame (after the slot's fence has been
>    waited on). Nothing needs it today. Add `reset()`, do not wire it.

> [!hint]- Hint 3: a snippet for the hard part
>
> The hard part is deciding which results mean "grow" and retrying exactly once:
>
> ```cpp
> // Pure, so it can be unit-tested: is this result a full pool (grow) and not a real failure (throw)?
> constexpr bool pool_is_full(VkResult r) {
>     return r == VK_ERROR_OUT_OF_POOL_MEMORY || r == VK_ERROR_FRAGMENTED_POOL;
> }
>
> void DescriptorAllocator::allocate(VkDescriptorSetLayout layout, std::span<VkDescriptorSet> out) {
>     VkResult r = try_allocate(m_pools[m_current], layout, out);
>     if (pool_is_full(r)) {
>         if (++m_current == m_pools.size()) m_pools.push_back(make_pool(m_device, m_perPool));
>         r = try_allocate(m_pools[m_current], layout, out);  // still full: the request is bigger than one pool
>     }
>     VK_CHECK(r);
> }
> ```

> [!question] Interview nugget: Bloomberg
> "Why retry exactly once, and why is `VK_ERROR_OUT_OF_DEVICE_MEMORY` not a reason to grow?" Deciding which errors mean "grow" yourself is what lets you defend that line.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> Not compiled, not run. It reuses `PoolSizes` and `make_pool` and adds nothing to them.
>
> **1. `src/utils/vulkan/DescriptorAllocator.h`** (add the house header block; `pool_is_full` and `allocate` are in Hint 3):
>
> ```cpp
> #pragma once
>
> #include "Descriptors.h"
>
> #include <span>
> #include <vector>
>
> namespace swish::vkx {
>
> class DescriptorAllocator {
> public:
>     void init(VkDevice device, const PoolSizes& perPool) {
>         m_device  = device;
>         m_perPool = perPool;
>         m_pools.push_back(make_pool(device, perPool));
>     }
>
>     void cleanup() {  // every set handed out dies here
>         for (VkDescriptorPool p : m_pools) vkDestroyDescriptorPool(m_device, p, nullptr);
>         m_pools.clear();
>         m_current = 0;
>     }
>
>     void allocate(VkDescriptorSetLayout layout, std::span<VkDescriptorSet> out);
>
>     [[nodiscard]] VkDescriptorSet allocate(VkDescriptorSetLayout layout) {
>         VkDescriptorSet set = VK_NULL_HANDLE;
>         allocate(layout, std::span<VkDescriptorSet>(&set, 1));
>         return set;
>     }
>
>     // Per-frame use only: every set from this allocator becomes invalid. Not wired up yet.
>     void reset() {
>         for (VkDescriptorPool p : m_pools) VK_CHECK(vkResetDescriptorPool(m_device, p, 0));
>         m_current = 0;
>     }
>
>     [[nodiscard]] size_t pool_count() const { return m_pools.size(); }
>
> private:
>     VkResult try_allocate(VkDescriptorPool pool, VkDescriptorSetLayout layout, std::span<VkDescriptorSet> out) const {
>         const std::vector<VkDescriptorSetLayout> layouts(out.size(), layout);
>         VkDescriptorSetAllocateInfo              ai{};
>         ai.sType              = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
>         ai.descriptorPool     = pool;
>         ai.descriptorSetCount = static_cast<uint32_t>(out.size());
>         ai.pSetLayouts        = layouts.data();
>         return vkAllocateDescriptorSets(m_device, &ai, out.data());
>     }
>
>     VkDevice                      m_device = VK_NULL_HANDLE;
>     PoolSizes                     m_perPool{};
>     std::vector<VkDescriptorPool> m_pools;
>     size_t                        m_current = 0;
> };
>
> }  // namespace swish::vkx
> ```
>
> Reasons for the shape:
>
> - A `class`: it owns pools and keeps the invariant "`m_current` is a valid index". Owner rule.
> - Fixed pool size, linear growth. Doubling is common elsewhere; here the total is under 60 sets, so growth
>   should never happen in a normal run. It exists so that adding a set is not a start-up crash.
> - No free flag and no `free()`. Individual frees fragment pools and nobody needs them.
> - `init` / `cleanup`, because the renderer's subsystems use two-phase init (see `src/renderer/README.md`).
>
> **2. Ownership.** `Renderer` holds `vkx::DescriptorAllocator m_descriptors;`, calls `init` after the device
> exists and `cleanup` after every subsystem's `cleanup`. In `RendererServices.h`:
>
> ```cpp
> // Renderer-owned set allocator (persistent sets). Like pipelineCache: not a global, it travels with the services.
> vkx::DescriptorAllocator* descriptors = nullptr;
> ```
>
> Forward-declare the class there. Initial capacity comes from your "Measure first" sum, rounded up, for example
> `{.maxSets = 64, .combinedImageSamplers = 128, .uniformBuffers = 32, .storageBuffers = 8}` (not added up by me).
>
> **3. A subsystem** (`DofPass.cpp:207-209`):
>
> ```cpp
> s.descriptors->allocate(m_setLayout, m_sets);  // was: make_pool + allocate_sets
> ```
>
> Then delete `m_pool` from `DofPass.h` and the destroy at `DofPass.cpp:146`. `m_sets` must convert to a `std::span`.
>
> **4. Resize.** `PostProcessManager::recreate` must stop calling the part of `destroyDescriptors` that drops the
> sets. Split `createDescriptorSets` into `allocateDescriptorSets()` (run once from `init`) and
> `writeDescriptorSets()` (run from `init` and from `recreate`). `destroyDescriptors` keeps destroying layouts
> only at `cleanup`. This is the largest edit of the task.
>
> **5. `MaterialDescriptors::rebuild`.** Allocate the `MAT_COUNT` sets once and let `rebuild` only write. This
> removes the "pool destroyed under a live frame" half of VK-19. It does not make the write itself safe while a
> frame is pending. Wait for the device to be idle before the write, or leave that part to the VK-19 fix.
>
> **6. Test** (`tests/utils/test_vulkan_DescriptorAllocator.cpp`): the pure predicate.
>
> ```cpp
> static_assert(swish::vkx::pool_is_full(VK_ERROR_OUT_OF_POOL_MEMORY));
> static_assert(swish::vkx::pool_is_full(VK_ERROR_FRAGMENTED_POOL));
> static_assert(!swish::vkx::pool_is_full(VK_ERROR_OUT_OF_DEVICE_MEMORY));
> ```
>
> Growth needs a device: prove it with the temp-force run in "Done when".

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| A. One growable allocator in `vkx`, owned by `Renderer`, persistent sets only (the Solution) | Adding a set is one line; exhaustion grows instead of crashing; eleven pool members go away | Resize paths must change to "rewrite, do not re-allocate"; no way to free one subsystem's sets | Now |
| B. A plus a per-frame allocator per frame slot, reset each frame | Ready for transient sets (per-draw material sets, debug views) | Code with no user; reset timing must follow the fences from task 08 | When the first per-frame set appears |
| C. Keep a pool per subsystem, but compute `PoolSizes` from the layouts | No ownership change; removes the hand counting, which is the real bug source | Still eleven pools and eleven destroy lines; needs layout bindings kept around | If the resize rewrite in `PostProcessManager` looks too risky this week |
| D. Leave it. `DESIGN_PATTERNS.md` 3.4 says "object pool: mostly don't" and that sets are allocated once | Zero work, zero risk | Every new feature with a set adds another hand-counted pool | If no new sets are planned |

The Solution uses A. It is the smallest version that removes the hand counts and it unblocks task 13. Be honest with yourself about D: the project's own pattern notes argue against pools by default. The
case for A is the number of sets about to be added, not elegance. B's `reset()` is included as three lines so
the later step is cheap, but it is not called.

## Pattern in play

**Object pool** and **factory function.** The allocator is a pool of pools: capacity is bought in blocks and
handed out piece by piece. `allocate(layout)` is a factory function in the project's sense (`make_*` or a free
function that returns a value, no factory class). Swish uses the same ideas in VMA (`gpu::deviceLocalImage`
sub-allocates from big memory blocks), in `vkx::make_pool` / `make_sampler`, and in the pass list's factory
functions. The ownership follows the `pipelineCache` precedent: one owner, passed in `RendererServices`, no
global. See [`docs/DESIGN_PATTERNS.md`](../../docs/DESIGN_PATTERNS.md), sections 3.2 and 3.4.

## Pitfalls

- Re-allocating on resize. With no `free`, every resize then leaks a full set of sets into the allocator and
  the pool count climbs. The "resize twenty times" check exists for this.
- `TaaPass::recreate` and `DofPass::recreate` build a blank `RendererServices` by hand
  (`TaaPass.cpp:174-178`). `descriptors` will be null there. They only rewrite sets, so it should not be
  used, but a null dereference here is the likely first crash.
- Moving ImGui onto the allocator. Its backend frees individual sets and needs `FREE_DESCRIPTOR_SET_BIT`.
- A request larger than one whole pool fails twice and throws. Size the pool for the biggest single request.

> [!question] Interview nugget: Datadog, Materialize
> "Per-frame sets come from a pool you reset each frame. With two frames in flight, what proves the GPU is done with them?" Wire it to your own task 08 fences and the answer is one sentence.

## Resources

- **Fundamentals (read before any summary):** [spec: descriptor sets](https://docs.vulkan.org/spec/latest/chapters/descriptorsets.html), [vkAllocateDescriptorSets](https://docs.vulkan.org/refpages/latest/refpages/source/vkAllocateDescriptorSets.html), [RAII](https://en.cppreference.com/w/cpp/language/raii), [CMU 15-445 (buffer pools)](https://15445.courses.cs.cmu.edu/fall2024/)
- Vulkan specification, "Resource Descriptors" (pools, `vkAllocateDescriptorSets` and its error codes,
  `vkResetDescriptorPool`): <https://docs.vulkan.org/spec/latest/chapters/descriptorsets.html>
- Vulkan Guide, "Mapping Data to Shaders": <https://docs.vulkan.org/guide/latest/mapping_data_to_shaders.html>
- Audit, VK-19 (`MaterialDescriptors::rebuild` destroys an in-flight pool):
  [`docs/audit/vulkan-and-gpu/README.md`](../../docs/audit/vulkan-and-gpu/README.md)
- In the repo: [`src/utils/vulkan/Descriptors.h`](../../src/utils/vulkan/Descriptors.h) header comment (MoltenVK
  notes on pool exhaustion), [`src/utils/vulkan/README.md`](../../src/utils/vulkan/README.md),
  [`docs/DESIGN_PATTERNS.md`](../../docs/DESIGN_PATTERNS.md) sections 3.1 (builder, `PoolSizes`) and 3.4.

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)

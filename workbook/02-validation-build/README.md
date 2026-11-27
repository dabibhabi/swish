# 02. Validation build with sync checks

> **Kind:** 🔧 tools · **Effort:** 0.5 day (estimate) · **Needs:** nothing · **Audit ids:** none of its own; it
> gives evidence for VK-01, VK-03, VK-04, VK-08, VK-22, VK-25, VK-26, VK-27, VK-28
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `src/renderer/VulkanContext/VulkanContext.cpp:13-17` and find why `make run` and `make debug` print no validation messages.
> - [ ] **Measure:** run `make debug`, confirm there are no `Validation:` lines, and check `vulkaninfo --summary` lists the layer.
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** one `make` target that builds a separate Debug tree and runs it with sync validation, saving the log.
> - [ ] **Done-check:** a triage table lists every distinct message with a count and an audit id or "new".
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

Vulkan does almost no checking of its own. If you break a rule, the driver may still draw a correct picture on
your machine and a broken one on another. The validation layers are an optional inspector that sits between the
app and the driver and reads every call, like a driving instructor in the passenger seat who says "you did not
signal" even though nothing crashed. This task builds a version of Swish with the inspector switched on,
including its strictest mode for timing mistakes, and sorts what it says into the known bug list.

## Why it matters

`make run` and `make debug` both define `NDEBUG`, and the code turns the layers off under `NDEBUG`. So the two
builds everyone uses have never had an inspector. The audit lists more than thirty renderer findings, many of
them races that only synchronisation validation can confirm. Tasks 08, 09, 15 and 18 each end with "the
validation log is quiet", so you need the log first.

## What exists today

| File | What is there now |
|---|---|
| [src/renderer/VulkanContext/VulkanContext.cpp:13-17](../../src/renderer/VulkanContext/VulkanContext.cpp) | `kEnableValidationLayers` is `false` under `NDEBUG`, `true` otherwise |
| [src/renderer/VulkanContext/VulkanContext.cpp:19](../../src/renderer/VulkanContext/VulkanContext.cpp) | The layer name, `VK_LAYER_KHRONOS_validation` |
| [src/renderer/VulkanContext/VulkanContext.cpp:38-47](../../src/renderer/VulkanContext/VulkanContext.cpp) | Messenger setup: warnings and errors; general, validation and performance types |
| [src/renderer/VulkanContext/VulkanContext.cpp:108-118](../../src/renderer/VulkanContext/VulkanContext.cpp) | The layer is added to the instance, with the messenger chained in `pNext`. No check that the layer is installed |
| [src/renderer/VulkanContext/VulkanContext.cpp:142-148](../../src/renderer/VulkanContext/VulkanContext.cpp) | `debugCallback`: prints `Validation: <message>` to stderr. Ignores severity, never aborts, no de-duplication |
| [Makefile:40-44](../../Makefile) | A comment that explains the `NDEBUG` trap and gives the configure command. There is no target |
| [Makefile:45-50](../../Makefile) | `debug-build` / `debug`: `RelWithDebInfo`, so validation is off |
| [docs/RECIPES.md:132-136](../../docs/RECIPES.md) | add-a-render-pass "Verify with": plain Debug build, run with `VK_KHRONOS_VALIDATION_VALIDATE_SYNC=1` |
| [docs/audit/vulkan-and-gpu/README.md:111-150](../../docs/audit/vulkan-and-gpu/README.md) | The finding index, VK-01 to VK-34, with the VUID where one is known |
| [tests/golden/README.md](../../tests/golden/README.md) | Mesh hashes differ at `-O0`; the comparison is skipped off the optimised path |
| [scripts/arch/snap.sh:21](../../scripts/arch/snap.sh) | The Arch helper always builds `build-debug` as `RelWithDebInfo`. It will not give you validation |

## Measure first

- Run `make debug` and confirm there is no line starting with `Validation:` in the terminal. That is the "before".
- Check the layer is installed: `vulkaninfo --summary` lists instance layers. On macOS the Vulkan SDK ships it;
  on Arch it is the `vulkan-validation-layers` package.
- Prediction to write down: how many *distinct* messages you expect, and which audit ids you expect to see
  first. Then compare.

## Your task

1. Make one command that configures and builds a plain Debug tree with the debug UI on, in its own build
   directory, and one that runs it with synchronisation validation enabled. A `make` target is the goal.
2. Run it. Capture stderr to a file. Do the standard tour: start, drive ten seconds, rain 0 to 1.0, time of day
   to midnight, each camera, resize the window, quit.
3. Reduce the log to distinct messages with a count each.
4. Triage: for each distinct message, write the audit id it matches, or "new". Put the table in
   `docs/audit/fixes/` (that folder already holds fix write-ups).
5. Learn to read one message fully: what the id means, which object, which command, which rule.

Do not fix the bugs here. That is tasks 08, 09, 15 and 18.

## Done when

- [ ] `make validate` (or your documented command) builds and runs with the layers on, without touching `build/` or `build-debug/`
- [ ] A saved log exists, with a first line that states the machine, driver and layer version
- [ ] A triage table lists every distinct message with a count and an audit id or "new"
- [ ] You can explain, for one `SYNC-HAZARD` message, who wrote, who read, and what is missing between them
- [ ] `make debug` and `make run` behave exactly as before (rain 0 looks the same; no new output)
- [ ] `make help` shows the new target

## Think about it first

1. Why does the code key validation on `NDEBUG` and not on `SWISH_DEBUG_UI`? What would it cost to have the
   layers on in `make debug`?
2. The layers can be enabled by the app (a layer name in `VkInstanceCreateInfo`) or from outside (an
   environment variable). Which does Swish do today, and which would let you validate `build-debug/swish`
   without rebuilding?
3. A validation message repeats every frame. How do you avoid a 200 MB log and still not miss a message that
   appears once?
4. Synchronisation validation reports a hazard between two accesses. Why can it not report races between two
   *frames in flight* as easily as inside one command buffer?
5. The app will be several times slower at `-O0` with layers. Which timing-dependent behaviour might change
   (frame cap, fence timeouts, treadmill)?

> [!question] Interview nugget: NVIDIA, AMD
> "Your frame looks right on your GPU with no barrier between a write and a read. Why is that no evidence the code is correct, and what could differ on a tile-based GPU?" You believe this only after seeing a hazard report on a frame that looked fine.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - The switch: `VulkanContext.cpp:13-17`.
> - The ready-made configure line: `Makefile:44`.
> - The env var: `docs/RECIPES.md:136`.
> - Targets to copy the shape from: `debug-build` and `debug` at `Makefile:45-50`, and the `.PHONY` list at `Makefile:21-22`.
> - The callback you may want to improve: `VulkanContext.cpp:142-148`.
> - The audit index with VUIDs: `docs/audit/vulkan-and-gpu/README.md:111-150`.

> [!hint]- Hint 2: the approach
>
> 1. Add a third build directory variable and two targets, shaped like `debug-build` / `debug`: one builds with
>    `-DCMAKE_BUILD_TYPE=Debug -DSWISH_DEBUG_UI=ON`, the other runs with the env var set and stderr copied to a file.
> 2. First run without the sync variable. Fix nothing, but make sure the app starts. Core validation errors come
>    first and are easier to read.
> 3. Then run with sync validation. Expect it to be slow.
> 4. Reduce the log. Each message carries a stable id (a VUID such as `VUID-vkCmdDraw-None-09600`, or a name
>    such as `SYNC-HAZARD-WRITE-AFTER-READ`). Sort and count by that id, not by the full text, because handles
>    and frame numbers differ on every line.
> 5. Triage by id against the audit index. Several audit entries quote their VUID.
> 6. Optional: make the callback print the id and the severity, and abort on the first error when an env var is set.
>
> Do not run `ctest` in the validation tree and expect goldens to mean anything; see Pitfalls.

> [!hint]- Hint 3: a snippet for the hard part
>
> Reading a message is the hard part. This one is invented for teaching; your real ones will differ.
>
> ```text
> Validation: Validation Error: [ SYNC-HAZARD-WRITE-AFTER-READ ] Object 0: handle = 0x..., type = VK_OBJECT_TYPE_IMAGE;
> | MessageID = 0x... | vkCmdBeginRenderPass(): Hazard WRITE_AFTER_READ in subpass 0 for attachment 0 ...
> Access info (usage: SYNC_COLOR_ATTACHMENT_OUTPUT_COLOR_ATTACHMENT_WRITE, prior_usage:
> SYNC_FRAGMENT_SHADER_SHADER_SAMPLED_READ, read_barriers: ..., command: vkCmdDraw, seq_no: 12, ...)
> ```
>
> Read it in this order:
>
> | Part | Question it answers |
> |---|---|
> | `[ SYNC-HAZARD-WRITE-AFTER-READ ]` | What kind of mistake. Group and count by this |
> | `Object 0: ... VK_OBJECT_TYPE_IMAGE` | Which resource. A raw handle; much better with debug names (see `utils/vulkan/DebugLabel.h`, unused today) |
> | `vkCmdBeginRenderPass():` | Which call triggered the check: the *second* access |
> | `usage:` | What the second access does: stage and access type |
> | `prior_usage:` and `command:` | What the first access was and which command made it |
> | `read_barriers` / `write_barriers` | Which barriers the layer saw in between. Empty means none covered it |
>
> Then ask: which pass in `PassList.def` made the prior access, which makes this one, and what barrier or
> dependency should sit between them.

> [!question] Interview nugget: NVIDIA
> "Here is a SYNC-HAZARD-WRITE-AFTER-READ. Who wrote, who read, and which stage and access masks belong in the missing barrier?" If an AI decoded your log, you have never read one, and the interviewer will hand you one.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> Written from reading the Makefile and `VulkanContext.cpp`. Not compiled, never run. I have not seen the real log,
> so the triage table below is a *prediction* from the audit text, not a result.
>
> **1. Makefile** (add `validate-build validate` to `.PHONY` at line 21):
>
> ```make
> VALIDATION_BUILD_DIR := build-validation
> VALIDATION_LOG       ?= $(VALIDATION_BUILD_DIR)/validation.log
>
> validate-build: ## Configure + build a plain Debug tree (validation layers ON, debug UI ON)
> 	@cmake -S . -B $(VALIDATION_BUILD_DIR) -DCMAKE_BUILD_TYPE=Debug -DSWISH_DEBUG_UI=ON
> 	@cmake --build $(VALIDATION_BUILD_DIR)
>
> validate: validate-build ## Run the Debug tree with sync validation; stderr goes to build-validation/validation.log
> 	@VK_KHRONOS_VALIDATION_VALIDATE_SYNC=1 ./$(VALIDATION_BUILD_DIR)/swish 2> >(tee $(VALIDATION_LOG) >&2)
> ```
>
> Reasons:
>
> - A third tree, because switching `build-debug` between build types would rebuild everything each time. The
>   Makefile header (lines 3-6) gives the same reason for the two trees that exist.
> - Debug UI on, so you can drive rain, time of day and cameras from the panel and exercise the debug-only passes.
> - `2> >(tee ...)` is bash process substitution. `make` uses `/bin/sh` unless told otherwise. Either add
>   `SHELL := /bin/bash` near the top, or use the plain form `2> $(VALIDATION_LOG)` and `tail -f` the file.
>   Check which the Makefile already assumes.
> - A release-shaped validation run (`-DSWISH_DEBUG_UI=OFF` with Debug) is worth one extra run by hand, because
>   release skips debug-only passes and that changes layouts (see VK-26).
>
> **2. Reduce the log** (no script file needed):
>
> ```sh
> grep -o '\[ [A-Za-z0-9_-]* \]' build-validation/validation.log | sort | uniq -c | sort -rn
> ```
>
> That prints one line per distinct message id with its count. Then `grep -m1 '<id>'` to read one full example.
>
> **3. Optional: a better callback** in `VulkanContext.cpp:142-148`. Small, and it makes triage far easier:
>
> ```cpp
> VKAPI_ATTR VkBool32 VKAPI_CALL VulkanContext::debugCallback(
>     VkDebugUtilsMessageSeverityFlagBitsEXT severity, [[maybe_unused]] VkDebugUtilsMessageTypeFlagsEXT type,
>     const VkDebugUtilsMessengerCallbackDataEXT* data, [[maybe_unused]] void* user) {
>     const bool  error = severity >= VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
>     const char* id    = data->pMessageIdName ? data->pMessageIdName : "?";
>     std::cerr << "Validation " << (error ? "ERROR" : "warn") << " [" << id << "]: " << data->pMessage << '\n';
>     // SWISH_VALIDATION_ABORT=1: stop at the first error so the debugger shows the call that caused it.
>     if (error && std::getenv("SWISH_VALIDATION_ABORT")) std::abort();
>     return VK_FALSE;
> }
> ```
>
> Reasons: `pMessageIdName` is the stable id to count by. Aborting at the first error turns "which call?" into a
> stack trace in lldb or gdb. Returning `VK_FALSE` stays, because `VK_TRUE` asks the layer to fail the call.
> This code only exists when `NDEBUG` is off, so release output is unchanged; `<cstdlib>` is needed for
> `getenv` and `abort`.
>
> **4. Triage table shape**, with what the audit predicts. Fill counts from your log and delete rows you do not see.
>
> | Message id (expected) | Count | Audit id | Notes |
> |---|---|---|---|
> | `SYNC-HAZARD-WRITE-AFTER-READ` on post-process images | | VK-01 | single-buffered images shared by two frames in flight |
> | `SYNC-HAZARD-*` in the bloom pyramid | | VK-03 | missing subpass dependencies |
> | `SYNC-HAZARD-*` before blended passes with `LOAD_OP_LOAD` | | VK-04 | barrier lacks colour-attachment read |
> | a VUID ending `06145` | | VK-08 | `vkx::depth_attachment` default layout |
> | `SYNC-HAZARD-*` on the spray particle buffer | | VK-22 | compute and vertex stages, one buffer |
> | a VUID ending `04553` | | VK-25 | linear filter on `D32_SFLOAT` |
> | layout `UNDEFINED` sampled by TAA | | VK-26 | only when dynamic geometry is empty |
> | a VUID ending `03320` | | VK-28 | depth+stencil aspect mask |
> | a VUID ending `00944`, on resize only | | VK-05 | zero-pixel image at tiny window sizes |
> | a VUID ending `00067`, in the controls window | | VK-29 | semaphore indexed by frame slot |
> | anything else | | new | add to `docs/audit/Add more to Audit.md` |
>
> The VUID fragments are quoted from the audit index; I did not check them against the specification.

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| A third `Debug` build tree and a `make validate` target (the Solution) | No source change; other trees untouched; obvious | `-O0` is slow; one more tree on disk; goldens do not apply there | Now. Lowest risk |
| A CMake option `SWISH_VALIDATION` that replaces the `NDEBUG` test | Validation at `RelWithDebInfo` speed; could ride on `build-debug` with a flag | Source change in `VulkanContext.cpp`; one more configuration to keep working | When `-O0` is too slow to reproduce a race |
| Enable from outside: `VK_INSTANCE_LAYERS=VK_LAYER_KHRONOS_validation` on `build-debug/swish` | No rebuild at all | No messenger is created under `NDEBUG`, so messages go to the layer's default output only; depends on loader setup | A quick check on a machine where you cannot build |
| Enable sync validation in code (`VkValidationFeaturesEXT` or `VK_EXT_layer_settings` in the instance `pNext`) | Cannot forget the env var | Always on means always slow; harder to turn off for a core-only run | Once the core log is clean and you want CI to enforce it |
| Vulkan Configurator (`vkconfig`) from the SDK | GUI, per-app presets, no code | Machine-local state; not reproducible from the repo | Exploring layer settings |

The Solution uses the first row because it changes no engine code and cannot affect the release binary. It
does not unblock validation in CI; the fourth row would.

## Pattern in play

**Make the invisible visible before changing anything.** It is the same idea as task 01, with a log in place
of a table. In code terms the debug messenger is a **callback (observer)**: the layer calls you. Swish uses the
same shape for `IPassObserver` (GPU profiler) and for the `PipelineRebuild` hooks. The build side follows the
project's rule of one build tree per configuration (`Makefile:3-6`).

## Pitfalls

- Running `make test` logic in the validation tree. Mesh golden hashes are bound to optimised clang on arm64
  and are skipped or differ at `-O0` ([tests/golden/README.md](../../tests/golden/README.md)). Do not
  regenerate a golden because a Debug build disagrees.
- The layer is not installed. `vkCreateInstance` then fails and the app throws "failed to create Vulkan
  instance!" (`VulkanContext.cpp:120-122`). Check `vulkaninfo` first.
- Reading the first hundred lines only. The same three messages repeat per frame and hide a fourth. Count by id.
- Trusting a quiet sync log as "no races". The layer mostly tracks hazards within what it can see in submitted
  command buffers; cross-frame races through CPU-side state are yours to reason about.
- MoltenVK and the RTX 3060 report different things. Tile-based behaviour (VK-23) will not show as a
  validation message at all.
- The `-O0` build is slow. Frame pacing and the 5 s acquire timeout may behave differently. That is not a
  renderer bug.
- Fixing as you go. Triage first; fixing one message often removes or reveals others.

> [!question] Interview nugget: Google, Datadog
> "Your log has a million lines and the handles change every frame. How do you reduce it to distinct issues without losing one that appears once?" Choosing the grouping key in step 3 is the skill; a script you did not write hides that choice.

## Resources

- **Fundamentals (read before any summary):** [Vulkan guide: validation overview](https://docs.vulkan.org/guide/latest/validation_overview.html), [Vulkan guide: synchronization](https://docs.vulkan.org/guide/latest/synchronization.html), [Synchronization Examples](https://github.com/KhronosGroup/Vulkan-Docs/wiki/Synchronization-Examples), [vkCreateInstance](https://docs.vulkan.org/refpages/latest/refpages/source/vkCreateInstance.html)
- Vulkan Guide, "Validation Overview": <https://docs.vulkan.org/guide/latest/validation_overview.html>
- Khronos Synchronization Examples: <https://github.com/KhronosGroup/Vulkan-Docs/wiki/Synchronization-Examples>
- Vulkan specification, "Synchronization and Cache Control": <https://docs.vulkan.org/spec/latest/chapters/synchronization.html>
- `VK_EXT_debug_utils` in the registry: <https://registry.khronos.org/vulkan/>
- The Vulkan-ValidationLayers repository documentation on layer settings and synchronisation validation (name
  only; check the exact env var spelling there for your SDK version)
- Audit: [docs/audit/vulkan-and-gpu/README.md](../../docs/audit/vulkan-and-gpu/README.md), finding index
- [docs/RECIPES.md](../../docs/RECIPES.md), add-a-render-pass, "Verify with"
- [Makefile](../../Makefile) lines 36-50

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)

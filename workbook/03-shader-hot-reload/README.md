# 03. Hot reload for every shader

> **Kind:** 🔧 tools · **Effort:** 1-2 days (estimate) · **Needs:** nothing (02 helps: run the result under
> validation) · **Audit ids:** VK-12
>
> **Try it without AI first.** The hints, a solution and the source links are all on this page. Open them one
> level at a time. Back to the [workbook index](../README.md).

*Largely AI-generated (Claude); written from reading the code on 2026-11-26. The solution was not compiled or run.*

> [!todo] Start here (tick as you go)
> - [ ] **First 15 minutes:** open `src/renderer/ShaderHotReload/ShaderHotReload.cpp:190-204` and find what is recompiled when a file in `shaders/common/` changes.
> - [ ] **Measure:** time a `composite.frag` save until the picture changes, then time the freeze after touching `shaders/common/hash.glsl`.
> - [ ] **Write your prediction** in "My notes" below (one sentence)
> - [ ] **Build:** recompile only the shaders that depend on a changed file, and safely rebuild only the pipelines that use them.
> - [ ] **Done-check:** saving `ssr.frag`, `godrays.frag`, `bloom_blur.frag` and `rain.frag` changes the picture without a restart; a syntax error keeps the old picture.
> - [ ] **Explain it out loud** in two sentences, no notes (the interview test)
>
> Stuck for 20 minutes? Open Hint 1 below. Only that one.

## In plain words

A shader is a small program that runs on the graphics card. Today, if you change one, you must quit Swish,
rebuild and start again, which takes a minute and loses your place on the road. Hot reload means: save the
file, and the running app swaps in the new version within a second. It is like changing a light bulb with the
power on, which is only safe if you are sure nobody is using that lamp at that instant. Today this works for
one shader out of about thirty-five. The task is to make it work for all of them.

## Why it matters

Every rain task from 05 onward is shader tuning. With a restart per edit you get perhaps thirty tries an hour.
With hot reload you get hundreds, at the same camera, the same rain level and the same time of day. Today,
saving anything but `composite.frag` logs `TODO(stub): no pipeline rebuild hook` and does nothing visible.
Saving a file in `shaders/common/` is worse: it recompiles every shader (about 35) on the main thread, freezes the app
for seconds, and then rebuilds one pipeline (audit VK-12).

## What exists today

| File | What is there now |
|---|---|
| [src/renderer/ShaderHotReload/ShaderHotReload.h:17-20](../../src/renderer/ShaderHotReload/ShaderHotReload.h) | `TODO(stub)` list: dependency tracking, worker thread, added/deleted files, hooks for other shaders |
| [src/renderer/ShaderHotReload/ShaderHotReload.h:40-47](../../src/renderer/ShaderHotReload/ShaderHotReload.h) | Pure helpers: `shader_stem`, `is_shader_source`, `is_shared_include`, `spv_path` |
| [src/renderer/ShaderHotReload/ShaderHotReload.h:93-97](../../src/renderer/ShaderHotReload/ShaderHotReload.h) | `ShaderHotReloadDeps`: injectable `now`, `scan`, `compile`. There is no "read a file" edge |
| [src/renderer/ShaderHotReload/ShaderHotReload.cpp:137-155](../../src/renderer/ShaderHotReload/ShaderHotReload.cpp) | `default_hot_reload_config`: output goes to the compile-time `SHADER_DIR` macro |
| [src/renderer/ShaderHotReload/ShaderHotReload.cpp:176-182](../../src/renderer/ShaderHotReload/ShaderHotReload.cpp) | `poll()`: rate limit, 0.5 s by default |
| [src/renderer/ShaderHotReload/ShaderHotReload.cpp:190-204](../../src/renderer/ShaderHotReload/ShaderHotReload.cpp) | What to recompile. A changed include means **every** shader |
| [src/renderer/ShaderHotReload/ShaderHotReload.cpp:206-224](../../src/renderer/ShaderHotReload/ShaderHotReload.cpp) | Compile loop. On failure it logs the glslc text and the old `.spv` stays |
| [src/renderer/ShaderHotReload/ShaderHotReload.cpp:226-245](../../src/renderer/ShaderHotReload/ShaderHotReload.cpp) | Hook dispatch: `trigger_all` for an include change, else `trigger(stem)`; unhooked stems log `TODO(stub)` |
| [src/renderer/PipelineRebuild/PipelineRebuild.h:18-38](../../src/renderer/PipelineRebuild/PipelineRebuild.h) | Registry of callbacks keyed by shader stem. Several callbacks per stem are allowed |
| [src/renderer/PipelineRebuild/PipelineRebuild.cpp:11-23](../../src/renderer/PipelineRebuild/PipelineRebuild.cpp) | A callback that throws is caught and reported; the others still run |
| [src/renderer/Passes/PassRebuild.h:15-17](../../src/renderer/Passes/PassRebuild.h) | The only rebuild entry point: `rebuild_composite_pass` |
| [src/renderer/Passes/CompositePass.cpp:18-21, 63-65](../../src/renderer/Passes/CompositePass.cpp) | Forwards to `PostProcessManager::rebuild_composite_pipeline` |
| [src/renderer/PostProcessManager/PostProcessManager_Pipelines.cpp:13-24](../../src/renderer/PostProcessManager/PostProcessManager_Pipelines.cpp) | `makeFullscreenPipeline(frag, renderPass, layout, extent)`: loads `fullscreen.vert.spv` + the fragment |
| [src/renderer/PostProcessManager/PostProcessManager_Pipelines.cpp:29-35](../../src/renderer/PostProcessManager/PostProcessManager_Pipelines.cpp) | `rebuild_composite_pipeline`: build new, `vkDeviceWaitIdle`, destroy old, swap. **This is the model** |
| [src/renderer/PostProcessManager/PostProcessManager_Pipelines.cpp:38-58](../../src/renderer/PostProcessManager/PostProcessManager_Pipelines.cpp) | `createPipelines`: seven fullscreen pipelines, each with its render pass, layout and extent |
| [src/renderer/Renderer/Renderer.cpp:105](../../src/renderer/Renderer/Renderer.cpp) | The one registration: `register_rebuild("composite", ...)` |
| [src/renderer/Renderer/Renderer_Frame.cpp:47](../../src/renderer/Renderer/Renderer_Frame.cpp) | `m_shaderReload.poll()`: after the fence wait, before any recording for this frame |
| [CMakeLists.txt:168-188](../../CMakeLists.txt) | The build's glslc rule, with `-MD -MF <spv>.d` depfiles on Ninja and Makefile generators |
| [tests/utils/test_renderer_ShaderHotReload.cpp](../../tests/utils/test_renderer_ShaderHotReload.cpp) | 11 GPU-free test cases (tag `[hotreload]`), including "a shared include recompiles every shader and triggers all hooks" at line 236 |

Who loads which shader (from a search for `.spv"` in `src/renderer`):

| Shader files | Pipeline owner |
|---|---|
| `bloom_extract`, `bloom_blur`, `ssao`, `ao_blur`, `ssr`, `godrays`, `composite` (+ `fullscreen.vert`) | `PostProcessManager` |
| `lighting.frag` (+ `fullscreen.vert`) | `DeferredLightingPipeline` |
| `basic.vert`, `gbuffer.frag` | `ScenePipeline` |
| `depth_only.*` | `DepthOnlyPipeline` |
| `rain.*`, `rain_splash.*` | `RainSystem` |
| `spray.*`, `spray_sim.comp` | `SpraySystem` |
| `glass.*` | `GlassPass` |
| `windshield_rain.*`, `windshield_wetness.frag` (+ `fullscreen.vert`) | `WindshieldRainPass` |
| `taa.frag`, `dof.frag`, `velocity.*`, `bloom_blur` + `bloom_combine` (pyramid) | `TaaPass`, `DofPass`, `VelocityPass`, `BloomPyramidPass` |
| `ibl_*.frag` | `IBLManager` (used once, at bake time) |

## Measure first

- `make debug`. Edit a visible constant in `composite.frag`, save, and time how long until the picture changes.
- Do the same in `ssr.frag` and in `rain.frag`. Copy the log lines from the "Render tools" panel.
- Touch `shaders/common/hash.glsl` (save without changes). Time the freeze. Count the "recompiled" lines.
- Prediction to write down: after your change, how many shaders should recompile when `puddle.glsl` is saved?
  (Find the answer with a text search before you write code.)

## Your task

1. Build the map from a shader file to the shaders that depend on it, including through `#include`.
2. Build the map from a compiled shader to the pipelines that use it, and a safe rebuild for each.
3. On a change, recompile only what depends on the changed file and rebuild only the pipelines that use it.
4. Keep failure safe at both stages: a compile error or a pipeline creation error leaves the old pipeline drawing.
5. Fix the VK-12 output directory mismatch.
6. Start with the seven `PostProcessManager` pipelines. Then add owners one at a time, rain first.

## Done when

- [ ] Saving `ssr.frag`, `godrays.frag`, `bloom_blur.frag` and `rain.frag` changes the picture without a restart
- [ ] Saving `puddle.glsl` recompiles only the shaders that include it, and those pipelines update
- [ ] A syntax error in a shader shows the glslc message in the panel, the picture stays as it was, and fixing the error recovers
- [ ] A shader that compiles but no longer matches its pipeline layout does not crash; the old pipeline stays
- [ ] `make test-debug` passes, with the include test rewritten and a new test for the dependency lookup
- [ ] A run under the validation build (task 02) shows no new message while reloading
- [ ] Rain 0 looks the same as before, and `make build` (release) is unchanged: the feature is debug only
- [ ] `tests/golden/release_spv.sha256` still verifies (you changed no shader source in this task)

## Think about it first

1. Two frames are in flight. `poll()` runs after waiting for *one* slot's fence. Is the other frame's command
   buffer still using the old pipeline? What are the two ways to make destroying it safe?
2. `rebuild_composite_pipeline` creates the new pipeline *before* destroying the old one. What exactly does
   that order protect against?
3. `fullscreen.vert` is used by more than ten pipelines. `rain.vert` and `rain.frag` share the stem `rain`. Is
   "stem" the right key for the map? What does a changed `fullscreen.vert` need?
4. `puddle.glsl` could include `hash.glsl`. Does your dependency lookup follow includes of includes?
5. The new `.spv` is on disk even when pipeline creation failed. What happens at the next window resize, when
   every pipeline is recreated from disk?

> [!question] Interview nugget: NVIDIA, AMD
> "`vkDeviceWaitIdle` before destroying the old pipeline works. What does it cost per reload, and how would a retire list keyed by frame-in-flight slot remove the stall?" You can sketch the retire list only if you have reasoned through the in-use case yourself.

## Help, one level at a time

> [!hint]- Hint 1: where to look
>
> - The decision you are replacing: `ShaderHotReload.cpp:199-204` and `:228-231`.
> - The model rebuild: `PostProcessManager_Pipelines.cpp:29-35`.
> - The seven pipelines and their parameters: `PostProcessManager_Pipelines.cpp:38-58`.
> - Where hooks are registered: `Renderer.cpp:105`.
> - Pipeline creation in other owners: search for `pipeline::create_graphics` (for example
>   `RainSystem.cpp:446` and `:465`, `GlassPass.cpp:167`, `DeferredLightingPipeline.cpp:82`).
> - The injectable edges for tests: `ShaderHotReloadDeps` at `ShaderHotReload.h:93-97`.
> - How includes are spelled: `shaders/lighting.frag:158`, `shaders/ssr.frag:51`.

> [!hint]- Hint 2: the approach
>
> Two maps, built separately.
>
> **Source map (who must recompile).** For each shader source, find the set of files it includes, following
> includes of includes. When a file under `common/` changes, recompile the sources whose set contains it. Make
> the lookup a pure function that takes file *contents*, and add one injectable "read file" edge so the tests
> stay GPU-free and disk-free.
>
> **Pipeline map (who must rebuild).** Keep the existing registry keyed by stem. Register one hook per pipeline
> per shader it loads. `fullscreen` gets a hook from every fullscreen pipeline. After an include change, trigger
> the stems that recompiled, not all hooks.
>
> **Safe swap.** Every rebuild follows the composite recipe: create the new pipeline from the new `.spv`; if
> that throws, change nothing; else wait until the GPU is idle, destroy the old one, store the new one. To avoid
> one device wait per pipeline, a rebuild may also push the old handle onto a "retire" list that is destroyed
> after a single wait at the end of the poll.
>
> **Order of work.** (1) Dependency lookup and its test. (2) Change `poll_now` and fix the old include test.
> (3) Generalise the composite rebuild to a table of the seven post pipelines. (4) Register them. (5) One
> forward owner (rain). (6) The rest, one per sitting. (7) The VK-12 output directory.

> [!hint]- Hint 3: a snippet for the hard part
>
> The transitive include lookup, pure and testable. `read` returns the text of a file, or an empty string.
>
> ```cpp
> // Names in `#include "x.glsl"` lines of `text` (no path resolution: common/ files are included by bare name).
> std::vector<std::string> direct_includes(std::string_view text) {
>     std::vector<std::string> out;
>     for (usize at = text.find("#include"); at != std::string_view::npos; at = text.find("#include", at + 1)) {
>         const usize open  = text.find('"', at);
>         const usize close = open == std::string_view::npos ? open : text.find('"', open + 1);
>         const usize eol   = text.find('\n', at);
>         if (close == std::string_view::npos || (eol != std::string_view::npos && close > eol)) continue;
>         out.emplace_back(text.substr(open + 1, close - open - 1));
>     }
>     return out;
> }
>
> // True when `source` includes `includeName`, directly or through other includes found under `commonDir`.
> bool depends_on(const fs::path& source, const std::string& includeName, const fs::path& commonDir,
>                 const std::function<std::string(const fs::path&)>& read) {
>     std::set<std::string>    seen;
>     std::vector<std::string> todo = direct_includes(read(source));
>     while (!todo.empty()) {
>         std::string name = std::move(todo.back());
>         todo.pop_back();
>         if (!seen.insert(name).second) continue;  // also stops include cycles
>         if (name == includeName) return true;
>         for (std::string& n : direct_includes(read(commonDir / name))) todo.push_back(std::move(n));
>     }
>     return false;
> }
> ```

> [!question] Interview nugget: Anthropic, Google
> "Your include walk meets `a.glsl` including `b.glsl` including `a.glsl`. How does it stop, and what does it cost for S shaders and I includes?" If you wrote the `seen` set yourself, you know exactly why it is there.

> [!success]- Solution (not compiled; read, close, then write your own)
>
> Written from reading the code. Not compiled, never run. New names are mine. Member names of
> `PostProcessManager` are taken from `PostProcessManager_Pipelines.cpp`; check them in `PostProcessManager.h`.
>
> **1. Dependency lookup.** Put `direct_includes` and `depends_on` from Hint 3 in `ShaderHotReload.cpp` (declared
> in the header next to the other pure helpers). Add a `read` member of type `std::function<std::string(const std::filesystem::path&)>` to `ShaderHotReloadDeps` and fill it in `default_hot_reload_deps` with an `std::ifstream` read.
>
> Reason for text scanning over glslc depfiles: the hot-reload command line deliberately omits `-MD -MF`
> (`ShaderHotReload.h:55`), and I could not confirm from the code that the build's `.d` files survive in the build
> directory under Ninja. A 20-line scan has no such doubt. It does not understand `#if` around an include, which
> only costs an extra recompile.
>
> **2. `poll_now`**, replacing `ShaderHotReload.cpp:191-204`:
>
> ```cpp
>     std::vector<fs::path> toBuild;
>     const fs::path        common = m_cfg.shaderDir / "common";
>     for (const fs::path& p : changed) {
>         if (is_shader_source(p)) {
>             toBuild.push_back(p);
>         } else if (is_shared_include(m_cfg.shaderDir, p)) {
>             const std::string inc = p.filename().string();
>             for (const FileStamp& f : scan)
>                 if (is_shader_source(f.path) && depends_on(f.path, inc, common, m_deps.read))
>                     toBuild.push_back(f.path);
>         }
>     }
>     std::sort(toBuild.begin(), toBuild.end());
>     toBuild.erase(std::unique(toBuild.begin(), toBuild.end()), toBuild.end());
> ```
>
> and the dispatch at `:226-241` loses its `includeChanged` branch: always loop `okStems` and `trigger(stem)`.
>
> Reason: one code path. A stem whose compile failed is not in `okStems`, so its pipelines are not touched. That
> is the "keep the old pipeline if compile fails" rule, already true for single files and now true for includes.
>
> **3. A table of the fullscreen pipelines** in `PostProcessManager` (debug only), generalising
> `rebuild_composite_pipeline`:
>
> ```cpp
> #ifdef SWISH_DEBUG_UI
> // One row per fullscreen pipeline this class owns: the fragment file and everything needed to rebuild it.
> struct FullscreenSlot {
>     const char*      frag;
>     VkPipeline*      pipeline;
>     VkRenderPass     renderPass;
>     VkPipelineLayout layout;
>     VkExtent2D       extent;
> };
>
> std::array<PostProcessManager::FullscreenSlot, 7> PostProcessManager::fullscreen_slots() {
>     return {{
>         {"bloom_extract.frag", &m_bloomExtractPipeline, m_bloomRenderPass, m_postProcessLayout, m_bloomExtent},
>         {"bloom_blur.frag", &m_bloomBlurPipeline, m_bloomRenderPass, m_postProcessLayout, m_bloomExtent},
>         {"ssao.frag", &m_ssaoPipeline, m_aoRenderPass, m_ssaoLayout, m_aoExtent},
>         {"ao_blur.frag", &m_aoBlurPipeline, m_aoRenderPass, m_postProcessLayout, m_aoExtent},
>         {"ssr.frag", &m_ssrPipeline, m_lightingRenderPass, m_ssrLayout, m_renderExtent},
>         {"godrays.frag", &m_godraysPipeline, m_bloomRenderPass, m_godraysLayout, m_godraysExtent},
>         {"composite.frag", &m_compositePipeline, m_compositeRenderPass, m_compositeLayout, m_swapExtent},
>     }};
> }
>
> // stem "ssr" rebuilds ssr.frag's pipeline; stem "fullscreen" rebuilds all seven. Throws before changing anything
> // if a new pipeline cannot be created.
> void PostProcessManager::rebuild_fullscreen_pipelines(std::string_view stem) {
>     std::vector<std::pair<VkPipeline*, VkPipeline>> fresh;  // (slot, new pipeline)
>     try {
>         for (const FullscreenSlot& s : fullscreen_slots()) {
>             const std::string_view frag(s.frag);
>             if (stem != "fullscreen" && frag.substr(0, frag.find('.')) != stem) continue;
>             fresh.emplace_back(s.pipeline, makeFullscreenPipeline(s.frag, s.renderPass, s.layout, s.extent));
>         }
>     } catch (...) {
>         for (auto& [slot, p] : fresh) vkDestroyPipeline(m_device, p, nullptr);  // never bound: safe to destroy now
>         throw;
>     }
>     if (fresh.empty()) return;
>     vkDeviceWaitIdle(m_device);  // the other frame in flight may still be drawing with the old pipelines
>     for (auto& [slot, p] : fresh) {
>         if (*slot != VK_NULL_HANDLE) vkDestroyPipeline(m_device, *slot, nullptr);
>         *slot = p;
>     }
> }
> #endif
> ```
>
> Reasons:
>
> - **Create first, destroy after.** If creation throws (missing file, interface mismatch reported by the
>   driver), nothing has changed. `PipelineRebuild::trigger` catches the exception and the panel shows it.
> - **All or nothing for `fullscreen`.** Seven new pipelines are made before any old one is touched, so a failure
>   on the fifth does not leave a half-swapped set.
> - **One `vkDeviceWaitIdle` for the batch.** Safe and simple. It stalls for a few milliseconds, which is fine
>   for a debug tool.
> - **A table.** The same seven rows could also drive `createPipelines` (`:38-58`), so the list exists once. That
>   is optional and touches release code, so do it as a separate step with a screenshot check.
>
> **4. Registration** in `Renderer.cpp`, replacing line 105:
>
> ```cpp
>     for (const char* stem : {"bloom_extract", "bloom_blur", "ssao", "ao_blur", "ssr", "godrays", "composite",
>                              "fullscreen"})
>         m_shaderReload.register_rebuild(stem, [this, stem] { m_postProcess->rebuild_fullscreen_pipelines(stem); });
> ```
>
> `rebuild_composite_pass` and `PassRebuild.h` then have no caller. The audit (VK-18) already calls
> `PassRebuild.h` redundant; delete it in the same change if nothing else includes it.
>
> **5. An owner outside `PostProcessManager`** (rain, as the pattern for the others). `RainSystem::createPipeline`
> assigns `m_pipeline` and then `m_splashPipeline` (`RainSystem.cpp:446, 465`), so save and restore around it:
>
> ```cpp
> #ifdef SWISH_DEBUG_UI
> void RainSystem::rebuild_pipelines(VkDevice device, VkPipelineCache cache, VkDescriptorSetLayout cameraSetLayout) {
>     const VkPipeline oldRain = m_pipeline, oldSplash = m_splashPipeline;
>     m_pipeline = m_splashPipeline = VK_NULL_HANDLE;
>     try {
>         createPipeline(device, cache, cameraSetLayout);
>     } catch (...) {
>         if (m_pipeline != VK_NULL_HANDLE) vkDestroyPipeline(device, m_pipeline, nullptr);  // half-built: drop it
>         m_pipeline       = oldRain;
>         m_splashPipeline = oldSplash;
>         throw;
>     }
>     vkDeviceWaitIdle(device);
>     vkDestroyPipeline(device, oldRain, nullptr);
>     vkDestroyPipeline(device, oldSplash, nullptr);
> }
> #endif
> ```
>
> Check first whether `createPipeline` also creates the pipeline *layout*; if it does, split that out, or the
> rebuild leaks a layout each time. Register it under stems `rain` and `rain_splash`. `WindshieldRainPass`,
> `DeferredLightingPipeline`, `TaaPass`, `DofPass` and the pyramid also need a `fullscreen` hook.
>
> **6. VK-12 output directory.** In `default_hot_reload_config` set `c.outputDir = util::paths::shader_dir();`
> (`utils/io/AppPaths.h:29`) so the watcher writes where the loaders read.
>
> **7. Tests** in `tests/utils/test_renderer_ShaderHotReload.cpp`: a `direct_includes` case (two includes, one
> commented-looking line, one with no closing quote); a `depends_on` case with a fake `read` map where
> `a.frag` includes `x.glsl` which includes `y.glsl`; and rewrite the case at line 236 to expect only the
> dependent shader to recompile and only its hook to run. That test change is an intended behaviour change, not
> a golden.
>
> **Not covered:** `ibl_*.frag` are bake-time shaders. A reload would need a re-bake; log "restart needed" for
> those stems and leave it.

## Alternatives and trade-offs

| Option | Good | Bad | When to pick it |
|---|---|---|---|
| Text-scan `#include`, hooks keyed by stem, wait-idle swap (the Solution) | Small; pure and testable; no build-system coupling | Scan ignores `#if`; a wait per rebuild batch; hooks are registered by hand | Now |
| Parse glslc depfiles (`-MD -MF`) | Exact, same source of truth as CMake | Depends on generator and on the files still being on disk; a Makefile-syntax parser | If includes become conditional or nested in ways the scan gets wrong |
| Each pass declares its shader files through `IRenderPass` (debug-only virtuals) and the registry builds the map | No hand registration; a new pass is reloadable by construction | Touches every pass; many pipelines live in managers, not passes | With task 20 or 21, when passes are being reshaped anyway |
| Deferred destruction: retire old pipelines and destroy them `MAX_FRAMES_IN_FLIGHT` frames later | No stall at all | More state; must also flush on shutdown and resize | If the wait is noticeable, or when hot reload moves to a worker thread |
| Recreate everything through the existing swapchain-recreate path on any change | Almost no new code | Rebuilds images and descriptors too; resets TAA history and exposure; slow | A stopgap for one afternoon of tuning |

The Solution uses the first row. It unblocks the rain tasks today and leaves the door open for row 3 later. It
does not move compilation off the main thread; with exact dependencies the stall is one or two glslc runs.

## Pattern in play

**Registry of callbacks** (`PipelineRebuild`) and **table-driven code**: one list of pipelines used by more
than one function. Swish does the same with `PassList.def` (the frame), `Tunables.def` (live numbers) and
`kCompositeInputs`. The swap itself is the **build-then-commit** idea: do everything that can fail on the side,
then switch in one step that cannot fail. The dependency-injected edges (`ShaderHotReloadDeps`) are what keep
the logic testable without a GPU. See [docs/DESIGN_PATTERNS.md](../../docs/DESIGN_PATTERNS.md), section 3.2.

## Pitfalls

- Destroying the old pipeline first. A failed create then leaves a null handle and a crash on the next draw.
- Skipping the wait because "the fence was waited". Only one slot's fence was. The other frame may be running.
- Forgetting `fullscreen.vert`. More than ten pipelines use it and it has no hook today.
- A reloaded shader with a different push-constant block or descriptor layout. The pipeline layout is not
  rebuilt, so the mismatch is yours. Under the validation build you get a clear message; without it, garbage.
- After a failed pipeline rebuild the new `.spv` is still on disk. The next resize recreates from disk and may
  fail there. Fix the shader before resizing.
- Editor "safe write" (write a temp file, rename). The watcher only sees added or modified paths
  (`ShaderHotReload.h:67-68`); check your editor produces a modified time change on the real file.
- The debug tree compiles with `-DSWISH_DEBUG_UI`. A shader that reloads fine there can still break the
  release build if the edit sits inside an `#ifdef`. Run `make build` before you call a shader done.
- Changing shader source in later tasks changes `tests/golden/release_spv.sha256`. That is an intended change
  with a changelog entry, never a regenerate-to-pass.

> [!question] Interview nugget: Bloomberg
> "Your editor saves by writing a temp file and renaming it over the original. Does an mtime watcher see that? How do you make it robust?" Testing it against your own editor is what makes the answer stick.

## Resources

- **Fundamentals (read before any summary):** [Vulkan spec: pipelines](https://docs.vulkan.org/spec/latest/chapters/pipelines.html), [vkCreateGraphicsPipelines](https://docs.vulkan.org/refpages/latest/refpages/source/vkCreateGraphicsPipelines.html), [vkDestroyPipeline](https://docs.vulkan.org/refpages/latest/refpages/source/vkDestroyPipeline.html), [vkDeviceWaitIdle](https://docs.vulkan.org/refpages/latest/refpages/source/vkDeviceWaitIdle.html)
- Vulkan specification, "Pipelines" (creation and destruction rules): <https://docs.vulkan.org/spec/latest/chapters/pipelines.html>
- Vulkan Guide, object lifetime: <https://docs.vulkan.org/guide/latest/index.html>
- Audit VK-12 and VK-18: [docs/audit/vulkan-and-gpu/README.md](../../docs/audit/vulkan-and-gpu/README.md)
- [docs/render-pipeline.md](../../docs/render-pipeline.md), "Debug render tools (stubs, 2026-10-10)"
- [docs/RECIPES.md](../../docs/RECIPES.md): add a shader, add a render pass
- [shaders/README.md](../../shaders/README.md): what each shared include is for
- glslc documentation in the shaderc repository, for `-MD`, `-MF` and `-I` (name only)

## My notes

Optional. One line each is plenty.

- Started:
- Predicted:
- What happened:
- Surprise or mistake:
- [ ] Ticked the box in the [workbook index](../README.md)

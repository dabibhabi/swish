---
name: add-render-pass
description: Add a new render pass or renderer manager to Swish, wired through Renderer / RendererServices. Use when introducing GPU work that needs its own pass, manager, or resources. Enforces the no-parallel-singletons rule and correct init/teardown ordering.
---

# Add a render pass / manager

## Steps
1. **Place** the component in its own folder: `make new-class NAME=MyPass DIR=renderer` creates
   `src/renderer/MyPass/MyPass.h` + `MyPass.cpp` (one class per header/source pair, `namespace swish`). Includes are
   rooted at `src/` (`"renderer/MyPass/MyPass.h"`), never `../`.
2. **Register** it through `Renderer` / `RendererServices` — do **not** create a parallel global
   singleton. Scene code must reach it via the renderer, never by holding a raw handle. Record it in
   `Renderer_Record.cpp` (geometry / lighting / forward) or `Renderer_PostPasses.cpp` (screen-space / post).
3. **No CMake edit:** `src/**/*.cpp` is globbed (`CONFIGURE_DEPENDS`); run `make build` to re-glob.
4. **Resources:** allocate via VMA using `GpuImage` / `GpuBuffer` RAII handles (see `docs/vma-memory.md`).
   Init subsystems in order; destroy in reverse.
5. **Descriptor sets:** respect the canonical indices (0 camera/lights · 1 G-buffer · 2 shadow · 3 IBL ·
   4 scene-params). Check every `VkResult` with the `VK_CHECK` pattern.
6. **Barriers/ordering:** insert the pass at the correct point in the deferred chain
   (CSM → G-buffer → lighting → SSAO → SSR → god-rays → DoF → forward → TAA → bloom → composite) and
   add the required image-layout transitions / sync via `swish::vkx::image_barrier` (`utils/vulkan/Barrier.h`; add a
   table row plus a test rather than hand-rolling a mask).
7. If the pass needs a shader, use the `add-shader` skill. Apply `moltenvk-gotchas` throughout.

## Verify
- `make build`; kill the running app before rebuilding. Verify visible output with `visual-verification`.
- Keep the release build byte-identical unless intended; gate any debug bits (`swish-debug-ui-gating`).
- Record it with the `changelog-entry` skill.

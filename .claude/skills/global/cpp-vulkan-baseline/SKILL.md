---
name: cpp-vulkan-baseline
description: Global C++20 and Vulkan/MoltenVK baseline every Swish agent must respect — language conventions, RAII, VK_CHECK, descriptor sets, no RT, units. Use on any C++ or GPU-adjacent task; deepen with vulkan-gpu / moltenvk-gotchas when needed.
---

# C++20 + Vulkan baseline (all agents)

## Language & style
- **C++20**, CMake, `namespace swish`, one class per folder (header + source).
- Type aliases from `utils/types/Types.h` (`Vec3`/`Mat4`/`u32`). Project includes are rooted at `src/` (`"utils/math/Smoothing.h"`), never `../`. Helpers live in `src/utils/<topic>/` (`swish::util::<topic>`; Vulkan glue `swish::vkx`).
- RAII: `GpuImage` / `GpuBuffer` via VMA — never raw `vkDestroy*` + `vkFreeMemory` pairs.
- Check every `VkResult` with `VK_CHECK` (`utils/vulkan/Check.h`); image barriers via `vkx::image_barrier` (`utils/vulkan/Barrier.h`).
- Two-phase init/cleanup where the codebase already does; destroy in reverse init order.
- Register new renderer managers through `Renderer` / `RendererServices` — no parallel singletons.
- New `.cpp` under `src/` and new shaders under `shaders/` are **globbed** (`CONFIGURE_DEPENDS`): no CMake edit (`make new-class NAME=Foo DIR=scene` scaffolds a class; see **add-shader**). New *tests* are listed by hand in `tests/CMakeLists.txt` or `tests/utils/CMakeLists.txt`. Shared GLSL goes in `shaders/common/`.

## Vulkan / MoltenVK (hard)
- API: Vulkan **1.3** through **MoltenVK on macOS**.
- **No ray tracing** — no `VK_KHR_ray_tracing_pipeline` / acceleration structures. Reflections = **IBL + SSR only**.
- **No comparison samplers** — no `sampler2DShadow`; manual PCF on plain `sampler2D`.
- Push-constant blocks = **multiples of 16 bytes**.
- Match blit formats; reverse-Z on scene depth (not on shadow atlas).
- Canonical lighting descriptor sets: 0 camera/lights · 1 G-buffer · 2 shadow · 3 IBL · 4 scene-params.
- App loads `.spv` at startup — **kill running swish before rebuild**.

## Units
- 1 m = 1000 WU = `util::units::kWuPerMetre` (`utils/units/Units.h`; never re-type `1000`, `0.3048` or pi). Physics SI in pure headers; WU on entities.
- Golden tests are the refactor safety net: never regenerate a golden to pass a refactor. `make check` before finishing.

## Debug / release
- Live tunables behind `#ifdef SWISH_DEBUG_UI` with **identity defaults** (skill: swish-debug-ui-gating).

## Go deeper (load when needed)
- Full GPU map → **vulkan-gpu**
- Short gotchas → **moltenvk-gotchas**
- New pass → **add-render-pass**
- Docs map → `docs/architecture.md`, `docs/render-pipeline.md`, `docs/vma-memory.md`

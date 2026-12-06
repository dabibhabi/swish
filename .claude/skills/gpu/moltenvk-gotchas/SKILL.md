---
name: moltenvk-gotchas
description: MoltenVK / Vulkan constraints for Swish (macOS). Use for any GPU-visible change — shaders, descriptor sets, push constants, blits, samplers. Prevents silent misbehaviour that only shows up on MoltenVK.
---

# MoltenVK / Vulkan gotchas

Swish runs Vulkan 1.3 through MoltenVK on macOS. These constraints are non-obvious and cause silent
failures if ignored.

## Constraints
- **No comparison samplers.** MoltenVK has no `sampler2DShadow` / compare path. Use a plain
  `sampler2D` + **manual PCF** compare. (This is why the shadow map is a plain depth texture.)
- **Push-constant blocks must be 16-byte multiples** (`vec4`-aligned). A non-multiple size silently
  misbehaves — pad the struct.
- **Match formats across blits.** e.g. the luminance/auto-exposure blit chain uses the HDR format so
  no conversion happens. Mismatched blit formats break on MoltenVK.
- **No ray tracing.** `VK_KHR_ray_tracing_pipeline` / `VK_KHR_acceleration_structure` are unavailable.
  Reflections are **IBL + SSR only** — no RT reflections, no SVGF-style RT denoisers.

## Descriptor set indices (canonical, see lighting.frag)
| Set | Contents |
|-----|----------|
| 0 | camera UBO + lights UBO |
| 1 | G-buffer (albedo / normal / material / depth) |
| 2 | shadow map (CSM atlas) |
| 3 | IBL (irradiance cube, prefiltered cube, BRDF LUT) |
| 4 | scene-params / debug live-tunables UBO |

## Units
- 1 scene-metre = 1000 world units (WU) = `util::units::kWuPerMetre` (`src/utils/units/Units.h`; `WORLD_SCALE` was removed 2026-09-29). Physics/geometry/lights are in WU.
- Validation layers run only in a plain `-DCMAKE_BUILD_TYPE=Debug` build (`make run` / `make debug` define `NDEBUG`). Set/binding numbers live in `shaders/common/bindings.glsl`.

## When something looks wrong
Suspect a **structural** bug (a computed-but-unused term, a constant normal, a mismatched binding)
before retuning constants.

---
name: night-scene
description: Night-scene realism guidance for Swish — wet-road BRDF, many lights, tonemap, atmospherics. Use when working on night driving look, lamp networks, or wet night reflections.
---

# Night scene realism

Primary research: [`docs/research-night-scene-realism.md`](docs/research-night-scene-realism.md).

## Themes
- Wet-road BRDF / puddle reflections at night
- Many-lights vs `MAX_POINT_LIGHTS = 32` (nearest-camera selection)
- Tonemap / exposure balance street vs sky
- Atmospherics (haze, god-rays, froxel fog)

## Rules
- Point lights compete with traffic headlights — budget carefully (`traffic-system`).
- Prefer extending existing IBL/SSR/god-ray paths over inventing RT.
- Verify at night exposure extremes with `visual-verification`.

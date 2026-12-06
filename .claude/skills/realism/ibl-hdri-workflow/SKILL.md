---
name: ibl-hdri-workflow
description: Split-sum IBL bake chain and swapping procedural sky for a real HDRI equirect in IBLManager. Use when changing env lighting, irradiance/prefiltered cubes, BRDF LUT, or deciding HDRI vs procedural.
---

# IBL / HDRI workflow

## As built
- Split-sum IBL baked from the **procedural sky** (shipped 2026-07-03).
- Descriptor set **3** = irradiance cube + prefiltered cube + BRDF LUT.
- Manager: `src/renderer/IBLManager/`.

## Open work
Swap env-cube source from procedural sky to a loaded `.hdr` equirect — bake chain already exists.
**Decide with the user first:** ship an `.hdr` asset vs keep procedural bake.

## Rules
- No RT reflections — IBL + SSR only.
- Insert new UBO fields at the end; keep std140 / MoltenVK constraints (`moltenvk-gotchas`, `vulkan-gpu`).
- Diagram: `docs/diagrams/ibl-split-sum.excalidraw`.

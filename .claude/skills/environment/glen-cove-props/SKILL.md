---
name: glen-cove-props
description: Procedural roadside detail for the Glen Cove LIE — config → baker → RoadScene generators → MeshBuilder → SceneGeometry. Use when adding or fixing signage, guardrail, lamps, overpasses, or Layer 5 polish props.
---

# Glen Cove roadside props

## Pipeline
`config/` TOML → baker → `RoadScene` section generators → MeshBuilder quads/`DrawCall`s → `SceneGeometry` → G-buffer → lighting.

Diagram: `docs/diagrams/roadside-detail.excalidraw`. Doc: `docs/glen-cove-lie.md`.

## Rules
1. No Vulkan calls from scene code — route meshes/textures through renderer managers.
2. Reference textures via `TEXTURE_DIR` / loaders.
3. Keep per-draw frustum + distance culling intact.
4. Give props real `boundsCenter`/`boundsRadius` when they should cull (unlike the player car's unbounded default).

## Status
Phase 1 done; 2a in progress per glen-cove doc. Layer 5 polish still open.

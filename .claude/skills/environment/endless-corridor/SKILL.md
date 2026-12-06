---
name: endless-corridor
description: Endless LIE corridor — chunk treadmill, origin rebase, service roads, ribbon primitive/follower, elevated interchanges, and culling. Use when changing RoadScene, Treadmill, RoadGeometry, or endless-road behaviour.
---

# Endless corridor

## Read first
- [`docs/endless-road.md`](docs/endless-road.md)
- [`docs/glen-cove-lie.md`](docs/glen-cove-lie.md) for roadside props
- `src/scene/{Treadmill,RoadScene,RoadGeometry}/`

## Ground truth
- Hand-authored ~4.2 km intro, then treadmilled 300 m chunks.
- Active window ≈ `kChunksAhead=8` / `kChunksBehind=2` (~2.4 km ahead, 600 m behind).
- Origin rebase keeps render Z in float32 range — see `world-units-and-rebase`.
- Ribbon primitive + follower make elevated diamond interchanges / ramps drivable.
- Per-draw frustum + distance culling — preserve it.

## Config
Scene parameters belong in **TOML under `config/`**, baked at build time — do not hardcode when a TOML field exists.

## Open (Layer 5)
Exit signage, network lights, junction UX, haze/far-plane tuning — see `tasks/todo.md`.

## Verify
Visible world changes → `visual-verification`. Road logic tests: `tests/test_road_scene.cpp`.

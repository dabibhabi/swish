---
name: rain-extremes
description: Mandatory rain intensity verification at both 0 and 1.0. Use whenever changing rain, spray, wetness, windshield drops, or puddles.
---

# Rain extremes

A feature that only reads correctly at one intensity is a **bug**, not a tuning issue.

## Required
1. Temp-force rain intensity to **0** → build → window-only screenshot → judge.
2. Temp-force to **1.0** → same loop.
3. Revert temp forces.
4. Keep `tests/test_rain.cpp` green.

Follow the full loop in `visual-verification`. Suspect structural bugs (computed-but-unused term) before retuning constants (`tasks/lessons.md`).

## Map
`docs/rain/codebase-map.md` for seams; managers `RainSystem`, `SpraySystem`, `WindshieldRainPass`.

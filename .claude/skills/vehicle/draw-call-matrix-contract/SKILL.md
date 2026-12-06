---
name: draw-call-matrix-contract
description: Rules for composing vehicle visuals into DrawCall model matrices without fighting the ribbon follower or treadmill. Use when changing wheel articulation, suspension visuals, traffic poses, or get_draw_calls.
---

# Draw-call matrix contract

## Ownership
- `m_position` / `m_rotation` — owned by driving integration + ribbon follower + crown Y-snap.
- Per-draw `dc.model` — where wheel spin/steer, suspension offsets, and traffic poses compose.

## Rules
1. Wheel/suspension articulation **never** writes entity pose — only draw matrices / LUTs.
2. GPU paths (G-buffer, CSM cascades, glass) already consume `dc.model` — prefer zero render-pipeline changes.
3. Phase A composition (car space): `T(P) · R_y(−δ) · F · R_x(s·θ) · F⁻¹` — steer left of spin; spin conjugated through baked corner frame `F` for camber.
4. Corner order: 0 FL · 1 FR · 2 BL · 3 BR; fronts steer; calipers steer but never spin.
5. Traffic reusing the player GLB: same index ranges, different `dc.model` (+ optional `dc.color`).

## Related
- `car-physics`, `wheel-phase-b-spec`, `traffic-system`
- Diagram: `docs/diagrams/wheel-articulation-asbuilt.excalidraw`

---
name: chrono-map
description: Index into docs/lessons-from-chrono/ and the prioritized Swish map for tire models, contact, solvers, wet-road μ, and numerics. Use when designing or implementing vehicle dynamics that should follow Project Chrono lessons rather than ad-hoc constants.
---

# Chrono → Swish map

Deep dive lives in [`docs/lessons-from-chrono/`](docs/lessons-from-chrono/00-index.md). Read the index, then the file that matches the seam.

| File | Use when |
|------|----------|
| `00-index.md` | Orientation |
| `01-architecture.md` | How Chrono vehicle modules layer |
| `02-tire-models.md` | TMeasy-lite / lateral curve for `CarPhysics` seam |
| `03-contact-as-measure-theory.md` | Non-smooth contact theory |
| `04-solvers-and-metric-spaces.md` | CCP / APGD-style solvers |
| `05-rotations-and-lie-groups.md` | Attitude / Lie-group stepping |
| `06-driveline-powertrain-drivers.md` | Powertrain / driver models |
| `07-wet-roads-and-rain.md` | **Phase C** `effective_mu()` + rain coupling |
| `08-numerics-toolbox.md` | Integration / conditioning |
| `09-swish-map.md` | **Prioritized plan** — start here for sequencing B/C |

## Rules
- Prefer principled models from these docs over ad-hoc constants; cite the source doc in CHANGELOG math.
- Chrono has **no** rain/hydroplaning model — file 07 is synthesis for Swish, not a port.
- Phase C wet-μ is a real gameplay change — CHANGELOG the grip delta explicitly.

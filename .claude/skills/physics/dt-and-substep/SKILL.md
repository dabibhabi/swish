---
name: dt-and-substep
description: Frame dt capping and fixed-substep accumulation for Swish physics. Use when integrating ODEs, suspension, or any per-frame simulation that must survive stalls without blowing up.
---

# dt cap & fixed substeps

## Frame dt
- App loop caps `dt` at `min(dt, 1/15 s)` after stalls — prevents integration blow-up.
- Do **not** duplicate that cap inside every subsystem; respect the App-level clamp.
- Variable render dt ≠ simulation step for stiff systems.

## Fixed substep pattern (Phase B and similar)
```
accumulator += dt
N = min(floor(accumulator / h), kMaxSubstepsPerFrame)
for i in 1..N:
    step(h)   # e.g. suspension_step
accumulator -= N * h
```
- Default suspension `h = 1/240 s`.
- Choose and document `kMaxSubstepsPerFrame` so a huge stall cannot run hundreds of steps in one frame.

## Related
- Suspension details → `wheel-phase-b-spec`
- Units → `world-units-and-rebase`

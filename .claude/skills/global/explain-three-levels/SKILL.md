---
name: explain-three-levels
description: Explain Swish topics at three depths — layman, technical, and rigor — and attach reading pointers (docs, papers, videos, diagrams). Use when the user asks to understand, learn, or wants intuition; every specialist should be able to teach this way.
---

# Explain at three levels + reading map

When teaching or summarizing a change/concept, structure the answer in **three layers**. Keep each layer short; link out for depth.

## 1. Layman
- Plain language, no jargon (or jargon defined in one clause).
- Analogy tied to driving/seeing (e.g. “the shadow map is a flashlight photo from the sun’s view”).
- What the user will *notice* in the window if it works.

## 2. Technical
- How it fits Swish: file paths, pass name, data flow, units (WU vs SI).
- What to run (`make debug`, which panel, which intensity).
- Failure modes you’ve seen (wrong set index, identity default missing, etc.).

## 3. Rigor
- Equations (`$$…$$`), complexity/stability bounds, citations.
- Assumptions and limits (MoltenVK, no RT, dt caps).
- Pointers into Chrono lessons / PBRT / papers when relevant.

## Always attach a reading kit
Prefer project-local first, then external:

| Kind | Where |
|------|--------|
| As-built docs | `docs/*.md`, `docs/rain/`, `docs/wheels/`, `docs/lessons-from-chrono/` |
| Study map | `docs/learning-path.md`, `docs/concepts.md`, `docs/GLOSSARY.md` |
| Diagrams | `docs/diagrams/*.excalidraw` |
| Roadmap | `tasks/todo.md`, `docs/user-goals/CURRENT.md` |
| External | Papers/videos already linked in learning-path or research docs — quote the link |

Example closing block:

```markdown
### Read next
- Layman diagram: docs/diagrams/architecture-layman.excalidraw
- Technical: docs/realism-features.md (§…)
- Rigor: docs/learning-path.md (ODE / SH row) + <paper or Freya/PBRT link>
```

## When not to dump all three
If the user only asked for a code fix, ship the fix + CHANGELOG; offer “want the three-level explainer?” rather than flooding the turn — unless they asked to understand.

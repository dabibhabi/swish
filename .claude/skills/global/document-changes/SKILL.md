---
name: document-changes
description: Global Swish rule for when and how to document work — CHANGELOG, docs/, GLOSSARY, data-types, diagrams. Use after any non-trivial code, shader, scene, or behaviour change; every agent should follow this.
---

# Document your changes

## When you MUST document
Document after any change that is more than pure formatting/comments:

| Change type | Required artifacts |
|-------------|-------------------|
| Behaviour / feature / bugfix | `CHANGELOG.md` via **changelog-entry** skill |
| UBO / struct / GLSL block layout | `docs/data-types.md` + matching C++/GLSL (**std140-data-types**) |
| New term / subsystem name | `docs/GLOSSARY.md` |
| New/changed architecture seam | Relevant `docs/*.md` + `docs/README.md` index |
| Pass order / ownership | Excalidraw under `docs/diagrams/` if flow changed |
| User-facing understanding | Prefer answering with **explain-three-levels** when teaching |

Skip CHANGELOG **only** for pure formatting/comment-only edits.

## How
1. Run the **changelog-entry** skill template (dated heading, past-tense summary, `<details>` technical summary, file-change table, LaTeX/mermaid when useful).
2. Update the owning doc (`docs/realism-features.md`, `docs/wheels/`, `docs/rain/`, etc.) if the as-built behaviour changed.
3. Hand heavy docs/diagram work to `docs-scribe` when the change is large; still leave a CHANGELOG yourself if you shipped the code.
4. Never commit/push unless the user asked.

## Definition of done (docs slice)
- [ ] CHANGELOG entry present (if non-trivial)
- [ ] Contract docs updated if layouts/APIs changed
- [ ] Links use `[path](path)` form
- [ ] User can find the change from `docs/README.md` or CHANGELOG

---
name: changelog-entry
description: Append the mandated Swish CHANGELOG.md entry after a non-trivial change. Use whenever you finish a code, shader, scene, or docs change that is more than pure formatting/comments. Produces a dated entry with a one-line summary, a collapsible technical summary, and a file-change table.
---

# CHANGELOG entry

Swish requires a CHANGELOG entry per non-trivial change. Skip **only** for pure formatting/comment edits.

## Steps
1. Confirm the change is non-trivial (touches behaviour, structure, or docs meaningfully).
2. Open `CHANGELOG.md` and add a new entry at the top of the dated list, using today's date.
3. Fill the template below. Link every touched file with `[path](path)`. Add a file-change table
   covering **every** touched file. Include `$$…$$` LaTeX or a mermaid block where it clarifies math
   or data flow.
4. Do **not** commit unless the user explicitly asks.

## Template
```markdown
### YYYY-MM-DD — <concise title>

<One-line, past-tense summary of what shipped.>

<details>
<summary>Technical summary</summary>

**Motivation / root cause.** <why this change exists>

**Fix.** <what changed, referencing [src/renderer/Foo/Foo.cpp](src/renderer/Foo/Foo.cpp)>

| File | Change |
|------|--------|
| [path/to/file.cpp](path/to/file.cpp) | <what changed> |

$$ optional math $$

</details>
```

## Notes
- Past-tense summary ("Added…", "Fixed…", "Refactored…").
- "add" = new feature, "update" = enhancement to existing, "fix" = bug fix — use the accurate verb.
- Keep the file-change table exhaustive; reviewers use it as the diff map.

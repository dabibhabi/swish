---
name: ponytail-engineering
description: The owner's engineering standards for comments, abstractions, naming, dependencies and C++/systems safety, with rule IDs (COMMENT-001, ABS-001, SAFE-001, ...). Use when writing or reviewing code on request, and in grill-council review. Works with the Ponytail plugin on or off.
argument-hint: "[review <files|diff>]"
---

# Ponytail Engineering

High information density, not zero comments. Never trade correctness for shorter code.

The rules, with IDs and the preserve list, are in [rules.md](rules.md). Read it before writing or reviewing.

## When writing code

Apply rules.md as you write. Keep every comment on the preserve list; drop the ones the rules name. Follow the project's existing conventions over any default here (naming, layering, error style).

## When reviewing (`/ponytail-engineering review <target>`)

Read-only: report, never edit. For each finding:

```text
<n>. <RULE-ID> <severity must|should|nice> <path:line>
   evidence: <the lines, verbatim, short>
   why: <one sentence>
   uncertainty: <low|medium|high, and what would settle it>
   recommend: <the change, in words>
```

Group by severity. End with `Not checked:` (files or rule families skipped). SAFE-001 findings are always `must`. If removing something would break a guarantee on the preserve list, say so rather than recommending removal.

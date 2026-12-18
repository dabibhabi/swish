---
name: leetcode-pattern-notes
description: How to build a LeetCode pattern deep dive (e.g. Two Pointers, Sliding Window) as verified Obsidian notes - a pattern hub, rigorous theory notes, and one deep-dive note per problem (easy/medium/hard) with Python and C++ implementations tested against brute force, invariant proofs in LaTeX, TikZ and Mermaid diagrams, traces and gotchas. Use for /add-pattern and when writing or checking any of those notes.
---

# LeetCode pattern deep dives

A pattern is a **topic of its own**, not a book. Layout (deep-dive rules in CLAUDE.md):

```
Study/CS/Algorithms/<Pattern>/
  _<Pattern>.md                 hub: learning path, pattern chooser (Mermaid), problem table, links
  Theory/NN <title>.md          rigorous notes: the variants, invariants, proofs, complexity, templates
  Easy/<LC#> <Title>.md         one deep dive per problem
  Medium/<LC#> <Title>.md
  Hard/<LC#> <Title>.md
```

Tags: `subject/cs`, `topic/algorithms`, `concept/<pattern-slug>` plus a problem concept
(`concept/three-sum`), `source/leetcode` (problems) or `source/<pattern-slug>-guide` (theory).
`status: draft` until note-verifier PASS. Provenance callout: AI-written, problem statements paraphrased
from LeetCode (link given), code tested as described.

## Sources and honesty
- **Never copy a LeetCode statement.** Paraphrase it in your own words, keep the constraints that matter,
  and link `https://leetcode.com/problems/<slug>/`. Examples may be your own.
- Theory cites real references by chapter where it relies on them (CLRS for loop invariants and
  correctness; Floyd 1967 / Knuth TAOCP Vol. 2 §3.1 ex. 6 for cycle detection; Dijkstra's Dutch national
  flag problem, *A Discipline of Programming* ch. 14). Anything without a source is labelled
  "derived here" and must be proved in the note.
- Every number in a note (complexities, trace values, outputs) comes from the run's checks.

## Theory note shape
1. The idea in one line (abstract callout).
2. When it applies: the structural property (sorted order, monotone predicate, linked structure) that
   makes discarding safe. State it as a lemma.
3. **Invariant and proof** in LaTeX: initialisation, maintenance, termination (CLRS style), and the
   *elimination argument* (why every pointer move discards only candidates that cannot be optimal).
4. Complexity derivation: a potential argument, e.g. $\Phi = r - \ell$ strictly decreases, so at most
   $n-1$ iterations.
5. Template in Python and C++ (same structure), with the boundary conditions called out.
6. Diagrams: a TikZ pointer picture; a Mermaid decision flow. Dark style (obsidian-dark-diagrams skill).
7. Gotchas, and when the pattern does **not** apply (counter-examples).

## Problem note shape (try-first)
```
# <LC#> · <Title> (<Difficulty>)
> [!abstract] Problem (paraphrased) + link + constraints that matter
> [!example] Worked Example (try-first): Given/Find, then nested folded Hint (only the Plan) and Solution
## 1 · Brute force and why it is too slow (complexity in LaTeX)
## 2 · Key insight (the lemma that makes the pointer move safe)
## 3 · Invariant and correctness proof ($$\begin{aligned}…\end{aligned}$$, reasons beside each line)
## 4 · Dry-run trace (table of pointer positions per step, from the implementation's real trace output)
## 5 · Python implementation  (+ folded "Check it in Python": tests vs brute force, real output)
## 6 · C++ implementation     (+ folded "Check it in C++": compiled with -std=c++17 -O2 -Wall, real output)
## 7 · Complexity (time and space, derived, not just stated)
## 8 · Gotchas (off-by-one, duplicates, overflow in C++, empty input, mutation while iterating, …)
## 9 · Variants and follow-ups (with LC numbers)
## Related (hub, theory notes, similar problems)
> [!info]- Note provenance
```
Diagrams: at least one TikZ or Mermaid per problem where the pointer motion is spatial (container,
rain water, cycle detection); Mermaid for decision logic.

## Writing from templates (never retype code or output)
Write `tmpl/<path>.md` with placeholders, then `python3 scripts/fill_note.py tmpl/x.md final/x.md
--checks checks-*.json --tikz diagrams/tikz --mermaid diagrams/mermaid` (exit 1 = something unfilled):
`{{CODE:167-py}}` / `{{CODE:167-cpp}}` for the implementation sections, `{{CHK:167-py|Check it in Python: …}}`
and `{{CHK:167-cpp|Check it in C++: …}}` for the folded test blocks, `{{OUT:167-trace}}` for the trace table,
`{{TIKZ:name}}`, `{{MMD:name}}`. Placeholders may sit inside callouts (the `> ` prefix is kept).
Then `scripts/lint_notes.py`, `scripts/check_vault.py final --vault <vault> --as "Study/CS/Algorithms/<Pattern>"`, `scripts/preview_note.py`, `scripts/check_snippets.py`.

## Verification (reference-implementer + note-verifier)
- Python and C++ implementations live in the run's `work/<run-id>/impl/` and are the **same code** as the
  note (fill blocks from files; never retype).
- Each solution is tested against a brute-force oracle on the book examples **and** ≥ 500 seeded random
  inputs (including empty, size 1, duplicates, negatives, extremes). C++ uses `long long` where sums can
  overflow `int`; tests include values near the limits.
- Traces in the note are printed by the implementation (an instrumented copy), not hand-written.
- note-verifier re-runs every Check block (Python and C++) and recomputes every complexity claim.

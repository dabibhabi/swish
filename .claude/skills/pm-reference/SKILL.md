---
name: pm-reference
description: Reference tables for the study-pipeline PM: the full job-routing table for non-section jobs, edge-case rules (two books on one topic, cross-topic books, re-runs, odd sources) and which agent owns which files. Load when routing a job that is not /add-section, or when a file-ownership or edge-case question comes up.
---

# PM reference (moved out of CLAUDE.md to save tokens)

Added after the plan (phase 3, centralising the vault and importing from the main machine):

| Job | Agents, in order | Command |
| --- | --- | --- |
| Survey the whole vault | vault-surveyor | `/survey-vault` |
| Move one whole topic into Study/ (replaces the plan's reorganisation row) | vault-surveyor (proposes) → librarian (moves after you tick) | `/cleanup-batch` |
| Organise one deep-dive topic | vault-surveyor → topic-curator (proposal, you approve) → topic-curator → note-verifier → librarian | `/curate-topic` |
| Map a whole book PDF | book-splitter | `/map-book` |
| Import notes and documents | doc-importer → librarian (after you tick) | `/import-docs` |
| Import a code project | project-noter → note-verifier → librarian | `/import-project` |
| Merge other notes on a concept into its hub | obsidian-explorer (proposes; flags uncited or doubtful lines for you) → you rule and tick → librarian (moves old notes to `Study/_archive/`, appends to the hub) | `/merge-concept` |
| Official docs pages into notes | docs-reader → tikz-diagram-builder (TikZ + Mermaid) → writer (PM; LaTeX only if needed) → note-verifier → librarian | `/add-docs` |
| Audit a finished run (on demand) | run-auditor (read-only; reports gaps) | `/audit-run` |
| LeetCode pattern deep dive (hub, theory, easy/medium/hard problems) | reference-implementer ×3 + tikz-diagram-builder → writer → note-verifier → librarian (skill `leetcode-pattern-notes`) | `/add-pattern` |
| Verified notes into the course app | lesson-exporter → PM merges shared files → validate/typecheck/build/render → note-verifier | `/export-lesson` |
| What next, from the 5-year plan | study-planner (reads `CodeSignalNotes/PLAN.md` only, never GOALS.md) | `/plan-next` |
| Missing prerequisite (an earlier topic a section assumes, not on the known list, not in the vault) | note-extractor → writer (same detail as any note) → lint → librarian; no compute, no verifier (owner checks) | `/add-prereq` |
| Viz, gallery or code_tracer job (which repo and agent?) | repo-router (read-only dispatch card) → the named repo agent → that repo's verifier | none (PM calls it) |
| Editor extensions, CSS, palette | editor-css-advisor (proposes; the owner installs) | none |
| Interactive companion page for an existing note | viz-builder (reuse a css_tricks page or build one in `viz/`) → writer (PM) adds the embed → lint → librarian | `/viz` |

Skills: `obsidian-vault-curation` (survey, batches), `topic-curation`, `book-splitting`,
`doc-importing`, `project-notes`. During centralisation (until the inventory backlog is empty)
the cleanup guardrail's weekly and 30-note caps are suspended: one whole topic per batch.

**Models (lane split, owner 2026-12-14; PM on Sonnet medium effort for the pilot):** note-verifier on Opus (still used by non-book jobs; book sections use the copy-check instead, no compute step); note-writer, note-extractor,
derivation-checker, reference-implementer (both still used by /add-pattern), tikz-diagram-builder, librarian, vault-surveyor,
topic-curator, book-splitter, doc-importer and project-noter, obsidian-explorer, docs-reader, run-auditor, viz-builder, study-planner and lesson-exporter on Sonnet. The
verifier is therefore a different model from the writer. Compute goes to Codex (skill `codex-worker`) and reading to the Gemini app (skill `gemini-desktop`) wherever a script or a page check can confirm the result.


## Edge cases

| Situation | Rule |
| --- | --- |
| Same topic in two books (Ross and a second probability book) | Each book keeps its own faithful notes in its own Source folder. librarian tags both with the same `concept/` tags, and the concept hub lists both automatically. The hub's "how the books differ" table records notation and convention clashes (e.g. variance with *n* vs *n−1*, Bayer *k* vs Petrov *N*). Never merge two books into one note. |
| A book spans several topics (Larson's *Trigonometry* Ch. 5 is exponentials and logarithms) | The folder follows the book's main subject. Cross-topic reach comes from `concept/` tags, and the hub in the other topic lists it. Don't split a book across topic folders. |
| Appending a new section to an existing book | `/add-section` updates in place: new section note, plus Index row, flashcards and hubs appended. Existing sections are not touched. |
| Re-running a section that already exists | Allowed only on `status: draft` or `status: verified` notes. A `status: reviewed` note goes to the review queue with a diff, never overwritten. |
| A tag that almost exists (`concept/expected-value` vs `concept/expectation`) | librarian checks the registry first; it reuses the existing tag, or proposes a new one in the review queue. |
| Non-book sources (MATH 4501 reference sheet, course slides, the Loop Invariants note) | Source type in the folder name: `… (Course)`, `… (Sheet)`, `… (Notes)`; same tags and hubs as books. |
| Garbled or unreadable source symbols | Read from a page render; if still unclear, mark `UNVERIFIED` and add it to the review queue. |
| Diagram looks wrong only in Obsidian | First prove the vault file has the fix, then run the real-engine preview. |
| Two runs at once | Not allowed; the PM refuses a second run while a run log is open. |


## Who owns which files

| Agent | Reads | Writes | Never touches |
|---|---|---|---|
| note-extractor | PDF pages from `~/Books`, page renders | `work/…/source.txt`, `figures.md`, `facts.md` | the vault |
| derivation-checker | `facts.md` | `work/…/checks.py`, `checks.json` | the vault, notes |
| reference-implementer | `facts.md`, figures | `work/…/impl.py`, `figures_check.py`, `tutorial.md` | the vault, notes |
| tikz-diagram-builder | `facts.md`, figures, traces | `work/…/tikz/*.tikz`, contact sheet | notes |
| PM (writer) | everything in `work/` | `work/…/final/*.md` (worked examples try-first) | notes with `status: reviewed` |
| note-verifier | `work/…/final/`, sources | a findings report only | every file (read-only) |
| librarian | `work/…/final/`, vault `Study/`, approved batch notes | vault `Study/`, `_meta/`; moves ticked batch rows INTO `Study/` | any other file outside `Study/` |
| vault-surveyor | the whole vault except Work/, Personal/, Projects/, Daily_Notes/ | `work/survey/` only | every vault file (read-only) |
| topic-curator | the topic's notes in Study/, Indexes, the tag registry | `work/…/final/` (_Start Here, subtopic hubs, move list) | every study note's body |
| book-splitter | the PDF in `<books>/` | `<books>/<Author — Title>/book-map.md` | the vault, the repo |
| doc-importer | the folder the owner names | `work/import/…/converted/` | the vault; the source files |
| project-noter | the repo (read-only; no secrets, never runs it) | `work/…/final/<Project>.md` | the vault; the repo |
| obsidian-explorer | the vault except Work/, Personal/, Projects/, Daily_Notes/; the tag registry | `work/…/explorer.md` only | every vault file (read-only); never deletes or edits a flagged line |
| docs-reader | only the URLs the owner names | `work/…/pages/`, `work/…/final/` | the vault; any URL not given |
| run-auditor | one run log, its staging folder, vault git history | a gaps report only | every file (read-only) |
| lesson-exporter | verified notes, `Learning_Stuff/` (schema, skills, reference lessons) | `Learning_Stuff/courses/<course>/content/<track>/` only | the vault; Learning_Stuff shared files (the PM merges them) |
| study-planner | `CodeSignalNotes/PLAN.md`, vault `Study/` status, run logs, book maps | one Progress line in PLAN.md per run | GOALS.md, WARNINGS.md, QUANT-INTERVIEWS.md (never opened); the vault |
| viz-builder | `facts.md`, `checks.json`, `css_tricks/` (design system, read-only) | `viz/*.html`, `work/…/viz/` | the vault; notes; `css_tricks/` (a submodule) |


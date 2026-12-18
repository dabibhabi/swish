---
name: obsidian-vault-curation
description: Rules for the centralisation project — surveying the large vault with a script, deciding what is study or learning material, and moving it topic by topic into Study/ (subtopic folders, books kept whole, duplicates kept and marked), so no archived or loose note is wasted. Use for /survey-vault and /cleanup-batch.
---

# Centralising the vault into Study/

Goal: every study and learning note in the vault lives in `Study/`, organised by topic, so each
topic has one entry point (`_Start Here`, see the `topic-curation` skill). Nothing is deleted,
merged or reworded on the way.

## Scope
- **Move:** study notes (math, CS) and other learning material: courses and self-study such as
  red teaming, AI security, content strategy, cloud. These become subjects in Study/ (e.g.
  `Study/Security/Red Teaming/`); the owner approves every new subject and topic name.
- **Leave:** work notes, meeting agendas, personal notes, task boards, deployment guides for
  work systems. The survey marks them `leave` so they are not proposed again.
- **Never open:** `Work/`, `Personal/`, `Projects/`, `Daily_Notes/` (blocked in settings too).

## Survey with a script, not by reading
The vault has thousands of files. Run
`python3 scripts/vault_inventory.py "<vault>" --out work/survey/inventory.md --json work/survey/inventory.json`
(vault from `local/machine.json`) and work from its output. Open a note only to settle a
low-confidence or near-duplicate row (at most 40 per survey). When a keyword guess is wrong,
propose a keyword for the `TOPICS` map.

## Batches: one whole topic at a time
- During centralisation there is no weekly cap and no 30-note cap: a batch is one whole topic
  (e.g. every Probability note, wherever it is). The caps return when the inventory backlog
  is empty.
- Batch note `Study/_meta/cleanup/batch-NN.md`, rows `- [ ] note · proposed home · tags ·
  reason · confidence`. Low confidence and flagged rows start unticked. The owner ticks.
- Move only ticked rows: `git mv` for tracked notes, `mv` + `git add` for untracked ones. One
  commit per batch, staging only the batch's paths. Take the vault lock first
  (`scripts/vault_lock.py`): the vault is shared by two machines.

## Where a note goes
- Before the topic is curated: `Study/<Subject>/<Topic>/<Origin> (Notes)/<same filename>.md`
  (e.g. `Archive (Notes)`, `Self-learning (Notes)`), or `(Sheet)` for reference sheets.
- After `/curate-topic`: `Study/<Subject>/<Topic>/<Subtopic>/<same filename>.md`. topic-curator
  writes that move list; librarian applies it.
- Books stay whole in `<Author — Title (Book)>/Chapter N/`. Never move a book section into a
  subtopic folder, and never put a loose note inside a book's folder.
- Same filename elsewhere in the vault (`dup-name`): do not move; flag for the owner.
- Near-duplicates (`near-dup`): move both. The subtopic hub marks one **read this** and the
  other **older version**. Never merge, never delete.
- `empty` and `untitled`: a final "orphans" batch, decided by hand.

## Tags on moved notes
Four families (`subject/`, `topic/`, `concept/`, `source/`), inline list, from the registry
`Study/_meta/tags.md`; old flat tags replaced; `status: draft`; `source/<origin-slug>` per origin
folder (e.g. `source/archive-probability`).

## Prove it
Every move: new path exists, old path gone, the new tag is in the file. `scripts/check_vault.py`
after every batch: the vault-wide count of broken or ambiguous links must not go up. After a
topic's batch lands, add "curate <Topic>" to the review queue.

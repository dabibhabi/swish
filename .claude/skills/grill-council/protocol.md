# Grill Council protocol

Formats shared by the main conversation, `gc-pm`, `gc-analyst`, `gc-scout` and `gc-adversary`. Plain sentences everywhere; no compressed style.

## Brief (main conversation to gc-pm)

```text
request: <the owner's request, in their words>
domain: .claude/skills/grill-council/domains/<x>.md   (secondary: <y>.md or none)
mode: <mode>   budget: <n> specialists per consultation, max 3 at once
ledger: <repo>/.grill/<topic>.md   (exists: yes|no)
known: <facts already established, with path:line>
```

Briefs from gc-pm to a specialist: one objective, the lens path, the excerpts it needs, and what to return.

## Findings

```text
F-<lens>-<n> [verified|hypothesis]
claim: <one or two sentences>
evidence: <path:line | doc URL | derivation written out>   (required for verified)
assumes: <what must hold for the claim>
if wrong: <consequence>
question: <optional candidate question for the owner>   recommend: <answer>
```

## Queue item (gc-pm to main conversation)

```text
Q-<n> (decides D-<id>)
question: <one sentence; must stand alone on a card>
why: <why it matters, which decisions it blocks; two sentences>
evidence: <F-ids, path:line>
options:
  1. <label, 1-5 words> (Recommended) - <one-sentence consequence>
  2. <label> - <consequence>
  3. <label> - <consequence>   (2 to 4 options)
depends_on: [D-ids]
reconsult_if: <answers that should send this back to the PM, or "non-recommended">
```

Each PM turn returns, in this order: `## Findings`, `## Defaults` (decisions taken without asking, with the reason they are cheap to reverse), `## Queue` (ranked), `done: yes|no`, and when done, `## Spec`.

## Ledger (`.grill/<topic>.md`, written only by the main conversation)

```markdown
# <topic>
Request: ...   Domain: ...   Mode: ...   Started: <date>   Commit: <git short hash>

## Decisions
### D-1 <title> (decided | open | defaulted | deferred)
Q: ...
Answer: ... (owner, <date>)
Ruling: <what> - <why> - <cost if wrong>
Alternatives: ...
Evidence: F-..., path:line
Depends on: ...   Blocks: ...
Uncertainty left: ...
Accept when: <testable criterion>

## Queue
1. Q-.. (D-..) ...

## Findings
F-... (copied from PM reports; note the commit; stale if its files changed since)

## Risks
- ...

## Spec
(written at the end)
```

The Answer and Ruling record only what the owner chose and said. A reason the PM assumed (for example "these are diagnostic logs") goes under "Uncertainty left", never into the Ruling.

Promote a decision to `docs/adr/NNNN-<slug>.md` only if it is hard to reverse, surprising without context, and a real trade-off. Link it from the decision.

## Spec

Goal and non-goals; decisions (link D-ids); interfaces and data; acceptance criteria (each testable); risks and open assumptions; the first milestone.

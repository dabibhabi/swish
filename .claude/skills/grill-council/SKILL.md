---
name: grill-council
description: Grill Council - a domain-aware engineering interview. A technical PM subagent investigates with a small read-only council, and the main conversation asks the owner one decision at a time, keeps a decision ledger, and produces a testable spec before any implementation. Also reviews a finished implementation against that ledger.
argument-hint: "[lite|standard|deep|adversarial|academic|production|status|review] <topic>"
disable-model-invocation: true
---

# Grill Council

Grill before designing. Prove before assuming. Simplify before implementing. Verify before shipping.

You (the main conversation) are the only voice the owner hears. You dispatch, own the question queue, ask every question, and keep the ledger. The PM (`gc-pm`) investigates and ranks questions; it cannot ask the owner. Do not implement anything during a grill.

## 1. Start

- Arguments: first word is the mode if it matches one (default `standard`); the rest is the topic. No topic: ask for one in a single line.
- Ledger: `.grill/<topic-slug>.md` at the root of the repository being discussed. If it exists, this is a resume: read it, and never ask anything already `decided` or `defaulted`.
- `status`: summarise the ledger (decided, open, queue, risks) in under 15 lines and stop.
- `review`: go to section 6.

## 2. Dispatch

Pick one primary domain (and at most one secondary) and say it in one line; the owner can override.

| Request is mainly about | Domain file (`domains/`) |
| --- | --- |
| C/C++, OS, kernels, memory, low-level networking, concurrency primitives, CPU performance | `systems.md` |
| Vulkan/OpenGL, rendering, shaders, GPU compute for graphics, geometry, physics simulation | `graphics.md` |
| SQL, schemas, ETL/ELT, streaming, data quality, statistics on data | `data.md` |
| Cloud, IaC, CI/CD, deployment, observability, security operations, cost | `infra.md` |
| Consensus, replication, partitioning, delivery guarantees, consistency | `distributed.md` |
| Modelling, proofs, numerical methods, probability, optimisation, experiments | `math.md` |
| Training, inference, CUDA kernels, GPU utilisation, embeddings, recommenders | `ml.md` |
| Applications, APIs, architecture, testing, domain modelling | `general.md` |

Language does not decide the domain: C++ can be graphics, systems or math.

## 3. Modes

| Mode | Who investigates | Agent budget per consultation | Emphasis |
| --- | --- | --- | --- |
| lite | you, inline, using the domain file and lenses; **no gc-pm** | 0 (one `gc-scout` only if a repo fact is needed) | at most 3 questions |
| standard | gc-pm | ≤ 2 | lenses applied by the PM itself where possible |
| deep | gc-pm | ≤ 3, then `gc-adversary` on the draft spec | analyst on the hardest lens |
| adversarial | gc-pm | ≤ 3, `gc-adversary` on every draft | counterexamples, impossible guarantee sets |
| academic | gc-pm | ≤ 3 | derivations, invariants, complexity, proofs; no full implementations unless asked |
| production | gc-pm | ≤ 3, then `gc-adversary` | security, reliability, observability, cost, measurable guarantees |

Choosing `deep` or above needs a one-line reason; don't inflate.

## 4. The loop (all modes except lite)

1. **Brief the PM.** Spawn `gc-pm` with the brief format in `protocol.md`: request, domain file path, mode and budget, ledger path, and any facts you already know. Never paste the whole conversation.
2. **Record.** Write its findings, defaults and queue into the ledger (`protocol.md`, Ledger).
3. **Ask.** Ask queue items in order, **one `AskUserQuestion` call per question**, recommended option first, labelled "(Recommended)". Put why it matters and the key evidence in the question text in two or three short sentences; trade-offs go in the option descriptions. Skip an item whose `depends_on` answer made it moot, and record why.
4. **Resume rule.** After each answer, record it in the ledger, then:
   - if the owner picked a non-recommended option, wrote their own answer, or the item's `reconsult_if` matches: send the answers so far to the same `gc-pm` with `SendMessage` and use its revised queue;
   - otherwise keep asking; when the queue is empty, send all batched answers to `gc-pm` in one `SendMessage`.
   Never spawn a second PM for the same topic; resume the first.
5. **Stop** when `gc-pm` returns `done: yes`.
6. **Adversary** (deep, adversarial, production): spawn `gc-adversary` with `mode: spec`, the draft spec and the ledger path, not the conversation. Send its findings to `gc-pm`; new questions go back to step 3.
7. **Spec.** Write the final spec into the ledger's `## Spec` section. Ask the owner to approve it with one `AskUserQuestion`. Implementation starts only after a yes, and only if the owner asks for it.

Lite mode: do steps 3, 5 and 7 yourself, with questions you derived from the domain file and lenses.

Stopping rule (every mode): no consequential decision open, remaining risks written down, every decision has an "accept when".

## 5. Reading files

Lenses live in `lenses/` and are loaded only when used. Pass lens paths and gathered excerpts in briefs; never ask an agent to re-read what another already returned.

## 6. Review (`/grill-council review <topic>`)

Checks a finished implementation against `.grill/<topic-slug>.md`. Read-only: never fix anything.

1. Find the change: the owner's named diff, branch or files; else `git diff` against the commit recorded in the ledger's Spec section.
2. In parallel: `gc-adversary` with `mode: review`, the ledger path and the file list; and the `verifier` agent with the ledger's "accept when" list, to run each check and report pass or fail with output.
3. Merge into one report grouped must / should / nice, each with `path:line`, the ledger item or rule ID, and evidence. Append it to the ledger as `## Review <date>`.
4. Ask the owner, one `AskUserQuestion`, what to do next.

---
name: codex-worker
description: Hand a pipeline lane to Codex (codex exec) instead of a Claude agent. Covers sympy and numpy checks, reference implementations, "Check it in Python" snippets, TikZ drafts, lint fixes and bulk text. Use for the compute lane of /add-section, /add-prereq and overnight runs, and whenever a task has a script that can check it.
---

# Codex worker

The owner's lane split (2026-12-14): Codex computes, Sonnet reviews what it returns, Sonnet writes, Opus verifies. Codex costs no Claude tokens. Send it everything that a script can check.

## Run it

Always use the ledger wrapper. It applies the safe recipe (timeout, stdin closed, log saved in `work/<job>/`), logs the tokens and prints the final answer:

```bash
python3 scripts/ai_ledger.py run codex --job <run-id> --role <role> --timeout 900 --sandbox workspace-write --prompt-file work/<run-id>/codex-<role>.md
```

Never pipe `codex exec` into another command and never leave stdin attached: either one makes it hang without a sound.

## The prompt file

1. First line, always: "You are a worker called by the PM, who has already done the session-start steps. Skip the 'First, every session' section and do only the task below."
2. Role: "Follow the developer_instructions in `.codex/agents/<role>.toml`" (derivation-checker, reference-implementer, tikz-diagram-builder and others).
3. Inputs as paths: `work/<run-id>/src/facts.md`, the page renders, the book map row.
4. Outputs as paths, all under `work/<run-id>/`: `checks/checks.py`, `checks/results.md`, `figures/*.tikz`.
5. Return format: 10 lines or fewer, giving files written, checks passed and failed, and anything it could not do.

Codex has no vault access and no network. Give it copies in `work/`, never vault paths.

## Check its output (Sonnet reviewer, then a script)

- The exit code alone proves nothing: read the exit text and confirm the output files exist. A run once exited 0 and wrote nothing.
- Re-run every check yourself: `python3 work/<run-id>/checks/checks.py`. A number the note uses must come from that run.
- Brute-force any listing (pairs, indices, traces) it typed by hand. It has invented one before.
- TikZ: strip `\documentclass`, `\usepackage` and `\begin{document}` and `\end{document}` before `scripts/preview_note.py`, or the preview hangs. Codex cannot run the preview (listen EPERM). Look at every PNG: renders still come out wrong (flipped grids, overlapping labels).
- A Sonnet reviewer reads `results.md` against facts.md and lists any claim with no check behind it. Only then does the writer use the output.

## Ledger

`python3 scripts/ai_ledger.py report --job <run-id> --by worker` shows the split. The PM checks it between runs against the night's cap.

---
name: gemini-desktop
description: Drive the Gemini desktop app and NotebookLM (its Notebooks tab) through the GUI for the reading and research lane. Covers book scouting, gap finding, facts from section cuts, sourcing roads and Universe pages, and diagram images. Use instead of a Claude agent for reading-heavy work; always check what comes back.
---

# Gemini desktop worker

The owner's lane split (2026-12-14) gives Gemini the reading lane, to save Claude tokens. Desktop app only, never a browser. Full method and test results: `tasks/orchestrator-plan.md` section 11.

## Before each burst

```bash
python3 scripts/mac_lock.py acquire <agent>
open -a Gemini
```

Release after each burst (switch app, click or type, screenshot): `python3 scripts/mac_lock.py release <agent>`. Only one agent drives the GUI at a time.

## Driving

- Tools: MacOS-MCP Snapshot, Click, Type, Shortcut. Clicks use screen points: divide screenshot pixels by the scale the Snapshot reports.
- Prompt: `LANG=en_US.UTF-8 pbcopy < prompt.md`, then command+v, then Enter. The Dock covers the send button, and plain `pbcopy` garbles "—".
- Answer: use the copy button, then `pbpaste > work/<run-id>/gemini/<name>.md`. Strip `[span_N](start_span)` and `[span_N](end_span)` markers with a regex.
- Answers take 40–150 s. Use Monitor, not polling screenshots.

## Jobs

| Job | Upload | Ask for | Check |
| --- | --- | --- | --- |
| Facts from a section | `python3 scripts/nlm_cut.py "<~/Books/Author — Title>" --section N.M`: the toc cut plus the section cut, in one notebook per topic | facts.md shape: definitions, theorems and examples verbatim, with each printed step | Sonnet adds page numbers (NotebookLM gives none) and checks each claim against the page renders. Expect about 98% correct, with worked analyses and exercises left out |
| Book scouting / gap finding | a list of gaps plus the toc cuts of candidate books | which book and section covers each gap | Open the book map and the page for every hit |
| Road / Universe sourcing | the road's two topics plus the toc cuts | the section and pages that connect them | Confirm the page; `validate_universe.py` returns 0 problems |
| Diagram image | none; model Neon | one figure, its labels spelled out | Read every word in the image (labels get misspelled); fix with a one-line edit request; `sips` to JPEG |

Image save: "…" then Copy, then write the clipboard to a file with osascript (`«class PNGf»`). The exact command is in section 11.

## Rules

- Gemini output is a draft. Nothing reaches a note until a check against the pages passes.
- One notebook per topic; never upload a whole book.
- Log time, quality and errors for each run in the run log under `## Gemini`. These runs also test the tool.
- If the app is signed out, stuck or out of quota: log it, release the lock, and give that step to a Sonnet agent.

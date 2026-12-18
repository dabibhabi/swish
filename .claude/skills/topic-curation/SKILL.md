---
name: topic-curation
description: How to organise one deep-dive topic in Study/ so it is not overwhelming — subtopic folders, a _Start Here page with an approved learning path, subtopic hubs that link every source (books stay whole), and "read this / older version" marks for duplicates. Use for /curate-topic and after a cleanup batch lands a topic.
---

# Curating a deep-dive topic

## Layout
```text
Study/<Subject>/<Topic>/
├── _Start Here.md                      learning path, one entry point
├── <Subtopic>/                         e.g. Expectation/, Distributions/
│   ├── _<Subtopic>.md                  the subtopic hub
│   └── <moved notes, same filenames>   loose and archived notes on this subtopic
├── <Author — Title (Book)>/Chapter N/  books stay whole (Index, Flashcards, order)
└── Projects/                           project notes for code that teaches this topic
```
- 3–8 subtopics per topic. A subtopic with fewer than 3 notes stays merged with its neighbour.
- Subtopic names are the book-neutral name of the idea (`Expectation`, not `Ross 5.2`).
- Book sections are never moved into subtopic folders; the subtopic hub links them.

## _Start Here.md (from templates/start-here.md)
1. **What this topic is** (2–3 lines) and what you can do after it.
2. **Learning path**: a numbered list of steps. Each step: subtopic, the ONE note to read first
   (the clearest, preferring `verified`/`reviewed` book sections), and what to practise.
   Order by prerequisites: a step never needs a later step.
3. **Where everything else is**: one line per subtopic hub, per book, and the Projects folder.
4. **Progress**: a Dataview table of notes in the topic by status.
The path is a proposal: the owner approves or edits it at the checkpoint before it is written.

## Subtopic hub `_<Subtopic>.md` (from templates/concept-hub.md)
- Definition (cited), "how the sources differ" table (every cell cited), the Dataview list on
  `#concept/<concept>`, and **Read this first** / **Also covers it** lists.
- Duplicates: both notes stay. Mark the better one **read this** and the other
  **older version · <what it still adds, or "nothing new">**. Judge by completeness, correctness
  (verified beats draft), and worked examples. Never merge or delete.

## Keeping it light
- One entry point per topic; nothing in the topic is more than two clicks from _Start Here.
- A hub lists at most 12 notes under "Also covers it"; more means the subtopic should split.
- No new prose explanations in hubs beyond the definition and the differences table: hubs
  route, the notes teach.

## Checks
note-verifier checks every definition, table cell and "older version" claim against the cited
notes. lint_notes.py and check_vault.py: 0 problems. Prove every file landed.

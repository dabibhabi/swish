---
name: doc-importing
description: Import notes and documents from outside the vault (another vault or folder, Word .docx, Notion and Google Docs exports, HTML, loose Markdown) into Study/ as clean Obsidian notes, preserving their content. Use for /import-docs.
---

# Importing documents

## Inputs
A folder the owner names (an export, another vault, a downloads folder). Never search the disk.

## Convert (to `work/import/<run-id>/converted/`)
| Input | How |
|---|---|
| `.md` (other vault, Notion export) | copy; strip Notion IDs from filenames (`Note 3f2a…c1.md` → `Note.md`) and fix links that used them |
| `.docx`, `.odt`, `.rtf` | `pandoc -f <fmt> -t gfm --wrap=none --extract-media=<dir>/media` |
| `.html` (Google Docs export, saved page) | `pandoc -f html -t gfm --wrap=none` |
| `.pdf` | not here: books go to /map-book; short PDFs are kept as attachments with a stub note |
| images, attachments | copy beside the note in an `attachments/` folder |

## Clean, without rewriting
- Frontmatter: `tags` (four families, inline list), `aliases` (the original title),
  `source: "<origin path or export name>, imported <date> from <machine>"`, `status: draft`.
- Fix only what conversion broke: heading levels, escaped characters, math (`\(..\)` → `$..$`,
  `\[..\]` → `$$..$$`), tables pandoc flattened, image links to `![[file]]`.
- Never summarise, shorten or reword. Content changes are /upgrade-note's job.
- Filename clash with any vault note: append ` (<origin>)` and report it.

## Hand-off
A table for librarian: converted file · proposed home (Subject/Topic/Subtopic or source
folder) · tags · confidence · notes. The owner ticks it like a cleanup batch; librarian moves
only ticked rows. Originals are never modified or deleted.

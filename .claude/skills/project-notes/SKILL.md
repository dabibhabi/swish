---
name: project-notes
description: Turn a code repository or project folder into one Obsidian project note — what it is, what it teaches, how it is organised, key files with short excerpts, how to run it, and its link — without copying the repo into the vault. Use for /import-project.
---

# Project notes

## Read the project (read-only)
- `git -C <repo> log --oneline -15`, `git -C <repo> remote -v`, the README, the build/config
  files (package.json, pyproject.toml, CMakeLists.txt, Makefile…), and the directory tree to
  depth 3 (skip node_modules, .venv, build, dist, .git).
- Open at most 10 source files: entry points and the files that carry the main idea.
- Never run the project's code or install its dependencies. Never copy secrets: skip `.env`,
  keys, tokens, credentials files.

## Write `Study/<Subject>/<Topic>/Projects/<Project name>.md` (templates/project-note.md)
1. **What it is** (2–3 lines) and **status** (active, finished, abandoned; last commit date).
2. **What it teaches**: the concepts, each with a `concept/` tag link and the note or hub in
   Study/ that explains it.
3. **Map**: a short tree of the folders that matter, one line each.
4. **Key files**: path · what it does · one excerpt of at most 25 lines that shows the idea.
5. **Run it**: the commands from the README or config, as written there.
6. **Link**: remote URL if any, else the local path and machine name.
Frontmatter: four tag families (`source/<project-slug>`), `status: draft`,
`repo: <url or path>`, `machine: <name>`.

## Checks
Every excerpt is copied from the file (verify by grep), never retyped. lint_notes.py and
check_vault.py: 0 problems.

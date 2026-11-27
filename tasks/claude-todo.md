# Claude to-do (do later, when the user asks)

## Comment style pass

The user is trimming redundant and overly detailed comments so the code is less overwhelming. Do not undo that.
Do not re-add the long comments that were removed (for example in `src/utils/io/AppPaths.h`).

Later, when asked, add comments in this style:

- One short line, placed on top of the thing it describes (above a property, function or block).
- Say what it does and why it is useful. Do not restate the code.
- Descriptive snake_case names carry most of the meaning, so skip a comment if the name already says it.
- Prefer a comment above each property or field over a trailing comment.

Scope when asked: the files the user names, or the ones they have already trimmed (`git diff` shows them). Not the whole repo.

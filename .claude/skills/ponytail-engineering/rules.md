# Ponytail Engineering rules

## Preserve list (never flag these comments for removal)

Comments that explain: mathematical reasoning; numerical stability; algorithmic invariants; resource ownership and object lifetimes; concurrency and memory ordering; GPU synchronisation; security assumptions; performance trade-offs; external API workarounds; non-obvious public API contracts.

## Comments

| ID | Rule |
| --- | --- |
| COMMENT-001 | Redundant comment: restates the code, narrates a straightforward loop or branch, names what a variable declaration obviously is, or repeats the function name. |
| COMMENT-002 | Boilerplate docstring on a trivial or private function (parameter lists that add nothing). Public API docs that state a contract are not COMMENT-002. |
| COMMENT-003 | Decorative banners and section separators. |
| COMMENT-004 | Step-by-step implementation narration ("First we…, then we…", "Step 1:"), typical of generated code. |

## Abstractions

| ID | Rule |
| --- | --- |
| ABS-001 | Unjustified abstraction: an interface, base class or generic with one implementation and no test seam or second use case. |
| ABS-002 | Trivial wrapper: a class or function that only forwards to another. |
| ABS-003 | Premature factory, registry or plugin system. |
| ABS-004 | Speculative extensibility: options, hooks or config nobody asked for. |
| ABS-005 | Design pattern used where a plain function or struct works. |

Do not flag an abstraction that enforces an architectural, ownership, safety or test boundary; name the boundary instead.

## Duplication and dependencies

| ID | Rule |
| --- | --- |
| DUP-001 | Duplicate functionality: re-implements something already in the codebase or the standard library. Cite the existing one. |
| DEP-001 | New dependency without justification, or for a few lines of code. |

## Naming

| ID | Rule |
| --- | --- |
| NAME-001 | Inconsistent with the project's convention (snake_case where the project uses it), or unclear, or needlessly long. The project's convention always wins. |

## C++ and systems

| ID | Rule |
| --- | --- |
| CPP-001 | Potentially unnecessary allocation, especially on a hot path or in a loop. |
| CPP-002 | Potentially unnecessary copy (pass by value of large types, missing move, copying into a temporary). |
| CPP-003 | Ownership more complex than needed (shared_ptr where unique ownership holds, raw owning pointers). |
| CPP-004 | Template or metaprogramming complexity without a measured or stated need. |

CPP findings are "potential": state the size, frequency or path that makes them matter, or mark uncertainty high.

## Safety (always must)

| ID | Rule |
| --- | --- |
| SAFE-001 | A change removes or weakens a correctness guarantee: RAII, lifetime rules, synchronisation, memory ordering, error handling, exception safety, input validation, or an existing test. |

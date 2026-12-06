# 01a notes

*Worked example of good notes, written by Claude (AI-generated, 2026-11-27) from the real session. Rewrite it in your own words: the habit matters more than this text.*

**Rules for good notes** (the five bullets below are the template; the extra sections are what make notes useful in a month):
1. **Predict before you run, record after.** A prediction you can be wrong about is how you learn.
2. **Symptom -> cause -> fix**, one line each. The fix alone is not enough: next time you only have the symptom.
3. **Put the real error text in** (first error only), so you can search for it later.
4. **Write the misconception, not just the mistake.** "I typo'd" teaches nothing; "I believed X" is fixable.
5. **End with a question you cannot answer yet.** That is your next thing to learn.

- Started: 2026-11-27, steps 0-8 of [GUIDE.md](../GUIDE.md).
- Predicted (which channel will be noisiest?): `corridor`, six startup lines. (Check this after the first run.)
- What happened: `LogFormat.h` -> sinks -> factory -> manager -> 5 channels converted; `[log]` tests pass (7 cases).
- Surprise or mistake: see the table. Biggest: one typo produced ~40 errors.
- Questions to ask later: see the end.

## Errors I hit

| Symptom (first error only) | Cause | Fix | Misconception behind it |
|---|---|---|---|
| `invalid preprocessing directive #DEFINE` | the preprocessor is case-sensitive | lowercase `#define`, or better: `inline constexpr` | "defines compile faster because they are constants" |
| `'Level' was not declared` | I never wrote the enums | `enum class Level` / `Style` in the namespace | "the rest of the header will explain itself" |
| would have printed `ESC[ESC[35mm` | constants were full escape sequences, `format_line` wrapped them a second time | decide once: constants hold the whole sequence, `format_line` just concatenates | "numbers and sequences are interchangeable" |
| `No test cases matched` | test file not in CMake | glob `test_*.cpp` | "CMake finds new files by itself" (it does not, unless you glob) |
| `STRAY root entry` from `make check` | Obsidian plugin folders in the repo root | `.git/info/exclude` | "untracked means harmless" (the repo has a guard) |

## What I learned (one line each)
- A color is text: `ESC [ 35 m` on, `ESC [ 0 m` off. Forgetting the off code colors the rest of the terminal.
- Macros have no type, no scope, no namespace. `constexpr` costs nothing at runtime either.
- Fix the **first** compiler error, rebuild, repeat. The rest is usually fallout.
- Abstract factory = one factory per output makes a *matching* formatter + sink, so callers never pick them separately.
- The logger must be handed to the profiler **before** `init()`, or its first lines go nowhere.

## How I checked it (so I can repeat it)
- `./build-debug/tests/utils/swish_utils_tests "[log]"` -> all pass.
- Same text as before on screen; colors only on a real terminal; `NO_COLOR=1` turns them off.

## Questions to ask later
- Why is `inline constexpr` in a header safe from ODR problems, and what does internal linkage cost?
- If two threads log at once, my mutex keeps lines whole. What would break if the Logger held a `std::string` instead of a `string_view` channel?
- `swish.log` is only flushed on warn/error. What do I lose if the app is killed by `SIGKILL`?

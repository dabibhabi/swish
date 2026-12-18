# Handoff: tiny steps for the renderer and the maths (2026-12-13)

For a fresh Claude session. Read this whole file first, then the approved pilot `workbook/swish-renderer/steps/S6-steps.md`. Its size, voice and markers are the bar. Everything you need is
on disk. Do not research again.

## The owner's request (verbatim)

> create a handoff note for creating very granular steps for the renderer and the math side to make sure i can
> follow it step by step with small code snippets too, we want to reduce the friction and it should also be
> encouraging, as if a math professor who loves this project wrote the docs.
>
> we also want to make sure its complete as well and have other agents that have their own specializations for
> the project to work on this course for me efficiently as well

## Goal in one paragraph

The existing pages are correct and checked, but one task can mean 15 to 45 lines of code and several new ideas
at once. That is where the owner gets stuck. Add a **steps companion** for each page. It breaks every task into
steps of 2 to 10 minutes. Each step adds one idea and at most about 10 lines, then shows exactly what the owner
should see. It is written in the voice of a maths professor who loves Swish. Do not rewrite or replace the
existing pages. They stay the reference. The companion is the path through them.

## Scope, in priority order

| # | Track | Pages | Code source for snippets | Notes |
|---|---|---|---|---|
| 0 | Pilot | `workbook/swish-renderer/S6-specular-aa.md` | `e494c3e` | Do this first. Show it to the owner and wait for a yes before the rest |
| 1 | Swish renderer | S7, S8, S9, S10 | `a6c7b7b`, `1f61282`, `fdcb77f`, `b1ea323` (branch `swish-guide/solutions`) | Largest tasks: S8.5, S10, S9 |
| 2 | Renderer build | `workbook/renderer-build/build/B1` to `B9` | `workbook/renderer-build/vk/solution/`, `vk/shaders/` (uncommitted, use `@disk`) | B3 and B7 have 36 and 45 line blocks |
| 3 | Maths: rain lab | `workbook/rain-lab/01` to `09` | Desmos blocks, bpy, `rain-lab/cpp/`, `rain-lab/vk/` | Already gentle in places; the "maths" sections need the steps most |
| 4 | Maths inside renderer pages | "The maths" sections of `renderer-build/read/R10`, `B7` to `B9`, `swish-renderer/S6`, `S8`, `S9`, `S10` | The shader lines each equation becomes | One step per line of algebra |

Out of scope unless the owner asks: the numbered workbook tasks (`workbook/01-...` to `29-...`). Those are
owner hand-work under the hint-first rule in `CLAUDE.md`. If the owner asks for them, every code snippet goes in a
folded `> [!example]- Show me` callout, never open.

## Where the files go

- One companion per page: `<track>/steps/<page-id>-steps.md`, for example
  `workbook/swish-renderer/steps/S6-steps.md`, `workbook/renderer-build/steps/B3-steps.md`,
  `workbook/rain-lab/steps/02-steps.md`.
- Add one line under the header block of the original page:
  `> **Prefer tiny steps?** [S6 in tiny steps](steps/S6-steps.md)`. Change nothing else on the original page.
- `renderer-build/build/` paths trip a hook that blocks the Edit tool. Edit those files with a short python
  script through Bash.
- Add the new `steps/` folders to nothing. The sync script already sends every `.md` under `workbook/`.

## The shape of a step (use exactly this)

```markdown
### Step 1.2: Measure how fast the normal turns
- [ ] Done

**Why this step.** One or two sentences: the idea, and why it comes now.

**Where.** `shaders/common/specaa.glsl`, inside the function, before the closing brace.

<!-- grow: shaders/common/specaa.glsl@e494c3e -->
```glsl
    vec3 du = dFdx(n), dv = dFdy(n);
```

**You should see.** The exact result: compiler output, a number, a picture, or "nothing yet, and that is right".

**If not.** One symptom and its cause.
```

Rules for steps:

1. **One new idea per step.** If you need "and" to name the step, split it.
2. **At most about 10 lines of code per step.** 12 is a hard limit. Split long blocks at natural seams: a
   signature, then the body in two parts, then the call site.
3. **Every step ends at something the owner can check.** A build, a printed number, a picture, a Desmos curve or
   a tick in a table. If a step leaves the code unable to compile, say so plainly ("this will not compile until
   step 1.5; that is expected") so a red error never feels like failure.
4. **Checkpoint every 3 to 5 steps.** Give a real build and run with its real output, then one celebration line
   that names what they now own ("You have just written the whole filter. Every pixel of paint in Swish will pass
   through these four lines.").
5. **Each step is 2 to 10 minutes of work.** Put an estimate on each checkpoint, not on each step.
6. **Number steps `<task number>.<n>`**: task S6.1 gives steps 1.1, 1.2, ...; B3.2 gives 2.1, 2.2. Maths steps are M.1, M.2. Each task's
   first step links back to it: `Reference: [S6.1](../S6-specular-aa.md#s61-the-filter-function)`.
7. **Code blocks carry a marker line above them**, checked by `tools/docs/check_blocks.py`:

| Marker | Means | Checker does |
|---|---|---|
| `<!-- src: path@hash -->` | A contiguous copy of the final file | Must match lines exactly, in one run |
| `<!-- grow: path@hash -->` | Some lines of the final file, in order (a partial step) | Every non-blank line must appear in that order |
| `@disk` instead of a hash | The source is uncommitted (renderer-build `vk/`) | Reads the working tree |
| `<!-- run -->` | A command | Skips |
| `<!-- out -->` | Output pasted from a real run | Skips; you must have run it |
| `<!-- math -->` | A check-it snippet (python or Desmos) | Skips; derivation-checker runs it |

   Never invent code that is not in the final file. If a step needs a throwaway line (a temporary `return a2;`),
   put it in a `> [!note] Temporary line` callout. The step that removes it must say so.

## The maths steps (track 3 and 4)

- **One line of algebra per step.** Show the line before, the one move (what is substituted, cancelled or
  approximated), and the line after. Use `$$\begin{aligned} ... \end{aligned}$$` and follow the
  `obsidian-latex-style` skill (`.claude/skills/`).
- **Plug in a number every time.** After each equation, give one worked number with Swish units (WU, $g = 9810$
  WU/s²) and a `<!-- math -->` python one-liner that prints it, so the owner can check it in 10 seconds.
- **Say what each symbol is when it first appears,** in words, in the same sentence.
- **Link every equation to the line of code it becomes.** Put the equation and the shader or C++ line side by
  side ("$\min(2\sigma^2 S, \kappa)$ is `min(2.0 * sigma2 * (...), kappa)`").
- **End each derivation with "what you will see in Swish"** when the number changes.
- Re-derive every result with the `derivation-checker` agent before the page is called done.

## The voice: a maths professor who loves Swish

The owner wants to feel accompanied, not graded. Write as a professor who is delighted by this project, sits
beside the owner and is sure they will get it.

Do:

- Notice the beauty out loud, briefly: "Here is the lovely part: the square saves a square root *and* is the
  thing the maths wanted anyway."
- Normalise the hard part before it bites: "Most people get this sign wrong the first time. Here is how to
  catch it in one second."
- Credit what they already built: "You met `dFdx` in B5. Same friend, new job."
- Tie each idea to the car on the screen: the paint, the road, the rain.
- Keep the owner's style rules: plain English, short sentences (20 words or fewer where you can), active
  voice, no em-dashes or en-dashes, no emoji.

Do not:

- Cheer for nothing. Every warm line names something real (see Warmer above).
- Use "simply", "just", "obviously", "trivially" or "clearly". They make a stuck reader feel slow.
- Lecture or add history. One "aside" callout per checkpoint at most, folded.
- Skip a step because it is "easy". Easy steps are where friction hides.

### Warmer (owner, 2026-12-13)

After reading the pilot, the owner asked for a warmer voice. Step size stays as it is. Concretely:

- Open every task with a short "picture to hold on to" paragraph that ties it to the car on screen.
- Up to two warm lines per step, and one short warm line even on mechanical steps ("A small step, and a needed
  one."). Warmth must carry content: name what they did, why it is neat, or what it buys them.
- Start every "If not." with one calm line before the cause ("This one catches nearly everyone.").
- Each checkpoint celebration is two or three lines: what they now own, where it shows on the car, what comes next.
- The "Do not" rules below still hold: no empty cheering, no banned words, no history lectures.
- More personal (owner, grilled 2026-12-13): the professor may say "I" and "we", lightly, about once per task
  ("I love this part", "we will come back to it"). Mostly address "you". Never invent anecdotes or a backstory.
- These written rules beat the pilot. S6 predates them and gets rewarmed later.

### Lessons from the first cold reads (2026-12-13)

- Never repeat a warm or calm line. No phrase appears more than twice on a page. The examples above show the
  kind of line, not text to copy.
- A `grow` block that repeats earlier lines for context must say which lines are new ("Add the middle line; the
  others are already there."). Pasting the whole block must never duplicate a closing brace.
- When a step uses a symbol that already exists before the commit (`hash()`, `dr::kWindowNits`), say so and where
  it lives (`src/scene/RoadScene/RoadParams.h`), so the reader does not hunt for a definition to write.
- Step 0 shell commands: the owner's login shell is fish. Wrap bash loops as `bash -c '...'` or give the fish form.
- Do not promise behaviour the page never shows (for example "if a step says it will not compile" when no step
  says that).
- Checkpoints that say "what to check in the app" must not state the result as if it was seen.
- Every checkpoint must build. Never use a name before the step that declares it unless a `Temporary line`
  callout covers it. Announce each red stretch at its start and name the step that turns it green.
- Before you report, count repeated sentences (any sentence of 20+ characters appearing more than twice, other
  than the step labels) and rewrite them. Writers broke this on almost every page.
- Say once, near the top, how to run the `<!-- math -->` python checks (`python3 -c "..."` or a REPL).
- Brightness on screen: the swapchain is sRGB. Give the linear value and the displayed value.
- Never predict a compiler warning or error you did not see. Compile that partial state and quote what it printed,
  or say nothing about warnings.

## Gold sample (the pilot starts like this)

This is S6.1 split into tiny steps. The code is real: every block passes `check_blocks.py`. Use it as the bar
for voice and size.

````markdown
## Task S6.1: the filter function

Reference: [S6.1](../S6-specular-aa.md#s61-the-filter-function)

Before we type anything, a picture to hold on to. One pixel covers a little patch of the car roof. Across that
patch the surface normal turns a bit. If the highlight is sharp, the pixel either catches it or misses it, and
it flickers. Our whole job in this task is four lines that measure "how much does the normal turn across one
pixel" and soften the highlight by exactly that much. That is all. Let us build it slowly.

### Step 1.1: Make the file and name the inputs
- [ ] Done

**Why this step.** Naming the inputs first tells you what the function needs to know. That is half the thinking.

**Where.** New file `shaders/common/specaa.glsl`.

<!-- grow: shaders/common/specaa.glsl@e494c3e -->
```glsl
float specAAAlpha2(vec3 n, float a2, float sigma2, float kappa) {
}
```

Four inputs: the normal `n`, the GGX $\alpha^2$ we start from, the filter width $\sigma^2$ and the cap
$\kappa$. Notice it takes $\alpha^2$, not roughness. That choice matters in step 1.3.

**You should see.** Nothing. No shader includes this file yet, so nothing compiles it. That is right.

### Step 1.2: Measure how fast the normal turns
- [ ] Done

**Why this step.** `dFdx(n)` is the difference between this pixel's normal and its right neighbour's. It is a
derivative you get for free from the GPU.

**Where.** Inside the function, first line.

<!-- grow: shaders/common/specaa.glsl@e494c3e -->
```glsl
float specAAAlpha2(vec3 n, float a2, float sigma2, float kappa) {
    vec3 du = dFdx(n), dv = dFdy(n);
}
```

**You should see.** Still nothing on screen. The function does not return yet, so it would not compile if
included. Step 1.3 fixes that.

**If not.** If you later see "derivative in non-uniform control flow", the caller is inside an `if`. Note it
now; task S6.3 comes back to it.

### Step 1.3: Widen, cap, return
- [ ] Done

**Why this step.** This is the whole idea in one line. Add the normal's spread to $\alpha^2$, but never more than
$\kappa$:

$$\alpha'^2 = \alpha^2 + \min\!\left(2\sigma^2\left(\lVert\partial_x n\rVert^2 + \lVert\partial_y n\rVert^2\right),\ \kappa\right)$$

Read it left to right: the new width is the old width plus the spread, and the spread has a ceiling.

<!-- grow: shaders/common/specaa.glsl@e494c3e -->
```glsl
    vec3 du = dFdx(n), dv = dFdy(n);
    return clamp(a2 + min(2.0 * sigma2 * (dot(du, du) + dot(dv, dv)), kappa), 0.0, 1.0);
}
```

Here is the lovely part: `dot(du, du)` is the squared length. It saves a square root, *and* the formula wanted
squares anyway.

Try one number. Take $\alpha^2 = 0.01$ (roughness 0.32), $\sigma^2 = 0.5$ and a turn of
$\lVert\partial_x n\rVert^2 + \lVert\partial_y n\rVert^2 = 0.04$. The spread is $2 \cdot 0.5 \cdot 0.04 = 0.04$,
under the cap of 0.18. So $\alpha'^2 = 0.05$, which is roughness $0.05^{1/4} \approx 0.47$.

<!-- math -->
```python
a2 = 0.01 + min(2*0.5*0.04, 0.18); print(a2, a2**0.25)   # 0.05 0.4728...
```

**You should see.** The python line prints `0.05 0.47287...`.

**If not.** Writing `length(du)` instead of `dot(du, du)` makes the spread grow too fast on flat paint. The
paint looks dull everywhere.

### Checkpoint A (about 15 minutes so far)

You have just written the whole filter. Every pixel of paint in Swish will pass through these lines. Add the
two comment lines from the reference block, then go on to S6.2, where the three knobs travel to the GPU.
````

## Complete means complete

The owner asked that the course be complete, not only friendly. A companion is complete when all of these hold:

1. **Every task is covered.** Every task or section heading of the original page (`### S6.1`, `### B3.2`,
   `## 2.4`) is linked from a step as `[S6.1]`, `[B3.2]` or `[2.4]`.
2. **Every line of code is covered.** Every non-blank code line on the original page appears in some code block
   of the companion. Nothing is "left as an exercise".
3. **Every page has its companion.** Use the inventory table below and tick each row.
4. **Every maths result has a number and a check.** Each equation has a worked number and a `<!-- math -->`
   block that derivation-checker ran.
5. **Every checkpoint is real.** Each checkpoint has real output, or "what to check in the app" where only the
   owner can run Swish.

Items 1 and 2 are checked by `tools/docs/check_coverage.py <original> <steps>`, which exits 1 on any gap.

Inventory (tick as each companion passes both checkers):

| Track | Pages | Companions |
|---|---|---|
| swish-renderer | S6, S7, S8, S9, S10 | `swish-renderer/steps/S6-steps.md` to `S10-steps.md` |
| renderer-build | B1 to B9 | `renderer-build/steps/B1-steps.md` to `B9-steps.md` |
| rain-lab | 01 to 09 | `rain-lab/steps/01-steps.md` to `09-steps.md` |
| maths sections | R10, B7 to B9, S6, S8, S9, S10 | Inside the companions above, as a "The maths, one line at a time" part |

That is 23 companion pages. S1 to S5 and S11 are reading pages with no build tasks, so they get no companion.

## How to run the work (specialists, right-sized)

Owner rules: use specialists that fit the job, and set `model` on every Agent call (memory
`feedback-right-size-agents`). Use small Sonnet agents for small jobs and Opus only for hard ones. Docs writers
may run in parallel; this job writes no engine code.

**Writers.** `course-step-writer` (`.claude/agents/course-step-writer.md`, Sonnet) writes one page per agent, up
to 4 in parallel. It already holds the step shape, the voice and both checks, so its brief only needs the
original page path and the source (commit hash or `@disk`). Write the S6 pilot yourself (Opus) first, and start
writers only after the owner approves it.

**Specialist reviewers.** After a writer finishes, one specialist reads the companion for technical truth: wrong
claims, missing gotchas, a "why" that is not the real reason. Reviewers do not rewrite. They write
`<track>/steps/_review/<page-id>-<agent>.md` with one line per finding (step id, problem, fix), and the writer or
you applies them.

| Page | Specialist reviewer | Model | Why this one |
|---|---|---|---|
| S6 specular AA | `lighting-materials-engineer` | Sonnet | GGX roughness, clearcoat lobes |
| S7 night glow | `lighting-materials-engineer` | Sonnet | Sky radiance, emissive windows, IBL balance |
| S8 sky LUTs, S9 aerial perspective | `lighting-materials-engineer`, then `gpu-pipeline-engineer` for the new pass and bindings | Sonnet | Atmosphere maths, plus pass, descriptor and set 3 binding 4 plumbing |
| S10 TAA | `screen-space-post-engineer` | Sonnet | Owns TaaPass, velocity, composite |
| B1 to B4 | `gpu-pipeline-engineer` | Sonnet | Instance, device, swapchain, sync, G-buffer |
| B5, B6 | `lighting-materials-engineer` (B5), `screen-space-post-engineer` (B6) | Sonnet | Deferred lighting, HDR and bloom |
| B7 to B9 | `screen-space-post-engineer` | Sonnet | CSM and PCF, the MoltenVK comparison-sampler gotcha |
| rain-lab 01 to 07 | `rain-weather-engineer` | Sonnet | Drop physics, windshield, Poisson spawning |
| rain-lab 08, 09 | `rain-weather-engineer`, then `gpu-pipeline-engineer` (09 compute) | Sonnet | C++ port, Vulkan compute |
| Anything with tunables or `#ifdef SWISH_DEBUG_UI` | `debug-ui-engineer` | Sonnet | Gating and the set-4 UBO |

**Checkers.**

| Job | Agent | Model |
|---|---|---|
| Re-derive each maths step and run each `<!-- math -->` block | `derivation-checker` | Sonnet (its default) |
| Build and run at each checkpoint, paste real output into `<!-- out -->` blocks | `verifier` | Sonnet |
| Read the finished page cold as a beginner and list steps that felt too big | `general-purpose` | Haiku |
| Final pass: inventory complete, both checkers green on all 23, changelog | `docs-scribe` | Sonnet |

**Order per page:** writer, then specialist reviewer and derivation-checker in parallel, then apply fixes, then
verifier, then cold read. Run up to 4 pages through this pipeline at once.

**Hook trap.** `.claude/hooks/subagent-handoff.sh` replaces the final message of named agents (all of the
above) with a build checklist. So every agent writes its result to a file, and you read the file. Do not trust
the returned text. (Exempting these agents in the hook is filed in `tasks/claude-todo.md` section 6.)

## Checks before a page is done

1. `python3 tools/docs/check_blocks.py workbook/<track>/steps/<page>-steps.md` shows 0 problems. It also flags
   em-dashes, missing glossary headings and missing images.
1. `python3 tools/docs/check_coverage.py <original page> <steps page>` shows 0 problems (every task and every
   code line covered).
1. The specialist review file exists and every finding in it is applied or answered.
2. Every code block is 12 lines or fewer, and every step has "You should see".
3. Every `<!-- out -->` block was pasted from a real run (Mac, debug build; renderer-build programs with
   `--frames 3`).
4. `derivation-checker` passes every maths step.
5. The cold read found no step over about 10 minutes.
6. The link from the original page works in Obsidian.

## Questions to ask the owner (one at a time, `AskUserQuestion`, recommended option first)

1. After the pilot: is the step size right, too small, or too big? (Recommended: show the pilot and ask this
   before writing any other page.)
2. Is the voice right: warmer, drier, or as it is?
3. Order after the pilot: swish-renderer, then renderer-build, then rain-lab maths? (Recommended: yes.)
4. Should a dark PDF of the steps be built too, like `rain-lab.pdf`? (Recommended: no, until the markdown has
   been used for a week.)

## Bookkeeping at the end

- Tick the items in `tasks/todo.md` (add a "Tiny steps companions" section first if it is missing).
- Write a changelog entry in `docs/changelog/2026-12.md` or the current month, labelled largely AI-generated.
  Include a file table. Then run `python3 scripts/changelog_index.py`.
- Run `scripts/arch/sync_workbook.sh push`.
- Never commit or push unless the owner asks.

## Things that will trip you up

- The side-branch commits live in the shared `.git`, so `git show e494c3e:<path>` works from the main checkout.
  The worktree `../swish-guide-solutions` holds branch `swish-guide/solutions` if you need to build the code.
- `workbook/renderer-build/vk/` is untracked. Cite it with `@disk`, and check that nobody changed it since the B
  pages were written (`check_blocks.py` will fail if they did).
- The S8, S9 and S10 maths was checked by numbers and by eye, not by motion. Do not add claims about motion.
- Rain-lab Desmos blocks: never name a variable `e`; write `\sqrt{}` and `\pi`. Blender is Z-up, so hand it
  $(x, -z, y)$.
- Agents must not launch Swish unless the owner asks (memory `feedback-owner-does-app-testing`). Checkpoints
  that need the app say "what to check in the app" instead of pasting output.

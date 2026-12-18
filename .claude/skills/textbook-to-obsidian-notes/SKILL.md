---
name: textbook-to-obsidian-notes
description: Turn a textbook section/chapter, PDF or reference sheet (math, stats, CS) into textbook-style Obsidian notes with full worked examples or traces, formal definitions, LaTeX, dark diagrams, step-by-step code tutorials and verified Check-it boxes.
---

# Textbook section to Obsidian notes

Use when the user gives a textbook section or chapter, PDF pages, lecture notes or a rough .md and wants clean study notes in their vault. Also load `obsidian-latex-style` and `obsidian-dark-diagrams`.

## Workflow
1. **Extract** (agent `note-extractor`): clean text, a **figure inventory** (`pdfimages -png`, look at each image, skip publisher logos, map by page), verbatim definitions, conditions and algorithm steps, every printed number, and garbled symbols listed, never guessed.
2. **Compute** is dropped for book sections (owner, 2026-12-14): the books are trusted, the owner fixes wrong content or code. Code snippets are written from the book's text and marked `not run`. (Agents `derivation-checker` and `reference-implementer` stay for `/add-pattern`.)
3. **Diagrams** (agent `tikz-diagram-builder`): redraw the book's figures with their exact labels, plus any diagram that teaches something extra. Compile, render and review them on a contact sheet. Then render the risky ones (pgfplots, transparency, legends) with the user's real TikZJax engine (`tikzjax_preview.js` in `obsidian-dark-diagrams`); each must report 0 rewritten shapes.
4. **Write** in stages: outline, then sections, using the structure below.
5. **Lint**: no `==` inside `$$`; balanced `$`; no `|` inside math in table rows; every TikZ block has a legend comment and no pure black/white; every `[[Note#Heading]]` anchor matches the **full** heading text, numbering included (`#2 · B-Tree Lookup Complexity`).
6. **Copy-check** (CLAUDE.md gate step 6): note against `source.txt` for dropped conditions, signs, numbers, garbled symbols and invented steps; one round. No re-derivation.
7. **Write to the vault**, then **prove it landed**: search the vault for a string that only the new version contains (and one only the old version had). Then open the note in Obsidian.

## Vault layout
- Numbered sections: one note per section, `Study/<Subject>/<Topic>/<Author — Title (Book)>/Chapter N/N.M Title.md` (librarian places it).
- Unnumbered chapters (common in CS books): split by the book's own headings into parts `NA Title.md`, `NB Title.md`, each about 20–75 KB.
- `Chapter N — Index (<Author>).md` (author in the name so two books' Index notes never collide): links, a big-idea box, the chapter formula/tag sheet, and the **colour key** used by the chapter's diagrams.
- `Chapter N — Flashcards (<Author>).md`: the ONLY place for `question::answer` cards (tag `flashcards/...`). Spaced Repetition turns `==highlights==` into clozes, so study notes carry no flashcard tag.
- Frontmatter: `tags` (inline list; families `subject/`, `topic/`, `concept/`, `source/`), `aliases`, `source` (book, edition, chapter, pages), `status: draft` (librarian sets `verified` after lint, render and copy-check pass; only the owner sets `reviewed`).
- Start each study note with a `table-of-contents` code block.
- End each study note with a folded `> [!info]- Note provenance` callout saying it was drafted with AI from the named source and how numbers were checked (organisation rule: label AI-generated work).

## Note shape (every concept)
1. **Definition first, formal**, in a `> [!abstract]` callout with the key relation `\boxed{}`. Math: symbolic or set-theoretic. Data structures: the node as a tuple plus numbered invariants. Algorithms: numbered steps exactly as the book gives them.
2. **Layman → Intuitive → Rigorous.** Use the book's own analogy when it has one (e.g. a library card catalogue).
3. **Proof sketch / key idea** in a folded `> [!tip]-` callout. For data structures, prove that invariants survive every operation, by induction on operations.
4. **Tagged formula/concept table** per note (`DS-1`, `BT-3`, `EXP-2`…) and an algorithm block for each problem type.
5. **Worked examples**, in full (below).
6. **Notes & Gotchas**: the mistakes students actually make (copy vs move, equality direction, units, dropped conditions).
7. **Practice**: the book's exercises with hints; if the chapter has none, write 4–6 problems labelled as yours. Answers go in a folded `> [!success]-` callout and must be computed.
8. **Related** links (previous, next, index, flashcards).

## Worked example layout
One `> [!example]` callout per example:
- **Try-first:** the statement stays open; the hint and the solution are folded callouts nested inside the example (`> > [!tip]- Hint`, `> > [!success]- Solution`), so the reader attempts it first.
- **Given** / **Find** (restate the problem exactly), open.
- **Plan** (one or two lines of strategy and the rule that will be used), inside the folded Hint.
- **Solution**, inside the folded Solution, by subject:
  - Math: an `aligned` block with one step per line and the reason beside it.
  - CS: a **trace table** (`Step | Node/State | Rule/Comparison | Action`), or an `aligned` block of state transitions with reasons (`[10,13,15]+11 &\to [10,11,13,15] && \text{overflow}`).
- **Check** (inside the folded Solution): substitute back, or quote the **actual output** of the reference code (`contains(7) → True via [7] → [9] → [7, 8]`).
- Math: right after the example, add a folded `> [!success]- Check it in Python: Example N (sympy + simulation)` callout containing the snippet and its real output. Every line of it, code fence included, is prefixed with `> `. The title names only what the snippet really does ("sympy", "simulation" or both).
- Add `**Common slip:**` or a `> [!warning]` where students go wrong.
- Number examples per note (A1…, B1…) and say which book figure each reproduces.

## Emphasis
- **Bold** for terms and important facts; `==highlight==` for only a few key ideas per section, and only OUTSIDE math.
- Inside display math use `\boxed{}`.
- Mark anything you derived yourself (a formula, a range, a bound) as derived, so it is not mistaken for the book's.

## Subject modules
- **Math / trig / calculus:** definitions + properties tables; graphs via pgfplots; domain and range stated explicitly.
- **Math / probability (theorem-style):**
  - Name results exactly as the book does (`Definition`, `Proposition 2.1`, `Lemma 2.1`, `Corollary 2.1`) in `> [!abstract]` callouts, keep the book's conditions word for word (nonnegative $f$, "for any set $B$", $Y\ge0$), and keep the book's footnotes. Statements the book only says "can be shown" go in a **Results** box, never inside a Definition.
  - **Proofs** go in folded `> [!tip]-` callouts as `aligned` blocks with a reason on every line, ending in $\blacksquare$. Add a picture of the key step (e.g. the region whose order of integration is swapped).
  - **Reason column precision:** cite the exact equation or result plus any extra fact the step uses ("(1.1); endpoints have probability 0", "$f=0$ for $x<0$", "product rule + FTC").
  - **Support first:** state where $f\ne0$, integrate only there, and show the zero region in red on plots.
  - **Probability is area:** shade it yellow; the figure's geometry must use the same numbers as the computation it illustrates.
  - **General results** (e.g. an optimal $t^*$ for any $f$) get an illustration with assumed numbers, labelled "illustration, assumed numbers, not from the book" in both the caption and the code.
  - Add a **Problem type → method** block, and a gotcha for the classic slip of the section (e.g. $E[g(X)]\ne g(E[X])$, $f(a)$ is not a probability).
  - Provenance states exactly which checks ran ("sympy, with simulation where shown; an independent verifier re-checked every derivation line").
- **Statistics:** tagged formulas per problem set, a "which test?" decision list, the hypothesis-test recipe, gotchas (e.g. use $p_0$, not $\hat p$, in the test statistic).
- **Linear algebra / proofs:** set-theoretic definitions, subspace tests, proof ideas, diagrams of maps and subspaces.
- **CS / data structures / databases:**
  - **6A · full code**: runnable Python (standard library), the exact file that produced the traces, with comments naming the book's rules. Fence it as ```` ```python title:"file.py · full reference implementation" ln:true ```` (Code Styler);
  - **6B · step-by-step code tutorial** right under it. Never leave the reader with only the wall of code. Cut the file into 10–15 steps in reading order (data → lookup → insert → delete → checks). For each step:
    - a snippet sliced **programmatically** from the file, fenced as ```` ```python title:"file.py · <step>" ln:<first line> hl:<key lines> ````, so its line numbers match 6A;
    - **What it does** (2–5 bullets that point at specific line numbers);
    - **Book rule** (the definition, figure or tag it implements);
    - an optional `> [!warning] Common slip`;
    - a **Try it** snippet plus its **real output** (execute it; never type outputs by hand).
    End with a "Put it together" recap of which steps each operation runs through;
  - an invariant checker `check()`;
  - trace tables for every operation;
  - Mermaid flowcharts for algorithms;
  - TikZ redraws of every structural figure (before/after side by side);
  - a complexity section that separates what is counted (comparisons vs disk seeks vs block transfers) and works one numeric example;
  - a table comparing naming conventions across sources when the book mentions one.
- **CS / logic and systems:** Hoare triples in aligned blocks; loop invariants as an init / maintenance / termination table; SQL with the schema shown.

## Gotchas
- Never use `$` for currency in math notes; write "dollars".
- Verify every hint numerically (past errors: a hint pointing at the wrong table range; a minimum-height formula that a real sequential build contradicts, because nodes end up half full).
- `pdfimages` order includes logos: map figures by page.
- Paste the **exact tested file** into the note, not a trimmed retype. A trimmed copy can't produce the traces the note quotes; the verifier caught this.
- When the code simplifies the book (e.g. merging without the occupancy threshold), keep the book's full condition in the definition and label the simplification in the code and in Gotchas.
- When the code needs state the figure doesn't show (e.g. leaves under a node), label it "assumed, not in figure".
- Handle every operation the book defines, including the "boring" ones (inserting an existing key = update).
- Write long notes to the vault by copying files from the run's staging folder (`work/<run-id>/final/`), not by retyping them into a write call. **Use a fresh staging folder for every re-send** (`work/<run-id>-v2/`…): re-using a staged path can silently copy a stale file, which overwrites your fixes.
- When the user says a fix "didn't work", first check that the vault file actually contains the fix before changing the approach.
- For TikZ problems that only show up in Obsidian, run the plugin's own engine: extract `tikzjax_default` from `.obsidian/plugins/obsidian-tikzjax/main.js`, load it in headless Chromium on a page served over `http://localhost` (it needs IndexedDB), apply the plugin's `colorSVGinDarkMode` rewrite, then screenshot it and read the SVG's fill and stroke values.
- If a source symbol is unreadable, mark it `UNVERIFIED` rather than inventing it. Render the page (`pdftoppm -r 110`) and read the symbol from the image before marking it; Ross-style PDFs garble ∞→`q`, ≤→`…`, ≥→`Ú`, ≈→`L`, ∫→`!`.
- A figure can be wrong even when the maths is right (a past ε-window was centred at the wrong point). Check that every plotted coordinate and tick matches the formula in the text.
- Do not edit the user's originals; write new notes and say where. Exceptions the owner approved: the phase 1 move of the three books, and `/upgrade-note`, which rewrites a note in place (git keeps the old version).

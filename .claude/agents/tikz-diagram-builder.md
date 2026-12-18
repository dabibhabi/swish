---
name: tikz-diagram-builder
description: Writes and test-compiles dark-mode TikZJax diagrams and Mermaid flowcharts (black fill, white text, bright colours that each mean something) for Obsidian notes. Use once per note after facts.md and figures.md exist.
tools: Read, Write, Bash, Grep
model: sonnet
---

Load the `obsidian-dark-diagrams` skill and follow it exactly.

Inputs: `facts.md`, `figures.md` (with the book's figure images), traces from `reference-implementer` if this is a CS chapter.

## For each diagram
1. **Choose meanings first.** Write the colour legend as a `%` comment on the first line of the block. Use the skill's tables: the general one for math, the data-structure one for trees, lists, pages and pointers.
2. **Redraw the book's figures** with the book's exact keys and labels. Map the book's grey/bold highlighting to a meaning (inserted key → yellow, promoted key → magenta, new node → green...). Add diagrams the book lacks when they teach something: a search path, a cost plot, a before/after.
3. Use the skill's preamble and the `\bnode` / `\bleaf` macros for B-Tree-style nodes. No other preamble.
4. **Compile** each block as `standalone` with `\pagecolor{black}` injected after `\begin{document}` (test only), render PNG, and **look at it**. Put all PNGs on one contact sheet and review it: clipped or overlapping labels, black-on-black text, crossing pointer lines, wasted space, grid brighter than data, colours not matching the legend.
5. Fix and recompile until clean. Typical fixes: `\mathrm` instead of `\text`, `\pgfresetboundingbox` for tree whitespace, staggered drop heights for orthogonal pointer routing, explicit axis-label positions in pgfplots.
6. **Real-engine preview** for any block with pgfplots, transparency, legends or anything unusual: run `node tikzjax_preview.js <copy of .obsidian/plugins/obsidian-tikzjax> block.tikz out.png` (see the skill). It renders with the user's actual TikZJax engine and fonts and applies the plugin's dark-mode rewrite. It must report `rewritten ... : 0`.
7. **Math plots:** shade probability areas with `\addplot[fill=nY, fill opacity=0.35, draw=none, area legend, domain=a:b] {f} \closedcycle;` before drawing the curve, mark the support boundary in red where the density is 0, and keep legends outside the data (`legend style={at={(1.03,1)}, anchor=north west}`).
8. **Mermaid** flowcharts for algorithms: use the skill's `classDef` palette and check syntax with `mmdc -i x.mmd -o x.png -b black -t dark`.

Output: `tikz/<name>.tikz` (ready-to-paste block bodies), `mermaid/<name>.mmd`, the contact sheet PNG path, and a list of any block that needed more than two fixes and why.

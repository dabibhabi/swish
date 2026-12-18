---
name: obsidian-dark-diagrams
description: Dark-mode TikZJax, pgfplots and Mermaid diagrams for Obsidian: near-black fill, near-white text, bright colours that each carry meaning. Tested preamble, math-plot and data-structure patterns, and a real-engine preview.
---

# Dark diagrams for Obsidian (TikZJax + Mermaid)

## Look
Near-black fill, near-white text, bright coloured lines and outlines. **Every colour must mean something** in that diagram. Write the meanings as a `%` comment on the first line inside the picture, and add a legend or labels when two or more colours appear. 3D objects are the exception: use shaded surfaces with light-on-dark edges and say so.

> **Never use pure black or pure white** (`black`, `white`, `#000000`, `#FFFFFF`) in a TikZ block. The obsidian-tikzjax setting "Invert dark colors in dark mode" (on by default) rewrites exact `#000`/`black` to the text colour, which turns fills light grey, and exact `#fff`/`white` to the page background, which makes white borders vanish. Use `nK` = `#0A0A0A` for fills and `nW` = `#FAFAFA` for white.

### General meanings (math, plots, flows)
| Colour | Meaning |
|---|---|
| White | axes, labels, neutral structure, plain arrows |
| Blue | the given or main function / object (e.g. the density $f$) |
| Green | result, inverse, valid, correct (e.g. the CDF $F$, an answer curve) |
| Yellow | key point, answer, the thing to notice; **probability as shaded area** |
| Red | constraint, asymptote, error, excluded; **where a density is zero** |
| Orange | change, parameter you choose or fix ($p$, $t$) |
| Magenta | transformed or derived version (e.g. the density of $Y=2X$) |
| Lavender | auxiliary construction ($y=x$, an approximating rectangle, a reference line, a proof region) |

### Data-structure meanings (trees, lists, pages, pointers)
| Colour | Meaning |
|---|---|
| White | node / cell structure, labels |
| Lavender | pointers (solid), sibling links and page boundaries (dashed) |
| Blue | node visited / currently examined |
| Yellow | searched or inserted key, the path taken |
| Magenta | key or node that moves between levels (promoted, demoted, rotation pivot) |
| Green | newly allocated or merged result node; the healthy case |
| Red | deleted key, removed pointer or separator, the pathological case |
| Orange | overflow/underflow trigger (full node), expensive step (cross-page pointer), erase unit |

Map the book's grey or bold highlighting onto these meanings instead of copying it. Add the chapter's colour key to its Index note.

## TikZ block format
A ```tikz fence containing `\begin{document}` … `\end{document}`. TikZ is preloaded; load extras with `\usepackage`. No `physics`. **amsmath is not loaded**, so `\text{}`, `\binom`, `\dfrac`, `\tfrac` and `\operatorname` fail: use `\mathrm{}`, `{n \choose k}` and `\frac`. Start the document with `\color{nW}` so default text and strokes are near-white.

## Preamble (tested)
```
\usepackage{pgfplots}
\pgfplotsset{compat=1.16}
\usetikzlibrary{arrows.meta,positioning,calc}
\definecolor{nW}{HTML}{FAFAFA}
\definecolor{nK}{HTML}{0A0A0A}
\definecolor{nY}{HTML}{FFE600}
\definecolor{nB}{HTML}{3DA5FF}
\definecolor{nG}{HTML}{39FF7A}
\definecolor{nR}{HTML}{FF4D5E}
\definecolor{nM}{HTML}{FF4DEB}
\definecolor{nL}{HTML}{C3A6FF}
\definecolor{nO}{HTML}{FF9A1F}
\tikzset{
  node/.style={draw=nW, fill=nK, text=nW, thick, rounded corners=2pt, inner sep=4pt, align=center},
  given/.style={node, draw=nB}, result/.style={node, draw=nG}, key/.style={node, draw=nY},
  bad/.style={node, draw=nR}, warn/.style={node, draw=nO}, derived/.style={node, draw=nM}, aux/.style={node, draw=nL},
  circ/.style={circle, draw=nW, fill=nK, text=nW, thick, minimum size=8mm, font=\small},
  flow/.style={-{Stealth[length=2.5mm]}, thick, draw=nW},
  ptr/.style={-{Stealth[length=2mm]}, thick, draw=nL},
  sib/.style={-{Stealth[length=2mm]}, thick, dashed, draw=nL}
}
\pgfplotsset{dark/.style={axis lines=middle, axis line style={nW, thick}, tick label style={nW}, every axis label/.append style={nW},
  grid=major, grid style={nW!22!nK}, legend style={fill=nK, draw=nW, text=nW}, axis background/.style={fill=nK}}}
```

## Math plot patterns (tested)
**Probability as area** (shade first, then draw the curve on top):
```
\begin{document}
\color{nW}
\begin{tikzpicture}
\begin{axis}[dark, xmin=-0.3, xmax=2.4, ymin=0, ymax=1.12, width=11cm, height=6.5cm, xlabel=$x$,
  legend style={at={(1.03,1)}, anchor=north west, font=\small}]
\addplot[fill=nY, fill opacity=0.35, draw=none, area legend, domain=1:2, samples=40] {3/8*(4*x-2*x^2)} \closedcycle;
\addlegendentry{$P\{X>1\}=\frac12$}
\addplot[nB, very thick, domain=0:2, samples=100] {3/8*(4*x-2*x^2)};
\addlegendentry{$f(x)$}
\addplot[nG, very thick, domain=0:2, samples=100] {3/8*(2*x^2-2*x^3/3)};
\addlegendentry{$F(x)$}
\addplot[nY, only marks, mark=*, mark size=2.5pt] coordinates {(1,0.5)};
\end{axis}
\end{tikzpicture}
\end{document}
```
- `\closedcycle` + `fill opacity` shades without the `fillbetween` library.
- `area legend` makes the legend swatch a filled box.
- Put legends **outside** the data (`at={(1.03,1)}, anchor=north west`).
- Mark where the density is zero with a **red** segment on the axis, and mark a jump with a **lavender** dashed reference line.
- When a label must sit outside the axis box, add `clip=false`.
- For `axis lines=left`, or when labels collide with data, place them explicitly:
  `every axis x label/.style={at={(axis description cs:0.5,-0.14)}, anchor=north, text=nW}` and
  `every axis y label/.style={at={(axis description cs:-0.02,1.03)}, anchor=south west, text=nW}`.
- **The geometry must match the formula it illustrates.** If a picture shows $\varepsilon f(a)$, centre the window at $a$ and draw the rectangle at height $f(a)$; compute tick positions from the same numbers as the note.

**Proof pictures** (e.g. interchanging the order of integration): shade the region in lavender with `fill opacity=0.18`, draw one horizontal slice in orange (fix $y$) and one vertical slice in green (fix $x$), and label each with its inner integral.

## Data-structure node macros (tested)
Add after the preamble when drawing B-Tree-style pages. Keys are `key/highlight/textcolour` triples; `none` means no highlight and `~` means an empty slot. Each macro defines `NAME-top`; `\bnode` also defines pointer anchors `NAME-p1`…`NAME-p4`, and `\bleaf` defines `NAME-l`/`NAME-r` for sibling links.

```
\newcommand{\bnode}[5]{% name, (x,y) top-left, border colour, keys, pointer list e.g. {1,2,3}
\begin{scope}[shift={#2}]
\foreach \k/\c/\t [count=\i] in {#4}{%
  \draw[nW, thick, fill=nK] ({(\i-1)*0.9},0) rectangle ({\i*0.9},-0.55);
  \draw[draw=\c, thick] ({(\i-1)*0.9+0.06},-0.06) rectangle ({\i*0.9-0.06},-0.49);
  \node[text=\t, font=\small] at ({(\i-0.5)*0.9},-0.275) {$\k$};}
\foreach \i in {1,...,4}{\draw[nW, thick] ({(\i-1)*0.675},-0.55) rectangle ({\i*0.675},-1.1);}
\foreach \i in {#5}{\fill[nL] ({(\i-0.5)*0.675},-0.825) circle (2.2pt);
  \coordinate (#1-p\i) at ({(\i-0.5)*0.675},-0.825);}
\draw[#3, very thick] (0,0) rectangle (2.7,-1.1);
\coordinate (#1-top) at (1.35,0);
\end{scope}}
\newcommand{\bleaf}[4]{% name, (x,y), border colour, keys
\begin{scope}[shift={#2}]
\foreach \k/\c/\t [count=\i] in {#4}{%
  \draw[nW, thick, fill=nK] ({(\i-1)*0.9},0) rectangle ({\i*0.9},-0.55);
  \draw[draw=\c, thick] ({(\i-1)*0.9+0.06},-0.06) rectangle ({\i*0.9-0.06},-0.49);
  \node[text=\t, font=\small] at ({(\i-0.5)*0.9},-0.275) {$\k$};}
\draw[#3, very thick] (0,0) rectangle (2.7,-0.55);
\coordinate (#1-top) at (1.35,0); \coordinate (#1-l) at (0,-0.275); \coordinate (#1-r) at (2.7,-0.275);
\end{scope}}
```

Usage (leaf split, insert 11, N = 3):
```
\bnode{Q}{(7.6,0)}{nW}{13/nM/nM, 18/none/nW, ~/none/nW}{1,2,3}
\bleaf{B}{(5.9,-2.2)}{nW}{10/none/nW, 11/nY/nY, ~/none/nW}
\bleaf{C}{(9.0,-2.2)}{nG}{13/none/nW, 15/none/nW, ~/none/nW}
\draw[ptr] (Q-p1) -- ++(0,-0.45) -| (B-top);
\draw[ptr] (Q-p2) -- ++(0,-0.45) -| (C-top);
\draw[sib] (B-r) -- (C-l);
```
Draw before and after side by side with a near-white `flow` arrow between them, and add one coloured caption line under each half saying what changed.

## Mermaid (algorithms, decision flows)
Obsidian renders Mermaid natively, and the TikZJax colour rewrite does not touch it. Use the same palette with `classDef`:
```
classDef given  fill:#0A0A0A,stroke:#3DA5FF,color:#FAFAFA,stroke-width:2px
classDef result fill:#0A0A0A,stroke:#39FF7A,color:#FAFAFA,stroke-width:2px
classDef warn   fill:#0A0A0A,stroke:#FF9A1F,color:#FAFAFA,stroke-width:2px
classDef moved  fill:#0A0A0A,stroke:#FF4DEB,color:#FAFAFA,stroke-width:2px
classDef key    fill:#0A0A0A,stroke:#FFE600,color:#FAFAFA,stroke-width:2px
classDef bad    fill:#0A0A0A,stroke:#FF4D5E,color:#FAFAFA,stroke-width:2px
classDef default fill:#0A0A0A,stroke:#FAFAFA,color:#FAFAFA
linkStyle default stroke:#C3A6FF
```
Attach a class with `A["text"]:::given`. Quote labels that contain punctuation. Check syntax with `mmdc -i x.mmd -o x.png -b black -t dark`. Trace every branch of a flowchart against the algorithm, including edge cases such as the root being the node that splits.

## Gotchas
- No pure black or pure white anywhere outside `%` comments (see the warning above). Grep each block for `black|white|FFFFFF|000000|\\text\{|\\binom` before delivering.
- Mixing with white gives white: dim grids with `nW!22!nK`, not `nW!22`.
- Don't name a `\foreach` variable after an existing macro (`\tag`, `\label`…); use `\tg`, `\lb`.
- Trees drawn with `child` can leave a large empty margin; end with `\pgfresetboundingbox \path (x1,y1) rectangle (x2,y2);`.
- Orthogonal pointer routes (`-- ++(0,-d) -|`) cross when they share one drop height; give the outer pointers a shorter drop than the inner ones.
- Wide figures: `[scale=0.85, every node/.style={transform shape}]`.
- Keep colour use consistent with the chapter's colour key.
- Do NOT add the CSS snippet `.theme-dark .block-language-tikz svg { filter: invert(1) ... }`: it would invert these colours.
- pgfplots trig uses degrees. Use `\pgfplotsset{compat=1.9}` if a plot fails to render.
- `\pagecolor{black}` is for test renders only, never in the delivered block.

## Always compile and look before delivering
**1. pdflatex contact sheet (every block).** Build `\documentclass[border=6pt]{standalone}`, then the block's preamble, then `\begin{document}\pagecolor{black}` and the body. Run `pdflatex`, then `pdftoppm -png -r 80 -singlefile`. Paste all PNGs onto one contact sheet and **look at it**. Check for:
- clipped or overlapping labels;
- dark-on-dark text;
- crossing pointers;
- wasted space;
- a grid brighter than the data;
- colours that don't match the legend comment;
- geometry that doesn't match the formula it labels.

**2. Real-engine preview** for blocks with pgfplots, transparency, legends, or anything that looked off in Obsidian. This renders with the user's actual TikZJax engine and fonts and applies the plugin's dark-mode rewrite:
- Copy `main.js` and `styles.css` from `.obsidian/plugins/obsidian-tikzjax/` into a folder.
- Save the script below as `tikzjax_preview.js`. Playwright with Chromium must be installed.
- Run `node tikzjax_preview.js <that folder> block.tikz out.png`, then look at `out.png`. It must print `rewritten to currentColor/background: 0`.

```javascript
const http = require('http'), fs = require('fs'), path = require('path');
const { chromium } = require('playwright');
const [pluginDir, blockPath, outPng] = process.argv.slice(2);
const main = fs.readFileSync(path.join(pluginDir, 'main.js'), 'utf8');
const start = main.indexOf('tikzjax_default = `') + 'tikzjax_default = `'.length;
let end = start; while (true) { end = main.indexOf('`', end); if (main[end - 1] !== '\\') break; end++; }
const engine = eval('`' + main.slice(start, end) + '`');            // the plugin's embedded TeX engine
const css = fs.readFileSync(path.join(pluginDir, 'styles.css'));      // embeds the math fonts
const src = fs.readFileSync(blockPath, 'utf8').split('\n').map(l => l.trim()).filter(Boolean).join('\n');
const page = `<html><head><link rel="stylesheet" href="/s.css"></head><body class="theme-dark"
 style="background:#0d1117;color:#c9d1d9;--background-primary:#0d1117"><div class="markdown-rendered">
 <div class="block-language-tikz" id="host"></div></div></body></html>`;
const server = http.createServer((q, r) => {                          // http, not about:blank: it needs IndexedDB
  if (q.url === '/s.css') { r.setHeader('content-type', 'text/css'); return r.end(css); }
  if (q.url === '/e.js') { r.setHeader('content-type', 'text/javascript'); return r.end(engine); }
  r.setHeader('content-type', 'text/html'); r.end(page);
}).listen(0, async () => {
  const b = await chromium.launch(), p = await b.newPage();
  await p.goto(`http://localhost:${server.address().port}/`);
  await p.evaluate(s => { const sc = document.createElement('script'); sc.type = 'text/tikz';
    sc.textContent = s; document.getElementById('host').appendChild(sc); }, src);
  await p.addScriptTag({ url: '/e.js' });
  try { await p.waitForFunction(() => { const s = document.querySelector('#host svg');
          return s && !s.outerHTML.includes('#3498db'); }, null, { timeout: 180000 }); }   // skip the spinner
  catch (e) { console.log('NO SVG (TeX error?)'); await b.close(); server.close(); process.exit(1); }
  await p.evaluate(() => { const s = document.querySelector('#host svg');                // plugin's dark-mode rewrite
    s.outerHTML = s.outerHTML.replaceAll(/("#000"|"black")/g, '"currentColor"').replaceAll(/("#fff"|"white")/g, '"var(--background-primary)"'); });
  await (await p.$('#host svg')).screenshot({ path: outPng });
  const svg = await p.$eval('#host svg', e => e.outerHTML), cnt = {};
  for (const m of svg.matchAll(/(fill|stroke)="([^"]+)"/g)) cnt[m[2]] = (cnt[m[2]] || 0) + 1;
  console.log('colours:', JSON.stringify(cnt));
  // a drawn shape is broken if its COMPUTED fill/stroke resolves to the text colour (was #000) or page background (was #fff)
  const bad = await p.evaluate(() => {
    const probe = document.createElement('div'); document.body.appendChild(probe);
    probe.style.color = getComputedStyle(document.body).color; const txt = getComputedStyle(probe).color;
    probe.style.color = getComputedStyle(document.body).getPropertyValue('--background-primary').trim(); const bg = getComputedStyle(probe).color;
    let n = 0;
    for (const el of document.querySelectorAll('#host svg path, #host svg rect, #host svg circle, #host svg ellipse, #host svg line, #host svg polygon, #host svg polyline, #host svg text, #host svg use')) {
      const cs = getComputedStyle(el);
      for (const v of [cs.fill, cs.stroke]) if (v === txt || v === bg) { n++; break; }
    }
    return n; });
  console.log('rewritten to currentColor/background:', bad);
  await b.close(); server.close();
});
```
The count uses each shape's **computed** colour, so pgfplots' legend wrapper groups (rewritten, but overridden by their children) don't count. A non-zero count means a real shape would turn grey or vanish.
Without the plugin's `styles.css`, glyphs come out garbled (`0:5`, `P f X > 1g`). That is a missing-font artefact, not a diagram bug.

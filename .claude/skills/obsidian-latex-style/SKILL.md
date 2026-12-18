---
name: obsidian-latex-style
description: Rules for LaTeX in Obsidian notes: aligned step-by-step derivations, proofs and state traces with a reason on every line, boxed key results, math inside callouts and tables, and what does and does not render.
---

# LaTeX in Obsidian

## Delimiters
- Inline `$...$`, display `$$...$$` (own lines for long ones).
- Never use `$` for money. Write "dollars".

## Step-by-step derivations
Use `aligned`, one relation per line, the reason in `\text{}` after `&&`, aligned on `&=` (or `&\to`, `&\approx`):

```
$$\begin{aligned}
C\int_0^2 (4x-2x^2)\,dx &= 1 && \text{every density integrates to }1\\
C\left[2x^2-\frac{2x^3}{3}\right]_{x=0}^{x=2} &= 1 && \text{antiderivative}\\
\frac{8C}{3} &= 1 && \text{evaluate at }2\text{ and }0\\
C &= \frac38 && \text{solve}
\end{aligned}$$
```

Rules:
- **Every line gets a reason**, and the reason names the exact rule plus any extra fact used: "(1.1); endpoints have probability $0$", "$f=0$ for $x<0$", "product rule + FTC", "interchange the order of integration".
- Don't skip a line the textbook shows. Add a line when a step combines two moves.
- Evaluation bars: `\Big|_{a}^{b}` or `\left[\,\cdot\,\right]_{a}^{b}`.
- Piecewise definitions: `f(x)=\begin{cases}\dots & 0<x<2\\ 0 & \text{otherwise}\end{cases}`.
- Use `\\[4pt]` to separate parts (a), (b) inside one aligned block.

The same pattern works for:
- **Proofs:** end the last line with `\qquad\blacksquare`.
- **Logic and semantics:** `\sigma, i &\models \square\phi \text{ iff } \forall j\ge i:\ \sigma,j\models\phi`, one clause per line.
- **State transitions (CS):** `[10,13,15]+11 &\to [10,11,13,15] && 4>N=3\Rightarrow\text{overflow}`.
- **Complexity:** `\log_{101}(4\times10^{9}) &\approx 4.79 && \text{change of base}`.

## Math inside callouts
Every line of a callout, including each line of a `$$` block and of a code fence, starts with `> `:

```
> $$\begin{aligned}
> a &= b && \text{reason}\\
> c &= d && \text{reason}
> \end{aligned}$$
```

## Math inside Markdown tables
- A `|` inside `$...$` in a table row **breaks the table**. Use `\mid` (separator), `\lvert x\rvert` (absolute value), `\lVert x\rVert` (norm).
- Keep table math short; move long formulas to a display block under the table.

## Emphasis in math
- `==highlight==` does NOT render inside math. Use `\boxed{...}` for the key result.
- Bold in math: `\mathbf{}` for vectors, `\boldsymbol{}` for Greek.
- Colour is not reliable in Obsidian math; use boxes and structure.

## Supported / unsupported in Obsidian math (MathJax)
- Works: `aligned`, `cases`, `array`, `pmatrix`/`bmatrix`, `\underbrace`, `\boxed`, `\xrightarrow`, `\mathcal`, `\mathbb`, `\operatorname`, `\binom`, `\dfrac`, `\tfrac`, `\lceil\rceil`, `\lfloor\rfloor`, `\Big|`, `\blacksquare`, and `\tag{1.1}` on a single display equation.
- These are fine in note math but **fail inside TikZ blocks** (no amsmath there): `\text`, `\binom`, `\dfrac`, `\tfrac`, `\operatorname`. See `obsidian-dark-diagrams`.
- Avoid: the `physics` package, `\newcommand` across notes, `\tag` inside `aligned` (put it on the outer line).
- Use `\text{...}` for words, and `\;` or `\quad` for spacing.
- Use `\ne`, `\le`, `\ge`, `\iff`, `\implies` rather than the Unicode forms.
- Code identifiers belong in backticks, not math (`bisect_right`, not $bisect\_right$).

## Conventions
- Name every symbol the first time it appears.
- Put conditions next to formulas: $f(x)=a^x$ with $a>0,\ a\ne1$; $K_{i-1}\le K_s<K_i$ with $K_0=-\infty$; $E[Y]=\int_0^\infty P\{Y>y\}\,dy$ for $Y\ge0$.
- Probability braces: `P\{X\in B\}` (escape the braces).
- Number tagged formulas in tables, not with `\tag`, except when echoing the book's own equation numbers.

## Check before saving
- Balanced `$` and `$$` outside code blocks.
- No `==` inside `$$`.
- No `|` inside math in a table row.
- Every aligned line ends with `\\` except the last, and every line has a reason.
- In callouts, no `$$` line or code-fence line is missing its `> ` prefix.

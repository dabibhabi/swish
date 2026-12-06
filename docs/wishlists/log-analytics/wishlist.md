---
status: wishlist (an idea, nothing here is built or scheduled)
written: 2026-11-27
effort: M (1-2 weeks for one person)
owner: owner
---

# Wishlist: log analytics (run history for Swish)

> *AI-assisted draft (Claude), 2026-11-27. Check the facts before you build on them.*

## In plain words
Every launch of Swish becomes rows in a small database. You can ask "is this commit slower than the last one?",
"which channel is getting noisy?" and "what causes the hitch every few hundred metres?", and get a number, not a feeling.

## What it needs
| Piece | Idea | Builds on |
|---|---|---|
| JSONL sink | one more `ILogFactory` writing one JSON object per line, with run id, commit, build type | [`src/utils/log/`](../../../src/utils/log/) |
| ETL | extract `.jsonl` + telemetry, transform to typed rows, load into DuckDB | `utils/telemetry`, `GpuProfiler` |
| Statistics | percentiles, bootstrap CI, control charts, FFT of frame time | see the math below |
| Dashboard | per-run charts, commit comparison, warning heatmap | [`motion.csv`](motion.csv) |

## Pipeline diagram (TikZ, compile with `pdflatex`)

```latex
\documentclass[tikz,border=6pt]{standalone}
\usetikzlibrary{arrows.meta,positioning}
\begin{document}
\begin{tikzpicture}[
  box/.style={draw, rounded corners=2pt, minimum width=2.4cm, minimum height=0.9cm, font=\small, align=center},
  srcbox/.style={box, fill=blue!8},
  etlbox/.style={box, fill=green!10},
  outbox/.style={box, fill=orange!12},
  flow/.style={-{Stealth[length=2.2mm]}, thick}
]
  \node[srcbox] (log)  {Swish\\LogManager};
  \node[srcbox, below=0.8cm of log] (tel) {Telemetry\\+ GpuProfiler};
  \node[etlbox, right=1.4cm of log] (jsonl) {JSONL\\sink};
  \node[etlbox, right=1.4cm of jsonl] (xform) {Parse and\\type rows};
  \node[etlbox, right=1.4cm of xform] (db) {DuckDB\\(runs, logs,\\pass\_timings)};
  \node[outbox, above right=0.6cm and 1.4cm of db] (stats) {Statistics};
  \node[outbox, below right=0.6cm and 1.4cm of db] (dash) {Dashboard};
  \draw[flow] (log) -- (jsonl);
  \draw[flow] (jsonl) -- (xform);
  \draw[flow] (tel.east) -| (xform);
  \draw[flow] (xform) -- (db);
  \draw[flow] (db) -- (stats);
  \draw[flow] (db) -- (dash);
\end{tikzpicture}
\end{document}
```

## The math

**Percentile** of frame times $x_1,\dots,x_n$ sorted ascending (linear interpolation):

$$Q(p) = x_{\lfloor h \rfloor} + (h - \lfloor h \rfloor)\,\bigl(x_{\lfloor h \rfloor + 1} - x_{\lfloor h \rfloor}\bigr), \qquad h = (n-1)p + 1$$

**Is this commit slower?** Bootstrap the difference of the 95th percentiles between commit $A$ and commit $B$.
Resample each run's per-run summaries (not raw frames, which are autocorrelated) $B$ times, and take the interval:

$$\Delta^{*}_b = Q^{*}_{B,b}(0.95) - Q^{*}_{A,b}(0.95), \qquad \text{CI}_{95\%} = \bigl[\Delta^{*}_{(0.025B)},\ \Delta^{*}_{(0.975B)}\bigr]$$

If the interval excludes $0$, flag a regression (the `regression_flag` row in the motion table).

**Slow drift in a per-run metric** (EWMA control chart, smoothing $\lambda$):

$$z_t = \lambda x_t + (1-\lambda) z_{t-1}, \qquad \text{alarm if } |z_t - \mu_0| > L\,\sigma_0\sqrt{\tfrac{\lambda}{2-\lambda}}$$

**Warnings per minute** as a Poisson rate $\lambda$; with a $\text{Gamma}(\alpha,\beta)$ prior it stays sensible after only a few runs:

$$\lambda \mid k \text{ warnings in } T \text{ min} \;\sim\; \text{Gamma}(\alpha + k,\ \beta + T)$$

**Periodic hitches** (for example chunk streaming): the power spectrum of frame time; a peak at frequency $f$ means a hitch every $1/f$ seconds.

$$P(f) = \Bigl|\sum_{t=0}^{N-1} x_t\, e^{-2\pi i f t / N}\Bigr|^2$$

## Motion design for the dashboard
Keyframes live in [`motion.csv`](motion.csv) so a script (or a designer) can read them. Columns:
`id, t_ms, duration_ms, element, property, from, to, easing, note`.

| id | t (ms) | dur (ms) | element | property | from → to | easing |
|---|---|---|---|---|---|---|
| 1 | 0 | 400 | `run_picker` | opacity | 0 → 1 | ease-out-cubic |
| 2 | 0 | 600 | `frame_time_chart` | path progress | 0 → 1 | ease-in-out-cubic |
| 6-7 | 1200 | 250/700 | `regression_flag` | opacity, pulse | 0 → 1, 1 → 1.25 | linear, sine |

(The table shows 3 of the 9 rows; the CSV is the source of truth.)

## Choices for you
1. **Smallest first step (1 day):** the JSONL sink and a run id. Nothing else.
2. **Then (1-2 days):** a 30-line Python script loading one run into DuckDB and three SQL queries you care about.
3. **Later:** bootstrap CI, EWMA alarm, FFT, and the dashboard.

**Risks:** info lines reach the file only on a clean exit (flush the JSONL sink on every line); parsing numbers out of
free text breaks when a message is reworded (use structured fields).

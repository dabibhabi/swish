# Project Ambition: the deep-dive PDF

> Largely AI-generated (Claude), 2026-11-27. Back to the [project ambition index](../README.md).

**[project-ambition-deep-dive.pdf](project-ambition-deep-dive.pdf)**: 27 pages, textbook style. One chapter per
topic, with the claims labelled fact, reported or guess; theorems with proofs; twelve figures; six code
listings; 38 references.

| Chapter | Main result |
|---|---|
| 2 Traffic | The equilibrium gap of the car-following model, so about 33 cars fill a bubble |
| 3 Police | A slower pursuer intercepts if and only if it starts inside a cone ahead of the player |
| 4 Chases | Apparent speed at the frame edge and bottom: why a low wide camera feels fast |
| 5 Rain | The steady water film on a draining lane; depth comes from the shape of the road |
| 6 Frame budget | A simpler model is invisible beyond distance = error x focal length |
| 7 Reviews and synthesis | Lessons, and one table of first slices |

## Rebuild

```sh
python3 make_diagrams.py     # needs cairosvg; writes diagrams/*.dat and the two SVG-based PDFs
mmdc -i diagrams/police.mmd -o diagrams/police.pdf     # and cutaway, water
pdflatex main.tex            # three times
```

`make_diagrams.py` re-runs the water strip model and the pursuit simulation that the figures plot.
The shorter picture versions are the five dark PDFs next to each topic page.

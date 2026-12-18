#!/usr/bin/env python3
"""Build one dark PDF from a track's tiny-steps companions (pandoc + xelatex).

Usage: python3 tools/docs/steps_pdf.py <steps dir> <out.pdf> <title>
Pages are ordered by their number (S6 < S10, B1 < B9, 01 < 09).
"""
import pathlib, re, subprocess, sys, tempfile

HEADER = r"""
\usepackage{xcolor}
\definecolor{bg}{HTML}{0D0D0D}\definecolor{fg}{HTML}{EDEDED}\definecolor{acc}{HTML}{6CB6FF}
\usepackage{eso-pic}\AddToShipoutPictureBG{\color{bg}\rule{\paperwidth}{\paperheight}}
\makeatletter\renewcommand{\normalcolor}{\color{fg}}\makeatother
\AtBeginDocument{\color{fg}\hypersetup{colorlinks=true,linkcolor=acc,urlcolor=acc}}
\setmonofont{Menlo}[Scale=0.85]
\usepackage{fvextra}
\DefineVerbatimEnvironment{Highlighting}{Verbatim}{breaklines,commandchars=\\\{\}}
\renewenvironment{quote}{\begin{list}{}{\leftmargin=1.2em\rightmargin=0pt}\item\relax\color{fg!80}}{\end{list}}
"""


def page_key(p):
    m = re.search(r"(\d+)", p.stem)
    return int(m.group(1)) if m else 0


def clean(md):
    md = re.sub(r"\[\[[^\]|]*\|([^\]]*)\]\]", r"\1", md)  # [[target|label]] -> label
    md = re.sub(r"\[\[(?:[^\]#]*#)?([^\]]*)\]\]", r"\1", md)  # [[target#Heading]] -> Heading
    md = re.sub(r"^(>\s*)\[!(\w+)\][-+]?\s*", lambda m: f"{m.group(1)}**{m.group(2).capitalize()}.** ", md, flags=re.M)
    md = re.sub(r"\]\((?!https?:)[^)]*\)", "]", md)  # local links lose their target in print
    return md


def main(src, out, title):
    pages = sorted(pathlib.Path(src).glob("*-steps.md"), key=page_key)
    assert pages, f"no *-steps.md in {src}"
    body = "\n\n\\newpage\n\n".join(clean(p.read_text()) for p in pages)
    with tempfile.TemporaryDirectory() as d:
        md, hdr = pathlib.Path(d, "all.md"), pathlib.Path(d, "h.tex")
        md.write_text(body)
        hdr.write_text(HEADER)
        subprocess.run(["pandoc", str(md), "-o", out, "--pdf-engine=xelatex", "--toc", "--toc-depth=2",
                        "--syntax-highlighting=breezedark", "-H", str(hdr), "-M", f"title={title}",
                        "-V", "geometry:margin=2cm", "-V", "mainfont=Helvetica Neue",
                        "-V", "mathfont=STIX Two Math", "-f", "markdown-implicit_figures"], check=True)
    print(f"{out}: {len(pages)} pages")


if __name__ == "__main__":
    main(*sys.argv[1:4])

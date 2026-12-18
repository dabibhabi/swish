#!/usr/bin/env python3
"""Completeness of a steps companion against its original page.
Every task or section heading (### S6.1, ### B3.2, ## 2.4) must be referenced, and every non-blank code line of the original
page's code blocks (mermaid excluded) must appear in some code block of the companion.
Usage: tools/docs/check_coverage.py original.md steps.md"""
import re, sys, pathlib

TASK = re.compile(r"^#{2,3}\s+([A-Z]?\d+\.\d+)\b", re.M)


def code_lines(text):
    out = []
    for lang, body in re.findall(r"^```(\w*)\n(.*?)^```", text, re.S | re.M):
        if lang != "mermaid":
            out += [l.strip() for l in body.split("\n") if l.strip()]
    return out


def main(orig, steps):
    o, s = pathlib.Path(orig).read_text(), pathlib.Path(steps).read_text()
    probs = [f"task {t} not referenced" for t in TASK.findall(o) if f"[{t}]" not in s]
    have = set(code_lines(s))
    probs += [f"code line missing: {l}" for l in dict.fromkeys(code_lines(o)) if l not in have]
    total = len(set(code_lines(o)))
    print(f"{steps}: {len(TASK.findall(o))} tasks, {total} code lines, {len(probs)} problems")
    for p in probs:
        print("  " + p)
    return len(probs)


if __name__ == "__main__":
    sys.exit(1 if main(*sys.argv[1:3]) else 0)

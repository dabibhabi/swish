#!/usr/bin/env python3
"""Voice checks for a tiny-steps page: repeated prose sentences (not code or instructions), banned words, dashes, steps without "You should see".

Usage: python3 tools/docs/check_voice.py <steps.md> [...]   (exit 1 on any problem)
"""
import collections, re, sys

BANNED = re.compile(r"\b(simply|just|obviously|trivially|clearly)\b|[–—]")
LABEL = re.compile(r"^\*\*(Why this step|Where|You should see|If not)\.\*\*\s*")


def problems(path):
    text = open(path).read()
    prose = re.sub(r"```.*?```", "", text, flags=re.S)  # code is payload, not voice
    out = [f"banned word or dash: {m.group(0)!r}" for m in BANNED.finditer(prose)]
    lines = [LABEL.sub("", l.lstrip("> ").strip()) for l in prose.splitlines()]
    sents = re.findall(r"[^.!?]{20,}[.!?]", " ".join(l for l in lines if l and not l.startswith(("#", "<!--", "|", "- ["))))
    for s, n in collections.Counter(x.strip() for x in sents).items():
        if n > 2 and not re.search(r"`|/|lines? (is|are) new|What to check", s):  # instructions repeat by design
            out.append(f"repeated {n}x: {s[:70]}")
    for step in re.split(r"\n### Step ", text)[1:]:
        if "You should see" not in step and "What to check" not in step:  # app-only steps predict instead
            out.append(f"no 'You should see': Step {step.split(':')[0]}")
    return out


if __name__ == "__main__":
    bad = 0
    for p in sys.argv[1:]:
        found = problems(p)
        bad += len(found)
        print(f"{p}: {len(found)} voice problems")
        for f in found:
            print("  " + f)
    sys.exit(1 if bad else 0)

#!/usr/bin/env python3
"""Check S6-S8 pages: every code block is a verbatim contiguous copy of git show <hash>:<path>.
Also: glossary links resolve, images exist, no em/en dashes in prose. Usage: tools/docs/check_blocks.py page.md ..."""
import re, subprocess, sys, pathlib

# Any worktree of this repo can `git show` the side-branch commits.
REPO = str(pathlib.Path(__file__).resolve().parents[2])
VAULT = pathlib.Path(REPO) / "workbook"
# src: block is a contiguous copy (@disk reads the working tree). grow: block lines appear in the file in order (a partial step).
SRC = re.compile(r"^<!-- (src|grow): (\S+)@([0-9a-f]{7,40}|disk) -->\s*$")
# run: a command, out: pasted real output, math: a check-it snippet run by derivation-checker.
FREE = re.compile(r"^<!-- (run|out|math) -->\s*$")
_cache = {}


def show(h, p):
    if h == "disk":  # uncommitted source, e.g. workbook/renderer-build/vk/solution
        f = pathlib.Path(REPO) / p
        return f.read_text().split("\n") if f.exists() else None
    if (h, p) not in _cache:
        r = subprocess.run(["git", "-C", REPO, "show", f"{h}:{p}"], capture_output=True, text=True)
        _cache[(h, p)] = r.stdout.split("\n") if r.returncode == 0 else None
    return _cache[(h, p)]


def contiguous(block, lines):
    n = len(block)
    return any(lines[i:i + n] == block for i in range(len(lines) - n + 1))


def ordered(block, lines):
    it = iter(lines)
    return all(any(b == l for l in it) for b in block if b.strip())


def headings():
    g = (VAULT / "renderer-build/GLOSSARY.md").read_text().split("\n")
    return {l.lstrip("#").strip() for l in g if l.startswith("#")}


def check(md):
    probs, blocks = [], 0
    text = pathlib.Path(md).read_text()
    lines = text.split("\n")
    heads = headings()
    i, prose = 0, []
    while i < len(lines):
        l = lines[i]
        if l.startswith("```"):
            lang = l[3:].strip()
            j = i + 1
            while j < len(lines) and not lines[j].startswith("```"):
                j += 1
            body = lines[i + 1:j]
            m = SRC.match(lines[i - 1]) if i else None
            if lang == "mermaid" or (i and FREE.match(lines[i - 1])):
                pass
            elif not m:
                probs.append(f"{md}:{i+1}: code block without <!-- src/grow/run/out/math --> line above")
            else:
                blocks += 1
                kind, path, h = m.groups()
                src = show(h, path)
                fits = contiguous if kind == "src" else ordered
                if src is None:
                    probs.append(f"{md}:{i+1}: git show {h}:{path} failed")
                elif not body or not fits(body, src):
                    probs.append(f"{md}:{i+1}: {kind} block does not match {path}@{h}")
            i = j + 1
            continue
        prose.append((i + 1, l))
        i += 1
    for n, l in prose:
        if "—" in l or "–" in l:
            probs.append(f"{md}:{n}: em/en dash in prose")
        for t in re.findall(r"\[\[renderer-build/GLOSSARY#([^\]|]+)", l):
            if t.replace("\\", "").strip() not in heads:
                probs.append(f"{md}:{n}: glossary heading missing: {t}")
        for img in re.findall(r"!\[[^\]]*\]\((img/[^)]+)\)", l):
            if not (pathlib.Path(md).parent / img).exists():
                probs.append(f"{md}:{n}: image missing: {img}")
    return probs, blocks


if __name__ == "__main__":
    total = []
    for md in sys.argv[1:]:
        p, b = check(md)
        print(f"{md}: {b} code blocks checked, {len(p)} problems")
        total += p
    for p in total:
        print("  " + p)
    print(f"TOTAL problems: {len(total)}")
    sys.exit(1 if total else 0)

#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The batterycheck contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Does the place where a global is declared matter for a near miss?

  .work/venv/bin/python tools/vc5/declorder.py 0xADDR [--pairs] [--src FILE]

VC5 orders the terms of a sum by when their globals were declared (docs/MATCHING.md). This gives each global of the function in turn a second
name, declared just before the function, so that it counts as the last one declared, and compiles the whole file. --pairs also tries every two
of them, in both orders. It changes nothing in src/. When a line scores better than the first one, move the declaration of that global by hand:
into the function if nothing else uses it, else to just before it, and run tools/check.sh for the functions that move with it.
The score is the one of permute.py: differing rows, cost. (0, 0.0) is a match."""
import argparse
import itertools
import re
import shutil
import subprocess
from multiprocessing import Pool

import objmatch
import permute
import srcfile

ROOT = objmatch.ROOT


def globals_of(src, code):
    """{name: its declaration} for the file-level externs the code uses"""
    out = {}
    for w in dict.fromkeys(re.findall(r"\b[a-zA-Z_]\w*\b", re.sub(r"/\*.*?\*/", "", code, flags=re.S))):
        m = re.search(r"^extern [^\n;()]*\b" + w + r"\b(?:\[[^\n;]*\])*;", src, re.M)
        if m:
            out[w] = m[0]
    return out


def compile_one(job):
    va, name, n, ws, text = job
    d = ROOT / ".work/declorder" / f"{va:#x}" / str(n)
    d.mkdir(parents=True, exist_ok=True)
    srcfile.headers(d)
    (d / "u.c").write_text(text)
    (d / "u.obj").unlink(missing_ok=True)
    subprocess.run([str(ROOT / "tools/vc5/cl.sh"), "/nologo", "/c", "/W3", "/O2", "u.c"], cwd=d, capture_output=True)
    if not (d / "u.obj").exists():
        return ws, None
    names = objmatch.names()
    permute._known.update(names)
    permute._known.update({"zq_" + w: names[w] for w in ws if w in names})
    return ws, permute.score(objmatch.Obj(str(d / "u.obj")), name, va, objmatch.Exe(ROOT / "original/game/Battery.exe"))


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("addr")
    ap.add_argument("--pairs", action="store_true")
    ap.add_argument("--src", help="default: the file of src/ with the function")
    a = ap.parse_args()
    src = open(a.src or srcfile.find(a.addr)).read()
    i, j = permute.span(src, a.addr)
    head = src.index("*/", i) + 2
    code = src[head:j]
    name = re.search(r"(\w+)\(", code)[1]
    decl = globals_of(src, code)

    def text(ws):
        c, d = code, ""
        for w in ws:
            c = re.sub(r"\b" + w + r"\b", "zq_" + w, c)
            d += re.sub(r"\b" + w + r"\b", "zq_" + w, decl[w]) + "\n"
        return src[:i] + d + src[i:head] + c + src[j:]

    sets = [()] + [(w,) for w in decl] + (list(itertools.permutations(decl, 2)) if a.pairs else [])
    jobs = [(int(a.addr, 16), name, n, ws, text(ws)) for n, ws in enumerate(sets)]
    print(f"{name}: {len(decl)} globals, {len(sets)} forms")
    with Pool(6) as pool:
        res = pool.map(compile_one, jobs, chunksize=1)
    base = res[0][1]
    print("now", base)
    bad = [ws for ws, r in res if r is None]
    if bad:
        print(f"{len(bad)} did not compile: {bad[:5]}")
    better = sorted((r[1], r, ws) for ws, r in res if r and base and r[1] < base[1])
    for _, r, ws in better[:15]:
        print(r, "declared last:", ", ".join(ws))
    if not better:
        print("no form is better: the place of the declarations does not matter here")


if __name__ == "__main__":
    main()

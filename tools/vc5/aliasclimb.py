#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The batterycheck contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Which references to a struct go through the local pointer, and which are written out?

    tools/vc5/aliasclimb.py SECONDS 0xADDR[+N] 'A=>B' ['A=>B'...] [START.c]

VC5 keeps `o->x` and `objects[n].x` apart, so a near miss can hang on a few references. This flips
random references between the two spellings, 15 copies to a build, in JOBS processes (default 3),
and keeps what lowers the score of permute.py. +N adds N declarations at the top of the file
(symshift.py). START.c is a function to start from in place of the one in src/, such as an
earlier result. The best one is written to .work/aliasclimb/0xADDR/best.c. Flips only that pair:
read the winner before use.
"""
import os
import random
import re
import sys
import time
from multiprocessing import Pool
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import srcfile, cart  # noqa: E402
import permute as p  # noqa: E402

N = 15


def climb(a):
    seed, limit, addr, pairs, start = a
    p.OUT = p.R / '.work/aliasclimb' / addr / str(seed)
    s = p.Search(addr, srcfile.find(addr).read_text())
    s.head, body = p.cparse.split(start or s.src0)
    words = sorted({w for q in pairs for w in q}, key=len, reverse=True)
    other = {a: b for q in pairs for a, b in (q, q[::-1])}
    # cut the body at every place where one of the spellings stands; declarations of the pointer stay whole
    cut = '|'.join(r'(?<![\w.>&])' + re.escape(w) if w[0].isalnum() else re.escape(w) for w in words)
    parts = re.split('(' + cut + ')', body)
    sites = [n for n, x in enumerate(parts) if x in other]

    def show(state):
        return ''.join(other[x] if n in state else x for n, x in enumerate(parts))

    g = random.Random(seed)
    cur = frozenset()
    first = now = best = (s.place(body), cur)
    if not first[0] or not sites:
        return first[0], first[0], 0, len(sites), s.head + body + '}\n'
    seen, n, idle, end = {cur}, 0, 0, time.time() + limit
    while time.time() < end and best[0][0]:
        new = []
        for _ in range(300):
            c = now[1] ^ frozenset(g.sample(sites, min(len(sites), g.choice((1, 1, 1, 2, 2, 3)))))
            if c not in seen:
                seen.add(c)
                new.append(c)
            if len(new) == N:
                break
        if not new:
            if now is best:
                break
            now = best
            continue
        res = [(r, c) for c, r in zip(new, s.build([show(c) for c in new])) if r]
        n, idle = n + len(res), idle + 1
        if not res:
            continue
        c = min(res, key=lambda q: q[0][1])[1]
        r = s.place(show(c))  # a copy further down can score lower than the function in its own place
        if r and r[1] < best[0][1]:
            best = now = (r, c)
            idle = 0
        elif r and (r[1] <= now[0][1] or g.random() < 0.1):
            now = (r, c)
        if idle % 20 == 19:
            now = best
    return first[0], best[0], n, len(sites), s.head + show(best[1]) + '}\n'


if __name__ == '__main__':
    limit, addr = float(sys.argv[1]), sys.argv[2]
    pairs = [x.split('=>') for x in sys.argv[3:] if '=>' in x]
    files = [x for x in sys.argv[3:] if '=>' not in x]
    start = Path(files[0]).read_text() if files else ''
    jobs = int(os.environ.get('JOBS', 3))
    with Pool(jobs) as pool:
        res = pool.map(climb, [(k, limit, addr, pairs, start) for k in range(jobs)])
    first, best, _, sites, text = min(res, key=lambda q: q[1][1] if q[1] else 1e9)
    if not first:
        sys.exit(f'{addr}: the start does not compile')
    out = p.R / '.work/aliasclimb' / addr / 'best.c'
    out.write_text(text)
    print(f'{addr}: {sites} references, {sum(q[2] for q in res)} forms, rows {first[0]} -> {best[0]}, score {first[1]:.1f} -> {best[1]:.1f}')
    print(out.relative_to(p.R))

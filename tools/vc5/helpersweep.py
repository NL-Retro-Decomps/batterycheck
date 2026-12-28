#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The batterycheck contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Score spellings of an inline helper on every function that calls it.

    tools/vc5/helpersweep.py HELPER SPEC.py [N]

A helper with a slightly wrong spelling can match in most callers and hold the others back, so one
caller says too little. SPEC.py is Python: `h` is the helper as it stands, `v(name, text)` adds a
spelling of the whole helper. N adds N declarations at the top of the file (symshift.py). Prints per
spelling the sum of the rows, the matches it would lose and the callers that change. Runs JOBS
builds at a time (default 4).
"""
import os
import re
import subprocess
import sys
from multiprocessing import Pool
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import srcfile  # noqa: E402
import permute as p  # noqa: E402


def callers(src, helper):
    for m in re.finditer(r'^/\* (0x4[0-9a-f]{5})[: ]', src, re.M):
        f = src[slice(*p.span(src, m[1]))]
        f = f[f.index('*/'):]
        if re.search(rf'\b{helper}\(', f):
            yield m[1], re.search(r'(\w+)\(', f)[1]


def rows(a):
    k, name, text, users = a
    d = p.R / '.work/helpersweep' / str(k)
    d.mkdir(parents=True, exist_ok=True)
    srcfile.headers(d)
    (d / 'u.obj').unlink(missing_ok=True)
    (d / 'u.c').write_text(text)
    subprocess.run([str(p.R / 'tools/vc5/cl.sh'), '/nologo', '/c', '/W3', '/O2', 'u.c'], cwd=d, capture_output=True)
    if not (d / 'u.obj').exists():
        return name, None
    obj, exe = p.objmatch.Obj(str(d / 'u.obj')), p.objmatch.Exe(p.R / 'original/game/Battery.exe')
    return name, {x: (p.score(obj, n, int(x, 16), exe) or (9999,))[0] for x, n in users}


if __name__ == '__main__':
    helper, spec, n = sys.argv[1], sys.argv[2], int(sys.argv[3]) if len(sys.argv) > 3 else 0
    # SRC=src/FILE.c: whose callers to compile. The helpers are in helpers.h: put its text in place of the #include
    src = Path(os.environ['SRC']).read_text().replace('#include "helpers.h"\n', (p.R / 'src/helpers.h').read_text())
    i, j = p.helper_span(src, helper)
    forms = [('base', src[i:j])]
    exec(Path(spec).read_text(), {'h': src[i:j], 'v': lambda name, text: forms.append((name, text))})
    users = list(callers(src, helper))
    work = [(k, name, p.shift(src[:i] + t + src[j:], n), users) for k, (name, t) in enumerate(forms)]
    with Pool(int(os.environ.get('JOBS', 4))) as pool:
        res = dict(pool.imap_unordered(rows, work))
    base = res.pop('base')
    if not base:
        sys.exit('the source does not compile')
    print('base', sum(base.values()), 'rows,', sum(not c for c in base.values()), 'of', len(base), 'callers match;',
          {x: c for x, c in base.items() if c})
    for name, r in sorted(res.items(), key=lambda q: sum(q[1].values()) if q[1] else 1e9):
        if r is None:
            print(name, 'does not compile')
            continue
        lost = [x for x in r if r[x] and not base[x]]
        print(name, sum(r.values()), 'LOST ' + ' '.join(lost) if lost else '', {x: (base[x], r[x]) for x in r if base[x] and r[x] != base[x]})

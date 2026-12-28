#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The batterycheck contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Turn written-out references back into the local pointer where the score allows it.

    tools/vc5/unalias.py 0xADDR START.c 'A=>B'

aliasclimb.py flips references at random, so its result has more B (`slots[i].`) than it needs.
This changes one B back into A (`s->`) at a time as long as the score of permute.py does not get
worse, prints the lines that must keep B and writes the function to .work/unalias/0xADDR.c.
"""
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import srcfile, cart  # noqa: E402
import permute as p  # noqa: E402

N = 15


def main():
    addr, start, pair = sys.argv[1:4]
    a, b = pair.split('=>')
    p.OUT = p.R / '.work/unalias'
    s = p.Search(addr, srcfile.find(addr).read_text())
    s.head, body = p.cparse.split(Path(start).read_text())
    now = s.place(body)
    if not now:
        sys.exit(f'{addr}: the start does not compile')
    print(addr, 'start', now)
    more = True
    while more:
        more = False
        at = [m.start() for m in re.finditer(re.escape(b), body) if body[m.start() - 1] != '&']
        new = [body[:i] + a + body[i + len(b):] for i in at]
        res = []
        for k in range(0, len(new), N):
            res += s.build(new[k:k + N])
        for _, k in sorted((r[1], k) for k, r in enumerate(res) if r and r[1] <= now[1] + 1e-6):
            r = s.place(new[k])
            if r and r[1] <= now[1] + 1e-6:
                body, now, more = new[k], r, True
                break
    print(addr, 'end', now)
    for line in body.split('\n'):
        if b in line:
            print(line.strip())
    out = p.R / '.work/unalias' / f'{addr}.c'
    out.write_text(s.head + body + '}\n')
    print(out.relative_to(p.R))


if __name__ == '__main__':
    main()

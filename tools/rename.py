#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The batterycheck contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Give the game's functions and variables other names, everywhere at once.

    tools/rename.py [-n] LIST       -n: only the checks

LIST has a line for each: `old new LEVEL why`; `#` lines are skipped. LEVEL is CONFIRMED, STRONGLY (SUPPORTED), LIKELY or
SPECULATIVE (docs/METHOD.md). `why` goes into data/battery_names.txt, with the old name behind it; `old new -` keeps the
level and the reason that are there. The source, the names,
the subsystems, the notes and the tools change; what tools/progress.py writes does not. Nothing changes when a new name
is in use already, by anything of any kind: a local variable of that name would hide it. Then run tools/check.sh.
"""
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
NAMES = 'data/battery_names.txt'
LEVELS = {'CONFIRMED': 'CONFIRMED', 'STRONGLY': 'STRONGLY SUPPORTED', 'LIKELY': 'LIKELY', 'SPECULATIVE': 'SPECULATIVE'}
SKIP = ('docs/progress/', 'docs/reference/', 'docs/media/', 'data/captures/', 'data/replays/')


def read(p):
    return (ROOT / p).read_bytes().decode('latin-1')


def main():
    args = [a for a in sys.argv[1:] if a != '-n']
    if len(args) != 1 or args[0].startswith('-'):
        sys.exit(__doc__)
    new = {}
    for line in open(args[0]):
        if line.strip() and not line.startswith('#'):
            old, name, level, why = (line.rstrip('\n').split(None, 3) + ['', '', ''])[:4]
            if old in new or (level != '-' and (level not in LEVELS or not why)) or not re.fullmatch(r'[a-z_]\w*', name):
                sys.exit('bad line, or twice: ' + line)
            new[old] = (name, LEVELS.get(level), why)
    files = subprocess.check_output(['git', '-C', str(ROOT), 'ls-files', '--cached', '--others', '--exclude-standard',
                                     'src', 'tools', 'data', 'docs', 'README.md'], text=True).splitlines()
    text = {p: read(p) for p in files if re.search(r'\.(c|h|s|txt|md|py|sh)$', p) and not p.startswith(SKIP)}
    code = '\n'.join(re.sub(r'/\*.*?\*/|"(?:\\.|[^"\\\n])*"', ' ', t, flags=re.S) for p, t in text.items()
                     if re.search(r'^src/.*\.[chs]$', p))
    used = {w.lstrip('_') if w.startswith('_') else w for w in re.findall(r'\b[A-Za-z_]\w*', code)}
    listed = dict(re.findall(r'^0x[0-9a-f]+ +(\w+)()', text[NAMES], re.M))
    to = [n for n, _, _ in new.values()]
    bad = ['there is no ' + a for a in new if a not in used and a not in listed]
    bad += ['more than one becomes ' + n for n in sorted(set(to)) if to.count(n) > 1]
    bad += ['%s: %s is in use' % (a, n) for a, (n, _, _) in new.items() if n not in new and (n in used or n in listed)]
    # the tools read the address from the end of a name that is not in the list
    bad += ['%s is not in %s: add its address there first' % (a, NAMES) for a, (n, _, _) in new.items()
            if a not in listed and re.search(r'_4[0-9a-f]{5}$', a) and not re.search(r'_4[0-9a-f]{5}$', n)]
    if bad or '-n' in sys.argv:
        print('\n'.join(bad) or 'fine: %d names' % len(new))
        return bool(bad)
    # `_name` is the name in an object file
    pattern = re.compile(r'(?<![A-Za-z0-9_])(_?)(%s)(?![A-Za-z0-9_])' % '|'.join(sorted(map(re.escape, new), key=len, reverse=True)))
    count = 0
    for p, t in text.items():
        if p == NAMES:
            out = []
            for line in t.splitlines(True):
                m = re.match(r'(0x[0-9a-f]+ +)(\w+)\s*(?:# ?(.*))?', line)
                if m and m[2] in new:
                    n, level, why = new[m[2]]
                    note = m[3].strip() if m[3] else ''
                    if level:
                        note = '%s: %s%s' % (level, why, ' | ' + note if note else '')
                    line = '%s%-20s # %s%swas %s\n' % (m[1], n, note, '; ' if note else '', m[2])
                    out.append(line)
                else:       # another line's note can name it; what follows "was" is history
                    out.append(re.sub(r'(?<!was )' + pattern.pattern, lambda m: m[1] + new[m[2]][0], line))
            done = ''.join(out)
        else:
            done, n = pattern.subn(lambda m: m[1] + new[m[2]][0], t)
            count += n
        if done != t:
            (ROOT / p).write_bytes(done.encode('latin-1'))
    print('%d names, %d places' % (len(new), count))


if __name__ == '__main__':
    sys.exit(main())

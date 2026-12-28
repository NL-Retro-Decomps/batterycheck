#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The batterycheck contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Give fields of the game's structures other names. The compiler says which uses belong to which structure.

    tools/fields.py LIST

LIST has a line for each: `Struct.old new`; `#` lines are skipped. The field is renamed where src/ declares the structure; then
every "is not a member of" error of the compiler names a use, until there are none. A name that only one structure has
is changed in the comments, docs/ and tools/ too. Then run tools/check.sh. Needs a clean src/ (git), so that a run
that fails can be undone.
"""
import re
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
WORK = ROOT / '.work' / 'fields'


def read(p):
    return p.read_bytes().decode('latin-1')


def write(p, t):
    p.write_bytes(t.encode('latin-1'))


def compile_one(p):
    write(WORK / p.name, read(p))
    return p, subprocess.run([str(ROOT / 'tools/vc5/cl.sh'), '/nologo', '/c', '/Zs', p.name], cwd=WORK, capture_output=True, text=True,
                             encoding='latin-1').stdout


def main():
    if len(sys.argv) != 2 or sys.argv[1].startswith('-'):
        sys.exit(__doc__)
    if subprocess.check_output(['git', '-C', str(ROOT), 'status', '--short', 'src'], text=True):
        sys.exit('src/ has changes: commit them first')
    new = {}
    for line in open(sys.argv[1]):
        if line.strip() and line[0] != '#':
            key, name = line.split()[:2]
            new[tuple(key.split('.'))] = name
    src = sorted((ROOT / 'src').glob('*.[ch]'))
    owners, tags = {}, {}
    decl = re.compile(r'^typedef struct (\w*)[^{;\n]*\{.*?^\} ?(\w+);', re.M | re.S)
    for p in src:
        for m in decl.finditer(read(p)):
            tags[m[1]] = m[2]
            for f in set(re.findall(r'\b(\w+)(?:\[[^\]]*\])*(?: : \d+)?;', re.sub(r'/\*.*?\*/', '', m[0], flags=re.S))):
                owners.setdefault(f, set()).add(m[2])
    for (s, f), n in new.items():
        if s not in owners.get(f, ()):
            sys.exit('no field %s.%s' % (s, f))
        if s in owners.get(n, ()):
            sys.exit('%s.%s is in use' % (s, n))
    alone = {f: n for (s, f), n in new.items() if len(owners[f]) == 1}
    rest = {k: n for k, n in new.items() if k[1] not in alone}
    for p in src:
        write(p, decl.sub(lambda m: re.sub(r'\b\w+\b', lambda w: rest.get((m[2], w[0]), w[0]), m[0]), read(p)))
    if alone:
        rx = re.compile(r'\b(%s)\b' % '|'.join(alone))
        docs = [p for g in ('docs/*.md', 'docs/research/*.md', 'data/battery_names.txt', 'tools/*.py', 'tools/experiments/*.py')
                for p in ROOT.glob(g)]
        for p in src + docs:
            t = read(p)
            done = rx.sub(lambda m: alone[m[1]], t)
            if done != t:
                write(p, done)
    WORK.mkdir(parents=True, exist_ok=True)
    for p in src:
        write(WORK / p.name, read(p))
    todo, places = [p for p in src if p.suffix == '.c'], 0
    for _ in range(60):
        with ThreadPoolExecutor(4) as pool:
            result = list(pool.map(compile_one, todo))
        todo = []
        for p, out in result:
            lines, hit, macro = read(p).split('\n'), {}, set()
            for m in re.finditer(r"\((\d+)\) : error C2039: '(\w+)' : is not a member of '(\w+)'", out):
                n = rest.get((tags.get(m[3], m[3]), m[2]))
                if not n:
                    sys.exit('%s: %s' % (p.name, m[0]))
                hit.setdefault((int(m[1]) - 1, m[2]), []).append(n)
            for (i, old), names in hit.items():
                lines[i], k = re.subn(r'(?<=[.>])%s\b' % old, names[0], lines[i])
                if not k:       # in a macro that this line uses
                    for j, line in enumerate(lines):
                        m = re.match(r'#define (\w+)', line)
                        while m and m[1] in re.findall(r'\w+', lines[i]):
                            lines[j], n = re.subn(r'(?<=[.>])%s\b' % old, names[0], lines[j])
                            k += n
                            if n:
                                macro.add((m[1], old))
                            if not lines[j].endswith('\\'):
                                break
                            j += 1
                    if not k and any(o == old and re.search(r'\b%s\b' % w, lines[i]) for w, o in macro):
                        continue    # done for an earlier use of the macro
                if len(set(names)) > 1 or not k:
                    sys.exit('by hand: %s:%d %s' % (p.name, i + 1, lines[i]))
                places += k
            if hit:
                write(p, '\n'.join(lines))
                todo.append(p)
            elif ' error ' in out:
                sys.exit(p.name + ':\n' + '\n'.join(re.findall(r'.* error .*', out)[:8]))
        if not todo:
            break
    print('%d fields: %d by their unique name, %d places of the others' % (len(new), len(alone), places))


if __name__ == '__main__':
    main()

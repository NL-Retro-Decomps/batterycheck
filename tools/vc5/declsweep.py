#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The batterycheck contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Does a function's code depend on the number of declarations before it?

    tools/vc5/declsweep.py FUNC 0xADDR

Compiles the file of src/ with FUNC 13 times with k = 0..12 dummy `extern int` lines right
before FUNC's address comment and prints the differing-row count for each k.
VC5's order of two calls in `f() + g()` flips with that count, with period 8
(GOTCHAS: declaration count); a count that matches at some k > 0 is fixed in
src/ by one more real declaration there (the function's own prototype).
"""
import os, re, subprocess, sys
sys.path.insert(0, 'tools/vc5')
import srcfile
func, addr = sys.argv[1], sys.argv[2]
src = srcfile.find(addr).read_text()
m = re.search(r'\n/\* ' + addr + r'[ :(]', src)
f = m.start() + 1
base = os.path.abspath(f'.work/declsweep/{func}')
out = []
for k in range(0, 13):
    d = f'{base}/{k}'
    os.makedirs(d, exist_ok=True)
    open(f'{d}/battery.c', 'w').write(src[:f] + ''.join(f'extern int zz{k}_{i};\n' for i in range(k)) + src[f:])
    srcfile.headers(d)
    subprocess.run(f'cd {d} && {os.path.abspath("tools/vc5/cl.sh")} /nologo /c /W3 {srcfile.flags(src)} battery.c > build.log 2>&1', shell=True)
    r = subprocess.run(['.work/venv/bin/python', 'tools/vc5/objmatch.py', '--diff', f'{d}/battery.obj', func, addr],
                       capture_output=True, text=True).stdout.strip().splitlines()[-1]
    out.append(f'{k}:{r.split()[1]}')
print(func, ' '.join(out))

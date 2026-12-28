#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The batterycheck contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""progress.py: writes docs/progress/PROGRESS.md, how much of Battery.exe is rebuilt from C.

usage: tools/progress.py [--no-build] [--out FILE]

Runs src/check.sh (unless --no-build: then the last run's .work/src/check.txt)
and counts the same way: a function is done only when our compiled bytes equal
the game's at its address (relocated fields masked, their targets checked).
Near misses get their instruction rows aligned against the game, with the
relocated fields of our side shown as addresses, as `objmatch.py --diff` does.
The functions src/ does not have yet are the starts Ghidra found or a
call or stored pointer reaches (tools/vc5/todo.py), named from
data/battery_names.txt. Subsystems come from data/battery_subsystems.txt.
The game's own code, zlib and GALAXY are counted apart and together. The C
runtime is linked from the compiler's library: that row counts the names the
byte matches gave (tools/vc5/libmatch.py, docs/research/executables.md).

It also writes docs/progress/BATTERYPROGRESS.HTML (every function, searchable and
filterable, with each near miss's instruction diff; template
tools/progress.html, the layout of wacky-re's WWPROGRESS.HTML) and
docs/progress/BATTERYPROGRESS.SVG (the README badge).
"""
import base64
import difflib
import io
import json
import os
import re
import struct
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools', 'vc5'))
import objmatch as M  # noqa: E402

EXE = os.path.join(ROOT, 'original', 'game', 'Battery.exe')
# Battery.exe's .text, docs/research/executables.md "Layout of .text"
GAME = [(0x401000, 0x42AF30), (0x42BA30, 0x42E010)]  # the second part stands between zlib and GALAXY: title bar, network, splash screen
PARTS = [  # what is counted: (what, short, ranges)
    ("The game's own code, `src/`", 'game', GAME),
    ('zlib 1.0.4, changed, `src/zlib/`', 'zlib', [(0x42AF30, 0x42BA30), (0x439160, 0x43CB60), (0x43E760, 0x4406B0)]),
    ('GALAXY Music System 4.00b (Carlo Vogelsang)', 'GALAXY', [(0x42E010, 0x439160), (0x43CB60, 0x43E760)]),  # the second part is its assembler
]
RUNTIME = ('C runtime (Visual C++ 5.0 SP3 `LIBC.LIB`)', 0x440720, 0x445C2C)


def part_of(a):
    return next((k for _, k, ranges in PARTS if any(lo <= a < hi for lo, hi in ranges)), None)


def size(ranges):
    return sum(b - a for a, b in ranges)


def jump_label(exe, a):
    """is the address only known from tables of addresses inside code (the cases of a switch)?"""
    text, at, seen = exe.read(0x401000, 0x44C2C), -1, 0
    for i in range(len(text) - 4):
        if text[i] == 0xE8 and 0x401000 + i + 5 + struct.unpack_from('<i', text, i + 1)[0] == a:
            return False
    while (at := text.find(struct.pack('<I', a), at + 1)) >= 0:
        near = [struct.unpack_from('<I', text, k)[0] for k in (at - 4, at + 4) if 0 <= k <= len(text) - 4]
        if not any(abs(v - a) < 0x1000 for v in near):
            return False
        seen += 1
    return seen > 0


def run(args, **kw):
    return subprocess.run(args, cwd=ROOT, capture_output=True, text=True, **kw).stdout


def subsystems():
    order, of, cur = [], {}, None
    for line in open(os.path.join(ROOT, 'data', 'battery_subsystems.txt')):
        line = line.strip()
        if line.startswith('## '):
            cur = line[3:].strip()
            order.append(cur)
            continue
        line = line.split('#')[0].strip()
        if line and cur:
            for n in line.split():
                of[n] = cur
    return order, of


def plain(sym):
    return sym.lstrip('_@').split('@')[0]


def checked():
    """{address: (name, status, symbol, object)} from the last src/check.sh run"""
    out = {}
    for line in open(os.path.join(ROOT, '.work', 'src', 'check.txt')):
        m = re.match(r'(MATCH|DIFFER)\s+(0x[0-9a-f]+)\s+(\S+)', line)
        if m:
            out[int(m[2], 16)] = (plain(m[3]), 'match' if m[1] == 'MATCH' else 'near', m[3])
    return out


def dis(code, va):
    from capstone import Cs, CS_ARCH_X86, CS_MODE_32
    cs = Cs(CS_ARCH_X86, CS_MODE_32)
    cs.skipdata = True
    return [(i.address, f'{i.mnemonic} {i.op_str}'.strip()) for i in cs.disasm(bytes(code), va)]


def align(addr, sym, objs, exe):
    """a near miss's rows: game and ours aligned on the normalised text"""
    for o in objs:
        f = o.func(sym)
        if f:
            break
    else:
        return None
    code, mask, rels = o.body(f)
    code = bytearray(code)
    for off, _n, typ in rels:  # placeholders, as objmatch --diff: relocated fields print as addresses
        if typ != M.IMAGE_REL_I386_REL32 and off + 4 <= len(code):
            v = struct.unpack_from('<I', code, off)[0] + 0x10000000
            struct.pack_into('<I', code, off, v & 0xFFFFFFFF)
    A = dis(code, addr)
    B = dis(exe.read(addr, len(code)), addr)
    # the same texts and order as objmatch --diff, so the counts agree with it
    na = M.norm(M.disasm(code, addr, mask))
    nb = M.norm(M.disasm(exe.read(addr, len(code)), addr, None))
    sm = difflib.SequenceMatcher(None, na, nb, autojunk=False)
    ops = sm.get_opcodes()
    while ops and ops[-1][0] == 'insert':
        ops.pop()
    d = sum(max(i2 - i1, j2 - j1) for t, i1, i2, j1, j2 in ops if t != 'equal')
    eq = sum(i2 - i1 for t, i1, i2, j1, j2 in ops if t == 'equal')
    hunks = []
    for grp in sm.get_grouped_opcodes(3):
        h = []
        for t, i1, i2, j1, j2 in grp:  # i: ours, j: the game
            if t == 'equal':
                h += [[' ', B[j][0], A[i][0], B[j][1]] for i, j in zip(range(i1, i2), range(j1, j2))]
            else:
                h += [['-', B[j][0], 0, B[j][1]] for j in range(j1, j2)]
                h += [['+', 0, A[i][0], A[i][1]] for i in range(i1, i2)]
        hunks.append(h)
    # the row count itself from objmatch --diff, the number src/nearmiss.txt carries
    r = subprocess.run([sys.executable, 'tools/vc5/objmatch.py', '--diff', getattr(o, 'path', ''), sym, '0x%x' % addr],
                       cwd=ROOT, capture_output=True, text=True).stdout.strip().splitlines()
    m = re.match(r'# (\d+) differing rows', r[-1]) if r else None
    if m:
        d = int(m[1])
    return {'d': d, 'i': eq + d, 'r': round(2.0 * eq / max(1, len(A) + len(B)), 4), 'h': hunks}


def logo_png():
    """Batteryman icon (docs/media/battery-man.png), resized as a transparent PNG."""
    from PIL import Image
    buf = io.BytesIO()
    Image.open(os.path.join(ROOT, 'docs', 'media', 'battery-man.png')).convert('RGBA') \
        .resize((160, 161), Image.LANCZOS).save(buf, 'PNG', optimize=True)
    return base64.b64encode(buf.getvalue()).decode()


def write_html(path, allf, sub_of, order, al, head, parts):
    fs = []
    for a, n, s in allf:
        f = {'a': a, 'n': n, 's': s, 'sub': sub_of.get(n, 'unsorted')}
        if s == 'near':
            f.update(al.get(a) or {'d': 0, 'i': 0, 'r': 0.0, 'h': []})
        fs.append(f)
    subs = [g for g in order if any(f['sub'] == g for f in fs)]
    subs += ['unsorted'] if any(f['sub'] == 'unsorted' for f in fs) else []
    data = json.dumps({'commit': head, 'parts': parts, 'subsystems': subs, 'functions': fs}, separators=(',', ':'))
    t = open(os.path.join(ROOT, 'tools', 'progress.html')).read()
    t = t.replace('/*ICON*/', logo_png()).replace('/*DATA*/', data.replace('</', '<\\/'))
    open(path, 'w').write(t)


def write_svg(path, done, total):
    """The README badge: the logo, Battery.exe, and a bar filled to the byte-identical share."""
    pct = 100.0 * done / total
    w = 290 * pct / 100
    svg = (
        '<svg xmlns="http://www.w3.org/2000/svg" xmlns:xlink="http://www.w3.org/1999/xlink" '
        'width="320" height="200" viewBox="0 0 320 200">\n'
        '<rect width="320" height="200" rx="8" fill="#0f2f2a"/>\n'
        '<image x="105" y="6" width="110" height="111" '
        'xlink:href="data:image/png;base64,%s"/>\n'
        '<text x="160" y="142" text-anchor="middle" font-family="monospace" font-weight="bold" font-size="22" '
        'fill="#ffd21f">Battery.exe</text>\n'
        '<clipPath id="fill"><rect x="15" y="158" width="%.2f" height="24"/></clipPath>\n'
        '<rect x="15" y="158" width="290" height="24" fill="#000" stroke="#eef6f2" stroke-width="1.5"/>\n'
        '<text x="160" y="175" text-anchor="middle" font-family="monospace" font-weight="bold" font-size="14" '
        'fill="#eef6f2">%.1f%%</text>\n'
        '<g clip-path="url(#fill)"><rect x="15" y="158" width="290" height="24" fill="#ffd21f"/>\n'
        '<text x="160" y="175" text-anchor="middle" font-family="monospace" font-weight="bold" font-size="14" '
        'fill="#10306b">%.1f%%</text></g>\n'
        '</svg>\n') % (logo_png(), w, pct, pct)
    open(path, 'w').write(svg)


def main():
    out = os.path.join(ROOT, 'docs/progress/PROGRESS.md')
    if '--out' in sys.argv:
        out = sys.argv[sys.argv.index('--out') + 1]
    if '--no-build' not in sys.argv:
        r = subprocess.run(['src/check.sh'], cwd=ROOT, capture_output=True, text=True)
        if r.returncode:
            sys.exit('src/check.sh failed:\n' + r.stdout[-2000:])
    funcs = checked()
    if not funcs:
        sys.exit('no comparisons in .work/src/check.txt: run src/check.sh')

    from todo import referenced
    exe = M.Exe(EXE)
    known = M.names()
    rev = {}
    for n, v in known.items():
        rev.setdefault(v, n)
    starts = sorted(v for v in set(M.ghidra_starts()) | referenced(exe) if part_of(v))
    objs = [M.Obj(os.path.join(ROOT, '.work', 'src', f))
            for f in sorted(os.listdir(os.path.join(ROOT, '.work', 'src'))) if f.endswith('.OBJ')]
    for o, f in zip(objs, sorted(f for f in os.listdir(os.path.join(ROOT, '.work', 'src')) if f.endswith('.OBJ'))):
        o.path = os.path.join(ROOT, '.work', 'src', f)
    sizes = {}
    for a, (n, s, sym) in funcs.items():
        for o in objs:
            f = o.func(sym)
            if f:
                sizes[a] = len(o.body(f)[0])
                break
    spans = [(a, a + sizes.get(a, 1)) for a in funcs]
    missing = {a: rev.get(a, 'fn_%06x' % a) for a in starts
               if a not in funcs and not any(s <= a < e for s, e in spans)
               and not (a not in M.ghidra_starts() and jump_label(exe, a))}

    al = {a: align(a, sym, objs, exe) for a, (n, s, sym) in funcs.items() if s == 'near'}
    order, sub_of = subsystems()
    libs = {'zlib': 'zlib', 'GALAXY': 'GALAXY Music System'}
    order = order + list(libs.values())
    allf = sorted([(a, n, s) for a, (n, s, _) in funcs.items()] + [(a, n, 'none') for a, n in missing.items()])
    sub_of.update({n: libs[part_of(a)] for a, n, _ in allf if part_of(a) in libs})
    count = {k: [s for a, _, s in allf if part_of(a) == k] for _, k, _ in PARTS}
    total = len(allf)
    done = sum(1 for _, _, s in allf if s == 'match')
    near = sum(1 for _, _, s in allf if s == 'near')
    head = run(['git', 'rev-parse', '--short', 'HEAD']).strip()
    ends = sorted(starts + [b for _, _, r in PARTS for _, b in r])
    size_of = {a: ends[ends.index(a) + 1] - a for a in starts}
    done_bytes = {k: sum(sizes.get(a, 0) for a, _, s in allf if s == 'match' and part_of(a) == k) for k in count}
    all_bytes = sum(size(r) for _, _, r in PARTS)

    def pct(a, b):
        return '%.1f%%' % (100.0 * a / b) if b else '-'

    def num(x):
        return '{:,}'.format(x)

    L = []
    w = L.append
    w('# Progress')
    w('')
    w('How much of `Battery.exe` is rebuilt from C. Generated by `tools/progress.py` (do not edit by hand),')
    w('measured at commit `%s`.' % head)
    w('')
    w('**%d of %d functions compile to the original\'s exact bytes (%s; %s of %s bytes of code): the game\'s own code and the two'
      % (done, total, pct(done, total), pct(sum(done_bytes.values()), all_bytes), num(all_bytes)))
    w('libraries in it, zlib and GALAXY. Of the game\'s own functions it is %d of %d (%s).**'
      % (count['game'].count('match'), len(count['game']), pct(count['game'].count('match'), len(count['game']))))
    w('')
    w('A function counts only when our build of `src/` (Visual C++ 5.0 with Service Pack 3, `/O2`; a few')
    w('files have other options) gives the same bytes as the game at the same address, with every address it refers')
    w('to checked as well. A near miss behaves the same as far as we know, but its code still differs: the')
    w('number is how many instruction rows differ (`tools/vc5/objmatch.py --diff`). The function list is')
    w('every start Ghidra found or a call or stored pointer reaches; it may still miss a few, most of all in GALAXY.')
    w('')
    w('To search and filter the functions and see each near miss\'s diff, open')
    w('[the progress page](https://nl-retro-decomps.github.io/batterycheck/progress/BATTERYPROGRESS.HTML) in a browser.')
    w('')
    w('## Battery.exe part by part')
    w('')
    w('| Part | Code | Status |')
    w('|---|---|---|')
    for what, k, ranges in PARTS:
        m_, n_ = count[k].count('match'), count[k].count('near')
        w('| %s | %s, %s bytes | %d of %d functions byte-identical (%s), %d near misses, %d not written yet |'
          % (what, ', '.join('0x%06X-0x%06X' % (a, b - 1) for a, b in ranges), num(size(ranges)), m_, len(count[k]), pct(m_, len(count[k])), n_,
             len(count[k]) - m_ - n_))
    what, lo, hi = RUNTIME
    w('| %s | 0x%06X-0x%06X, %s bytes | %d functions identified byte for byte; linked from the library, nothing to rewrite |'
      % (what, lo, hi - 1, num(hi - lo), sum(1 for v in known.values() if lo <= v < hi)))
    w('')
    w('## By subsystem')
    w('')
    w('The grouping is ours, from what each function does: `data/battery_subsystems.txt`. Functions')
    w('without a known role yet are "unsorted".')
    w('')
    w('| Subsystem | Functions | Byte-identical | Near misses | Not written | Done |')
    w('|---|---:|---:|---:|---:|---:|')
    groups = order + ['unsorted']
    for g in groups:
        fs = [s for _, n, s in allf if sub_of.get(n, 'unsorted') == g]
        if not fs:
            continue
        m_, n_, x_ = fs.count('match'), fs.count('near'), fs.count('none')
        w('| %s | %d | %d | %d | %d | %s |' % (g, len(fs), m_, n_, x_, pct(m_, len(fs))))
    w('| **All** | **%d** | **%d** | **%d** | **%d** | **%s** |' % (total, done, near, total - done - near, pct(done, total)))
    w('')
    w('## Every function')
    w('')
    w('In address order. Names without a meaning yet keep their address (`library_load`); the evidence for')
    w('each name is in `data/battery_names.txt`. Sizes of functions not written yet run to the next')
    w('known start.')
    w('')
    w('| Address | Function | Bytes | Subsystem | Status |')
    w('|---|---|---:|---|---|')
    for a, n, s in allf:
        st = {'match': 'byte-identical', 'none': 'not in src/ yet'}.get(s)
        if s == 'near':
            st = 'near miss, %d instruction rows differ' % al[a]['d'] if al.get(a) else 'near miss'
        w('| 0x%06X | `%s` | %s | %s | %s |' % (a, n, num(sizes.get(a) or size_of.get(a, 0)),
                                              sub_of.get(n, 'unsorted'), st))
    w('')
    open(out, 'w').write('\n'.join(L))
    readme = os.path.join(ROOT, 'README.md')
    r = open(readme).read()
    game, all_, all_done = count['game'], total, done
    total, done, near = len(game), game.count('match'), game.count('near')  # the README's sentence is about the game's own code
    # the count in the README's status block, and the sentence under "Matching decompilation"
    r, n = re.subn(r"\d+ of \d+ functions \([\d.]+%\)", '%d of %d functions (%s)' % (done, total, pct(done, total)), r, count=1)
    text = ('%d more are near misses and %d are not written. By size, %s of the game\'s own code is done.\n') % (near, total - done - near, '%.0f%%' % (100.0 * done_bytes['game'] / size(GAME)))
    if done == total:
        text = 'All of the game\'s own code matches. What lies between the functions is filler (bytes 0x90 and 0xCC).\n'
    left = [(k, c.count('match'), len(c)) for k, c in count.items() if k != 'game']
    text = 'Of the game\'s own %d functions %d match. ' % (total, done) + text
    text += 'The libraries in the program: ' + ', '.join('%s %d of %d' % x for x in left) + '. The picture counts all %d functions.\n' % all_
    r, k = re.subn(r'(<!-- progress: written by tools/progress.py -->\n).*?(<!-- /progress -->)', lambda m: m[1] + text + m[2], r, flags=re.S)
    if n != 1 or k != 1:
        sys.exit('README.md: the status block or the progress block is missing')
    open(readme, 'w').write(r)
    os.makedirs(os.path.join(ROOT, 'docs', 'progress'), exist_ok=True)
    write_html(os.path.join(ROOT, 'docs', 'progress', 'BATTERYPROGRESS.HTML'), allf, sub_of, order, al, head,
               [[{'game': "The game's own code"}.get(k, k), c.count('match'), len(c)] for k, c in count.items()])
    write_svg(os.path.join(ROOT, 'docs', 'progress', 'BATTERYPROGRESS.SVG'), all_done, all_)
    print('%s: %s; together %d of %d byte-identical (%s)' % (
        os.path.relpath(out, ROOT), ', '.join('%s %d of %d' % (k, c.count('match'), len(c)) for k, c in count.items()), all_done, all_, pct(all_done, all_)))


if __name__ == '__main__':
    main()

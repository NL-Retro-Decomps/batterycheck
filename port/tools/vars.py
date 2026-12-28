#!/usr/bin/env python3
"""Write port/src/vars.S: every variable of the game that src/ uses and does not define, at its place in one block of memory.

    port/tools/vars.py            write it (needs the objects of tools/check.sh in .work/src)
    port/tools/vars.py --check    only say whether it is up to date

The game counts on the order of its variables: anim_set_4 is anim_sets[4], and one address can have two names. So they are
labels in one block, `game_memory`, which stands for 0x446000 to 0x4dd000 of the original (.rdata and .data). Tried on 32-bit Linux
only (2026-12-28); it is meant for Windows and WebAssembly too, where fixed addresses in a linker script, as wacky-re has, would be a problem.
The file holds names and distances, nothing of the game: the values come from the player's own Battery.exe when the port starts.
"""
import re
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent
OUT = ROOT / 'port' / 'src' / 'vars.S'
START, END = 0x446000, 0x4DD000


def symbols(path):
    """the names an object needs, and those it defines"""
    b = path.read_bytes()
    table, count = struct.unpack_from('<II', b, 8)
    strings = table + 18 * count
    needs, defines = set(), set()
    i = 0
    while i < count:
        raw, value, section, _, storage, aux = struct.unpack_from('<8sIhHBB', b, table + 18 * i)
        if raw[:4] == b'\0\0\0\0':
            at = strings + struct.unpack('<I', raw[4:])[0]
            raw = b[at:b.index(b'\0', at)]
        name = raw.rstrip(b'\0').decode('latin-1')
        if storage == 2:
            (needs if section == 0 and value == 0 else defines).add(name)
        i += 1 + aux
    return needs, defines


def main():
    objects = sorted((ROOT / '.work' / 'src').glob('*.OBJ'))
    if not objects:
        sys.exit('no objects in .work/src: run tools/check.sh first')
    needs, defines = set(), set()
    for o in objects:
        n, d = symbols(o)
        needs |= n
        defines |= d
    known = {}
    for line in (ROOT / 'data' / 'battery_names.txt').read_text().splitlines():
        m = re.match(r'0x([0-9a-f]+)\s+(\w+)', line)
        if m:
            known.setdefault(m[2], int(m[1], 16))
    rows, lost = [], []
    for symbol in sorted(needs - defines):
        if '@' in symbol or symbol.startswith('__imp_'):
            continue                                    # Windows
        name = symbol[1:]
        m = re.search(r'_([0-9a-f]{6})$', name)
        at = known.get(name) or (int(m[1], 16) if m else None)
        if at is not None and START <= at < END:
            rows.append((at, name))
        else:
            lost.append(name if at is None else '%s (0x%x)' % (name, at))
    rows.sort()
    text = ['/* Written by port/tools/vars.py: do not edit. The variables of the game, each at its place in one block. */',
            '#if defined(__ELF__) || defined(__wasm__)', '#define NAME(x) x', '#else', '#define NAME(x) _##x', '#endif',
            '#define VAR(name, at) .globl NAME(name); .set NAME(name), NAME(game_memory) + at - 0x%x' % START,
            '    .bss', '    .balign 4096', '    .globl NAME(game_memory)', 'NAME(game_memory):', '    .skip 0x%x' % (END - START), '']
    text += ['VAR(%s, 0x%x)' % (n, a) for a, n in rows]
    text += ['', '#ifdef __ELF__', '    .section .note.GNU-stack,"",@progbits', '#endif', '']
    text = '\n'.join(text)
    print('%d variables; not a variable of the game: %s' % (len(rows), ' '.join(lost)))
    if '--check' in sys.argv:
        sys.exit(0 if OUT.exists() and OUT.read_text() == text else 'port/src/vars.S is not up to date')
    OUT.write_text(text)


main()

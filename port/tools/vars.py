#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The batterycheck contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Write port/src/vars.S: every variable of the game that src/ uses and does not define, at its place in one block of memory.

    port/tools/vars.py            write it (needs the objects of tools/check.sh in .work/src)
    port/tools/vars.py --check    only say whether it is up to date

It also writes port/src/pointers.h, the places in .data that hold an address: the port has to correct those (port/src/data.c). For that it needs
the original in original/game. And port/src/behaviour_list.h, the functions an object can have as its behaviour, for the saved games.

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
POINTERS = ROOT / 'port' / 'src' / 'pointers.h'
BEHAVIOURS = ROOT / 'port' / 'src' / 'behaviour_list.h'
START, END = 0x446000, 0x4DD000
DATA, DATA_END, DATA_FILE = 0x448000, 0x44E5C0, 0x46C00     # the game's own part of .data; GALAXY's and zlib's come after it
# These look like an address and are not one: text of three letters, and two start-up functions of the C library.
TEXT = {0x44800C, 0x448018, 0x44A140, 0x44A14C, 0x44A158, 0x44A1A4, 0x44A208, 0x44A51C, 0x44A6F8, 0x44D854}
MORE = (0x44E7C4, 0x44E84C, 0x44E850, 0x44E854, 0x44E858)     # GALAXY's: the text of its version, and four waves
CODE = {0x440F50: 'port_copy'}                               # what a pointer to code points to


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


def behaviours(known):
    names = set()
    for c in sorted((ROOT / 'src').glob('*.c')):
        names |= set(re.findall(r'behavior = ([a-z]\w+);', c.read_text('latin-1')))
    rows = sorted((known[n], n) for n in names)
    return '\n'.join(['/* Written by port/tools/vars.py: do not edit. What an object can do: the address in the original, and the function. */']
                     + ['BEHAVIOUR(0x%x, %s)' % r for r in rows] + [''])


def pointers():
    exe = (ROOT / 'original' / 'game' / 'Battery.exe').read_bytes()
    rows = []
    for at in (*range(DATA, DATA_END, 4), *MORE):
        value, = struct.unpack_from('<I', exe, DATA_FILE + at - DATA)
        if at in TEXT or not 0x401000 <= value < END:
            continue
        if value < START:
            if value not in CODE:
                sys.exit('0x%x points to code at 0x%x: say in CODE what that is' % (at, value))
            rows.append('CODE(0x%x, %s)' % (at, CODE[value]))
        else:
            rows.append('DATA(0x%x, 0x%x)' % (at, value))
    return '\n'.join(['/* Written by port/tools/vars.py: do not edit. The addresses in the game\'s .data: where, and to what. */'] + rows + [''])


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
            '#ifdef __ELF__', '#define HIDE(x) .hidden x', '#else', '#define HIDE(x)', '#endif',
            '#ifdef __wasm__', '#define DATA(x) .type x, @object; .size x, 4', '#else', '#define DATA(x)', '#endif',
            '#define VAR(name, at) .globl NAME(name); HIDE(NAME(name)); .set NAME(name), NAME(game_memory) + at - 0x%x; DATA(name)' % START,
            '#ifdef __wasm__', '    .section .bss.game_memory,"",@', '    .type game_memory, @object', '    .size game_memory, 0x%x' % (END - START),
            '    .p2align 12', '#else', '    .bss', '    .balign 4096', '#endif',
            '    .globl NAME(game_memory)', 'NAME(game_memory):', '    .skip 0x%x' % (END - START), '']
    text += ['VAR(%s, 0x%x)' % (n, a) for a, n in rows]
    text += ['', '#ifdef __ELF__', '    .section .note.GNU-stack,"",@progbits', '#endif', '']
    text = '\n'.join(text)
    print('%d variables; not a variable of the game: %s' % (len(rows), ' '.join(lost)))
    if '--check' in sys.argv:
        same = OUT.exists() and OUT.read_text() == text and POINTERS.exists() and POINTERS.read_text() == pointers() \
            and BEHAVIOURS.exists() and BEHAVIOURS.read_text() == behaviours(known)
        sys.exit(0 if same else 'port/src/vars.S, pointers.h or behaviour_list.h is not up to date')
    OUT.write_text(text)
    POINTERS.write_text(pointers())
    BEHAVIOURS.write_text(behaviours(known))


main()

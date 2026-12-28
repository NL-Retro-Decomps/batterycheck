#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The batterycheck contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Assemble a src/*.s file with GNU as into a Win32 object like the compiler's.

    gas.py FILE.s FILE.OBJ

GNU as on Linux writes ELF. objcopy turns that into COFF, but keeps ELF's relocation numbers, which mean something else there, and does not mark
functions. This sets both right, for the absolute 32-bit relocation and for that of a call: another one is an error, not a guess.
"""
import os
import struct
import subprocess
import sys
import tempfile

R_386_32, DIR32 = 1, 6
R_386_PC32, R_386_PLT32, REL32 = 2, 4, 0x14
CODE, EXTERNAL, FUNCTION = 0x20, 2, 0x20


def main(src, out):
    with tempfile.TemporaryDirectory() as d:
        elf, coff = os.path.join(d, "a.o"), os.path.join(d, "a.obj")
        subprocess.run(["as", "--32", "-o", elf, src], check=True)
        subprocess.run(["objcopy", "-I", "elf32-i386", "-O", "pe-i386", elf, coff], check=True)
        data = bytearray(open(coff, "rb").read())
    _, nsec, _, symptr, nsym, optsz, _ = struct.unpack_from("<HHIIIHH", data, 0)
    code = set()
    for i in range(nsec):
        rawptr, relptr, _, nrel, _, flags = struct.unpack_from("<IIIHHI", data, 20 + optsz + 40 * i + 20)
        if flags & CODE:
            code.add(i + 1)
        for r in range(nrel):
            at = relptr + 10 * r + 8
            typ = struct.unpack_from("<H", data, at)[0]
            if typ == R_386_32:
                struct.pack_into("<H", data, at, DIR32)
            elif typ in (R_386_PC32, R_386_PLT32):  # ELF counts from the field and keeps -4 in it, COFF counts from behind it
                struct.pack_into("<H", data, at, REL32)
                field = rawptr + struct.unpack_from("<I", data, relptr + 10 * r)[0]
                struct.pack_into("<i", data, field, struct.unpack_from("<i", data, field)[0] + 4)
            else:
                sys.exit(f"{src}: relocation type {typ} is not supported")
    i = 0
    while i < nsym:
        at = symptr + 18 * i + 8
        _, sec, _, cls, aux = struct.unpack_from("<IhHBB", data, at)
        if cls == EXTERNAL and sec in code:
            struct.pack_into("<H", data, at + 6, FUNCTION)
        i += 1 + aux
    with open(out, "wb") as f:
        f.write(data)


if __name__ == "__main__":
    if len(sys.argv) != 3:
        sys.exit(__doc__.strip())
    main(*sys.argv[1:])

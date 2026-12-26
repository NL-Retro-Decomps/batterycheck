#!/usr/bin/env python3
"""Assemble a src/*.s file with GNU as into a Win32 object like the compiler's.

    gas.py FILE.s FILE.OBJ

GNU as on Linux writes ELF. objcopy turns that into COFF, but keeps ELF's relocation numbers, which mean something else there, and does not mark
functions. This sets both right. Only the absolute 32-bit relocation is supported: another one is an error, not a guess.
"""
import os
import struct
import subprocess
import sys
import tempfile

R_386_32, DIR32 = 1, 6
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
        relptr, _, nrel, _, flags = struct.unpack_from("<IIHHI", data, 20 + optsz + 40 * i + 24)
        if flags & CODE:
            code.add(i + 1)
        for r in range(nrel):
            at = relptr + 10 * r + 8
            typ = struct.unpack_from("<H", data, at)[0]
            if typ != R_386_32:
                sys.exit(f"{src}: relocation type {typ} is not supported")
            struct.pack_into("<H", data, at, DIR32)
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

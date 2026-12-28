#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The batterycheck contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Write a hand-written pixel routine of the game as a C function with one __asm block, to start from.

    tools/vc5/asm2c.py 0xSTART 0xEND "void tile_draw(int tile, char *dst, int mask)" [--locals count,_,_,next,...] [--from 0xADDR] [--size name=1] [--naked]

Only for functions that were assembler in the original (AGENTS.md, rule 3): say in the comment above the function what shows it. Parameters and
locals get their names from the prototype and --locals (the first one at [ebp-4]; _ for one that is not used), globals from
data/battery_names.txt, jump targets become labels. --from skips the C statements before the block. --size gives the size in bytes of a variable
that is not a dword. --naked is for a function from an assembler file: it converts all of it. The prologue and epilogue are left to the compiler. Read the result, name what is still a number and split off what was C.
"""
import re
import sys
from pathlib import Path

import capstone

sys.path.insert(0, str(Path(__file__).resolve().parent))
import objmatch as M  # noqa: E402

SIZE = {"byte": 1, "word": 2, "dword": 4, "qword": 8}


def convert(start, end, proto, local=(), first=None, sizes=None, end_label="done", naked=False, piece=False):
    sizes = sizes or {}
    exe = M.Exe(M.ROOT / "original" / "game" / "Battery.exe")
    name = {}
    for n, a in M.names().items():
        name.setdefault(a, n)
    params = [re.search(r"(\w+)\s*$", p.split("[")[0])[1] for p in re.search(r"\((.*)\)", proto)[1].split(",") if p.strip() != "void"]
    frame = {8 + 4 * i: p for i, p in enumerate(params)}
    frame.update({-4 * (i + 1): v for i, v in enumerate(local) if v != "_"})
    md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)
    code = list(md.disasm(exe.read(start, end - start), start))
    if piece:           # a block in the middle of a function: a jump to its end leaves it
        code = [c for c in code if c.address < end]
    # the epilogue: the pops before mov esp, ebp / pop ebp / ret
    last = len(code) - 1 if piece else max(i for i, c in enumerate(code) if c.mnemonic == "ret")
    stop = last - 2
    while code[stop - 1].mnemonic == "pop":
        stop -= 1
    epilogue = {c.address for c in code[stop:last + 1]}
    begin = first or next(c.address for i, c in enumerate(code) if i > 2 and c.mnemonic != "push" and c.mnemonic != "sub")
    body = [c for c in code[:stop] if c.address >= begin]
    if piece:
        epilogue, body = {end}, code
    if naked:           # a function of an assembler file: everything, the prologue and epilogue too
        epilogue, body = set(), code[:last + 1]
    targets = sorted({int(c.op_str, 16) for c in body if c.mnemonic[0] == "j"})
    inside = {t: f"L{i + 1}" for i, t in enumerate(t for t in targets if t not in epilogue)}
    used_end = any(t in epilogue for t in targets)

    def mem(m, other):
        size, inner, seg = m[1], m[3], "ss:" if m[2] == "ss:" and "ebp" not in m[3] else ""
        k = re.fullmatch(r"ebp ([+-]) (0x[0-9a-f]+|\d+)", inner)
        var, declared = None, 4
        if k:
            off = int(k[2], 0) * (1 if k[1] == "+" else -1)
            base = next((b for b in (off, off & ~3) if b in frame), None)
            if base is None:
                return m[0]
            var = frame[base] + (f"[{off - base}]" if off != base else "")
            declared = sizes.get(frame[base], 4)
        else:
            k = re.fullmatch(r"(?:(.*?) \+ )?0x([0-9a-f]{6})", inner)
            if k:
                a = int(k[2], 16)
                b = max((x for x in name if x <= a and a - x < 0x40), default=None)
                if b is None:
                    return m[0]
                reg = k[1].replace(" ", "") if k[1] else ""
                off = f"{a - b}" if a != b else ""
                var = name[b] + (f"[{'+'.join(x for x in (reg, off) if x)}]" if reg or off else "")
                declared = sizes.get(name[b], 4)
        text = var or f"[{inner.replace(' ', '')}]"
        text = seg + text
        text = re.sub(r"0x([0-9a-f]+)", lambda z: str(int(z[1], 16)), text)
        if (var and declared == SIZE.get(size)) or (not var and other):
            return text
        return f"{size} ptr {text}"

    out = []
    for c in body:
        if c.address in inside:
            out.append(f"    {inside[c.address]}:")
        ops = c.op_str
        if c.mnemonic.startswith("rep"):
            t = c.mnemonic
        elif c.mnemonic in ("pushal", "popal"):
            t = c.mnemonic[:-1] + "d"
        elif c.mnemonic[0] == "j":
            t = f"{c.mnemonic} {inside.get(int(ops, 16), end_label)}"
        else:
            parts = ops.split(", ")
            reg = any(re.fullmatch(r"[a-ds][lhxip]|e[a-ds][xip]|di|si|edi|esi|mm\d", p) for p in parts) and c.mnemonic not in ("movzx", "movsx")
            ops = re.sub(r"(byte|word|dword|qword) ptr (\w\w:)?\[([^\]]*)\]", lambda m: mem(m, reg), ops)
            ops = re.sub(r"(?<![\w\[])0x([0-9a-f]+)", lambda m: str(int(m[1], 16)) if int(m[1], 16) < 1024 else "0" + m[1] + "h", ops)
            k = re.search(r", 0([0-9a-f]{6})h$", ops)
            if k and int(k[1], 16) in name:
                ops = ops[:k.start()] + f", offset {name[int(k[1], 16)]}"
            t = f"{c.mnemonic} {ops}".strip()
        out.append("        " + t)
    if used_end:
        out.append(f"    {end_label}:")
    return "    __asm {\n" + "\n".join(out) + "\n    }\n"


def main(a):
    if len(a) < 3:
        print(__doc__.strip())
        return 2
    naked = "--naked" in a
    a = [x for x in a if x != "--naked"]
    opt = {"--locals": "", "--from": None, "--size": ""}
    for o in opt:
        if o in a:
            i = a.index(o)
            opt[o] = a[i + 1]
            del a[i:i + 2]
    sizes = {k: int(v) for k, v in (x.split("=") for x in opt["--size"].split(",") if x)}
    loc = [x for x in opt["--locals"].split(",") if x]
    names = [x if x != "_" else f"unused{i}" for i, x in enumerate(loc)]
    print(a[2] + "\n{")
    for n in names:
        print(f"    int {n};")
    print(("\n" if names else "") + convert(int(a[0], 16), int(a[1], 16), a[2], loc, opt["--from"] and int(opt["--from"], 16), sizes, naked=naked) + "}")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

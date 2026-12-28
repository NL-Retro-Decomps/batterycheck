#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The batterycheck contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Score many source forms of a function quickly: one compile for many forms, compared in memory.

    from batch import Batch
    b = Batch(head, [("layers_draw_soft", 0x4115a0), ...])
    b.scores([text, ...])    each text is C with the functions of the list, spelled layers_draw_soft and so on -> [(rows, rows), ...]

Each form's functions get a suffix (__0, __1, ...) and go into one file after head, so the compiler and Python start once for a whole batch.
The rows are those of objmatch.py --diff, but with the real addresses in place of the relocated fields: a reference to the wrong global counts
as a differing row here. The functions before a form in the file can shift its code (docs/MATCHING.md), so confirm a hit in the real file.
"""
import difflib
import os
import re
import struct
import subprocess
import sys
import tempfile
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import capstone

sys.path.insert(0, str(Path(__file__).resolve().parent))
import objmatch as M  # noqa: E402

ROOT = M.ROOT
WORK = ROOT / ".work" / "batch"
MD = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_32)


def lines(code, va):
    out = []
    for i in MD.disasm(bytes(code), va):
        if i.mnemonic[0] == "j" and i.op_str.startswith("0x") and va <= int(i.op_str, 16) < va + 0x4000:
            out.append(i.mnemonic + " @")
        else:
            out.append(f"{i.mnemonic} {i.op_str}")
    return out


def address(sym, known):
    s = sym.lstrip("_@").split("@")[0]
    if s in known:
        return known[s]
    m = re.search(r"_([0-9a-f]{6})$", s)
    return int(m[1], 16) if m else None


def linked(obj, name, va, known):
    f = obj.func(name) or obj.func("_" + name)
    code, _mask, rels = obj.body(f)
    code = bytearray(code)
    for off, sym, typ in rels:
        a = address(sym, known)
        if a is None or off + 4 > len(code):
            continue
        v = struct.unpack_from("<I", code, off)[0] + a - (va + off + 4 if typ == M.IMAGE_REL_I386_REL32 else 0)
        struct.pack_into("<I", code, off, v & 0xFFFFFFFF)
    return bytes(code)


def rows(ours, game):
    sm = difflib.SequenceMatcher(None, ours, game, autojunk=False)
    return sum(max(i2 - i1, j2 - j1) for t, i1, i2, j1, j2 in sm.get_opcodes() if t != "equal")


def job(args):
    head, funcs, texts, flags, keep = args
    WORK.mkdir(parents=True, exist_ok=True)
    known = M.names()
    exe = M.Exe(ROOT / "original" / "game" / "Battery.exe")
    with tempfile.TemporaryDirectory(dir=WORK) as d:
        src = [head]
        for k, t in enumerate(texts):
            for n, _ in funcs:
                t = re.sub(rf"\b{n}\b", f"{n}__{k}", t)
            src.append(t)
        Path(d, "a.c").write_text("\n".join(src))
        r = subprocess.run([str(ROOT / "tools/vc5/cl.sh"), "/nologo", "/c", "/W0", *flags, "/Foa.obj", "a.c"], cwd=d, capture_output=True, text=True)
        if not os.path.exists(d + "/a.obj"):
            if len(texts) == 1:
                return [None if not keep else r.stdout]
            h = len(texts) // 2         # one form with an error must not lose the others
            return job((head, funcs, texts[:h], flags, keep)) + job((head, funcs, texts[h:], flags, keep))
        obj = M.Obj(d + "/a.obj")
        out = []
        for k in range(len(texts)):
            one = []
            for n, va in funcs:
                code = linked(obj, f"_{n}__{k}", va, known)
                game = exe.read(va, len(code) + 24)
                one.append(0 if code == game[:len(code)] else max(1, rows(lines(code, va), lines(game, va)[:len(lines(code, va))])))
            out.append(tuple(one))
        return out


class Batch:
    def __init__(self, head, funcs, flags=("/O2",), size=24, jobs=6):
        self.head, self.funcs, self.flags, self.size = head, funcs, flags, size
        self.pool = ProcessPoolExecutor(jobs)
        self.seen = {}

    def scores(self, texts):
        new = [t for t in dict.fromkeys(texts) if t not in self.seen]
        parts = [new[i:i + self.size] for i in range(0, len(new), self.size)]
        for p, r in zip(parts, self.pool.map(job, [(self.head, self.funcs, p, self.flags, False) for p in parts])):
            self.seen.update(zip(p, r))
        return [self.seen[t] for t in texts]


if __name__ == "__main__":
    print(__doc__.strip())

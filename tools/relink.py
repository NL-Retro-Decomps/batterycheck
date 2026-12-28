#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The batterycheck contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Link a complete Battery.exe with the game's own linker, and compare it with the original.

    tools/relink.py [--ours]

Run src/check.sh first. The linker (VC5's LINK.EXE 5.10) gets:
  - our objects (.work/src/*.OBJ): every function, string and table that matches, at the original's place (/ORDER)
  - LIBC.LIB and the import libraries of the compiler
  - .work/link/ORIG.OBJ: the ranges that have no source yet, copied from your own original/game/Battery.exe
The report counts what came from where. A function that does not match is taken from the original,
or with --ours from our source: then the bytes differ. Nothing of this belongs in git.
Output: .work/link/Battery.exe and Battery.map.
"""
import argparse
import hashlib
import re
import struct
import subprocess
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "tools" / "vc5"))
from libmatch import members  # noqa: E402
from objmatch import IMAGE_REL_I386_DIR32, IMAGE_REL_I386_REL32, Obj, names  # noqa: E402

SRC, OUT = ROOT / ".work" / "src", ROOT / ".work" / "link"
EXE = ROOT / "original" / "game" / "Battery.exe"
LIBS = "advapi32 comctl32 gdi32 shell32 user32 winmm wsock32 version comdlg32 libc kernel32 oldnames".split()
BASE, TEXT, THUNKS, LIBC = 0x400000, 0x401000, 0x4406B0, 0x440720
# objects of LIBC with data only: before which function the original has them (from the order of their data)
LIBC_DATA_OBJECTS = [("__callnewh", ["__newmode"]), ("___initstdio", ["___lc_handle"]),
                     ("_wctomb", ["__cfltcvt_tab", "__pctype"]), ("___crtGetStringTypeA", ["___decimal_point"])]
# Imports of code that /OPT:REF dropped again. Nothing of them is left but their effect on LINK's sort (qsort, not stable) of the address
# table: with these counts at these places in the order of the libraries it comes out as in the original. SPECULATIVE: other counts give the
# same table, and which functions they were is not known (these are any that the game does not use)
UNUSED = {"advapi32": [(6, 1)], "gdi32": [(5, 1)], "user32": [(46, 1), (56, 3), (57, 1)], "winmm": [(2, 4)], "wsock32": [(12, 11)],
          "comdlg32": [(0, 2)], "kernel32": [(0, 2), (32, 7)]}
CODE, DATA, RDATA, BSS = 0x60000020, 0xC0000040, 0x40000040, 0xC0000080
COMDAT = 0x1000
GAME_RDATA, LIBC_RDATA = 0x446378, 0x446470
LIBC_DATA, CRT_TABLES = 0x44F940, 0x30
# zeroed data: the game's own (BSS1), LIBC's, then the common symbols of all (BSS2: C globals without a value)
BSS1, LIBC_BSS, BSS2, BSS_END = 0x4521F0, 0x46E88C, 0x46EC64, 0x4DC73C
EMPTY, EMPTY_NAME = 0x4522BC, "??_C@_00A@?$AA@"  # the string "": all zero, so it is between the zeroed variables
LIBC_COMMON = {"___piob": 0x4DB5E4, "__bufin": 0x4DB600, "__nstream": 0x4DC600, "___pioinfo": 0x4DC620, "__nhandle": 0x4DC720, "__crtheap": 0x4DC724,
               "___ismbcodepage": 0x4DC728, "___onexitend": 0x4DC72C, "___onexitbegin": 0x4DC730, "__FPinit": 0x4DC734,
               "__acmdln": 0x4DC738}


def coff(path, sections, undefined=()):
    """sections: (name, flags, align, bytes or a size, comdat selection or 0, [(symbol, offset)], [(offset, symbol, type)])"""
    strings, syms, index = bytearray(b"\0\0\0\0"), [], {}

    def name8(n):
        n = n.encode("latin-1")
        if len(n) <= 8:
            return n.ljust(8, b"\0")
        strings.extend(n + b"\0")
        return struct.pack("<II", 0, len(strings) - len(n) - 1)

    def sym(n, value, sec, cls, typ=0, aux=b""):
        index.setdefault(n, len(syms))
        syms.append(name8(n) + struct.pack("<IhHBB", value, sec, typ, cls, len(aux) // 18))
        syms.extend(aux[i:i + 18] for i in range(0, len(aux), 18))

    for i, (n, flags, _, raw, comdat, labels, rels) in enumerate(sections, 1):
        size = raw if isinstance(raw, int) else len(raw)
        syms_name = f"{n}"
        sym(f"{syms_name}", 0, i, 3, aux=struct.pack("<IHHIHBxxx", size, len(rels), 0, 0, 0, comdat))
        for s, off in labels:
            sym(s, off, i, 2, 0x20 if flags & 0x20 else 0)
    need = [s for x in sections for _, s, _ in x[6]]
    for s in [*undefined, *need]:
        if s not in index:
            sym(s, 0, 0, 2)
    head, body = b"", b""
    pos = 20 + 40 * len(sections)
    for n, flags, align, raw, comdat, _, rels in sections:
        size = raw if isinstance(raw, int) else len(raw)
        data = b"" if isinstance(raw, int) else bytes(raw)
        r = b"".join(struct.pack("<IIH", o, index[s], t) for o, s, t in rels)
        flags |= (align.bit_length() << 20) | (COMDAT if comdat else 0)
        head += n.encode().ljust(8, b"\0") + struct.pack(
            "<IIIIIIHHI", 0, 0, size, pos if data else 0, pos + len(data) if r else 0, 0, len(rels), 0, flags)
        body += data + r
        pos += len(data) + len(r)
    struct.pack_into("<I", strings, 0, len(strings))
    path.write_bytes(struct.pack("<HHIIIHH", 0x14C, len(sections), 0, pos, len(syms), 0, 0) + head + body + b"".join(syms) + strings)


class Game:
    def __init__(self):
        import pefile
        self.pe = pefile.PE(str(EXE))
        self.sec = {s.Name.rstrip(b"\0").decode(): (BASE + s.VirtualAddress, s.Misc_VirtualSize, s.get_data()) for s in self.pe.sections}
        self.imports = {i.address: (d.dll.decode().split(".")[0].lower(), i.name.decode() if i.name else i.ordinal)
                        for d in self.pe.DIRECTORY_ENTRY_IMPORT for i in d.imports}
        # the name table has them in the order in which the linker took them from the libraries
        self.pulled = [self.imports[i.address] for i in sorted((i for d in self.pe.DIRECTORY_ENTRY_IMPORT for i in d.imports if i.name),
                                                               key=lambda i: i.struct_table.AddressOfData)]

    def read(self, va, n):
        for lo, size, raw in self.sec.values():
            if lo <= va < lo + max(size, len(raw)):
                return raw[va - lo:va - lo + n].ljust(n, b"\0")
        raise SystemExit(f"{va:#x}: outside the image")


def matched():
    """name -> (address, matches) from the last src/check.sh"""
    out = {}
    for line in (SRC / "check.txt").read_text().splitlines():
        m = re.match(r"(MATCH|DIFFER)\s+(0x[0-9a-f]+)\s+(\S+)", line)
        if m:
            out[int(m[2], 16)] = (m[3], m[1] == "MATCH" and "REFS WRONG" not in line)
    return out


def imp_names():
    """(dll, name) -> __imp__Name@N, from the import libraries"""
    out = {}
    for lib in (x for x in LIBS if x not in ("libc", "oldnames")):
        p = next(p for p in (ROOT / ".work/toolchains/VC5SP3/LIB").iterdir() if p.name.lower() == lib + ".lib")
        for s in set(re.findall(rb"__imp__(\w+)@(\d+)", p.read_bytes())):
            out.setdefault((lib, s[0].decode()), f"__imp__{s[0].decode()}@{s[1].decode()}")
    return out


def split(p, o):
    """an object without COMDATs (/Od, or GNU as) again, with a section per function"""
    out = []
    for f in sorted(o.functions, key=lambda f: (f["sec"], f["value"])):
        sec = o.sections[f["sec"] - 1]
        lo, hi = f["value"], f["end"]
        labels, rels = [(f["name"], 0)], []
        for off, i, typ in sec["relocs"]:
            if not lo <= off < hi:
                continue
            s = o.symbols[i]
            name = s["name"]
            if s["cls"] != 2:  # a label of the function itself, such as a switch table's
                if s["sec"] != f["sec"] or not lo <= s["value"] < hi:
                    raise SystemExit(f"{p.name}: {f['name']} refers to {name}, outside the function")
                name = f"{p.stem}{name}"
                if (name, s["value"] - lo) not in labels:
                    labels.append((name, s["value"] - lo))
            rels.append((off - lo, name, typ))
        out.append((".text", CODE, 1, sec["raw"][lo:hi], 1, labels, rels))
    q = OUT / p.name
    coff(q, out)
    return q


def rebuild(p, o, game, funcs, learn):
    """an object with variables of its own (src/zlib): a section per function, table and string, and without the functions that the game
    does not have. Returns the new path and {address: (symbol, size, is it zeroed)} of the variables"""
    base, keep, out, data = {}, [], [], {}

    def name(s):
        """(symbol, what to add to the field)"""
        sec = o.sections[s["sec"] - 1] if s["sec"] > 0 else None
        if s["cls"] == 2 or s in o.functions:
            return s["name"], 0
        if sec["flags"] & 0x20:  # a label inside a function
            f = next(f for f in o.functions if f["sec"] == s["sec"])
            return f["name"], s["value"]
        return f"_{p.stem}_{s['sec']}", s["value"]

    def follow(n, at):
        """the addresses of what section n (which the original has at `at`) refers to"""
        for off, i, typ in o.sections[n - 1]["relocs"]:
            s = o.symbols[i]
            val, add = struct.unpack("<I", game.read(at + off, 4))[0], struct.unpack_from("<I", o.sections[n - 1]["raw"], off)[0]
            va = (val + at + off + 4 if typ == IMAGE_REL_I386_REL32 else val - add) & 0xFFFFFFFF
            if s["cls"] == 2:
                learn(s["name"], va)
            if s["sec"] > 0 and not o.sections[s["sec"] - 1]["flags"] & 0x20 and s["sec"] not in base:
                base[s["sec"]] = va - s["value"]
                keep.append(s["sec"])
                follow(s["sec"], va - s["value"])

    for f in o.functions:
        va = next((v for v, (n, _) in funcs.items() if o.func(n) is f), None)
        if va is not None:
            if not funcs[va][1]:
                raise SystemExit(f"{p.name}: {f['name']} does not match: not supported in a file with variables")
            keep.append(f["sec"])
            follow(f["sec"], va)
    for n in sorted(keep):
        sec = o.sections[n - 1]
        raw, rels, labels = bytearray(sec["raw"]), [], []
        for off, i, typ in sec["relocs"]:
            s, add = name(o.symbols[i])
            struct.pack_into("<I", raw, off, (struct.unpack_from("<I", raw, off)[0] + add) & 0xFFFFFFFF)
            rels.append((off, s, typ))
        if sec["flags"] & 0x20:
            labels = [(f["name"], 0) for f in o.functions if f["sec"] == n]
        else:
            labels = [(s["name"], s["value"]) for s in o.symbols.values() if s["sec"] == n and s["cls"] == 2]
        zeroed = bool(sec["flags"] & 0x80)
        if not sec["flags"] & (0x20 | COMDAT):
            labels.insert(0, (f"_{p.stem}_{n}", 0))
            want = bytearray(game.read(base[n], len(raw)))
            for off, _, _ in rels:
                want[off:off + 4] = raw[off:off + 4]
            if want != raw:
                raise SystemExit(f"{p.name}: the variables at {base[n]:#x} differ from the original's")
            data[base[n]] = (labels[0][0], len(raw), zeroed)
        out.append((".text" if sec["flags"] & 0x20 else ".bss" if zeroed else ".data", CODE if sec["flags"] & 0x20 else BSS if zeroed else DATA,
                    16 if sec["flags"] & 0x20 else 4, len(raw) if zeroed else raw, 2 if labels[0][0].startswith("??_C@") else 1, labels, rels))
    q = OUT / p.name
    coff(q, out)
    return q, data


def unalign(d, o, numbers):
    """alignment 1 for these sections (numbers from 1)"""
    for n in numbers:
        at = 20 + 40 * (n - 1) + 36
        struct.pack_into("<I", d, at, struct.unpack_from("<I", d, at)[0] & ~0xF00000 | 0x100000)


def anyof(d, o, numbers):
    """COMDAT selection "any" instead of "no duplicates", so the copy that comes first is used"""
    symptr, nsym = struct.unpack_from("<II", d, 8)
    i = 0
    while i < nsym:
        at = symptr + 18 * i
        sec, _, cls, naux = struct.unpack_from("<hHBB", d, at + 12)
        if cls == 3 and naux and sec in numbers:
            d[at + 18 + 14] = 2
        i += 1 + naux


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--ours", action="store_true", help="link our version of the functions that do not match")
    a = ap.parse_args()
    if not (ROOT / ".work/toolchains/VC5SP3/BIN/MSVCRT.DLL").exists():
        raise SystemExit("no MSVCRT.DLL next to LINK.EXE: copy DEVSTUDIO/VC/REDIST/MSVCRT.DLL from the VC++ 5.0 CD to .work/toolchains/VC5SP3/BIN")
    OUT.mkdir(parents=True, exist_ok=True)
    game, funcs = Game(), matched()
    where, clash = {}, []  # symbol -> address, as the original's own code has it

    def learn(s, va):
        if where.setdefault(s, va) != va:
            clash.append(f"{s}: {where[s]:#x} and {va:#x}")

    placed, objs, defined, wanted = {}, [], set(), []  # address -> (symbol, size)
    tables, zeroed = {}, {}  # variables of our source: the same
    for p in sorted(SRC.glob("*.OBJ")):
        o = Obj(p)
        rebuilt = None
        spare = [f for f in o.functions if not any(o.func(n) is f for n, _ in funcs.values())]
        if spare or any(s["name"] in (".data", ".bss") and s["raw"] and not s["flags"] & COMDAT for s in o.sections):  # GNU as writes empty ones
            rebuilt, data = rebuild(p, o, game, funcs, learn)
            for va, (n, size, zero) in data.items():
                (zeroed if zero else tables)[va] = (n, size)
            o = Obj(rebuilt)
        for f in o.functions:
            va = next((v for v, (n, _) in funcs.items() if o.func(n) is f), None)
            if va is None:
                raise SystemExit(f"{p.name}: {f['name']} has no address in check.txt")
            f["va"], f["ok"] = va, funcs[va][1]
        if any(not o.sections[f["sec"] - 1]["flags"] & COMDAT for f in o.functions):
            q = split(p, o)
            n = Obj(q)
            for f in n.functions:
                f.update({k: o.func(f["name"])[k] for k in ("va", "ok")})
            o = n
        elif rebuilt:
            q = rebuilt
        else:
            q = OUT / p.name
            q.write_bytes(p.read_bytes())
        d = bytearray(q.read_bytes())
        for s in o.symbols.values():
            if ";" in s["name"]:  # in an /ORDER file the rest would be a comment
                old, s["name"] = s["name"], s["name"].replace(";", ":")
                d = d.replace(old.encode("latin-1") + b"\0", s["name"].encode("latin-1") + b"\0")
        for f in o.functions:  # padding that the original does not have there
            sec = o.sections[f["sec"] - 1]
            code, n = sec["raw"], len(sec["raw"])
            while n and code[n - 1] == 0x90 and game.read(f["va"] + n - 1, 1) != b"\x90":
                n -= 1
            after = min((v for v in funcs if v > f["va"]), default=n + f["va"])
            while n and code[n - 1] == 0x90 and f["va"] + n > after:
                n -= 1
            sec["raw"] = code[:n]
            struct.pack_into("<I", d, 20 + 40 * (f["sec"] - 1) + 16, n)
        unalign(d, o, [f["sec"] for f in o.functions if f["va"] % 16])
        anyof(d, o, [f["sec"] for f in o.functions if not f["ok"]])
        q.write_bytes(d)
        objs.append((q, o))
        defined |= {s["name"] for s in o.symbols.values() if s["cls"] == 2 and s["sec"] > 0}
        wanted += [s["name"] for s in o.symbols.values() if s["cls"] == 2 and s["sec"] == 0]
        for f in o.functions:
            sec = o.sections[f["sec"] - 1]
            learn(f["name"], f["va"])
            if f["ok"] or a.ours:
                placed[f["va"]] = (f["name"], len(sec["raw"]))
            else:
                defined.discard(f["name"])
                wanted.append(f["name"])
            for off, i, typ in sec["relocs"] if f["ok"] else []:
                s = o.symbols[i]
                if s["cls"] == 2:
                    val, add = struct.unpack("<I", game.read(f["va"] + off, 4))[0], struct.unpack_from("<I", sec["raw"], off)[0]
                    learn(s["name"], (val + f["va"] + off + 4 if typ == IMAGE_REL_I386_REL32 else val - add) & 0xFFFFFFFF)
    strings = {}
    for _, o in objs:
        for s in o.symbols.values():
            if s["name"].startswith("??_C@") and s["sec"] > 0:
                raw = o.sections[s["sec"] - 1]["raw"]
                va = where.get(s["name"])
                if va is None or game.read(va, len(raw)) != raw:
                    print(f"string without a place: {s['name']} {raw[:40]!r}")
                else:
                    strings[va] = (s["name"], len(raw))
    for c in clash:
        print("two addresses:", c)
    known = names()
    twice = {f["name"] for _, o in objs for f in o.functions if not f["ok"]}  # also in our object: the first one counts
    orig = Orig(game, placed, {**strings, **tables}, zeroed, where, known, defined, wanted, twice)
    orig.size["resources"] = resources(game, OUT / "ORIG.RES")
    link(orig, objs, a)
    return report(game, orig, placed, strings, tables, a.ours)


class Orig:
    """the ranges without source, as COMDATs in one object"""

    def __init__(self, game, placed, strings, zeroed, where, known, defined, wanted, twice):
        self.order, self.sections, self.size = [], [], Counter()
        self.twice, self.address = twice, {}
        labels, self.undefined = {}, []
        data = game.sec[".data"][0] + CRT_TABLES
        imp = {s: n for s, n in ((s, s) for s in set(wanted)) if n.startswith("__imp__")}
        for s in dict.fromkeys(wanted):
            if s in defined or s in imp:
                continue
            va = where.get(s) or known.get(s.lstrip("_"))
            if va is None and (m := re.fullmatch(r"_\w+_([0-9a-f]{6})", s)):  # the name says it
                va = int(m[1], 16)
            if va is None:
                print("symbol without an address:", s)
            elif not THUNKS <= va < 0x446000:  # those come from the libraries
                labels.setdefault(va, []).append(s)
        self.labels = labels
        self.gaps(game, ".text", CODE, TEXT, THUNKS, placed)
        self.gaps(game, ".data", DATA, data, LIBC_DATA, strings)
        self.gaps(game, ".rdata", RDATA, GAME_RDATA, LIBC_RDATA, {})
        for s, va in LIBC_COMMON.items():
            if s not in labels.setdefault(va, []):
                labels[va].append(s)
        at = BSS1
        for va, (n, size) in sorted({**zeroed, EMPTY: (EMPTY_NAME, 4), LIBC_BSS: (None, 0)}.items()):
            if va > at:
                s = f"_orig_{at:x}"
                self.sections.append((".bss", BSS, 4, va - at, 1, [(s, 0), *self.take(at, va)], []))
                self.order.append(s)
                self.address[s] = at
            if n:
                self.order.append(n)
                self.address[n] = va
            at = va + (size + 3 & ~3)
        self.sections.append((".bss$z", BSS, 4, BSS_END - BSS2, 0, self.take(BSS2, BSS_END), []))
        for va in labels:
            if LIBC_DATA <= va < BSS1 or LIBC_BSS <= va < BSS2 or va >= BSS_END:
                print("inside LIBC's data:", hex(va), labels[va])
        self.library_calls(game, known)

    def take(self, lo, hi):
        return [(s, va - lo) for va in sorted(self.labels) if lo <= va < hi for s in self.labels[va]]

    def gaps(self, game, name, flags, lo, hi, have):
        at = lo
        for va in [*sorted(v for v in have if lo <= v < hi), hi]:
            if va < at:
                raise SystemExit(f"{have[va][0]} at {va:#x} starts inside the item before it")
            raw = game.read(at, va - at)
            if va > at and (len(raw) > 3 or raw.strip(b"\0") or self.take(at, va)):
                s = f"_orig_{at:x}"
                labels = [(s, 0), *self.take(at, va)]
                self.sections.append((name, flags, 1, raw, 2 if self.twice.intersection(x for x, _ in labels) else 1, labels, []))
                self.order.append(s)
                self.address[s] = at
                self.size[name] += len(raw)
            if va < hi:
                self.order.append(have[va][0])
                self.address[have[va][0]] = va
                at = va + have[va][1]

    def library_calls(self, game, known):
        """what the linker takes from the libraries, in the original's order: an object after the other, as they were first asked for.
        The ranges without source have no relocations, so the linker does not know what they need"""
        lib = ROOT / ".work/toolchains/VC5SP3/LIB/LIBC.LIB"
        raw = lib.read_bytes()
        n = struct.unpack_from(">I", raw, 68)[0]
        public = set(raw[72 + 4 * n:68 + int(raw[56:66])].split(b"\0"))
        libc = [next((s for s in (n, "_" + n) if s.encode() in public), None) for v, n in sorted((v, n) for n, v in known.items())
                if LIBC <= v < 0x446000]
        libc = [s for s in libc if s]
        target = {known[n]: s for n in known for s in (n, "_" + n) if s in libc and s != "__exit"}
        thunks = []
        syms = imp_names()
        for va in range(THUNKS, LIBC - 5, 6):
            op, at = struct.unpack("<HI", game.read(va, 6))
            if op == 0x25FF:
                thunks.append(syms[game.imports[at]].removeprefix("__imp_"))
        pulled = game.pulled[:game.pulled.index(("kernel32", "HeapFree"))]  # the rest is what LIBC needs
        for dll in (x for x in LIBS if x not in ("libc", "oldnames")):
            mine = [syms[i] for i in pulled if i[0] == dll] if dll != "wsock32" else ["__imp_" + s for s in thunks if (dll, s[1:].split("@")[0]) in syms]
            if dll == "comctl32":
                mine = ["__imp__InitCommonControls@0"]
            spare = iter(sorted(s for (d, _), s in syms.items() if d == dll and s not in mine and (d, _) not in game.imports.values()))
            for at, n in sorted(UNUSED.get(dll, ()), reverse=True):
                mine[at:at] = [next(spare) for _ in range(n)]
            self.undefined += mine
        for before, data in LIBC_DATA_OBJECTS:
            k = libc.index(before)
            libc[k:k] = data
        late = ("__strupr", "__stricmp")  # the game asks for strupr and stricmp: OLDNAMES.LIB, after everything else
        self.undefined += [*(s for s in libc if s not in late), "_strupr", "_stricmp"]
        # what the ranges without source ask for, as relocations: /OPT:REF drops what nothing refers to. The bytes come out the same
        for k, (name, flags, al, raw, sel, labels, _) in enumerate(self.sections):
            if name != ".text":
                continue
            raw, rels, va = bytearray(raw), [], int(labels[0][0][6:], 16)
            i = 0
            while i < len(raw) - 5:
                s = syms.get(game.imports.get(struct.unpack_from("<I", raw, i + 2)[0]))
                if s and (raw[i] == 0xFF and raw[i + 1] in (0x15, 0x25, 0x35) or raw[i] == 0x8B):
                    raw[i + 2:i + 6] = bytes(4)
                    rels.append((i + 2, s, IMAGE_REL_I386_DIR32))
                    i += 5
                elif raw[i] in (0xE8, 0xE9):
                    s = target.get((struct.unpack_from("<I", raw, i + 1)[0] + va + i + 5) & 0xFFFFFFFF)
                    if s:
                        raw[i + 1:i + 5] = bytes(4)
                        rels.append((i + 1, s, IMAGE_REL_I386_REL32))
                        i += 4
                i += 1
            self.sections[k] = (name, flags, al, raw, sel, labels, rels)
        for i in game.imports.values():
            if i not in syms and i[1] != 17:  # COMCTL32's InitCommonControls has no name there; startup.c asks for it
                print("import without a name:", i)


def resources(game, path):
    """the original's icons, dialogs and version info as a .res file (for LINK's CVTRES), in the order of their data"""
    def ident(e):
        if e.name is None:
            return struct.pack("<HH", 0xFFFF, e.id)
        return str(e.name).encode("utf-16-le") + b"\0\0"

    items = [(lang.data.struct.OffsetToData, lang.data.struct.Size, ident(typ), ident(name), lang.id, typ.id)
             for typ in game.pe.DIRECTORY_ENTRY_RESOURCE.entries for name in typ.directory.entries for lang in name.directory.entries]
    out = bytearray(struct.pack("<IIHHHHIHHII", 0, 32, 0xFFFF, 0, 0xFFFF, 0, 0, 0, 0, 0, 0))
    for rva, size, typ, name, lang, _ in sorted(items):
        ids = typ + name
        ids += bytes(-len(ids) % 4)
        out += struct.pack("<II", size, len(ids) + 24) + ids + struct.pack("<IHHII", 0, 0x1030, lang, 0, 0) + game.pe.get_data(rva, size)
        out += bytes(-len(out) % 4)
    path.write_bytes(out)
    return sum(i[1] for i in items)


def link(orig, objs, a):
    # /OPT:REF drops a COMDAT that nothing refers to, and the original has such code (padding, unused assembler functions): there it
    # was no COMDAT. So the read-only block, which always stays, refers to it: field + address = the original's four bytes
    used, ours = set(), set()
    for _, o in objs:
        for f in o.functions:
            ours |= {f["name"]} if f["ok"] else set()
            if f["ok"] or a.ours:  # a near miss is not in the program: what only it uses counts as unused
                used |= {o.symbols[i]["name"] for _, i, _ in o.sections[f["sec"] - 1]["relocs"]} - {f["name"]}
        for s in o.sections:
            if s["name"] == ".data":
                used |= {o.symbols[i]["name"] for _, i, _ in s["relocs"]}
    # tables of functions in the copied data, such as the effects of GALAXY: real references, so give them to the linker too. The bytes stay
    at = {orig.address[s]: s for s in ours if s in orig.address}
    for k, (n, flags, al, raw, sel, labels, rels) in enumerate(orig.sections):
        if n == ".data" and not flags & 0x80:
            raw, rels = bytearray(raw), list(rels)
            taken = {off for off, _, _ in rels}
            for off in range(-orig.address[labels[0][0]] % 4, len(raw) - 3, 4):
                s = at.get(struct.unpack_from("<I", raw, off)[0])
                if s and off not in taken:
                    struct.pack_into("<I", raw, off, 0)
                    rels.append((off, s, IMAGE_REL_I386_DIR32))
                    used.add(s)
            orig.sections[k] = (n, flags, al, bytes(raw), sel, labels, rels)
    lone = [labels[0] for n, _, _, _, sel, labels, _ in orig.sections if sel and not used.intersection(s for s, _ in labels)]
    lone = [s for s, _ in lone] + sorted(ours - used)
    k = next(k for k, s in enumerate(orig.sections) if s[0] == ".rdata")
    n, flags, _, raw, _, labels, _ = orig.sections[k]
    raw, rels = bytearray(raw), []
    if 4 * len(lone) > len(raw):
        raise SystemExit(f"{len(lone)} items without a reference: more than the read-only block can hold")
    for i, s in enumerate(lone):
        struct.pack_into("<I", raw, 4 * i, (struct.unpack_from("<I", raw, 4 * i)[0] - orig.address[s]) & 0xFFFFFFFF)
        rels.append((4 * i, s, IMAGE_REL_I386_DIR32))
    orig.sections[k] = (n, flags, 8, raw, 0, labels, rels)
    coff(OUT / "ORIG.OBJ", orig.sections, orig.undefined)
    (OUT / "order.txt").write_text("".join(s.removeprefix("_") + "\r\n" for s in orig.order), encoding="latin-1")  # LINK adds the underscore
    exe = OUT / "Battery.exe"
    exe.unlink(missing_ok=True)
    cmd = [str(ROOT / "tools/vc5/cl.sh"), "--link", "/NOLOGO", "/OUT:Battery.exe", "/MAP:Battery.map", "/ORDER:@order.txt", "/OPT:REF,NOICF",
           "/SUBSYSTEM:WINDOWS", "ORIG.OBJ", *(q.name for q, _ in objs), "ORIG.RES", *(x + ".lib" for x in LIBS)]
    log = subprocess.run(cmd, cwd=OUT, capture_output=True, encoding="latin-1").stdout
    (OUT / "link.log").write_text(log)
    lines = [x for x in log.splitlines() if "LNK4065" not in x and "LNK4089" not in x]  # both expected
    print("\n".join(lines[:25]))
    if not exe.exists():
        raise SystemExit("LINK.EXE made no exe")


def report(game, orig, placed, strings, tables, ours):
    import pefile
    path = OUT / "Battery.exe"
    pe = pefile.PE(str(path))
    good = True
    for s in pe.sections:
        n = s.Name.rstrip(b"\0").decode()
        va, size, raw = game.sec.get(n, (0, 0, b""))
        d = s.get_data()
        same = sum(x == y for x, y in zip(d, raw))
        first = next((i for i, (x, y) in enumerate(zip(d, raw)) if x != y), None)
        good &= same == len(raw) == len(d) and (BASE + s.VirtualAddress, s.Misc_VirtualSize) == (va, size)
        print(f"{n:7} {same} of {len(raw)} bytes equal" + (f", first difference at {va + first:#x}" if first is not None else ""))
        if (BASE + s.VirtualAddress, s.Misc_VirtualSize) != (va, size):
            print(f"        at {BASE + s.VirtualAddress:#x} size {s.Misc_VirtualSize:#x}, original {va:#x} size {size:#x}")
    code = sum(n for _, n in placed.values())
    text = game.sec[".text"][1]
    libc = BASE + game.pe.sections[0].VirtualAddress + text - THUNKS
    print(f"code: {code} bytes from src/, {libc} from the compiler's libraries, {orig.size['.text']} copied from the original, of {text}")
    print(f"from src/: {sum(n for _, n in strings.values())} bytes of strings, {sum(n for _, n in tables.values())} of tables; copied from the original: {orig.size['.data']} of .data, "
          f"{orig.size['.rdata']} of .rdata, {orig.size['resources']} of resources")
    # LINK writes the date, and (between the DOS part and "PE") how many objects of which tools it got: neither can come from source
    new, old = bytearray(path.read_bytes()), EXE.read_bytes()
    a, b = pe.DOS_HEADER.e_lfanew, game.pe.DOS_HEADER.e_lfanew
    size = game.pe.OPTIONAL_HEADER.SizeOfHeaders
    head = bytearray(new[a:size] + bytes(max(0, a - b)))[:size - b]
    head = bytearray(bytes(head).ljust(size - b, b"\0"))
    head[8:12] = old[b + 8:b + 12]
    if bytes(head) != old[b:size] or pe.OPTIONAL_HEADER.SizeOfHeaders != size:
        good = False
        print("the header differs in more than the date and the list of objects")
    new[:size] = old[:b] + head
    path.write_bytes(new)
    print("header: date and list of objects set to the original's")
    same = bytes(new) == old
    print(f"Battery.exe: {'identical to the original' if same else 'NOT identical'}, {len(new)} bytes, sha1 {hashlib.sha1(new).hexdigest()}")
    return 0 if same or ours else 1


if __name__ == "__main__":
    sys.exit(main())

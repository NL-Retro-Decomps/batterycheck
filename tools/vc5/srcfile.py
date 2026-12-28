# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The batterycheck contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Which file of src/ has a function, and what a copy of that file needs to compile elsewhere (for the search tools)."""
import re
import shutil
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent.parent


def find(addr):
    """the C file with the function at addr (0xADDR), by the address comment above it as src/check.sh reads it"""
    for f in sorted((ROOT / 'src').rglob('*.c')):
        if re.search(r'^/\* %s[: ]' % addr, f.read_text(), re.M):
            return f
    raise SystemExit(f'{addr} is not in src/')


def first(path):
    """the C file of the first function that a script of spellings names"""
    m = re.search(r'0x[0-9a-f]{6}\b', Path(path).read_text())
    if not m:
        raise SystemExit(f'{path} names no function (0xADDR)')
    return find(m[0])


def headers(d):
    """copy every header of src/ into folder d"""
    for h in (ROOT / 'src').rglob('*.h'):
        shutil.copy(h, d)


def flags(src):
    """the options of a file: its own cflags line, else those of src/check.sh"""
    m = re.search(r'^/\* cflags: (.*) \*/$', src, re.M)
    return m[1] if m else '/O2'

#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The batterycheck contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
# Run Visual C++ 5.0's cl (or link, lib, dumpbin) under Wine, headless.
#
#   tools/vc5/cl.sh [cl options] FILE.c        compile in the current directory
#   tools/vc5/cl.sh --link [link options]      LINK.EXE
#   tools/vc5/cl.sh --lib  [lib options]       LIB.EXE  (e.g. /LIST LIBC.LIB)
#   tools/vc5/cl.sh --dumpbin [options]        DUMPBIN.EXE
#
# Paths in arguments are Windows paths as Wine sees them: relative ones work
# from the current directory; absolute Linux paths are Z:\... (winepath -w).
# Toolchain: $MSVC5_DIR, else .work/toolchains/VC5SP3 (the game's: VS97 SP3),
# else .work/toolchains/VC5 (the CD as released) - tools/vc5-install.sh.
ROOT=$(cd "$(dirname "$0")/../.." && pwd)
VC=${MSVC5_DIR:-$ROOT/.work/toolchains/VC5SP3}
[ -n "${MSVC5_DIR:-}" ] || [ -f "$VC/BIN/CL.EXE" ] || VC=$ROOT/.work/toolchains/VC5
[ -f "$VC/BIN/CL.EXE" ] || { echo "no VC5 in $VC: tools/vc5-install.sh"; exit 1; }
export WINEPREFIX="$ROOT/.work/wine-vc5" WINEARCH=win32 WINEDEBUG=-all DISPLAY=
W=$(echo "Z:$VC" | tr / '\\')
export WINEPATH="$W\\BIN" INCLUDE="$W\\INCLUDE" LIB="$W\\LIB"
TOOL=CL.EXE
case "${1:-}" in
    # the linker sorts with qsort from msvcrt.dll, and the order of equal items ends up in the exe: not Wine's, but the one from the CD
    --link) TOOL=LINK.EXE; shift; export WINEDLLOVERRIDES="msvcrt=n,b" ;;
    --lib) TOOL=LIB.EXE; shift ;;
    --dumpbin) TOOL=DUMPBIN.EXE; shift ;;
esac
# a file, not a pipe: the first wine of a prefix leaves helpers behind that keep a pipe open for minutes
OUT=$(mktemp) || exit 1
trap 'rm -f "$OUT"' EXIT
wine "$W\\BIN\\$TOOL" "$@" > "$OUT" 2>&1 < /dev/null
RC=$?
tr -d '\r' < "$OUT"
exit $RC

#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The batterycheck contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
# Compile each C file of src/ and its folders with the game's compiler and compare every function
# with Battery.exe at the address in the comment above it.
#
#   src/check.sh            MATCH / DIFFER per function, then the count
#   CFLAGS="/Ox" src/check.sh    other options (default /O2: same bytes as /Ox so far);
#                                a file's own "/* cflags: ... */" line wins
#
#   JOBS=1 src/check.sh          files compiled at the same time (default 4, or half the processors if that is less)
#
# Objects go to .work/src/<NAME>.OBJ. Exit status 1 when the source does
# not compile; DIFFER lines are not failures (near misses are expected).
set -e
ROOT=$(cd "$(dirname "$0")/.." && pwd)
OUT="$ROOT/.work/src"
mkdir -p "$OUT"
cd "$OUT"
if [ -z "${JOBS:-}" ]; then
    JOBS=$(($(nproc) / 2))
    [ "$JOBS" -le 4 ] || JOBS=4
    [ "$JOBS" -ge 1 ] || JOBS=1
fi
rm -f ./*.part
cp "$ROOT"/src/*.h "$ROOT"/src/*/*.h .
export ROOT
# each src/*.c is one translation unit, as the game's own files were: VC5's
# code for a function can depend on what came before it in the same file.
# So the files can be compiled in any order; each one's result goes to <name>.part.
printf '%s\n' "$ROOT"/src/*.c "$ROOT"/src/*/*.c | xargs -d '\n' -n 1 -P "$JOBS" sh -c '
    SRC=$1
    base=$(basename "$SRC" .c)
    OBJ=$(echo "$base" | tr a-z A-Z).OBJ
    cp "$SRC" "$base.c"
    rm -f "$OBJ"
    # a file can pin its own options: a line "/* cflags: /Od /Oi */"
    FLAGS=$(sed -n "s|^/\* cflags: \(.*\) \*/\$|\1|p" "$SRC" | head -1)
    "$ROOT/tools/vc5/cl.sh" /nologo /c /W3 ${FLAGS:-${CFLAGS:-/O2}} /Fo$OBJ "$base.c" > "$base.log" 2>&1 || true
    if [ ! -f "$OBJ" ] || grep -q " error " "$base.log"; then
        cat "$base.log"
        exit 255    # xargs starts no more
    fi
    grep -i warning "$base.log" || true
    # "/* 0xADDR: ..." followed (after more comment lines) by "type name(" -> name addr
    awk "
        /^\/\* 0x[0-9a-f]+[: ]/ { addr = \$2; sub(\":\", \"\", addr); next }
        addr != \"\" && /^[A-Za-z_].*[A-Za-z_][A-Za-z0-9_]* ?\(/ {
            line = \$0; sub(/ ?\(.*/, \"\", line); n = split(line, w, /[ *]+/)
            print w[n], addr; addr = \"\"
        }
    " "$SRC" | "$ROOT/.work/venv/bin/python" "$ROOT/tools/vc5/objmatch.py" --list "$OBJ" > "$base.out" || true
    grep -v "^#" "$base.out" > "$base.part" || true
' sh || exit 1
: > check.txt
for SRC in "$ROOT"/src/*.c "$ROOT"/src/*/*.c; do
    cat "$(basename "$SRC" .c).part" >> check.txt
done
# src/*.s: what was assembler in the original and needs an instruction size that __asm cannot ask for; GNU as, from binutils
for SRC in "$ROOT"/src/*.s "$ROOT"/src/*/*.s; do
    [ -f "$SRC" ] || continue
    base=$(basename "$SRC" .s)
    OBJ=$(echo "$base" | tr a-z A-Z).OBJ
    rm -f "$OBJ"
    "$ROOT/.work/venv/bin/python" "$ROOT/tools/vc5/gas.py" "$SRC" "$OBJ"
    # "/* 0xADDR: ..." followed by "_name:" -> _name addr
    awk '
        /^\/\* 0x[0-9a-f]+: / { addr = $2; sub(":", "", addr); next }
        addr != "" && /^_[A-Za-z0-9_]+:/ { sub(/:.*/, ""); print $0, addr; addr = "" }
    ' "$SRC" | "$ROOT/.work/venv/bin/python" "$ROOT/tools/vc5/objmatch.py" --list "$OBJ" | grep -v '^#' >> check.txt || true
done
cat check.txt
echo "# $(grep -c "^MATCH" check.txt) of $(wc -l < check.txt) functions match, $(grep -c "REFS WRONG" check.txt) with wrong references"

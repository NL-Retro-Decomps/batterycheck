# tools/

Python 3 in `.work/venv` (`tools/setup.sh` makes it: capstone, pefile, pillow).
Every tool prints its usage with no arguments.

| Tool | Does |
|---|---|
| `pe.py FILE...` | PE summary: sha256, link time, linker version, sections, overlay, Rich header decoded, imports per DLL, compiler/library strings |
| `pe.py --imports FILE` | every import with its IAT address |
| `pe.py --va2off FILE 0xVA` / `--off2va` | convert between virtual address and file offset |
| `winrun.py` | drive the original under Wine on Xvfb: start/stop, key (real hold), keys, shot, the game's log (`docs/reference/running-the-original.md`) |
| `vc5/cl.sh [opts] FILE.c` | Visual C++ 5.0 `cl` under Wine, headless (`--link`, `--lib`, `--dumpbin` for the others); install with `tools/vc5-install.sh <CD image>` |
| `vc5/objmatch.py FILE.obj [NAME [0xVA]]` | each function of a COFF .obj: MATCH at its address (names file), or FOUND by searching `.text`; relocated fields masked, nop padding trimmed |
| `vc5/objmatch.py` MATCH lines | also check every masked global / call target against `data/battery_names.txt`: `REFS WRONG` names the ones that disagree |
| `vc5/objmatch.py --diff FILE.obj NAME 0xVA` | instruction listing ours/game side by side, differing rows marked; `# JUMP:` lines for jumps that go to another row (their operand is masked) |
| `vc5/objmatch.py --near FILE.obj [NAME]` | for functions not found: the most similar function start in the game and its differing-row count |
| `vc5/libmatch.py [-l\|-m] LIB...` | which functions of a static library occur in the game; `-m A B` lists those only one library version has (pinned SP3's LIBC) |
| `vc5/hybrid.py [--skip N,..] [--only N,..]` | link the objects of the last `src/check.sh` into a new `.hybrid` section of Battery.exe and `jmp` from each written function to ours (`.work/hybrid/Battery.exe`); self-checks every relocation of the matched functions against the original first |
| `vc5/batch.py` | a module: score many source forms of a function per second, one compile for a batch, real addresses compared |
| `vc5/asm2c.py 0xSTART 0xEND "PROTOTYPE"` | a starting point for a routine that was assembler in the original: `__asm` with labels and names |
| `vc5/gas.py FILE.s FILE.OBJ` | assemble a `src/*.s` file with GNU as into a Win32 object; `src/check.sh` runs it |
| `winrun.py start --exe PATH` | run another build (the hybrid) as `Hybrid.exe` in the game folder |
| `winmem.py EXPERIMENT.py` | start the original and read or write its variables while it plays (`experiments/rules.py`: keys, cheats, batteries, the boss) |
| `fields.py LIST` | give fields of structures other names; the compiler finds which uses belong to which structure |
| `rename.py [-n] LIST` | give functions and variables other names in the source, the notes and the tools at once, and keep the evidence in `data/battery_names.txt` |
| `relink.py [--ours]` | link `.work/src` into a complete `.work/link/Battery.exe` with the game's linker and compare it with the original; `--ours`: also our version of functions that do not match |
| `replay.py check SCRIPT` | play a script of `data/replays/` tick by tick in the original and the hybrid, and compare the state and every pixel; `self` compares the original with itself |
| `vc5/splittest.py` | compile `battery.c` as a file per subsystem and print which functions would stop matching |
| `vc5/variants.py FUNC 0xADDR FILE.py` | compile many spellings of one function (copies of battery.c that FILE.py puts in `V`) and print each one's differing-row count |
| `vc5/symshift.py [N...]` | rows of each near miss against the number of symbols before it: which ones depend on it, and the best number for `permute.py 0xADDR+N` |
| `vc5/aliasclimb.py SECONDS 0xADDR[+N] 'A=>B'... [START.c]` | climb over which references use the local pointer (`o->`) and which are written out (`objects[n].`), 15 copies to a build |
| `vc5/unalias.py 0xADDR START.c 'A=>B'` | takes the written-out references that are not needed out of a result of `aliasclimb.py` |
| `vc5/helpersweep.py HELPER SPEC.py [N]` | scores spellings of an inline helper on every function that calls it |
| `vc5/permute.py [--minutes M] [--slice S] [--helpers] 0xADDR[+N]...` | random rewrites of near misses that keep the meaning, keeping what lowers the row count (`JOBS`, `K` in the environment); state in `.work/permute/0xADDR/` |
| `vc5/permute_test.py [ROUNDS [SEED]]` | checks that the rewrites of `permute.py` keep the meaning: random copies of small functions, compiled with gcc and compared. Run it after adding a rule |
| `vc5/permmin.py 0xADDR[+N] [--apply]` | takes out of a permuter result what its score does not need |
| `vc5/nearrefs.py [NAME...]` | addresses and strings a near miss uses that the game's function does not (the row diff masks them) |
| `vc5/placesweep.py FUNC 0xADDR [LAST]` | the function's row count when moved after each of the last LAST functions in battery.c (its code follows what comes before it, GOTCHAS) |
| `vc5/declsweep.py FUNC 0xADDR` | the function's row count with 0..12 extra declarations before it (VC5's call-order tie-break, GOTCHAS) |
| `vc5/todo.py [MAXSIZE]` / `-d 0xADDR` | unnamed game functions, smallest first / one disassembled with names and strings |
| `vc5/nearmiss.py [--no-build]` | rank the near misses by differing rows into `src/nearmiss.txt`, keeping its hand-written status column |
| `vc5/declorder.py 0xADDR [--pairs]` | does it matter where a near miss's globals are declared? Tries each one as the last declared; changes nothing in `src/` |
| `progress.py [--no-build]` | `docs/progress/PROGRESS.md`, `docs/progress/BATTERYPROGRESS.HTML` (every function, searchable, near-miss diffs) and `.SVG` (the README badge) from a fresh `src/check.sh` |
| `ghidra/decomp.sh battery $PWD/original/game/Battery.exe` | Ghidra headless: apply `data/battery_names.txt`, add `battery_funcs.tsv` starts, dump every function to `.work/ghidra/battery.c` (~1 min) |
| `ghidra/fn.sh battery 0xADDR...` | print one function from that dump |

DREA's DOS tools (MZ/LE loaders, real-mode disassembler, Watcom and Turbo
Pascal matching, `dosrun.py`) are not copied: they do not apply to a PE. The
Watcom matching tools of `../wacky-re/tools/wc/` are the model for the VC5
ones this project will need (compile one function, compare it with the game
at its address, list the differences); those VC5 tools exist now in `tools/vc5/`.
`tools/vc5/ordersweep.py` sweeps a function's declaration orders in parallel
(`-j N`) and ranks them (see GOTCHAS).

Name per-session one-off probes `tools/probes/<topic>.py`; promote a probe to
`tools/` when a check or a second session uses it.

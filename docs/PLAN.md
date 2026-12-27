# Plan

Where the project stands and what is next. History is in git; do not keep a
session diary here.

## State

- Executables identified: `Battery.exe`, PE32, Visual C++ 5.0, static CRT,
  zlib 1.0.4, GALAXY XM player, JJ2 engine build of 9 April 1998
  (`docs/research/executables.md`). Data in early JJ2 formats, all
  read and checked against the files (`docs/research/formats.md`, `tools/j2*.py`).
- Harness: works. Wine 9.0 on Xvfb, `tools/winrun.py`; menu, new game,
  walking and jumping checked by screenshot. `tools/winmem.py` reads and writes
  the running game's variables. No debugger yet.
- Ghidra: whole-program dump in about a minute, 581 functions on the first
  pass; `data/battery_names.txt` now holds 1092 named addresses.
- Matching: the game's toolchain is pinned: VC5 + VS97 SP3 (linker 5.10.7303,
  SP3 compiler, SP3 LIBC), installed under Wine by `tools/vc5-install.sh`
  and run by `tools/vc5/cl.sh`. `tools/vc5/objmatch.py` (match, search, diff,
  near) and `tools/vc5/libmatch.py` compare .obj/.lib code with the game.
  Named by byte match: 107 CRT functions.
- zlib: all 40 functions match, from a changed copy of 1.0.4 ([src/zlib](../src/zlib/README.md)).
- Decompilation: `src/*.c` (and one routine in `src/unpack4.s`), each file one translation unit, types in
  `src/battery.h`, options per file in a `/* cflags: */` line. The counts are in
  [progress/PROGRESS.md](progress/PROGRESS.md). Every function is
  written. WRONG, corrected 2026-12-26: this said that the last 36 were tails and jump tables. They were whole functions: C with `__asm` in it,
  pixel loops in `__asm`, and nine from an assembler file.
- File boundaries: `compare_byte_0d` 0x411090 matches only first in its file
  (`src/f411090.c`), so a source file of the game starts there (STRONGLY
  SUPPORTED).
- Hybrid build: `tools/vc5/hybrid.py` puts every written function into a
  `.hybrid` section of the original exe and jumps there from the original's
  starts. 2026-12-26, with the 397 written functions in, all matched:
  `tools/replay.py` finds no difference in `rain` (2,661 ticks; `rain-nommx` with 395 matched). Screenshot of the run with 321 matched:
  `data/captures/hybrid/hybrid-361-walk.png`. Not exercised: the dialogs, full
  screen, the tile cache. `--skip` and `--only` also send
  pointers to a skipped function (the behaviour table) to the original.

- The whole exe: `tools/relink.py` links `src/`, LIBC and the import libraries with the game's linker. 2026-12-27: byte for byte
  the original (sha1 1362d99e...). Of the 281,644 bytes of code 204,507 come from `src/`, 21,884 from the libraries and 55,253 from the original.

- Hybrid, 2026-12-27: builds with 452 matched functions, zlib among them. The scripts `walk` (240 ticks) and `rain` (2,661 ticks) are the same in state and picture.

## Checks

| check | proves |
|---|---|
| `tools/check.sh` | every function that was byte-identical still is, with the right addresses |
| `tools/vc5/nearrefs.py` | a near miss uses no address or string that the game's function does not |
| `tools/relink.py` | with the linker's own rules, every function, string and import of ours is where the original has it, and every address in it is right |
| the hybrid | the written functions work together in the running game, as far as you play it |

`tools/replay.py` makes the hybrid a behaviour test: the same keys at the same tick, a clock that does not depend on the computer, and the state
and every pixel compared at each tick. 2026-12-26: 8 scripts, 23,273 ticks in the three levels, no difference (`data/captures/replay.txt`). 7,079
of those frames were drawn by `fn_4115a0`, then a near miss; it matches now. Not covered: sound, the menu, saving, the joystick, full screen, and anything the
scripts do not play; which functions they reach was not measured.

## What is left

1. `window_update_title` (0x42BBB0, `src/title.c`), the last function that does not match: the same instructions, but two stack slots
   are swapped.
2. The subsystems that [research/INDEX.md](research/INDEX.md) lists as open or
   not started: sound and the memory map among them.
3. The questions in [research/open-questions.md](research/open-questions.md).
4. The parts of the linked exe that are still copied from the original ([research/linking.md](research/linking.md)): the data tables as C, the
   resources as a script, the padding of the assembler files, and what is left of GALAXY.
5. GALAXY ([research/sound.md](research/sound.md)): the loaders for 669, AMFF, IT, XM, FAR, MOD, MTM, STM and ULT are not written, three functions in
   `src/galaxy/` do not match yet, and the assembler half needs `.s` files.
6. A port ([port/README.md](../port/README.md)).

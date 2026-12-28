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

- The whole exe: `tools/relink.py` links `src/`, LIBC and the import libraries with the game's linker. 2026-12-28: byte for byte
  the original (sha1 1362d99e...). Of the 281,644 bytes of code 259,620 come from `src/`, 21,884 from the libraries and 140 from the original.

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
of those frames were drawn by `layers_draw_soft`, then a near miss; it matches now. Not covered: sound, the menu, saving, the joystick, full screen, and anything the
scripts do not play; which functions they reach was not measured.

## What is left

Every function matches (2026-12-28). The goal now is a port for Windows, Linux and the browser, with downloads on the releases page. In this
order; each step ends with `tools/check.sh` at 581 of 581, and each batch with `tools/relink.py` still giving the original file:

1. **Names.** `tools/rename.py LIST` changes them everywhere at once.
   - Functions and most variables: done. What still has an address in its name has no known meaning yet, does nothing (`one_41b130`), or is a
     second name of an address, which has to go without changing the compiled code.
   - Fields (`tools/fields.py`): 72 done. `field_50` to `field_74` of `Object` stay: each behaviour uses them for something else.
   - To do: the fixed numbers (states, events, sounds, animation sets) and locals.
2. **Structure.** One header with every variable, its address and its meaning; one with the structures; `battery.c` split into a file per
   subsystem (`data/battery_subsystems.txt`). The compiler's code depends on what stands before a function in its file
   ([MATCHING.md](MATCHING.md)). Measured 2026-12-28 with `tools/vc5/splittest.py`: of the 359 functions in `battery.c` 339 still match in a file
   of their subsystem, with all declarations kept in their place. The 20 others need the right declarations before them
   (`tools/vc5/declsweep.py`) or another place. Not measured: the same with one shared header.
3. **The port** ([port/README.md](../port/README.md)): the same source with SDL3, 32-bit for Linux and Windows, and wasm32 for the browser. The game's
   `__asm`, DirectDraw and GALAXY's mixer need C in their place. The data tables that are not in `src/` yet
   ([research/linking.md](research/linking.md)) come from the player's own `Battery.exe`.
4. **Releases**: CI builds the three; a version tag gets the Windows and Linux downloads. No game files in them.

Beside that: the subsystems that [research/INDEX.md](research/INDEX.md) lists as open, and [research/open-questions.md](research/open-questions.md).

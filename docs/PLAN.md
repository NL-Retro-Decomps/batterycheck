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
   - Fixed numbers: events, object states and classes, player animations, sounds, animation sets, particles and exit states have names
     (`src/battery.h`, with where each kind of name comes from). `event_param`'s bit fields and the menu's Windows ids still are numbers.
   - To do: locals, a few at a time, where a function is worked on.
2. **Structure.** `battery.c` is split into 24 files with a header per subsystem, `structs.h` and `helpers.h` (2026-12-28, 581 of 581, relinked
   exe identical). What it took: [MATCHING.md](MATCHING.md), "Splitting". To do: one line per function on what it does, where that is
   missing, and the small files from before the split (`f407170.c`, `f411090.c`, `tiles.c`, `sprites.c`) into the same shape.
3. **The port** ([port/README.md](../port/README.md)): the same source with SDL3, 32-bit for Linux and Windows, and wasm32 for the browser. The
   first values of the variables ([research/linking.md](research/linking.md)) come from the player's own `Battery.exe`.
   - Linux: the menu and the levels work, with the 8-bit drawing in C. 2026-12-30: `tools/replay.py port` finds no difference with the original
     in the 9 scripts (28,113 ticks, state and picture; `data/captures/replay-port.txt`). Saving, loading and settings work; the saved game
     is the original's, byte for byte.
   - Sound works: GALAXY's player and mixer in C. 2026-12-30: `port/tests/soundtest.c` finds no difference with the original's code in the
     music of the three levels and in random patterns, in every sample and variable.
   - Windows: built with MinGW from the same source. 2026-12-30: the 9 scripts are the same there too, under Wine.
   - The browser: built with Emscripten. 2026-12-30: the 9 scripts are the same there too, in Node; `port/tests/page_test.py` plays and saves in
     Chromium and Firefox.
   - Gamepads: `port/src/pad.c`. Only tried with SDL's virtual one and a simulated one in a browser.
4. **Releases**: CI builds the three. A tag like `v1.0` makes a draft of a release with the Windows and Linux downloads, without game files
   ([port/README.md](../port/README.md), "Make a release"). To do: the first one.

Beside that: the subsystems that [research/INDEX.md](research/INDEX.md) lists as open, and [research/open-questions.md](research/open-questions.md).

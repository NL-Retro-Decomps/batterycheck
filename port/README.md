# The port

**Just started (2026-12-28): nothing to play yet.** First goal: a Linux window that shows the menu.

## Plan

The port compiles the same `src/` that matches the original, for 32-bit Linux, 32-bit Windows (MinGW) and wasm32, with SDL3. What the
source needs from outside, counted from the objects of `tools/check.sh`:

| What | How much | In the port |
|---|---|---|
| The game's variables that `src/` does not define | 668 | `src/vars.S`: one block with a label for each, written by `tools/vars.py`. Works on 32-bit Linux; not tried for Windows and wasm yet |
| Their first values | `.rdata` and `.data` | read from the player's own `Battery.exe` at the start, never shipped. To do, with the pointers in them corrected |
| Windows functions | 164 imports, and WSOCK32 and VERSION | a small `windows.h` of our own and the few that matter on SDL3: window, messages, time, files, palette. To do |
| Assembler | 22 files with `__asm` | C, compared with the original's routine on the same random memory. To do, the 8-bit drawing first |
| Sound | GALAXY's mixer and `waveOut` | the mixer in C, SDL3 for the output. To do |

The game starts in 640 x 480 with 8 bits per pixel (`game_main`, 0x401c80), so the menu needs only the 8-bit drawing.

## Conventions

This page has conventions from our earlier ports (redcat: C + SDL2 + Emscripten; cold: C + SDL2 with a
self-check binary), for whoever begins. The tools it names under `tools/real/` and `tools/le/` belong to those projects.

## Code

- Every function that implements an original routine names it in its
  comment: address, what it does, and the instruction behind any non-obvious
  constant (`/* 0x114b8: the first racer with the most points */`).
- Keep the original's data layout where files are read (structs with the
  offsets in comments); the port reads the player's own game files, it does
  not ship them.
- Original timing: if the game has no frame cap, pick a fixed rate and say
  so; port BIOS-tick delays as whole ticks (`(ms * 10 + 548) / 549` ticks of
  55 ms).
- Films and screens the original shows full-screen in mode 13h stretch to
  640 × 480 (2 × 2.4).
- A debug switch of the original (`/DEBUG`, a level select) is worth
  mirroring as a CLI flag: it is also the way to test.

## Testing without a human

- A headless mode: render N frames with a given input script and write the
  screen buffer as raw bytes or PNG (`tools/real/raw2png.py`), then compare
  with a dump from the original.
- Generators and rules: run the original's routine under Unicorn
  (`tools/le/emu.py`) and compare case by case with the port's, for
  thousands of seeds.
- A self-check binary that exits non-zero on failure (cold's `coldcheck`),
  plus a mutation list: each entry puts one fixed bug back and names the
  check that must then fail. A check that passes with its bug back proves
  nothing.
- For a one-off look at a state that is hard to reach by playing, add a
  temporary hook (an env variable that jumps there), take the screenshot
  under Xvfb, and remove the hook before committing.

## Layout that worked

```
port/
  CMakeLists.txt     desktop (SDL2) and core library targets
  src/               one file per subsystem (race.c, menu.c, smacker.c ...)
  tools/             generators of tables from the original (gen_*.py)
  web/               Emscripten build: shell.html, build.sh, serve.sh
```

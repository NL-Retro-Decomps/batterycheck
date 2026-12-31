# The port

The game on Linux, on Windows and in a browser, compiled from the same `src/` that matches the original, on SDL3. **2026-12-30: the menu and the three levels work, with
music and sound.** In the recorded games they are the same as the original's, tick by tick and pixel by pixel. Saving and loading work too, and a saved
game is the same file as the original's. Gamepads work in the menus too, which the original's joystick didn't.

## Play

Play it in the browser at <https://batterycheck.retrodecomps.nl/>, or download the program for Windows or Linux from the
[releases](https://github.com/NL-Retro-Decomps/batterycheck/releases/latest). Both need your own copy of the game.

From this repository, `port/play.sh <game folder>` builds the Linux version the first time and starts it. After a change in the source,
build it again yourself, as below.

## Build and run

You need your own copy of the game, CMake 3.24, Python 3, gcc with 32-bit support, and the 32-bit development packages of X11 or Wayland (CMake
names one that is missing). Sound needs the 32-bit library of PulseAudio, PipeWire or ALSA (the last also at build time). The window that asks for the game's
folder needs D-Bus (its headers at build time, the 32-bit library to run) or `zenity`. SDL3 is downloaded and built with it.

```sh
cd port
cmake --preset linux && cmake --build --preset linux -j 4
build/linux/batterycheck --game ../original/game
ctest --preset linux -j 4
```

For Windows, on Linux with the package `g++-mingw-w64-i686`:

```sh
cmake --preset windows && cmake --build --preset windows -j 4
```

`build/windows/batterycheck.exe` needs nothing beside it.

Without `--game` the program looks for the game in the current folder and then in its own. If it isn't there, it asks for the folder where the game is
installed and copies the game from it, once, to the folder `Game` next to the saved games (7 MB). To choose again, delete that folder. No copy? The
Internet Archive keeps [an image of the CD](https://archive.org/details/BATTERYCHECK), with the installer on it.

For a browser, with [Emscripten](https://emscripten.org) 7.0.5, the version of CI and of the website (another one can build a page that doesn't work; `EMSDK` set to its folder, as its `emsdk_env.sh` does):

```sh
cmake --preset web && cmake --build --preset web -j 4
python3 -m http.server --bind 127.0.0.1 --directory build/web/site
```

`build/web/site` is everything a web server needs, 2 MB, without anything of the game: the page asks for the player's own copy, a CD image, its
`Setup.exe` or the folder of the installed game, and links to the image on the Internet Archive. The game's files and the saved games stay in that browser.

Arrow keys and Enter in the menu; Alt+Enter switches the whole screen on and off. `--help` lists the options and says where saved games and settings go. The
game's folder is only read.

## Scenes

`--scene NAME` starts at an interesting place, without the menu: for a film, or to try something. `--scene list` names them all.

```sh
port/play.sh <game folder> --scene boss
port/play.sh <game folder> --scene random
port/play.sh <game folder> --scene rain,228,27     # any tile of binnen, rain or boss
```

F5 starts the scene again with everything in the level as it was, F6 goes to the next scene and F7 to the one before. `src/scene.c` has the table.
The original's cheats work too, such as `hhklm` to fly ([the list](../docs/research/input.md#cheats)).

## Make a release

Push a tag like `v1.0`. CI builds everything and makes a draft of a release with a `.zip` for Windows and a `.tar.gz` for Linux, without files of the
game. Read it, try the downloads, and publish it on GitHub. `release/` has the readme for players, the text of the release and `pack.sh`, which
puts a download together. The Linux program is built on Ubuntu 22.04, so that it also starts on older systems.

## How it works

| What the source needs from outside | In the port |
|---|---|
| gcc in place of VC5 | `tools/source.py` copies `src/` with C for the `__asm` blocks that stand between C. `src/` itself stays as it matches |
| 668 variables that `src/` does not define | `src/vars.S`: one block with a label for each, written by `tools/vars.py` |
| Their first values | `src/data.c` reads them from the player's own `Battery.exe`, and corrects the 285 pointers in them (`src/pointers.h`, addresses only) |
| Windows | `compat/windows.h` and `src/win32.c`: the functions the game calls, as far as one window needs them. The game draws through GDI (`-noddraw -noddrawwin`) |
| The window, keys, files | `src/video.c` and `src/files.c`, on SDL3 |
| Joysticks | `src/pad.c`, on SDL3: joystick 1 for the game. Its menus only know the keyboard, so there the pad presses the keys |
| The player's files | `src/chooser.c` asks for the installed game, `src/files.c` copies it |
| The registry | `src/registry.c`: `settings.txt` in the folder of the saved games |
| Addresses in a saved game | `src/saves.c` writes the original's numbers (`src/behaviour_list.h`), so each can read the other's |
| `qsort` and `rand` | `src/libc.c`: with the original's order and numbers. The colours of water depend on the order of equal items |
| Drawing in assembler | `src/draw.c`: C, 8 bits per pixel. `tests/drawtest.c` compares it with the original |
| A browser | `web/game.js` keeps the files and starts the game, `web/index.html` is the page (`web/page.css` its looks, with the typefaces of retrodecomps.nl). The game waits inside its own loops, so it needs Emscripten's `ASYNCIFY` |
| The game on a CD | `web/cd.js` unpacks a CD image or the installer in the browser ([the format](../docs/research/executables.md#the-installers-files)) |
| Dialogs, the network, the debug window | `src/stubs.c`: left out |
| Sound: GALAXY | The loaders are compiled from `src/galaxy/`. `src/galaxy.c`: the player and the mixer, which are assembler in the original, in C. `tests/soundtest.c` compares them with it |
| The output of the sound | `src/audio.c`, on SDL3. 16 bits and stereo always; the original mixes the music further ahead |

VC5 works out the arguments of a call from the last to the first, clang from the first to the last. Three calls take two random numbers each;
`tools/source.py` writes their order out. WebAssembly also stops at a call with the wrong number of arguments, which x86 lets pass: the list
`CALLS` in the same file has those.

The game's files are compiled with `-O0`: some variables have two names, and an optimizing gcc takes them for two variables.

## Tests

- `tests/drawtest.c` puts the original's machine code at its own address, gives it and `src/draw.c` the same random pictures, tiles and layers, and
  compares the screens and masks. It needs `original/game/Battery.exe` and an x86 computer, so CI can't run it.
- `tests/soundtest.c` does the same for `src/galaxy.c` with the music of each level: first as it is, then with random patterns that have every
  effect, with samples of the game's kind over it. Every sample of the sound and every variable has to be the same.
- `tools/replay.py port data/replays/*.txt` plays recorded games in the port and compares each tick with the original: the state and every pixel.
  `tools/replay.py windows` does it with the Windows program under Wine, and `tools/replay.py web` with the browser's in Node. About a minute, without a window. It needs the game, and Wine for the original's side the first time. `src/replay.c` is the port's half of it.
- `tests/page_test.py` uses the page as a player does, in Chromium or Firefox: it chooses the game's folder or CD image, plays, saves, loads the page again and
  looks whether the saved game is still there and whether there was sound. It needs the game and Playwright.
- `node tests/cd_test.js ../original/game ../original/cd/setup/Setup.exe` compares what `web/cd.js` unpacks with the installed game.
- For a run without hands: `PORT_KEYS=2000:28,3000:0d` presses keys (milliseconds, Windows' key number in hexadecimal),
  `PORT_PAD=2000:1,2100:0` holds buttons of a gamepad that isn't there (`pad_test` in `src/pad.c` has the numbers), `PORT_SHOTS=2500:menu.bmp` saves the picture, `PORT_EXIT=4000` ends the program, `PORT_LOG=1` prints the game's log and `PORT_QUIET=1` leaves
  message boxes out. The menu came out the same as the original's under Wine, pixel for pixel (2026-12-28).

## Conventions

From our earlier ports (redcat: C + SDL2 + Emscripten; cold: C + SDL2 with a self-check binary). The tools named here under `tools/real/` and
`tools/le/` belong to those projects.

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

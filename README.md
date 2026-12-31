<div align="center">

# Battery Check

[![CI](https://github.com/NL-Retro-Decomps/batterycheck/actions/workflows/ci.yml/badge.svg)](https://github.com/NL-Retro-Decomps/batterycheck/actions/workflows/ci.yml)
[![Port](https://github.com/NL-Retro-Decomps/batterycheck/actions/workflows/port.yml/badge.svg)](https://github.com/NL-Retro-Decomps/batterycheck/actions/workflows/port.yml)
[![License: GPL-3.0-or-later](https://img.shields.io/badge/License-GPL--3.0--or--later-blue.svg)](LICENSE)

<!-- status -->
| Matching | Port | Progress |
|---|---|---|
| 413 of 413 functions (100.0%) | [Play in the browser](https://batterycheck.retrodecomps.nl/) | [All functions](https://nl-retro-decomps.github.io/batterycheck/progress/BATTERYPROGRESS.HTML) |
<!-- /status -->

<img src="docs/media/cover.jpg" width="220" alt="The cover of the CD-ROM: Batteryman, a yellow and orange robot with a battery for a body, leaps below the Battery Check logo. Dutch text: Actie loopt van 9 mei t/m 20 juni 1998, and Gratis cd-rom bij inlevering van 15 lege batterijen">

</div>

> [!IMPORTANT]
> **The game is not included.** You need your own copy of the Battery Check CD; the Internet Archive keeps [an image of it](https://archive.org/details/BATTERYCHECK). Nothing here changes or redistributes the original files.

A study of **Battery Check** (1998), a Dutch Windows 95 platform game that Orange Games made for Stibat's battery-recycling campaign, and a
rebuild of its program in C that compiles back to the same machine code. A port of that source runs the game on today's Windows and Linux and in
the browser.

![The original game: in the first level, Binnen, Batteryman runs right past a battery-powered machine and jumps](docs/media/battery-walk.gif)

Battery Check runs on a build of the Jazz Jackrabbit 2 engine dated 9 April 1998, with earlier versions of JJ2's file formats. Batteryman
runs through levels of conveyor belts, lifts, pumps and water. Each machine runs on a battery holder he has to put a fresh battery in, while
his own charge runs down.

The research notes say how the original works, worked out from `Battery.exe` and its data, and from experiments with it running under Wine.

<p>
  <img src="docs/media/menu.png" width="49%" alt="The main menu: the Battery Check logo, Batteryman, and the buttons Nieuw spel, Spel laden and Stoppen">
  <img src="docs/media/binnen.png" width="49%" alt="The start of the first level, Binnen: Batteryman on a teal tiled floor next to a battery holder, the full and empty battery counters at the top, the energy bar between them">
</p>

All of these are the original `Battery.exe`, captured under Wine.

## Play

Play it at <https://batterycheck.retrodecomps.nl/>, with your own copy of the game: an image of the CD, its `Setup.exe` or the folder of the
installed game. The game and your saved games stay in your browser.

For Windows and Linux there are [downloads](https://github.com/NL-Retro-Decomps/batterycheck/releases/latest). The first time, the program asks
for the folder where the game is installed.

From this repository on Linux, point the launcher at that folder (the one with `Battery.exe` in it). It builds the port the first time:

```sh
port/play.sh <game folder>
port/play.sh <game folder> --fullscreen
```

[port/README.md](port/README.md) has the keys and the options, and says how to build the port for all three.

| Port feature | Details |
|---|---|
| Platforms | Linux and Windows (SDL3), and the browser via Emscripten (WebAssembly) |
| The game | The menu and the three levels, with music and sound. Saved games are the same files as the original's |
| Controls | Keyboard and gamepad, in the menus too |

### The original with our code in it

The matching source also runs inside the original, as a hybrid: `tools/vc5/hybrid.py` links every function we have written
into a new section of the original `Battery.exe` and jumps there from each original function, so the game plays with our code in it. After
the [setup](#setup):

```sh
tools/install-game.sh                           # a Wine prefix in .work/wine with the game in it
.work/venv/bin/python tools/winrun.py start     # the original, on a hidden display
src/check.sh && .work/venv/bin/python tools/vc5/hybrid.py                    # build the hybrid
.work/venv/bin/python tools/winrun.py start --exe .work/hybrid/Battery.exe   # and run it
```

[Running the original](docs/reference/running-the-original.md) explains the keys, screenshots and the game's log.

## How it works

```mermaid
flowchart LR
    SRC["src/ (game C, GALAXY, zlib)"]

    subgraph Matching["Matching build (VC5 SP3 under Wine)"]
        CMP["Compare vs original/game/Battery.exe"]
        HYB["tools/vc5/hybrid.py (hybrid exe)"]
        REL["tools/relink.py (byte-exact Battery.exe)"]
        CMP --> HYB
        CMP --> REL
    end

    subgraph Port["Port (port/)"]
        LIN["Linux (SDL3)"]
        WIN["Windows (SDL3)"]
        WEB["Browser (Emscripten / Wasm)"]
    end

    SRC --> CMP
    SRC --> LIN
    SRC --> WIN
    SRC --> WEB
```

## Matching decompilation

<a href="https://nl-retro-decomps.github.io/batterycheck/progress/BATTERYPROGRESS.HTML"><img src="docs/progress/BATTERYPROGRESS.SVG" width="40%" alt="Battery.exe: the share of the program's functions that compile to the original's bytes"></a>

`src/` is compiled with the compiler and options the game was built with: Visual C++ 5.0 with Service Pack 3, `/O2`, under Wine. Each
function is compared byte for byte with the original at the same address, and counts only when the bytes are the same and every address it
uses is the right one.

<!-- progress: written by tools/progress.py -->
Of the game's own 413 functions 413 match. All of the game's own code matches. What lies between the functions is filler (bytes 0x90 and 0xCC).
The libraries in the program: zlib 40 of 40, GALAXY 128 of 128. The picture counts all 581 functions.
<!-- /progress -->

The picture also counts the two libraries inside the program that need rebuilding: zlib, which the developers had changed, and the GALAXY
music player. The C runtime comes straight from the compiler.

The [progress page](https://nl-retro-decomps.github.io/batterycheck/progress/BATTERYPROGRESS.HTML) lists every function: search it, filter
it by status or subsystem, and click a near miss to see its instruction diff against the game. [`PROGRESS.md`](docs/progress/PROGRESS.md)
has the same numbers as tables. [`docs/MATCHING.md`](docs/MATCHING.md) describes the workflow and [`docs/COMPILER.md`](docs/COMPILER.md)
the compiler.

```sh
tools/check.sh                                  # compile everything, and name each function that no longer matches
src/check.sh                                    # the result of every function
.work/venv/bin/python tools/progress.py         # rewrite the progress pages and the numbers above
.work/venv/bin/python tools/vc5/objmatch.py --diff .work/src/FILE.OBJ NAME 0xADDR       # where one function differs
```

### The whole program

`tools/relink.py` links these objects with the game's own linker into a complete `Battery.exe`, byte for byte the original. Not everything in it
comes from source yet: the tool copies what is missing from your own `original/game/Battery.exe` (the GALAXY music library, most of the data
and the icons and dialogs) and prints how much that is.

```sh
src/check.sh && .work/venv/bin/python tools/relink.py     # .work/link/Battery.exe, compared with the original
```

## Setup

<details>
<summary>Setup (for building the matching decompilation)</summary>

You need Linux with Wine (including its 32-bit part), Python 3, your own CD, and Visual C++ 5.0 Professional with the Visual Studio 97
Service Pack 3. The compiler is not included; [`docs/COMPILER.md`](docs/COMPILER.md) explains which images you need.

```sh
tools/setup.sh                                  # says what is missing, and makes .work/venv
tools/vc5-install.sh <VC5 CD image> <SP3>       # the compiler, under Wine
```

The CD and the installed game go in `original/`, untouched: see [`original/README.md`](original/README.md). `original/SHA256SUMS` lists the
files the notes were made with, and `tools/setup.sh` compares yours with it.

</details>

## Layout

| Path | Contents |
|---|---|
| `src/` | The decompiled game. Each near miss has a `differs:` note, and `src/nearmiss.txt` ranks them |
| `src/galaxy/` | The GALAXY Music System in the program, as far as it is rebuilt ([sound.md](docs/research/sound.md)) |
| `src/zlib/` | The program's changed copy of zlib 1.0.4, under [zlib's own license](src/zlib/README.md) |
| `tools/` | Setup and checks, readers for the game's file formats, running the original; [`tools/README.md`](tools/README.md) lists them |
| `tools/vc5/` | Compiler driver, function comparison, library matching, variants, the hybrid build |
| `tools/ghidra/` | Ghidra headless dump of every function, with the names applied |
| `data/` | Function names with their evidence, the subsystem grouping; `captures/` has recordings of the original and the hybrid |
| `original/` | Where your copy of the game goes; only checksums are in git |
| `docs/` | [The plan](docs/PLAN.md), [matching](docs/MATCHING.md), [the compiler](docs/COMPILER.md), [gotchas](docs/GOTCHAS.md), [the research method](docs/METHOD.md) |
| `docs/research/` | [What has been established](docs/research/INDEX.md) about the game, by subsystem, and [open questions](docs/research/open-questions.md) |
| `docs/reference/` | [Running the original](docs/reference/running-the-original.md), and traps from earlier projects |
| `docs/progress/` | The generated progress pages |
| `port/` | [The port](port/README.md): `src/` on SDL3, for Linux, Windows and the browser |

## Contributing

[`CONTRIBUTING.md`](CONTRIBUTING.md) says how to help, and [`docs/PLAN.md`](docs/PLAN.md) what is left.

Each finding in the notes is labelled CONFIRMED, STRONGLY SUPPORTED, LIKELY or SPECULATIVE. An inference is never presented as fact. A
matching function proves that the C does what the game's code does. A near miss does not.

## Credits

<details>
<summary>Credits</summary>

- The game: Orange Games for Stibat, 1998, on the Jazz Jackrabbit 2 engine. The cover image is cut from the game's main menu.
- The matching workflow follows [fnv_decomp](https://github.com/momusdigital/fnv_decomp).
- [Capstone](https://www.capstone-engine.org) and [Ghidra](https://ghidra-sre.org) take the original's code apart.

</details>

## License

Our code and notes are under the [GNU General Public License, version 3 or later (GPL-3.0-or-later)](LICENSE), with an additional
attribution term under GPL section 7(b) (see [NOTICE.md](NOTICE.md)). Any work containing this material must preserve the credit text
("Based on the Battery Check decompilation by NL Retro Decomps / https://github.com/NL-Retro-Decomps/batterycheck") in its Appropriate
Legal Notices. New contributions come in under GPL-3.0-or-later with this term.

Earlier versions published under the MIT License retain their notice in [LICENSES/MIT.txt](LICENSES/MIT.txt). `src/zlib/` is under zlib's
license ([`zlib.h`](src/zlib/zlib.h)).

The license does not cover the game. Battery Check, its program, its data and its artwork are the property of their rights holders. This
repository contains no game data and is meant for people who own the game. It is a fan project, not affiliated with Orange Games, Stibat or
their successors.

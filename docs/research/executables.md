# Executables

Status: OPEN (identification done; compiler options, library list and source
file names not yet).

## Battery.exe (the game)

`original/game/Battery.exe`, 359 936 bytes,
sha256 `67772fe8…5912`. Everything below from `tools/pe.py` unless noted.

| | | Level |
|---|---|---|
| Format | PE32, i386, GUI subsystem, OS 4.0 | CONFIRMED |
| Link time | 1998-04-17 10:46:26 UTC (PE header) | CONFIRMED |
| Build stamp | `GRADE (Win32, Build 98-98) Apr  9 1998 13:28:33` (string; `__DATE__`/`__TIME__` of one source file) | CONFIRMED (string) |
| Linker | 5.10, Rich header `Cvtomf510` build 7303: Visual C++ 5.0 with a service pack | STRONGLY SUPPORTED |
| Compiler | Visual C++ 5.0 **with Visual Studio 97 Service Pack 3** (SP3's C1/C2 behind `cl` 11.00.7022). zlib's `inflate` (1064 bytes, 0x42b0f0) is byte-identical when compiled with SP3's compiler and differs with the CD's original one | CONFIRMED (byte match, 2026-11-17) |
| Options | `/O2`, `/Ox` and `/Ogityb1 /Gs` give the same zlib bytes; the exact set is not pinned yet. Game code: `/O2` matches 102 functions (`/O2` and `/Ox` give identical game bytes, `/O1`, `/Ot`, `/Os` do not, so only /O2 vs /Ox is undecidable from the bytes); the event template file (0x407170) was built with `/Od /Oi` (CONFIRMED: 1272-byte match, `src/f407170.c`), so options differed per source file | OPEN |
| Assembler objects | 2 OMF objects through cvtomf: MASM 6.x modules (the blitters?) | CONFIRMED that 2 exist; what they are is open |
| Image | base 0x400000, entry 0x440d50, **no relocations** (always loads at 0x400000) | CONFIRMED |
| Sections | `.text` 0x401000 (0x44c2c), `.rdata` 0x446000, `.data` 0x448000 (0x9473c in memory, 0xa200 on disk: ~0x8a000 of BSS), `.rsrc` 0x4dd000 | CONFIRMED |
| C runtime | statically linked **SP3** `LIBC.LIB`: 143 of its functions occur byte for byte (`tools/vc5/libmatch.py`), against 131 of the CD's original `LIBC.LIB`; the 12 extra (`_output`, `fast_error_exit`, `__setmbcp`, `tolower`, ...) match only SP3's, none only the original's. The CRT sits at the end of `.text`, from about 0x440720 (`vsprintf`) | CONFIRMED |
| Libraries in it | zlib 1.0.4 (`deflate 1.0.4` / `inflate 1.0.4` banners); GALAXY Music System v4.00b by Carlo Vogelsang (XM player, `Non commercial beta license for Epic MegaGames`) | CONFIRMED (strings) |
| Imports | KERNEL32 71, USER32 69, GDI32 32, WINMM 15, WSOCK32 15, ADVAPI32 6, VERSION 3, COMCTL32 1, SHELL32 1; `ddraw.dll`, `DSOUND.DLL`, `RICHED32.DLL` are loaded at run time (strings) | CONFIRMED |

### Layout of `.text`

| Range | What | Level |
|---|---|---|
| 0x401000 .. 0x42af30 | the game's own code (not yet split by source file) | |
| 0x42af30 .. 0x42ba30 | zlib: `inflate.c` (`inflateEnd` 0x42af30, `inflate` 0x42b0f0), `adler32` 0x42b790, `zcalloc`/`zcfree` 0x42ba00 | CONFIRMED (byte matches) |
| 0x42ba30 .. 0x42e010 | the game's own code again: title bar, network (`NET:` log lines), debug window, splash screen (`DDSplashClass`). It calls the game's `log_printf` and memory manager and uses the game's resources. Counted under GALAXY until 2026-12-27, which was wrong | CONFIRMED (calls and strings) |
| 0x42e010 .. 0x439160 | GALAXY Music System, from its default malloc and file functions on | STRONGLY SUPPORTED (0x435203 to 0x435298 point to them) |
| 0x439160 .. 0x439db0 | zlib: `inflate_codes`, with `inflate_fast` inlined in it | CONFIRMED (byte match) |
| 0x439db0 .. 0x43b6f0 | zlib inflate internals (infblock, infutil, inftrees) | CONFIRMED (byte matches) |
| 0x43b6f0 .. 0x43cb60 | zlib deflate.c | CONFIRMED (byte matches) |
| 0x43cb60 .. 0x43e760 | GALAXY's assembler: mixer code that changes itself (0x43cb60 holds the placeholder 0xc0dec0de). Counted under zlib until 2026-12-27, which was wrong | STRONGLY SUPPORTED (GALAXY calls it at 0x43786b and 0x43789e) |
| 0x43e760 .. 0x4406b0 | zlib trees.c | CONFIRMED (byte matches) |
| 0x4406b0 .. 0x440720 | jumps to WSOCK32 and VERSION | CONFIRMED (disassembly) |
| 0x440720 .. 0x445c2c | VC5 SP3 LIBC | CONFIRMED (byte matches) |

The game's zlib is a changed copy of 1.0.4, and all its 40 functions match (CONFIRMED, 2026-12-27):
[src/zlib/README.md](../../src/zlib/README.md) lists what the developers changed. No public release from 1.0-pre to 1.1.4 matches better.

### Engine

Jazz Jackrabbit 2's engine: STRONGLY SUPPORTED.
For: messages that name the other game (`Make sure Jazz Jackrabbit 2 has been
installed correctly…`, `Please solve this problem and restart Jazz Jackrabbit
2.`), JJ2's data formats (`docs/research/formats.md`), the `Orangegames` and Epic
strings, the engine name `GRADE` in the log. The build is dated 9 April 1998,
and its data formats are older than retail JJ2's (`formats.md`), so this is
not the retail JJ2 code (LIKELY: no retail `Jazz2.exe` compared yet).

## The CD's other programs

All four are VC5 (linker 5.10, cvtres 1668) and from one build of Orange
Games' own installer kit (linked 1998-04-16 within 15 s of each other).
Not part of the decompilation.

| File | What | Notes |
|---|---|---|
| `cd/setup/Setup.exe` | installer wizard | 12 MB overlay at file offset 0x18a00, magic `DiDi`, then `0xDEADBABE`; holds the game files and a DirectX 5 redistributable (`Redist\DirectX\…` names). Its format: "The installer's files" below: `original/game` came from running it under Wine (`original/README.md`) |
| `cd/AutoRun.exe` | CD autorun menu | 2237-byte overlay, magic `DEADBABE`, `-AR-` |
| `game/UnInst.exe` | uninstaller | reads `UnInst.j2` (magic `DDUnInst`), the install log the installer writes |

## The installer's files

CONFIRMED (2026-12-30): `port/web/cd.js` takes the 12 files the port needs out of `Setup.exe` with this, the same as `original/game` byte for byte
(`port/tests/cd_test.js`); an experiment did it with all 14 that the installer copies. The overlay starts with 40 bytes: `DiDi`, `0xDEADBABE` and
numbers whose meaning is unknown. Then a record for each file, all numbers little-endian:

| Offset | What |
|---|---|
| 0 | `FILE` |
| 4 | size of the file, 32 bits |
| 8 | bytes of packed data after the name, 32 bits |
| 12 | unknown |
| 24 | number of the group, 16 bits: 0 programs and readme, 1 animations, data and tiles, 2 levels, 3 music, 4 and up DirectX (STRONGLY SUPPORTED: only 0 to 3 were unpacked) |
| 28 | length of the name, 16 bits; then the name |

The packed data: a 16-bit size for each block of 16384 bytes of the file, then the blocks. A block is the CRC-32 of its contents and a piece of a zlib
stream. The pieces of all files in a group are one stream, so only the first file of a group starts with a zlib header.

## Toolchain install notes (2026-11-17)

- The VC5 CD keeps the compiler uncompressed (no setup needed) and carries the CRT source
  (`VC\CRT`). SP3's `VC\BIN` holds only `CVTRES.EXE`; its C1/C2/LINK sit elsewhere on the
  disc (`tools/vc5-install.sh` encodes this).
- The Rich header has no compiler entries (VC5's `cl` did not stamp them), so the compiler
  had to be pinned by byte match.
- `WinMainCRTStartup` 0x440d50 (416 bytes) is byte-identical to the CD's pre-SP3 CRT
  (masked compare), so it cannot tell the CRT versions apart; `_output` and the other 11
  SP3-only functions can. CONFIRMED

## Traps

- `UnInst.j2` is written by the installer for this install (it holds the
  install path), so its checksum is only valid for an install to
  `C:\Games\Battery`.

# Research index: read this first, then open ONE file

How to work: `docs/METHOD.md`. Status: **CLOSED** = confirmed and pinned by a
check, do not re-derive; **OPEN** = work remains (say what).

| Question | File | Status |
|---|---|---|
| Executables: format, compiler, libraries, engine, the CD's other programs | `executables.md` | OPEN (options, library split) |
| File formats: J2L levels, J2T tilesets, J2A animations, J2D data, XM music | `formats.md` | OPEN (J2L, J2T, J2A and J2D read; some fields open) |
| Memory map: sections, globals, tables | `memory.md` | not started |
| Startup chain, WinMain, main loop, frame timing | `game-loop.md` | OPEN (startup done, the frame loop is not) |
| Input: keyboard, joystick, mouse, the cheat words | `input.md` | OPEN (keyboard, mouse and cheats done; joystick not run) |
| Video: DirectDraw modes, palette, blitter, present | `video.md` | OPEN (colour tables only) |
| Tile cache: layer sections in video memory | `tile-cache.md` | OPEN (code only) |
| Camera: following, look-ahead, shake, limits | `camera.md` | OPEN (code only, not measured) |
| Particles: slots, kinds, gravity | `particles.md` | OPEN (code only, not measured) |
| Sound: GALAXY, DirectSound, XM, samples | `sound.md` | OPEN (the C half; the mixer and player are not read) |
| How the exe was linked: options, order, libraries | `linking.md` | COMPLETE for code and data; the header's object list OPEN |
| Network, spy window, splash screen, title bar | `network.md` | OPEN (code only, not run) |
| Objects: the actor array, behaviours, fields | `objects.md` | OPEN (behaviour table, field meanings) |
| Player: movement, platforms, states and animation | `player.md` | OPEN (code only, not measured) |
| Random numbers: the inlined generator | `random.md` | OPEN (seeding) |
| Game rules: batteries, energy, mechanisms, Freddy, the boss | `gameplay.md` | OPEN (rules read and run; umbrella and pumps not run) |

Add a row per subsystem. Keep each file to what is true now; history lives in
git. Template: `_TEMPLATE.md`.

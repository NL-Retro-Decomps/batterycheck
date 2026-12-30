# Input: keyboard, joystick, mouse, cheats

Status: OPEN (the joystick is read, not run)

## Summary

There is no DirectInput. A keyboard hook (0x41f810) keeps a table of held keys, `keys_held`, and two queues. Once a tick 0x40f2a0 turns the
held keys into the bits at 0x1d0 of the player, and 0x40f570 takes one key from each queue for pause, escape and the cheats. "Run" means
measured with `tools/experiments/rules.py keys` and `cheats`; the output is in `data/captures/rules.txt`.

## Findings

### Keys

- CONFIRMED (0x408460, 0x40f2a0; run):

| Key | Binding | Bit | Does |
|---|---|---|---|
| left, right | 4, 6 | 0x1d0 low half, -1 or 1 | walk |
| up, down | 0, 2 | 0x1d0 high half, -1 or 1 | look up, look down |
| space | 8 | 0x1d1 bit 1 (`fire`) | swap a battery, press the red button |
| Ctrl, either one | 12, 13 | bit 3 (`jump`) | jump; go on after losing a life |
| Enter | 10 | bit 2 | nothing: no code reads it |
| Shift | 14 | bit 4 | nothing: no code reads it |

  WRONG, corrected: the source called Ctrl's bit `run` and Enter's bit `jump`.
- CONFIRMED (0x408460, 0x40f270; run): W, A, S, D, H, F, G and J are set up as a second set of keys and never used: the only write to the set's
  number (0x4b11d4) is 1. So a second player was planned, or left over from Jazz Jackrabbit 2 (the reason is SPECULATIVE).
- CONFIRMED (0x4085c0, 0x408700): the bindings are saved in `BATTERY.CFG` (0x180 bytes at offset 0x10) and read back. No menu changes them.
- CONFIRMED (0x40f570): one key per tick: escape opens the menu, tab shows the frame rate, F12 writes a screenshot (`Batt0001.pcx` or `.tga`,
  0x418d00). F1 sets 0x4d7ec0, which nothing reads.
- CONFIRMED (0x41f810, 0x40f2a0; run): Pause stops the ticks. Pause or space goes on, and that space does not also swap.
- CONFIRMED (0x41f810): Alt+Enter switches full screen, Alt+F4 quits.

### Joystick

- CONFIRMED (0x423a80, 0x40f2a0, 0x40f100; code): joystick 1 through winmm, polled every third tick, works beside the keyboard. An axis counts
  from 16000 of 32768. Button 1 is space, button 2 the jump, button 9 the pause. `-nojoy` turns it off. The same code runs in the
  port with a virtual gamepad (2026-12-30): walking, the jump and the pause work so; the original was not run with a joystick. Its menus read the
  keyboard only (0x40c4f0).

### Mouse

- CONFIRMED (0x424770; every use of 0x452e80 to 0x452e8c in the disassembly): the window queues mouse moves and clicks, and nothing takes them
  out. The game and its menu do not use the mouse; the bar with Spel, Video and Muziek is Windows' own menu.

### Cheats

- CONFIRMED (0x40f570, words at 0x44a9b8; the ones marked * run): type the word during a level. Each one adds to `cheats_used` (0x1d4).

| Word | Does |
|---|---|
| `hhklm` * | fly through everything with the arrow keys, again to stop |
| `hhsterf` | energy to -1 |
| `hhjezus` * | sets a counter to 21000 (5 minutes) that nothing reads: it has no effect |
| `hhvolgende` * | the next level |
| `hhsupbat` * | 4 super batteries |
| `hhstroom` * | full energy |
| `hhstopmaarinmijndoos` | 15 full batteries |
| `hhblowfreddy` * | removes every Freddy |
| `hhzondertanden` * | removes every energy-sucker |
| `hhzonderhanden` | charges every id and steps every trigger |
| `hhsmokin` * | smoke round the player, again to stop |
| `hhpluseen` * | one more life |

## Traps

- A key press from `xdotool` that is shorter than a tick (14 ms) can be missed by the held-key table. Hold it for some ticks.

# Video

Status: OPEN (colour tables only; modes, blitter and present are not written up)

## Summary

The game draws in 256 colours. `colour_tables_make` makes all lookup
tables from the palette at 0x4d7900; the log line comes when a level loads.

## Findings

- CONFIRMED (byte match of 0x410e60; the log line `MakePaletteTables`): each palette
  colour gets a luminance of 0.299 r + 0.587 g + 0.114 b (19591, 38446, 7499
  over 65536). Colours 0, 15 and 255 are first set to black, white, white.
  237 colours are sorted by luminance / 4; each of the 64 levels gets a list of
  at least 48 candidates around it.
- STRONGLY SUPPORTED (code 0x4110b0, near miss: registers only): the nearest colour is
  searched in the candidate list of the wanted luminance only, by squared
  distance in r, g and b, and stops early under 0x6c. The result also goes into
  the RGB555 table at 0x4790a0.
- CONFIRMED (byte match of 0x411180): `trans_lut` 0x4c58e0 is a 256 by 256 table of
  mixes: rows 16 to 239 hold (2 * row colour + colour) / 3, rows 240 to 247 every
  colour at 7/8 plus a rising amount of white. `shade` 0x4d5900 has 32 rows; each moves
  colours 48 to 79 a further step towards 78 (176 to 207 are mapped to the same
  range) and leaves the others alone.

## Traps

- CONFIRMED (`port/tests/drawtest.c`, which runs the original's routines): a mirrored picture that reaches over the right edge of the screen is
  drawn one pixel too far to the left (0x419820 and the four other mirrored routines: the first column is `screen_width - 1`, but only
  `x - screen_width` pixels are skipped).
- CONFIRMED (the same test, with a known value left on the stack): `layer_masks_make` (0x412f70) can use `out2` before it has a value, when a layer
  stands exactly on a multiple of 32 lines and a tile is empty with one below it. LIKELY harmless: it can only mark too much as visible.
- CONFIRMED (0x40c9d0, the same test): the plane in perspective is drawn in whole bands of 32 lines, also below a view whose height is no multiple
  of 32.

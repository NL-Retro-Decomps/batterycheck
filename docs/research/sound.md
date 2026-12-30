# Sound: the GALAXY Music System

Status: the C half is rebuilt in `src/galaxy/` and matches; the assembler half, player and mixer, matches completely

## Summary

The game plays its music and sounds with the GALAXY Music System 4.00b by Carlo Vogelsang, linked into `Battery.exe`
([executables.md](executables.md)). It has two halves. The C half, 0x42e010 to 0x4361d0, loads music and samples and drives the sound
output. The assembler half, 0x4361d0 to 0x439160 and 0x43cb60 to 0x43e760, plays the notes and mixes. A timer calls the mixer.

## Findings

### The two halves

- CONFIRMED (byte match of the functions in `src/galaxy/`): the C half is compiled with the game's own compiler and `/O2`, one file per kind
  of music or sample (LIKELY: only the order of the functions says so). The declarations before a function change VC5's code
  ([MATCHING.md](../MATCHING.md)), and one shared header fits all files, with the variables, the structures and nothing from `windows.h`.
- STRONGLY SUPPORTED (code only): the other half is hand-written assembler: frames with `enter 0,0`, `pusha`, the result written into the saved
  `eax`, no padding between functions, and code that is changed while it runs (the constant 0xc0dec0de at 0x43cb60).

### Loading

- CONFIRMED (byte match, `src/galaxy/gal_load.c`): `galaxy_music_load(file, flags)` looks at the first 48 bytes and calls the loader for MTM, FAR,
  IT, AMFF, S3M, PTM, ULT, XM, 669 and STM; anything else is taken for a MOD. `galaxy_sample_load(file, flags)` does the same for samples: AMFF's own
  kind, `.au`, `.wav` and Scream Tracker 3's.
- CONFIRMED (byte match): flag 1 reads with `fread` and the like, flag 2 from memory, without either the functions that
  `galaxy_set_files` set. Flag 8 for a sample sets bit 0 of `flags2` in it: `gal_read_sample` then makes it a loop of 65,536 samples.
- CONFIRMED (byte match, `src/galaxy/gal_sample.c`): the data of a sample is turned into signed values, without differences between neighbours,
  left and right apart, and what follows the end (silence, or the loop again) is written behind it for 31 samples, so that the mixer can read past the end.
- CONFIRMED (byte match of the PTM and S3M loaders): a pattern in memory is the number of its last row, then per row the
  notes and a 0. A note is a byte with the channel and three bits that say what follows: 0x80 an effect, 0x40 instrument and note, 0x20 a volume. The
  loaders turn the effects of other trackers into those of a MOD.

### The output

- CONFIRMED (byte match, `src/galaxy/gal_out.c`): `galaxy_detect` tries DirectSound (driver 12), then waveOut (13), then takes driver 14, for which it
  opens nothing (LIKELY: no sound). It does not use DirectSound when the driver is emulated.
- CONFIRMED (byte match): `galaxy_output_start(window, flags, ms)` halves the rate, then 16 bits to 8, then stereo to mono until `waveOutOpen` accepts
  the format. It then plays a buffer of one second in a loop, and starts a timer (`timeSetEvent`, every `ms` / 2 ms, `ms` from 5 to 995).
- CONFIRMED (byte match, `gal_gas.s`, `gal_play.c`): the timer mixes in two steps. `galaxy_mix_music` mixes the music for what has been played.
  `galaxy_mix_samples` then takes what is already in the output back into the mix buffer, adds the game's own samples, and writes it again.
  STRONGLY SUPPORTED (the places the timer passes): so the music is mixed almost a second ahead and a sound of the game just before it plays.

### The player and the mixer

All CONFIRMED by a byte match of the assembler half (`gal_note.c`, `gal_fx.c`, `gal_play.c`, `gal_api.c`, `gal_mix.c`, `gal_mmx.c`, `gal_gas.s`), unless it says otherwise.

- `gal_tick` is one tick of the music, called while mixing: the next row when it is time, then the effects, envelopes, the slides of the two main
  volumes, and samples that are not whole in memory. The effects are those of a MOD file, through a table of 16 (0x44e7cc) and one of 16 for effect E
  (0x44e80c). E0, E3 and EF do nothing. All loaders translate the effects of their format to these.
- A channel is 0x50 bytes (`Channel` in `galaxy.h`). `since` 0 is music. For a sample of the game it is the tick it began: with no free channel, the oldest
  one is replaced. -2 is never replaced, -1 is not whole in memory.
- The volume of a channel is main volume, volume, envelope and fade, multiplied through three look-ups in one table of 65 * 256 numbers.
- The mixer is a template that is never called where it stands. `gal_make_mixer` copies the one for mono or stereo to memory of its own and writes the
  address of the volume tables over each 0xc0dec0de in it. With MMX (cpuid, bit 23) `gal_make_mmx_mixer` takes another one, and the version text
  changes from `v4.00b` to `v4.MMX!`.
- The echo: `gal_mix_echo` can call one, but nothing in the game puts it together: its place holds a single `ret` (`gal_build`), and
  `gal_make_echo` and `gal_make_mmx_echo` have no caller.
- Also without a caller: play, change and let go a note of an instrument (0x438804, 0x4389db, 0x438a32), go to an order (0x438697), a clock with `rdtsc` (0x438ff4).
- Run with sound, 2026-12-27: in Binnen the original and the hybrid (572 functions of ours) are at the same order and row of `binnen.xm` after 1,163 ticks, with the
  same speed and tempo. The sound itself was not compared.

### The formats of music

- CONFIRMED (byte match, `gal_xm.c`): FastTracker 2 needs version 0x104. Per instrument it takes 10 of the 12 points of each envelope, and an effect in the
  volume column only when the effect column is empty.
- CONFIRMED (byte match, `gal_far.c`): Farandole Composer: 255 patterns at most. Only its effect 15 (speed) is kept.
- CONFIRMED (byte match, `gal_amff.c`): GALAXY's own format is a RIFF file of type AMFF with the blocks MAIN, ORDR, PATT, NOTE and INST.
- CONFIRMED (byte match, `gal_stm.c`): Scream Tracker 2: the tempo in the header is not used.

## Traps

- 669 (CONFIRMED, byte match): `gal_load_669` clears each instrument a second time after writing its id. `galaxy_music_free` only frees instruments with
  the id `INST`, so those of a 669 file are never freed.
- IT (CONFIRMED, byte match): the sustain point of the pan envelope is read from its end, that of the volume envelope from its start.
- `galaxy_output_stop` (stop) returns 0 even when the player refused to stop.
- PTM (CONFIRMED, byte match): after each sample the loader goes back to `position + start` and not to `position`. That is only right when the music starts at 0 in its file.
- The MMX mixer (`gal_mmx_mixer`, 0x43df70; CONFIRMED, `port/tests/soundtest.c`) makes the weights for two samples at a time, and the second pair is
  made while a bit of the first is still in `bl`. When the high byte of `pos_frac` is odd at the start, every second sample in the blocks of eight
  weighs the first of its two values 0x40 of 0x8000 too heavy.
- The same routine (CONFIRMED, the same test): the first value of an 8-bit sample has the mixer's flags (`al`) as its low byte.
- An instrument number in a row where the note is let go (CONFIRMED, the same test; 0x436527): the volume comes from `map[0x7f]`, which is behind
  the 120 notes. It is `env_flags`, taken as the number of a sample.
- A note on a channel that never had an instrument (CONFIRMED, it crashes there; 0x43668f): the original looks up instrument 128, and finds the orders.
  With random patterns `div` overflowed once too (CONFIRMED, 0x436272), LIKELY because effects had taken the period below 0. The port goes on.

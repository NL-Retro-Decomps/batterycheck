# Game rules: energy, batteries, mechanisms, enemies, the boss

Status: OPEN (rules read and measured; a player's route through the levels, the umbrella and the pumps are read, not run)

## Summary

Batteryman swaps batteries in holders. A swap charges the holder's id for a while and steps its trigger; every mechanism with the same id then
moves. Everything he does costs energy. Player fields: `energy` 0x60, `lives` 0x118, `full_batteries` 0x140, `super_batteries` 0x144,
`empty_batteries` 0x148 (`players` 0x4c55e0). "Run" below means measured in the original with `tools/experiments/rules.py`; the output is in
`data/captures/rules.txt`. The game runs 70 ticks a second.

## Findings

### What each event is

CONFIRMED (the behaviour's animation set from `event_info_setup` 0x407170, its pictures in `Anims.j2a` looked at, and the CD's readme):

| Event | Readme's name | Behaviour | Set | Binnen | Rain | Boss |
|---|---|---|---|---|---|---|
| 33 | batterijhouder: battery holder | 0x406890 | 3 | 52 | 27 | 3 |
| 35 | (not named) a round float on the water | 0x404fd0 | 7 | 17 | 4 | |
| 37, 41 | waterpomp: pump | 0x405100 | 24 | 6 | 1 | |
| 38 | liftje: lift | 0x406530 | 12 | 16 | 4 | |
| 40 | zwevend platform: flying platform | 0x4061c0 | 17 | | 4 | |
| 42 | oplaadpoort: charging gate | 0x403fd0 | 19 | 17 | 11 | 1 |
| 43, 44 | stamper | 0x405db0, 0x4029f0 | 21, 26 | 18 + 4 | 8 | |
| 46 | water | 0x404c60 | 24 | 21 | 4 | |
| 47 | lopend bandje: conveyor belt | 0x405aa0 | 2 | 7 | 18 | |
| 48 | zuiger: suction tube | 0x405310 | 25 | 14 | 1 | |
| 51, 52 | energy-sucker (orange, red) | 0x401f50, 0x404250 | 22, 4 | 11 + 1 | 6 + 48 | |
| 53 | Freddy de Draak | 0x4056e0 | 10 | 3 | 3 | |
| 54 | rain | 0x405890 | 8 | | 1 | |
| 55 | television with the boss's head | 0x403e40 | 1 | 3 | 3 | |
| 56 | de baas: the boss | 0x403580 | 0 | | | 1 |
| 58 | parapluutje: flying umbrella | 0x402db0 | 15 | | 5 | |
| 60 | a head: one life | 0x406f10 | 16 | 6 | 6 | |
| 61 | (not named) checkpoint lamp of a holder | 0x406d40 | 3 | 11 | 4 | |
| 62 | full battery | 0x406f10 | 16 | 108 | 31 | |
| 63 | superbatterij | 0x406f10 | 16 | 3 | 4 | |
| 66 | rode knop: red button | 0x403090 | 0 | | | 1 |

- CONFIRMED (the level files; 0x408b50, 0x40af90): event 29 is the start, 17 the exit, 1 a tile to jump through from below, 39 the point where
  platforms turn.
- CONFIRMED (the level files): Rain holds four super batteries. The readme says three in each level.
- CONFIRMED (the cheats): `hhblowfreddy` removes every 0x4056e0 and `hhzondertanden` ("without teeth") every 0x401f50 and 0x404250. Run: 3 and
  12 objects before, 0 and 0 after.

### Energy

- CONFIRMED (0x4094b0, 0x40beb0; run): full is 7000, and the bar is `energy / 7000` of its width.
- CONFIRMED (0x409f00; standing, walking, swap and water run): what it costs a tick: standing 1 per 2 ticks (70 in 140 ticks), walking 1, a jump 3, then 4 while
  rising, 1 at the top, 0 falling and landing, in water 25. On top: 17 a jump, 140 a swap. So a full battery lasts 200 s standing, 100 s
  walking and 4 s in water.
- CONFIRMED (all but the boss's ball run): what others take: a drop of rain `rain_rate` (0x416ce0; 160 in Rain, from its tile), an electric ball of the boss 1400
  and 35 ticks stunned (0x40bd00), an orange sucker 700 (0x401f50), a red one 1400 (0x404250), a stamper 350 a
  tick, on below zero until he restarts (0x409f00).
- CONFIRMED (0x40af90): tired means slower: 6 px a tick above 3500, 4 above 1050, 2 above 0.
- CONFIRMED (0x403fd0, 0x409f00; run): a charging gate stops the player within 64 px below 6650 and gives 70 a tick: 1000 to full in 82 ticks.
  From 6650 up it fills him at once.
- CONFIRMED (0x405890; run): rain falls only in columns that are open to the sky. In such a place he was hit 7 times in 70 ticks, so a full
  battery lasts about 6 seconds.
- CONFIRMED (0x416ce0; code): a rain drop ends on the first object whose picture it hits. That is all an umbrella does; every other object
  with a picture shelters him as well.
- CONFIRMED (code): the readme says walking against a belt costs energy. There is no such rule: it only takes longer.

### Lives and the end of a game

- CONFIRMED (0x409f00, 0x409e30; run): energy at 0 takes one life. The game then waits for the jump key and puts him at `start_x`, `start_y`
  with 7000 energy. He starts with 5 lives and the game is over when `lives` goes below 0, so there are 6 tries. The screen shows `X 0` for
  the last one.
- CONFIRMED (0x406d40; code): a lamp beside a holder sets the restart point to where he stands when that holder is swapped. Ten ids in
  Binnen have one. The four in Rain (ids 50, 51, 53, 54) drive nothing else: those holders are only checkpoints.
- CONFIRMED (0x401ad0, 0x409510): lives and batteries go along to the next level; energy is filled.
- CONFIRMED (0x40c4f0, 0x41b240): the menu saves one game, `SAVEGAME.000`, with the whole state of the level.

### Batteries and mechanisms

- CONFIRMED (0x409f00; run): space swaps when he stands on the ground within 90 px of a resting holder, at least 8 px to the side of its switch
  and facing the same way as it. One full battery becomes one empty one. He starts with 15.
- CONFIRMED (0x406890; run): 75 ticks later the holder's id gets charge 255 (`charge_levels[id]`) and its trigger (`trigger_counts[id]`)
  goes up by one. The charge falls by 1 every 4 ticks: 1020 ticks, 14.6 s.
- CONFIRMED (each behaviour): lifts, platforms, stampers, belts, umbrellas and pumps start when their trigger changes and stop by their own
  rule; a suction tube works as long as the charge is above 0.
- CONFIRMED (0x408910, the level files): an id has 8 bits: 6 from the event's parameters and, above them, the 2 bits Jazz Jackrabbit 2 uses for
  the difficulty. Binnen uses ids up to 134. Every holder drives something. One lamp in Binnen (id 63) has no holder.
- CONFIRMED (0x4056e0; run): Freddy, within 64 px, takes an empty battery every 32 ticks and gives a full one for every third. He forgets the
  rest: 7 empties gave 2 and the seventh was lost.
- CONFIRMED (0x40bd00; run): items 60, 62 and 63 give one life, full battery or super battery.
- CONFIRMED (0x402940): a stamper going down destroys the suckers under it.

### The boss

- CONFIRMED (0x403580, 0x409f00; run): entering his level takes all full and empty batteries (super batteries stay). Holders there take super
  batteries, and their charge does not run out (0x403090 sets it back to 255).
- CONFIRMED (0x403090; run): the red button works once a holder is charged. Within 80 px, space gives him the shock.
- CONFIRMED (0x403580; run with 3): he counts the holders swapped. With one or two he recovers, with three he is beaten: he falls, and after
  140 ticks the secret text slides in: "LAAT LEGE BATTERIJEN NIET LIGGEN" (do not leave empty batteries lying about).
- CONFIRMED (0x403580): nothing happens after that. The text stays until the player presses escape.

## Open

- Whether all four super batteries of Rain can be reached.
- Test: stand under an umbrella in the rain and let a pump empty a basin, with `tools/winmem.py`.

## Traps

- The energy is at 0x60 of the player (0x4c5640). Older notes said `field_0a0`: they counted from 0x4c55a0.

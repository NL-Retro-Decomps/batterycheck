# MATCHING: rebuilding Battery.exe's code byte for byte

The pattern is the one fnv_decomp (github.com/momusdigital/fnv_decomp) used and
sam-re and wacky-re worked through for Turbo Pascal and Watcom C. Here it is
adapted to a 1998 Win32 game built with Visual C++ 5.0:

1. pin one exact binary;
2. recover the exact toolchain;
3. match the libraries first (they are free matches);
4. keep one list of every function: the plan and the progress meter;
5. one check nobody can argue with: a function is byte-identical or it is not;
6. rewrite functions one at a time in C until each compiles to the same bytes;
7. name things with their evidence, and say what is known about every near miss.

This file is the workflow. The traps and levers it points at live in
`docs/GOTCHAS.md` ("VC5 matching levers that worked", "This project's traps"); the
numbers live in `docs/progress/PROGRESS.md` and `docs/PLAN.md`. Do not copy them here.

## 0. The target (CONFIRMED)

`original/game/Battery.exe`, checksum in `original/SHA256SUMS`: a PE32 GUI
program, linked by Microsoft's linker 5.10, image base 0x400000 and **no
relocation table**, so it always loads at the same addresses. Every address in
this project is the image's own virtual address: the same in Ghidra, objdump,
a debugger and the notes. Layout of `.text` (`docs/research/executables.md`):

| Range | What | Rebuilt from |
|---|---|---|
| 0x401000-0x42AF2F and 0x42BA30-0x42E00F | **the game's own code**, 413 functions | `src/*.c` (this file's subject) |
| 0x42AF30-0x42BA2F, 0x439160-0x43CB5F, 0x43E760-0x4406AF | zlib 1.0.4, changed, 40 functions | [`src/zlib/`](../src/zlib/README.md) |
| 0x42E010-0x43915F, 0x43CB60-0x43E75F | the GALAXY Music System 4.00b; from 0x4361D0 on its assembler | [`src/galaxy/`](research/sound.md), partly |
| 0x440720-0x445C2B | the C runtime, VC5 SP3 `LIBC.LIB` | the library itself |

## 1. The toolchain

Visual C++ 5.0 with Visual Studio 97 Service Pack 3, `/O2`, under Wine. [COMPILER.md](COMPILER.md) has the
evidence, the options and how to install it.

## 2. Libraries first

`tools/vc5/libmatch.py [-l|-m] LIB...` searches the game for every function
of a static library, relocated fields masked. LIBC (SP3) and zlib 1.0.4
(compiled from its source with the game's options) match as they are; their
names are in `data/battery_names.txt` and they need no rewriting. GALAXY
has no source available: its C half is decompiled like the game itself.

## 3. The list of work

- `data/battery_names.txt`: every function and global by address,
  `0xADDR name  # LEVEL: why`. Placeholder names carry the address
  (`library_load`).
- `tools/vc5/todo.py [MAXSIZE]` lists the game functions without a name,
  smallest first; `todo.py -d 0xADDR` disassembles one with names and strings
  annotated. A start counts when Ghidra found it or a call or stored pointer
  reaches it: a 16-aligned address after padding alone can be mid-function.
- `data/battery_subsystems.txt`: the grouping of the game's functions.
- `src/nearmiss.txt`: every function that compiles but differs, ranked by
  instruction rows (`tools/vc5/nearmiss.py` regenerates the numbers and keeps
  the status column, which is written by hand). Status: empty = open,
  `MATCH`, `SKIP: <causes, what was tried>`, `LAYOUT: <why it is not fixable
  in C>`. Take the first open line.
- `docs/progress/PROGRESS.md` and `docs/progress/BATTERYPROGRESS.HTML`: written by
  `tools/progress.py` from a fresh build, never by hand.

## 4. The check: `src/check.sh`

```sh
src/check.sh                          # compile every src/*.c, compare every function
.work/venv/bin/python tools/vc5/objmatch.py --diff .work/src/FILE.OBJ NAME 0xADDR
.work/venv/bin/python tools/progress.py   # docs/progress/PROGRESS.md, docs/progress/BATTERYPROGRESS.*
```

Each `src/*.c` is one translation unit, as the game's own files were. The
script copies it to `.work/src`, compiles it with its options, and runs
`tools/vc5/objmatch.py` on every function whose definition follows an address
comment (`/* 0xADDR: ... */`). Relocated fields are masked in the byte
compare; then every masked field is checked against the names file (and each
string literal against the game's string): `REFS WRONG` names a function whose
bytes match but whose addresses do not. The last line is the count, with the
number of wrong references.

**Run the whole check after any change, including a change to declarations.**
VC5's code for a function depends on what came before it in the same file
(section 5, GOTCHAS).

## 5. Matching one function

1. **Write the C** in the file of its subsystem in `src/`, after the functions already there,
   with the address comment above it. Declare new globals and prototypes
   right before the function that first uses them, not at the top of the file.
2. **Run `src/check.sh`.** MATCH: update the findings, the names and
   `docs/PLAN.md`, run `tools/vc5/nearmiss.py --no-build`, and commit.
3. **Otherwise read the diff before changing anything:**
   `objmatch.py --diff`. OURS is the LEFT column, the game the RIGHT, and the
   last line is the row count. Relocated fields print as `@` on both sides.
4. **Classify the rows** against GOTCHAS, "VC5 matching levers that worked".
   The ones that recur:
   - a value held across a call: a local keeps one callee-saved register for
     the whole function; a temporary of one expression gets a stack slot or a
     register a later variable reuses. Pick the C form from the code;
   - `xor ebx, ebx` at the top with that register used for every 0: VC5 does
     this past a count of zero uses (open-questions.md 7);
   - two calls in `f() + g()` in the other order: a tie-break that moves with
     the number of declarations before the function, with period 8.
     `tools/vc5/declsweep.py FUNC 0xADDR` shows it; one more real declaration
     (the function's own prototype) fixes it. Only new symbols count;
   - registers or operand order that no spelling moves: the function's
     position in the file. `tools/vc5/placesweep.py FUNC 0xADDR` moves it
     after each earlier function; after moving one, run the whole check and
     repair the functions after it with declsweep;
   - store order, signedness (`unsigned` for `jae`), a `switch` case
     tail-merged with its default.
5. **Probe spellings in bulk:** `tools/vc5/variants.py FUNC 0xADDR FILE.py`
   compiles every copy of the function's file that FILE.py puts in `V` and prints each
   one's row count. Apply the winner to `src/` and run the whole check.
   For several functions, or alternatives in several places, use
   `tools/vc5/cart.py [--apply] SPEC.py`: it tries every combination, packed
   as renamed copies into a few compiles (1,000 spellings in about ten
   seconds). Its files are cut down, so a score of 0 there can still be a
   near miss in the full file (0x426560): only check.sh counts. `FULL=1`
   keeps the other functions whole; `tools/vc5/fullcart.py` builds the
   unchanged file once per spelling and names the matches each one loses.
   A function that stays a few rows off can match at another place in the
   file (0x426560, 0x42a620, 0x40dec0, 0x40edf0): moving it is cheap to try.
6. **Write down what you learned.** A near miss keeps a `differs:` note in
   its comment in `src/` with the causes and the spellings tried,
   and its `src/nearmiss.txt` line the count and the status. A
   new lever goes into GOTCHAS, and into `../DREA/harness/TRAPS.md` when it
   is about VC5 rather than this game. Commit after each function.
7. **Read `git diff src/nearmiss.txt` after every change.** check.sh guards only the MATCH
   count: commit c37b596 made three near misses worse (2 -> 6, 5 -> 105, 22 -> 28) and
   nearmiss.py wrote the new numbers without a warning. A count that went up is a
   regression of the change, like a lost MATCH.

Traps of a VARIANTS.py (2026-11-17/18):
- Assert that each `src.replace` target occurs exactly once: a missed anchor silently
  yields the control, a non-unique one edits an earlier function (`int d;` hit another
  function: C2065; a definition anchor hit the prototype; a wrong `../` depth to cl.sh
  compiled nothing; "every variant gives exactly 6"). When all variants score the same,
  read the variants and the build logs first.
- variants.py reuses `.work/variants/<file>/<name>/` and does not check cl's exit status,
  so a variant that fails to compile could be scored from an earlier run's object (LIKELY,
  from the code). Name each run's variants file uniquely.
- A near miss can hide a real C bug: obj_rain had 16 px where the game has 32 (0x200000),
  and the diff showed it; obj_sucker_orange left case 5 early, which only the hybrid showed. Read
  the diff for wrong constants before blaming registers.

Levers found on 2026-12-26 (each one moved a function here to a match, or most of the way):
- `LOWORD(x)` and `x & 0xffff` differ: `EndDialog(hwnd, wParam & 0xffff)` and a `switch
  (wParam & 0xffff)` share one register (0x423bf0). The same for `(unsigned char)x` and
  `x & 0xff` in a product: the cast swaps the operands (0x420dc0, 220 rows to 0).
- Late register saves in reverse order after an early return: the rest of the body is an
  inlined function (0x41f810).
- Two equal bodies in an if/else are merged in the output, but raise the register priority
  of the variables in them (0x41dc90).
- `cond ? 1 : 0` assigned, then tested, puts the "0" block after the epilogue; an if/else
  leaves it in line (0x41cfb0).
- Buffers in separate blocks share stack: a big `char cmd[512]` that starts below the others
  but overlaps them is in its own block (0x41cfb0).
- A jump from `__asm` to a C label outside the block turns the optimizer off for the whole
  function, without a pragma (0x40c9d0, tested both ways). **In such /Od code the stack slot of a
  local depends on its name**: 16 hash buckets, in bucket order from ebp down, last declared first inside a
  bucket; an inner scope comes after the outer one; unused locals get a slot too. A single
  letter is in bucket `c & 15`. Choose names by bucket (0x40c9d0).
- Nested or anonymous structs and unions add symbols, plain bitfields do not.
- `tools/vc5/permute.py` is the last step: it rewrites one function at random (statement
  order, declarations, commuted operands, casts) and keeps what lowers the row count; it
  parses C with `cparse.py`, which needs unknown Windows types added to its list.
  Its runs before 2026-12-26 04:35 say nothing: `cart.py` cached object files by path, so every
  batch after the first was scored on the first build and no gain could show. CONFIRMED (same
  9 bodies: 1 scored before the fix, 9 after). `log.txt` with a `start` and an `end` line only,
  over many runs, was the sign. It
  scores several copies in one file; a gain is checked again at the function's own place, because
  a later copy can compile differently (obj_stamper: 2 rows as the 8th copy, 6 in place).
  `tools/vc5/permmin.py 0xADDR [--apply]` takes out what the score does not need.

Levers found later on 2026-12-26 (the evidence is the match or the drop in rows named):
- **Judge a big near miss by structure first**: `tools/vc5/shape.py` masks registers and stack
  slots. player_object_overlap had 340 rows but 80 structural ones, and those named the cause.
- **Copy the tail into each branch.** An early `clamp; return;` or `y += vy;` that looks shared may
  be written once per branch: VC5 merges the copies, but each one counts as a use and moves a
  register. camera_move lost its `goto` and went from 65 rows to 21, particles_update from 128 to 108. The
  same with `a += c ? x : y` written as an if/else (particles_update, 46 to 33 structural rows).
- **Stores that do not mix with the loads after them** mean an inlined helper with a pointer
  parameter: `any_key(&input bits)` in player_input_anim (43 rows to 29).
- A value compared at the end from the register it was loaded in at the start is a local
  (`k = p->field_060`, player_input_anim, 29 to 13).
- A loop count that goes down before the call that uses it: `f(i--, ...)` with an empty third part
  in the `for` (layers_draw_soft).
- `jg` against `ja` on a counter: the counter is unsigned (player_object_overlap).
- One more jump table entry than ours: two cases with the same text, written twice
  (player_input_anim, cases 0x20 and 0x21).
- An argument that is changed at the top may be a new local (object_make_solid) or an expression repeated
  at each use (text_draw). A compare against the global itself, not a saved copy, frees a register
  (water_tint).
- An inlined helper called with `min(...)` arguments: they are evaluated right to left (colour_tables_make).
- A caller that uses eax after the call: the function returns a value (colour_nearest).
- **A sum whose terms come out in another order than written**: VC5 sorts the terms of one `+`/`-`
  tree, also across locals. `x - w * 0x8000 - v` in the game's order came only with a volatile read
  of `v` (camera_move, a match). That is a stand-in: what stopped the sort in the original is not known.
- A field set to 0 right before a sum may still be in the sum: the 0 is folded away, but the order
  of the store shows it (camera_move, `look_ahead_y`).
- Statement order can be read from the listing when the stores are to globals (WinMain 0x41cfb0).
- **Try the plainest source before copying the compiler's pointers.** Row and column pointers in the
  listing can be strength reduction: `buf[k * 32 + x + y * stride]` with no pointer locals took
  tile_strip_upload from 29 rows to 5. Not always: colour_nearest and layers_setup got worse by it.
- The same for values: no local copy of what is read. `buf[i]` three times in one expression matched
  tile_strip_upload where a local `c` and a byte pointer left 5 rows; `offscreen_surfaces[i]` written out in
  every line matched gdi_open; `m >>= 1` and `1 << bits` again matched event_param after a month.
  `tools/vc5/aliasclimb.py` flips single references between `o->` and `objects[n].`.
- `tools/vc5/permute.py` knows these moves since 2026-12-26 (`inline`, `reuse`, `split`, `oneblock`,
  `tofor`, `countdown`, `unstep`, `byte`, and other symbol bands). On the sources from before the hand
  matches it found gdi_open, tile_strip_upload and tile_draw_quarter again in about 10 seconds each, and
  took event_param from 9 rows to 1. Rules `cache`, `alias` and `chain` came with mem_init, which it
  did not find again within 50 seconds. When a hand match uses a move it lacks: add the rule, run
  `permute_test.py`, then try it on the old source.
- **A register that lives longer than its last visible use**: a store that uses it comes later in the
  source, and the scheduler moved it up. mem_init: the size is stored after the end address is made
  from it, through a local (6 rows to a match; 40 spellings of the address itself changed nothing).
- **0 rows is not a match until the references are checked.** With `a = b = e` the wrong way round
  mem_init had the game's bytes and stored two pointers at each other's address. `permute.py` counts
  this since 2026-12-26; `variants.py` does not.
- VC5 sorts the terms of a sum itself: in window_proc no order, grouping or declaration place changed
  its 12 rows (about 270 builds, 2026-12-26). Do not repeat that sweep. A local copy of one term did
  (`border`, 12 rows to 6), and with it the rows depend on the symbol count.
- **Name the result of a call before testing it**: `int hit = f(x); if (hit)` against `if (f(x))` moves
  register priority. bullet_collide went from 15 rows to a match. So did obj_umbrella (7 rows, two registers
  swapped): `e = event_get(..); if (e == 0x27 || ..)`.
- **A low score can be a dead end.** The permuter had bullet_collide at 2 rows, by a road that does not lead
  to the match; the match is one step from the 15-row source. Go back to the source now and then
  (`permute.py` does for a third of its restarts), and try each single step from there.
- **Big near misses: search, read the diff, clean up, search again.** sprite_draw_rotated went 63, 25, 20, 9, 2
  rows in one afternoon: the permuter found that `ic`, `is` and `ey` change in place, the listing then
  showed the plain order of the products, and a second search the separate sum for the lower corners.
- A value the game computes once and keeps in a slot is a local, even next to a twin that has one
  already: `yo = vp_h - y` in the last strip of layers_draw_soft (64 rows to 54, with statement orders 47).
- `permute.py 0xADDR@NAME` rewrites an inline helper and scores the function that calls it.
- **A shared inline helper with a slightly wrong spelling matches in most callers and holds the others
  back.** `rnd()` read `rnd_index` through a local; 15 of its 22 callers matched all the same. With both
  table positions computed first obj_charging_gate went from 24 rows to 2, player_input_anim from 13 to 5, and
  no match was lost. Score a helper on all its callers at once: `tools/vc5/helpersweep.py`.
- **A load the game never uses is a computation the original did not use.** obj_suction_tube loads
  `players[0].y` and stores it in a slot nobody reads. The source clamps it to the column and then
  passes `o->y` after all. VC5 folds the branches, keeps the load, and later registers change with it
  (20 rows to a match). Rule `ghost` of `permute.py` looks for it.
- **One wrong statement can show as three spots.** obj_boss had 21 rows in three places: a draw takes
  its frame from a local, and `o->field_6c--` stands before `o->anim_frame = 0`. What helps one spot
  can look useless while another is wrong: test single changes, then combine the ones that help.
- **An odd first value may be no value.** colour_nearest seemed to start with `c = g`: VC5 loads an unset
  local from its home, and that slot was g's. With `int c;` g weighs less and r, g and b fall in place.
  The rest was the order of the first sum, which no spelling changed: VC5 sorts such terms by symbol
  number, so there the order of the `extern` lines (b, g, r) and the place of the function count.
- **The same symptom in several near misses is one missing helper.** obj_battery_holder, obj_boss and
  particles_draw all loaded a frame into another register and pushed it earlier. The helper is
  `r = anims[a].frames[f]; if (r == 0) return 0; return r;` (`anim_frame_in`): the test leaves no code
  but splits the block, and VC5 does not move loads across that. Which test it was, the bytes do not
  say. Rule `ghost` of `permute.py` makes such a split with an unused variable; look for the helper then.
- **Read all fields through one form first, then look for the test.** `object_pre_update` read some fields through `o` and some through
  `objects[n]`. That compiled closer (6 rows) but was wrong: with everything through `o` the instructions were right at once and only two
  registers were swapped (12 rows). What fixed those was a value that goes through "0 stays 0, else n" (`num_in`): the compiler merges
  the two paths late, so no code is left, but the value counts one use more. A test whose paths merge early changes nothing.
- **The same lever moves other things too.** `if (x) k = x; else k = 0;` on an index keeps the compiler from stepping a pointer through
  the table (`layers_setup`, 9 rows to a match), and on a term of a sum it fixes which term is loaded first (`sprite_draw_rotated`, 2 rows to a
  match). Rule `same` of `permute.py` tries it on every value. What the original had there is unknown; mark it SPECULATIVE.
- **A pointer the game keeps and yours folds away is set twice.** `kind = &s->kind;` once is folded into every use. Set again to the
  same value on one path (after the call in `surf_free2_in`), it stays in a register, as in `display_close` (9 rows to a match). Read
  the listing for which access goes through the pointer and which does not: here only the last one does. Rule `again` of `permute.py`.
- **If the rows that differ come from an inlined helper, search the helper.** `permute.py --helpers 0xADDR` adds a search for each helper
  the function calls. A matching helper is compiled with all its callers; if one is lost, give the function a helper of its own.
- **Judge a form by its instructions, not by its rows.** `persp_shade_build` stood at 2 rows with two hand-made pointers in its last loop.
  Plain `t[i] = t[j]` scored 43, but its loop had the game's instructions one for one; only the registers were swapped through the
  whole function. From there one step was enough: the clamp is a `?:` value, `v < 0 ? 0 : v > 63 ? 63 : v`, not an `if` chain. When a
  near miss is stuck, write the plainest source, ignore register names, and look for the first row that differs in more than those.
  Rule `select` of `permute.py` turns `if (c) v = x;` and chains of it into `?:` and back.
- **`lea r,[p + 9]` and then `lea r,[r + j*2]` is a pointer to the member array.** `level_load` writes `fr = level.anim[i].frames;` once and
  both copy loops read `fr[j]`. With `level.anim[i].frames[j]` the compiler folds the two into one address from another register. A pointer
  local in one loop only gave 31 to 166 rows: it has to be the same local in both. An unused local in our source was the hint.
  Rule `member` of `permute.py` does this step, and finds the match from the old source at once. It needed field types per struct: `frames`
  exists in several structs, and the permuter knew types by field name only.
- **Wrong stack slots: write down which variables share a slot, in the game and in ours.** In `directdraw_detect` the game kept `value` with the
  result flag and `lang` with a variable of the inlined helper; ours kept the flag and the helper's variable together. So the flag was two
  variables, one per question, and the slots of all five fell into place (11 rows to 2). The order of the declarations did nothing; their
  scope did. Rules `part` (a stretch where a variable is set before it is read gets its own) and `scope` (a declaration moves into an inner
  block or out) of `permute.py` now go from 11 to 2 rows by themselves, in 23 seconds.
- **`imul eax,edx` where ours has `imul edx,eax`:** the compiler overwrites the operand that it need not keep. In `obj_rain` the width went
  through `num_in()` (returns n, and 0 for 0) and the product landed in the right register; a local, a ternary or another helper did not do it.
  It is the third function that needs `num_in`, after `object_pre_update` and `sprite_draw_rotated`. What it was in the original is unknown. Moving the
  helper up shifted the symbol numbers of what lies between: four matches lost, back after five declarations moved.
- **Compile the whole file, also what comes after the function.** `permute.py` and the hand scripts cut the file off after the function they
  worked on. `num_in(tv >> 9)` in `quad_draw` scored 10 that way and 2 in the real file: what follows can change the code (why is unknown; adding
  symbols at the top or the end does not do it). A whole compile takes about a second. Forms rejected before 2026-12-26 18:00 were
  measured in the cut file, so they may deserve another try.
- **The compiler sorts the terms of an address itself,** and no spelling changes that: 195 forms of `data[column + row]` gave the same bytes.
  A term behind a test that leaves no code (`num_in`) is not sorted along. Rule `wrap` of `permute.py` puts `num_in()` round any number.
- **`[index + base]` or `[base + index]` tells whether the index was a variable.** In `a[k].x` the index comes first when it is used once. When
  the compiler keeps `k * size` for several uses, it comes last. The game has it first *and* uses it five times in `player_input_anim`
  (0x409f00): there the source had the byte offset in a variable, `off = k * sizeof(Object)`. About 180 other forms gave the same wrong order.
  To see such a thing, list all places in the game with either order and look at how the matching ones are written. Rule `offset` of
  `permute.py` does it in one step.
- **A sum in the wrong order that no spelling moves: look at where its globals are declared.** VC5 loads the one that was declared later first.
  Moving `extern int screen_height;` out of the functions to file level, before `win_border_h`, put three sums of `window_proc` right. The inner
  declarations had each counted as a symbol, so twelve declarations from further down had to move up to keep the numbers of the later functions.
- **Read a cast pointer into a local when the original must have.** `MINMAXINFO *m = (MINMAXINFO *)lParam;` gave the game's order of
  `ptMinTrackSize.y`; the cast written out twice did not.
- **A global that only one function uses may have been a static variable of it.** Declare it inside the function. `mem_need` as the first
  declaration of `dlg_memory_proc` gave the plain sum that 300 forms with a file-level declaration did not.
  `tools/vc5/declorder.py 0xADDR` tries this for every global of a function, in seconds. Start it from the plainest source, without `num_in()`.
- **Two forms that are each 2 rows off, in different places: search from both.** `window_proc` needed the last entry read through
  `(&a[n])[-1]`, a pointer to the entry written, and a signed `i`. None of them helped alone. The permuter found it as two odd `+ -1`; testing the
  types afterwards gave the plain source.
- **After such a fix, try the old ideas again,** and start again from the clean source. particles_update went
  from 96 rows to 20 with 19 references written out as `slots[i].`, and stuck there. The same climb from a
  source with only `s->` and `y += vy` once after each if/else went from 41 rows to 3; the last was
  a local for the gravity. A mix of spellings that only a search explains is a sign of a dead end.
  `unalias.py` takes out what is not needed: three references are left.
- **Test every spelling in several symbol bands** (0, 64, 128, 192 dummy declarations), not only at 0.
  A form thrown out at 0 can be the right one: player_object_overlap stood at 25 rows with the right source, and
  its 16 other spellings of two sums all gave the same code; 128 more symbols gave the match. In a
  test file of its own VC5 always subtracts first; only the place in battery.c turned it round.
- Or the pointers are real, but set elsewhere: layers_draw_cached (236 rows to a match) takes its row pointers
  at the top of the layer loop, before the visibility test, and steps them in the `for`.
- A stack slot that two values share is one variable: in player_object_overlap the width lies in the slot of the
  right edge, so it is `right -= left;` and not `w = right - left;` (308 rows to 62).
- The reverse: a value that gets a register of its own is a variable of its own. sprite_draw_rotated: separate
  inverse sine and cosine, not `c = (c << 8) / scale`.
- In an inline helper, index a table with the parameter, not with the field it was just stored in.
- **Rank big near misses by structure, not by rows**: `tools/vc5/shape.py` compares with registers and
  slots masked. sprite_draw_rotated went 127, 133, 91, 82 rows while its structure went 104, 50, 45, 26; by rows
  the first right step looked worse.
- A changed number of locals can lose a match further down the file (anim_set_load, twice). Move as many
  `extern`s past that function, or before the change, and check that their first use is still after them.

## 6. A near miss is not a proof: the hybrid

A MATCH proves the C does what the game's code does; a near miss does not.
`tools/vc5/hybrid.py` links every function of the last check into a new
section of the original exe and jumps there from each original start, so the
game runs with our code (`tools/winrun.py start --exe .work/hybrid/Battery.exe`).
Before writing, it checks that every relocated field of each matched function
resolves to what the original has there. That catches wrong names-file
entries. Layout (STRONGLY SUPPORTED, 2026-11-18 build output "107 functions redirected ...
15232 bytes in .hybrid at 0x4e4000"): a `.hybrid` section at 0x4e4000, flags 0xE0000060;
symbols resolve from our objects, then the names file, then `fn_XXXXXX` placeholders
parsed from the hex, then the IAT for `__imp__`; functions under 5 bytes are not
redirected (no room for `E9 rel32`); the self-check translates jump tables and function
pointers to our copies back to the original addresses. A behaviour comparison against the original needs input replayed per
game frame: two runs of the original with wall-clock key holds already differ.

**The diff masks addresses, so a near miss can use a wrong global and show nothing.** Run
`tools/vc5/nearrefs.py` after writing or changing one: it lists the addresses and strings the
game's function does not use (level_load, 2026-12-26: every level "damaged" in the hybrid).
What it lists for a strength-reduced loop (an end address) is not an error.

**A last row that no spelling moves can be two causes at once.** `tools/vc5/symshift.py` shows which
near misses change with the number of symbols before them (2026-12-26: 6 of 39; the pattern has a
period of 8 for some and wide bands of about 250 for others). For those, test spellings under the
best shift (`permute.py 0xADDR+N`): obj_stamper had 6 rows for a month, 2 under a shift of 192, and
then 0 with the counter in a local; at shift 0 the same local still left 4. After the match, move the
function to where the count is right. A new local or declaration shifts all that follows: use an
existing local, or move one `extern` down to its first use to balance it. CONFIRMED by the byte
matches of obj_stamper_long (one more declaration before it) and obj_stamper.

## 7. Names, after the match, with their evidence

Names go in `data/battery_names.txt` with an evidence level (CONFIRMED,
STRONGLY SUPPORTED, LIKELY, SPECULATIVE; `docs/METHOD.md` section 2) and the reason.
Behaviours keep `obj_XXXXXX` and fields keep `field_XXX` until there is
evidence for a better name. A match proves the code, not the name: the
game's own strings (in Dutch) are the best evidence for one.

## 8. What is left

- The parts of the linked exe that `tools/relink.py` still copies from the
  original ([research/linking.md](research/linking.md)).

## Twins, and functions without optimization

- **Look for a twin first.** `layers_draw_soft` stayed at 54 rows for days. Its MMX copy `layers_draw_mmx` is the same text with one `emms`; `__asm` gives it a
  frame pointer, so its variables stand in the stack at fixed offsets and the order of the statements can be read. Scored together
  (`tools/vc5/batch.py`), one text gave 0 rows in both. A form that is right for one twin only is not the source.
- **Reused variables.** Two variables that never live at the same time may be one in the source. In `tiles_mirror` one pointer walks the
  pixels and later the masks; with two pointers 10 rows stay.
- **`/Od`: gaps in the stack.** A function that saves ebx, esi and edi for nothing and keeps stack slots it does not use was compiled without
  optimization. There the order of the locals follows a hash of their names, and the order of declaration within one hash value: other names,
  other offsets (`src/tiles.c`).
- **Two variables fight for one register.** In `layer_masks_make` ebx had to go to `l`, not to `x`. Reading a field again (`l->col`) where the copy `x`
  could be used takes uses away from `x`; that, with the assignments in the order of the game's loads, turned 30 rows into 4.
- **Score only what is open.** A long `__asm` part that already matches makes every try slow: leave it out, but keep its lines that use the
  function's variables, because the stack slots follow the number of uses. A form that does not compile splits its batch again and again, so
  shuffle declarations without their initializers.

## An assembler file of the original

The nine routines at 0x41b680 to 0x41c009 come from an assembler file. Eight match as `__asm` in `src/unpack.c`. `picture_unpack_nibbles` needs two jumps in
their long form where the short one fits, and `__asm` always takes the short one, whatever the options.

- STRONGLY SUPPORTED: that assembler started with every jump long and shortened one when the distance fitted, without counting that the jump itself
  gets 4 bytes shorter. This gives the right size for all 176 jumps of the nine routines; starting short and growing, or counting exactly, gets
  these two wrong. Which assembler it was is not known.
- So the routine is `src/unpack4.s`, for GNU as: `.d32` asks for the long jump, `{load}` for the original's one of two equal register encodings. A
  `.s` file is only for a routine that was in an assembler file in the original, with a rule like this one to explain what `__asm` cannot say.

The assembler half of GALAXY (0x4361d0 to 0x439150, 0x43cb60 to 0x43e757, 88 routines) went the same way: 76 as `__asm`, 12 in `src/galaxy/gal_gas.s`.

- Two of its routines have one jump that is long by the same rule, so it is LIKELY the same assembler.
- `__asm` also cannot say: `cpuid` and `rdtsc`; `mov es, ax` without a size prefix; `rep` before the size prefix of `stosw`.
- **A code address looks like a number.** `mov esi, 43cb60h` in code that copies code matches as a plain number, and then nothing moves with the function.
  Write `offset name`, and `name[ebx+5dh]` for a place in it.
- **A row of small routines behind a table is not one function.** Ghidra had the 29 effects as a few functions of up to 1,186 bytes; the table gives the starts.

## The ordering window

CONFIRMED by experiment (2026-12-26, VC5 SP3, `/O2`, on `directdraw_detect`): the compiler orders the instructions of a long block in pieces of about
80, counted from the start of the block. With volatile stores inserted one at a time, the order at one spot changed at 55 to 59 stores and
again at 136 to 139; with calls of three instructions, at 20 and again at 47. Instructions before the last branch do not count, and
statements that leave no code do not either. The notes on Visual C++ 6 (see below) give 81.

So when a near miss sits in a block of more than about 80 instructions and only the order differs, look at the number of instructions
earlier in the same block: one too many or too few there moves the edge.

## The calling convention of a function without arguments

`__cdecl`, `__stdcall` and `__fastcall` give a function without arguments the same entry and the same `ret`, but not always the same code
(CONFIRMED by experiment, 2026-12-26, VC5 SP3, `/O2`, `directdraw_detect`). When the function itself is `__stdcall` or `__fastcall`, a load of a stack
variable right after a call to a `__stdcall` function comes later: other instructions that do not need it go first.

| `directdraw_detect` declared as | After the call at 0x426052 |
|---|---|
| `__cdecl` | `mov edx,[esp+0x14]`, `xor ecx,ecx`, `lea eax,[esp+0x1ec]` |
| `__stdcall` or `__fastcall` | `xor ecx,ecx`, `lea eax,[esp+0x1ec]`, `mov edx,[esp+0x14]` (the game) |

So when such a load is the only difference, change the convention of the function it is in. `tools/vc5/permute.py` tries this first.

The lead came from [MSVC6-decomp](https://github.com/SMSG-decomp/MSVC6-decomp), a study of the next version of this compiler: its scheduler
gives the load two extra steps after a call when the frame pointer is left out and the function has one of two conventions
(`sched_mark_call_arg_edge`, `sched_init_cpu_model`). It is a good place to look when an order cannot be explained; check what it says
with an experiment, because it describes Visual C++ 6.

## More levers, from 0x42BA30 to 0x42E00F

- **A function that is folded into its callers and also stands on its own** (`spy_close`, `spy_save_position`): the file was compiled with
  `/Ob2`. `src/spy.c` has it in its `cflags` line. The other new files match with and without it.
- **The number of variables counts.** In `window_update_title` the order of two loads (`mov al, [edi]` before or after
  `mov dl, [esi]`) changes with the number of declared variables, also unused ones. Such a difference says that the original had more or
  fewer variables, not that the expression is wrong.
- **The order of the declarations** decided `title_bar_draw` and `splash_show`: two structures the other way round.
- **A statement after an `if`/`else`** can have been in both branches. The compiler merges the copies, but late, so it does not move the
  store past what follows (`net_window_proc`). `permute.py` has this as the rule `tail`.
- **`min(255, x * scale >> 8)`** gives `and cl, 0; cmp ecx, 0xff00`: the shift is folded into the comparison.

### Levers from GALAXY (2026-12-27)

- **A sum or product of two globals: the one declared later comes first.** `rate * ms` and `ms * rate` give the same code; the order of the two
  `extern` lines decides. So a file's own variables stand after the shared header, as in the original.
- **`x /= 2` is not `x >>= 1`** for an unsigned `x`, and `x *= 2` is not `x <<= 1`: the instruction can be the same, the registers around it are not.
- **`flags &= 4; flags |= a; flags |= b;`** is not `flags = (flags & 4) | a | b`: one store in both, but another order inside.
- **Bytes on the stack show the variables.** A byte that is kept at two places in the original is two variables in the source, even if one
  would do (the note's two bytes and the effect's two bytes in `src/galaxy/gal_s3m.c`: from 144 rows to 5).
- **Two operands in the other order, and nothing in the source changes it: the headers are wrong.** For `a + b` with equal costs the compiler decides
  by an internal number that depends on how many names were declared before the function. A variable or typedef counts 1, a function 1 and 1 for each
  parameter, a structure 2, fields and macros nothing; it repeats about every 512. So scan 0 to 1,100 in steps of 25: 0 to 200 is not enough.
- **Then look for the real header, do not fill up with names.** `gal_s3m.c`, `gal_stm.c` and `gal_far.c` match with the includes of `gal_out.c`
  (`windows.h`, `mmsystem.h`, `dsound.h`), the others without. zlib had 31 made-up names; `#include <time.h>` does the same for all 40 functions.
  The number of names a header brings is as good as a fingerprint: of 27 sets tried for zlib, one fits.
- **`a = b = c = 0;`** is not three statements, and the defaults before `c = *src++;` are not those after it (`gal_xm.c`: from 30 rows to 0).
- **An address past the end of an array is a loop bound.** The bytes match with any bound, since the address is masked. `objmatch.py` reports it
  as a wrong reference (`gal_far.c` stops at 255 patterns, not at 256).
- **`<mmreg.h>` is a header to try too.** `gal_wav.c` and `gal_mod.c` match with `windows.h`, `mmsystem.h`, `mmreg.h`, and not with `dsound.h` in its
  place. With the wrong headers the right source of `gal_wav.c` scored 63 rows and a wrong one 9, so the row count led away from it.
- **A 16-bit shift where only the low byte is used:** the shifted value is in an `unsigned short` local, and the mask comes later, where it is used
  (`bits = fmt.bits >> 2; ... | (bits & 6)`). With the mask in the same expression the compiler shifts 8 bits.
- **`hi * 256 + lo` is not `(hi << 8) + lo`:** the order of the two loads differs (`gal_mod.c`).
- **The number of different constants in a function counts**, also when the code stays the same (`gal_it.c`: `i <= 31` for `i < 32` gives 100 rows less,
  and a `case` that does the same as `default` does so too). A constant that the game does not compare with is not the answer, only the sign.
- **`add ptr, step` before the `inc` of the loop counter is a pointer that the source moves by hand** at the end of the body. A pointer that the compiler
  makes from `data[ch * 320 + ...]` is moved after the `inc`, and may point some bytes further in (`gal_ult.c`: 27 rows to 22).
- **Two variables set to 0 before a call, not after it,** decide which registers survive the call (`gal_ult.c`: 325 rows to 55 with `n = 0; row = 0;` above the read).
- **`[ebx + edi]` for `[edi + ebx]` can be the order of the declarations:** in `gal_ult.c` `n` has to be declared before `data`. That was the last of its rows.
- **Many swapped stack slots and nothing else: another loop has another counter.** In `gal_it.c` the loop over the orders counts with a variable of its own
  (`j`, not `i`): 50 rows to 13. Try each counter in each loop first; it is a small grid.
- **Unsigned parameter types and `sizeof` change how VC5 factors products and sorts sums.** In `gal_load_ptm`, `p0 * 0x0fffffff` comes from plain `(h->patterns[pat + 1] - h->patterns[pat]) * 16` once `gal_read` takes `unsigned int` (like `fread`'s `size_t`) instead of `int`; removing the extra `n1, n2, x` locals and placing `vol = 0xff;` first matched the rest. In `gal_load_mtm`, `h->nsamples * sizeof(MtmSample)` (unsigned `size_t`) restored the original seek sum order alongside `src += 192`.

- **A test that the compiler folds away still leaves its mark.** In `gal_load_it` the mask was reloaded twice after `vol &= x`, and nothing near that line
  helped. `ch = ((c - 1) & 0x3f) ? (c - 1) & 0x3f : 0;`, 25 lines higher, gives the same instructions for `ch` and shares the reload. The match is CONFIRMED;
  that the original was spelled this way is SPECULATIVE. `permute.py` found it (1,615 spellings); a grid of its changes, one to four at a time, showed which one counted.

### `window_update_title`: two swapped stack slots (solved 2026-12-28)

For a long time 16 rows were left: the slots -0x18 and -0x1c were swapped, and one product loaded its operands in the other order.

- **How many variables live on the stack decides which slot each of them gets.** One more or one fewer moved the swap to another pair, with every
  instruction still right. In 768 mixes of counters only two choices changed anything, and both were about variables on the stack. Counters that stay
  in a register do not count, and neither did the order of the declarations or 0 to 511 more names before the function.
- So look at which loops share a counter. Here the colour in the fade code (`color`), the lines of the last two passes (`line`), the tiles of the texture (`left`) and
  the first table (`c`) each have a variable of their own. A complete grid over the variables on the stack (1,152 cases, a minute) found it.
- **Do not search by the number of rows alone.** One swapped pair costs 13 to 17 rows, so a nearly right version scores no better than a wrong one. Count the pairs of
  slots that differ, and apart from that the other rows. `permute.py` counts rows, and stopped at 5 with a form nobody would write.
- The order of the two loads then depended on the number of variables: with `state` and `dither` as variables of their own it is right.
- The match is CONFIRMED. The names, and that the original shared its counters in exactly this way, are SPECULATIVE: other mixes with the same number may match too.

## Splitting `battery.c` into a file per subsystem

Done 2026-12-28: `battery.c` (359 functions) became 24 files with a header per subsystem, `structs.h` and `helpers.h`; all still match and the
linked exe is the original's. Every result here is a compile compared with the game. Moving a function or a declaration can break another
one, so run `tools/check.sh` after each move.

- **What moves a function's code** is the list of symbols before it: how many, and in which order those that the function uses were declared
  (STRONGLY SUPPORTED: counts and orders changed one at a time). For a count that works, the count plus 512 worked too in the functions tried.
- **Replacing bodies by prototypes is not neutral:** a body adds symbols (locals, labels).
- **The order of the headers is a lever,** and so is the order of the functions in the file. A random search over both, keeping what is not
  worse, solved all but six functions. The orders in the files come from that search and mean nothing else.
- **A header that the file does not need can be the problem.** `obj_stamper` and `obj_stamper_long` never matched behind all headers and did
  at once with the eight that they need (`stampers.c`).
- **A missing Windows header can be the problem too.** `window_proc` needs 120 to 320 more symbols before it: `#include <ddraw.h>` gives them.
- **A sum of globals follows the order of their declarations.** `window_proc` also needs `win_border_w` declared after the headers, so it is in
  no header. The same goes for `frame_count`: `obj_battery_holder` needs it declared inside the function, and that does nothing once a header has it.
- **An included file is a symbol, a `#define` is not** (CONFIRMED 2026-12-28 by compiles that differ in one thing). A header with only
  `#define`s broke `obj_lift` and `obj_stamper` wherever its `#include` stood; the same lines pasted in the file did nothing, and neither did 1 to 64
  more of them. So the names of the game's numbers are in `battery.h`. With `/FR` a `#define` counts too: `quads.c` leaves them out
  (`NO_NUMBERS`), because one more already breaks `quad_draw_translucent`.
- **Vary two distances at the same time** when one count finds nothing: symbols before the structures, and between the globals and the function.
  Count rows, not the first difference: an early swap hides that the rest is right.
- **`quad_draw` and `quad_draw_translucent` depend on the whole file, also on what comes after them** (CONFIRMED by a probe: somewhere between
  1200 and 2000 more small functions that return a string, before or after them, give the match; unused declarations after them do not). In a small file they match with
  `/FR` (browse information), which changes no code by itself. That is a workaround and not the original's option: with `/FR` on every file 58
  functions stop matching, among them zlib's, whose source is known. What the original had there is unknown.

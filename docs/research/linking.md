# How Battery.exe was linked

Status: COMPLETE for code and data; the header's list of objects OPEN

## Summary

`tools/relink.py` links our objects with VC5 SP3's `LINK.EXE` and gets the original file, byte for byte (2026-12-27, sha1
1362d99e64e1f2392bece19ee2e325d33452587a). What has no source yet goes in as blocks copied from the original; the tool prints how much.

## Findings

- CONFIRMED (experiment): `/OPT:REF` without folding of equal functions. With `/OPT:NOREF` every imported function gets a jump in `.text`,
  and the original has only the 18 for WSOCK32 and VERSION and one for `RtlUnwind`. With folding, equal functions become one.
- CONFIRMED (experiment): the order of the libraries is ADVAPI32, COMCTL32, GDI32, SHELL32, USER32, WINMM, WSOCK32, VERSION, COMDLG32, LIBC,
  KERNEL32, and OLDNAMES last. COMDLG32 was linked and nothing of it is used: only its name is left in the file (0x4474ce).
- CONFIRMED (code 0x4091ed, 0x40f74f): the game calls `strupr` and `stricmp` by their old names, without an underscore. They come from
  OLDNAMES.LIB, so LIBC's code for them is the last in `.text`.
- CONFIRMED (experiment): the string `""` is at 0x4522BC, among the zeroed variables. Our source had it as a variable.
- CONFIRMED (experiment): most variables without a value (0x46EC80 to 0x4DC73C, 440 KB) come after LIBC's own: they are C globals without `= 0`
  or `static`.
- STRONGLY SUPPORTED: every game function is used by another one or by a table. Only eight functions have no reference in the code, the
  assembler ones at 0x41B879 to 0x41BF9D; they and the padding next to them were not in COMDATs, or `/OPT:REF` had dropped them.
- LIKELY: the source had more functions than the exe, and `/OPT:REF` dropped them. The import table is in the order of `LINK`'s sort, which is
  not stable, so it depends on imports that are no longer there. A model of that sort gives the original's table for all 213 imports
  when 11 more WSOCK32 functions are asked for (5 to 11 of them between `closesocket` and `recvfrom`), 2 of COMDLG32 and 9 to 12 of KERNEL32.
  Four sets of counts were found that give the same table; the tool uses one of them. Which functions they were is not known.

## What is still copied from the original

GALAXY and zlib (code), `window_update_title`, the padding around the assembler files, the variables with a value, the read-only tables,
the icons, dialogs and version info. In the header: the date, and the list that says how many objects of which tool version went in.

## Traps

- `/ORDER` works on COMDATs only. Objects compiled with `/Od`, and those of GNU as, have none: the tool splits them, a section per function.
- The number of declarations in a source file changes the code further down: the two for `""` could not go (`unused_decl_4522bc`).

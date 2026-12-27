# zlib in Battery.exe

zlib 1.0.4 by Jean-loup Gailly and Mark Adler, **changed** so that it compiles to the code in `Battery.exe`: all 40 of its functions
there are byte for byte the same. The license and the original copyright notice are in [`zlib.h`](zlib.h). For your own programs, use the real zlib.

`zconf.h` and `infutil.h` are unchanged. The game's developers had an edited copy. What they changed (CONFIRMED: without it the bytes differ):

| Where | Change |
|---|---|
| all | compiled with `/O2 /Ob2`: the compiler may put any function into another |
| `zlib.h`, `deflate.c`, `inflate.c` | `deflateInit`, `deflateInit2`, `inflateInit` and `inflateInit2` are functions, without the version check |
| `deflate.c` | default compression level 9, was 6 |
| `compress.c` | level 9 |
| `deflate.h` | `UNALIGNED_OK`, zlib's own option for a faster `longest_match` |
| `crc32.c` | `DYNAMIC_CRC_TABLE`, zlib's own option; 16 bytes per step, was 8 |
| `adler32.c` | the two halves are cut to 16 bits before they are combined, as Windows' `MAKELONG` does |
| `infblock.c` | the files `infcodes.c`, `infblock.c`, `infutil.c`, `inffast.c` and `inftrees.c` as one file; `inflate_fast` and `inflate_trees_bits` are `static` |

`zutil.h` includes `<time.h>`, which zlib 1.0.4 does not. The compiler's choice of registers depends on how many names were declared before a
function. Of 27 sets of standard headers tried, only this one gives the original's code for all 40 functions. LIKELY, not certain, that it was this one.

The game does not have all functions of these files: the linker dropped what was not used, or the developers had taken it out.

#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The batterycheck contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Copy src/ for gcc: port/tools/source.py OUTFOLDER

src/ compiles to the original's exact bytes, so it is never edited for the port. The copy gets C in place of the few __asm blocks that
stand between C, and nothing for a function that port/src/draw.c has. Each change says how often its text has to be there; when
that is no longer so, the source has changed and this stops. A file that comes out the same is not written, so it is not compiled again.
"""
import re
import sys
from pathlib import Path

SRC = Path(__file__).resolve().parent.parent.parent / 'src'
# left out: Windows dialogs and title bar, the splash screen, the debug window, the network (port/src/stubs.c), and the
# drawing in assembler (port/src/draw.c).
OUT = {'dialogs', 'title', 'splash', 'spy', 'net', 'unpack', 'layermask', 'mirror', 'persp', 'tiles', 'tiles_mmx', 'tiletrans',
       'sprites'}
# of GALAXY, src/galaxy: its assembler (port/src/galaxy.c), its output (port/src/audio.c), and the kind of music that needs more of the assembler
OUT_GALAXY = {'gal_note', 'gal_fx', 'gal_play', 'gal_api', 'gal_mix', 'gal_mmx', 'gal_cpu', 'gal_out', 'gal_amff'}
FUNCTIONS = {'layers.c': ['layer_draw_persp'], 'screen.c': ['fps_get', 'fixmul']}

# the performance counter divided by a clock: 64 bits by 32
CLOCK = re.compile(r'__asm \{\s*mov edx, (\w+)\.HighPart\s*mov eax, \1\.LowPart\s*div (\w+)\s*mov \1\.LowPart, eax\s*\}')
CLOCKS = {'helpers.h': 3, 'input.c': 1, 'layers.c': 2, 'window.c': 5}
# Calls with an argument more than the function has, through a cast, and results that the caller doesn't know of: nothing on x86, and the end of the
# program in WebAssembly, where the types have to be right.
CALLS = [(re.compile(r'\(\(File \*\(\*\)\(const char \*, int\)\)file_open_write\)\(([^()]+), [01]\)'), r'file_open_write(\1)'),
         (re.compile(r'\(\(void \(\*\)\(int, int(?:, int)?\)\)nothing_401560\)\((\w+), [^()]+\)'), r'nothing_401560(\1)'),
         (re.compile(r'\(\(void \(\*\)\(void\)\)nothing_401560\)\(\)'), 'nothing_401560(0)'),
         (re.compile(r'\(\(int \(\*\)\(int\)\)zero_40e970\)\(\d\)'), 'zero_40e970()'),
         (re.compile(r'\(int \(__cdecl \*\)\(VideoMode38 \*\)\)one_4264e0'), 'port_one'),
         (re.compile(r'(?=static __inline void enum_video_modes_inline\()'), 'extern int port_one(VideoMode38 *); '),
         (re.compile(r'\bvoid (?=galaxy_(?:set_memory|version|set_callback|set_rate|music_free|sample_change|channel_stop|music_stop|output_stop|'
                     r'music_volume|sample_volume|set_files|exit)\()'), 'int ')]
# Two random numbers for one call: VC5 works the arguments out from the last to the first, and clang the other way round. These are all the calls
# where that makes a difference.
RANDOM = (re.compile(r'(particle_spawn_\d)\((.*rnd\(\).*?), (.*rnd\(\).*?)((?:, -1)?)\);'), r'{ int last = \3; \1(\2, last\4); }')
RANDOMS = {'behaviours.c': 2, 'player.c': 1}
# where tools/replay.py stops the game: the start of a level, a tick, the end of a frame (port/src/replay.c)
STOP = 'extern void port_stop(int); port_stop(%d);'
OTHER = {
    'helpers.h': [(re.compile(r'__asm \{\s*mov eax, r\s*mov ebx, 0x1340.*?\}', re.S),
                   'v = (int)(((unsigned long long)(unsigned int)(r * r) * 0x1340) >> 32); if (v < 0) v = 0;', 1)],
    'layers.c': [(re.compile(r'__asm \{\s*mov edx, h.*?\}', re.S),
                  'while (h-- > 0) { memcpy(d, s, w); d += screen_pitch; s += 32; }', 2)],
    'level.c': [(re.compile(r'(?<=\nvoid rnd_seed\(int seed\)\n\{\n    int i;\n)\n'), STOP % 1, 1),
                (re.compile(r'(?<=\nvoid game_tick\(void\)\n\{)\n'), STOP % 2, 1),
                # a saved game has the address of what an object does, counted from nothing_401560 (port/src/saves.c)
                (re.compile(r'int rel = \(int\)beh - \(int\)nothing_401560;'),
                 'extern int saves_number(void (*)(int)); int rel = saves_number(beh);', 1),
                (re.compile(r'objects\[i\]\.behavior = \(void \(\*\)\(int\)\)\(\(char \*\)nothing_401560 \+ rel\);'),
                 '{ extern void (*saves_behaviour(int))(int); objects[i].behavior = saves_behaviour(rel); }', 1)],
    'galaxy.h': [(re.compile(r'#define GAL_ENTER\(\) \\\n.*?\n        ;\n#define GAL_LEAVE\(\) gal_busy--', re.S),
                  'extern void audio_lock(void), audio_unlock(void);\n#define GAL_ENTER() audio_lock()\n#define GAL_LEAVE() audio_unlock()', 1)],
    # the source tells the compiler the truth as it was: the numbers with and without a sign
    'gal_data.c': [(re.compile(r'\(\*gal_read\)\(void \*, int, int, void \*\)'), '(*gal_read)(void *, unsigned int, unsigned int, void *)', 1)],
    'layerpos.c': [(re.compile(r'__asm \{.*?\}', re.S), 'r = (int)((long long)a * b >> 16);', 1)],
    # the source tells the compiler the truth as it was: two prototypes of one function
    'stubs.h': [(re.compile(r'extern void video_init\(int\);'), 'extern void video_init(void);', 1)],
    # option_find ends without a result when the option isn't there. On x86 that is the 0 it just compared with, in WebAssembly any number.
    'startup.c': [(re.compile(r'video_init\(-1\)'), 'video_init()', 1),
                  (re.compile(r'(?<=\n        p = strstr\(p \+ 1, word\);\n    \})(?=\n\}\n)'), ' return 0;', 1)],
    'screen.c': [(re.compile(r'(?<=\nunsigned char screen_unlock\(int unused\)\n\{\n    void \*surf;\n)\n'), STOP % 3, 1)],
}


def without(text, name):
    """text without the body of function `name`: its prototype stays"""
    m = re.search(r'^[a-z][^\n;]*\b%s\([^;{]*\)\n\{.*?^\}\n' % name, text, re.S | re.M)
    if not m:
        sys.exit('src: %s is not there' % name)
    head = m[0][:m[0].index('\n{')]
    return text[:m.start()] + head + ';' + '\n' * (m[0].count('\n') - head.count('\n')) + text[m.end():]


def change(name, text):
    for f in FUNCTIONS.get(name, []):
        text = without(text, f)
    lines = lambda m, new: new + '\n' * m[0].count('\n')
    text, n = CLOCK.subn(lambda m: lines(m, '%s.QuadPart = (unsigned int)((unsigned long long)%s.QuadPart / (unsigned int)%s);' % (m[1], m[1], m[2])), text)
    if n != CLOCKS.get(name, 0):
        sys.exit('src/%s has changed: %d clocks' % (name, n))
    text, n = RANDOM[0].subn(RANDOM[1], text)
    if n != RANDOMS.get(name, 0):
        sys.exit('src/%s has changed: %d calls with two random numbers' % (name, n))
    for old, new in CALLS:
        text = old.sub(new, text)
    if re.search(r'\)(?:file_open_write|nothing_401560|zero_40e970|one_4264e0)\)\(', text):
        sys.exit('src/%s: a call that WebAssembly would stop at' % name)
    for old, new, count in OTHER.get(name, []):
        text, n = old.subn(lambda m: lines(m, new), text)
        if n != count:
            sys.exit('src/%s has changed: %d times %s' % (name, n, old.pattern))
    if '__asm' in re.sub(r'/\*.*?\*/', '', text, flags=re.S):
        sys.exit('src/%s: there is still __asm in it' % name)
    return text


def main():
    to = Path(sys.argv[1])
    to.mkdir(parents=True, exist_ok=True)
    (to / 'galaxy').mkdir(exist_ok=True)
    for f in sorted(SRC.glob('*.[ch]')) + sorted(SRC.glob('galaxy/*.[ch]')):
        if f.stem in OUT | OUT_GALAXY and f.suffix == '.c':
            continue
        text = change(f.name, f.read_bytes().decode('latin-1'))
        if f.suffix == '.c':
            text = '#line 1 "%s"\n' % f + text
        new = text.encode('latin-1')
        out = to / f.relative_to(SRC)
        if not out.exists() or out.read_bytes() != new:
            out.write_bytes(new)


main()

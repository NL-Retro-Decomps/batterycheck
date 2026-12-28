#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The batterycheck contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Run the original and read its variables while it plays: experiments for the research notes.

  .work/venv/bin/python tools/winmem.py EXPERIMENT.py [ARGS...]

The experiment is a Python file with a function run(g, args). g starts the game through tools/winrun.py and can

  g.u32("game_ticks")  g.i32("players", 0x60)  g.u8(...)      read a global of data/battery_names.txt (or an address), plus an offset
  g.poke32("players", value, 0x60)                            write one, in the running copy only
  g.down("Left")  g.up("Left")  g.key("space", 0.2)           real key presses
  g.wait_ticks(70)                                            wait for the game's own 70 Hz clock
  g.new_game()                                                from the menu into Binnen
  g.shot("out.png")

Linux lets a program read the memory of the processes it started itself (/proc/PID/mem), so the experiment has to start the game: this does not
work on a game that already runs. Battery.exe has no relocations, so the addresses are the ones of the notes. The game is always stopped at the
end. Key presses take a few milliseconds to arrive: count in game ticks, never in seconds."""
import importlib.util
import struct
import sys
import time
from pathlib import Path

import winrun

ROOT = Path(__file__).resolve().parent.parent


def names():
    out = {}
    for line in (ROOT / "data/battery_names.txt").read_text().splitlines():
        w = line.split("#")[0].split()
        if len(w) >= 2 and w[0].startswith("0x"):
            out[w[1]] = int(w[0], 16)
    return out


def game_pid():
    """the process that has Battery.exe itself mapped at 0x400000 (wine's own helpers do not)"""
    for p in Path("/proc").iterdir():
        if not p.name.isdigit():
            continue
        try:
            maps = (p / "maps").read_text()
        except OSError:
            continue
        for line in maps.splitlines():
            if line.startswith("00400000-") and line.endswith((".exe",)) and str(winrun.GAMEDIR) in line:
                return int(p.name)
    return None


class Game:
    def __init__(self):
        self.names = names()
        self.mem = None

    def start(self, args=()):
        winrun.start(list(args))
        pid = game_pid()
        if not pid:
            raise SystemExit("the game's process was not found")
        self.mem = open(f"/proc/{pid}/mem", "r+b", buffering=0)

    def addr(self, what, off=0):
        return (self.names[what] if isinstance(what, str) else what) + off

    def read(self, what, off, n):
        self.mem.seek(self.addr(what, off))
        return self.mem.read(n)

    def u8(self, what, off=0):
        return self.read(what, off, 1)[0]

    def u32(self, what, off=0):
        return struct.unpack("<I", self.read(what, off, 4))[0]

    def i32(self, what, off=0):
        return struct.unpack("<i", self.read(what, off, 4))[0]

    def poke32(self, what, value, off=0):
        self.mem.seek(self.addr(what, off))
        self.mem.write(struct.pack("<I", value & 0xffffffff))

    def poke8(self, what, value, off=0):
        self.mem.seek(self.addr(what, off))
        self.mem.write(bytes([value & 0xff]))

    def down(self, k):
        winrun.xdo("keydown", k)

    def up(self, k):
        winrun.xdo("keyup", k)

    def key(self, k, hold=0.12):
        winrun.key(k, hold)

    def type(self, word):
        for c in word:
            winrun.key(c, 0.06)
            time.sleep(0.04)

    def shot(self, out):
        winrun.shot(out, False)

    def until(self, test, what, secs=20.0):
        end = time.time() + secs
        while time.time() < end:
            if test():
                return
            time.sleep(0.005)
        raise RuntimeError(f"waited {secs} s for {what}")

    def wait_ticks(self, n):
        t = self.u32("game_ticks") + n
        self.until(lambda: self.u32("game_ticks") >= t, f"{n} ticks", n / 70 * 3 + 5)

    def new_game(self):
        time.sleep(6)
        winrun.key("Return", 0.3)
        self.until(lambda: self.u32("game_ticks") > 0 and self.u32("object_count") > 1, "the level", 40)
        self.wait_ticks(70)


def main(a):
    if not a or a[0].startswith("-"):
        print(__doc__.strip())
        return 2
    spec = importlib.util.spec_from_file_location("experiment", a[0])
    exp = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(exp)
    g = Game()
    if winrun.load():
        raise SystemExit("a game is already running (tools/winrun.py status)")
    try:
        g.start()
        exp.run(g, a[1:])
    finally:
        if g.mem:
            g.mem.close()
        winrun.stop()
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

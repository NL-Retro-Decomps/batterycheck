#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The batterycheck contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Play the same input tick by tick in the original and in the hybrid, and compare what every tick does.

  .work/venv/bin/python tools/replay.py check SCRIPT [--exe PATH]   the original (kept from an earlier run when SCRIPT did not change) against
                                                                    PATH (default .work/hybrid/Battery.exe, from tools/vc5/hybrid.py)
  .work/venv/bin/python tools/replay.py self SCRIPT                 the original twice: must be the same, or the comparison means nothing
  .work/venv/bin/python tools/replay.py run SCRIPT OUT.rec [--exe PATH] [--break TICK] [--picture TICK]     one recording; --break changes one byte
                                                                    at TICK, --picture stops after TICK and saves its frame
  .work/venv/bin/python tools/replay.py compare A.rec B.rec
  .work/venv/bin/python tools/replay.py port SCRIPT...              the original against the port (port/build/linux/batterycheck), without a window
  .work/venv/bin/python tools/replay.py windows SCRIPT...           the same with the port for Windows (port/build/windows/batterycheck.exe), under Wine
  .work/venv/bin/python tools/replay.py web SCRIPT...               the same with the port for the browser (port/build/web), in Node

How it works: the running copy gets three small hooks (tick 0x4015b0, end of a frame 0x40efe0, start of a level 0x423bb0) that make the game wait
until this program has read its state and set the keys. QueryPerformanceCounter is answered from here while a level runs: every frame is exactly
one tick later, so nothing depends on how fast the computer is. No file is changed. The game runs with -nosound.

A tick is the same when these are: the players, all objects (their behaviour as the original's address), the charges, triggers, tables of ids,
particles, random numbers, level state and every pixel of the frame. Every 350 ticks the whole .data section is kept too.

SCRIPT, one step a line, # for comments:
  60 Right+Ctrl        hold these keys for 60 ticks (Left Right Up Down Space Ctrl Enter Shift; - for none)
  put 118 40           move the player to this event tile
  visit 33 -40 -8 60 Space      to every live object of event 33: stand at this offset in pixels, hold the keys for 60 ticks
  set energy 7000      a player field (energy lives full supers empty)
  nommx                draw with the routine for processors without MMX from here on
  type hhvolgende      a word, one letter a tick
  save  load           with the menu of the level; the saved game is compared too
  random 7 200         200 random steps from seed 7: keys, and now and then a jump to an object
"""
import hashlib
import pickle
import random
import os
import struct
import subprocess
import sys
import time
import zlib
from pathlib import Path

import winmem
import winrun

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / ".work" / "replay"
class Original(int):
    """an address in the original. The port has the same variable somewhere else; any other number is an address in the port itself"""


CODE, VARS = 0x445D00, 0x4DC800         # unused ends of the pages of .text and .data
ENABLED, MODE, SEQ, ACK, KIND, STOPS, CLOCK, REAL = (Original(VARS + 4 * i) for i in (0, 1, 2, 3, 4, 5, 6, 8))
COUNT = Original(VARS + 0x28)
IAT_QPC = 0x446108
SOFT = 0x4115A0                         # the renderer without MMX: its calls are counted
DATA, DATA_END = Original(0x448000), 0x4DC73C
SEED, TICK, FRAME = 1, 2, 3
HOOKS = ((SEED, 0x423BB0, 5), (TICK, 0x4015B0, 5), (FRAME, 0x40EFE0, 8))    # kind, function, bytes of its first whole instructions
KEYS = dict(Left=0x125, Up=0x126, Right=0x127, Down=0x128, Space=0x20, Ctrl=0x11, Enter=0x0D, Shift=0x10)
FIELD = dict(energy=0x60, lives=0x118, full=0x140, supers=0x144, empty=0x148)
ESCAPE, DOWN = 0x1B, 0x128
START_MS = 100000                       # what the game's clock says at the start of a level
P = "players"
PORT = ROOT / "port/build/linux/batterycheck"
WINDOWS = ROOT / "port/build/windows/batterycheck.exe"
WEB = ROOT / "port/build/web/batterycheck.js"
BLOCK, BLOCK_END = 0x446000, 0x4DD000    # the original's variables: game_memory in the port


def p32(v):
    return struct.pack("<I", v & 0xFFFFFFFF)


def hook_code(at, kind, first, back):
    """push the registers, tell the kind, wait for the answer, then do the instructions that the jump replaced"""
    test = ENABLED if kind == SEED else STOPS
    wait = (b"\x60\x9c" + b"\xc7\x05" + p32(KIND) + p32(kind) + b"\xff\x05" + p32(SEQ)      # pushad pushfd; [KIND] = kind; [SEQ]++
            + b"\xa1" + p32(SEQ) + b"\xf3\x90" + b"\x39\x05" + p32(ACK) + b"\x75\xf6"        # eax = [SEQ]; do pause; while ([ACK] != eax)
            + b"\x9d\x61")
    c = b"\x83\x3d" + p32(test) + b"\x00" + b"\x74" + bytes([len(wait)]) + wait + first     # if ([test]) wait
    return c + b"\xe9" + struct.pack("<i", back - (at + len(c) + 5))


def clock_code():
    real = b"\xff\x25" + p32(REAL)
    ours = (b"\x8b\x44\x24\x04\x52" + b"\x8b\x15" + p32(CLOCK) + b"\x89\x10" + b"\x8b\x15" + p32(CLOCK + 4) + b"\x89\x50\x04\x5a"
            + b"\xb8\x01\x00\x00\x00\xc2\x04\x00")
    return b"\x83\x3d" + p32(MODE) + b"\x00" + b"\x75" + bytes([len(real)]) + real + ours


class Replay(winmem.Game):
    def begin(self, exe):
        """start the game, and a level from the menu"""
        self.folder = winrun.GAMEDIR
        old = self.folder / "SAVEGAME.000"
        self.saved = old.read_bytes() if old.exists() else None
        self.start((["--exe", str(exe)] if exe else []) + ["-nosound"])
        self.install()
        time.sleep(4)
        winrun.key("Return", 0.3)

    def end(self):
        if self.mem:
            self.mem.close()
        winrun.stop()
        if self.saved is not None:              # as it was
            (self.folder / "SAVEGAME.000").write_bytes(self.saved)
        else:
            (self.folder / "SAVEGAME.000").unlink(missing_ok=True)

    def write(self, a, b):
        self.mem.seek(a)
        self.mem.write(b)

    def install(self):
        self.back = {}
        for a in self.names.values():       # where our copy of each function is
            if 0x401000 <= a < 0x445C2C:
                b = self.read(a, 0, 5)
                to = a + 5 + struct.unpack("<i", b[1:])[0]
                if b[0] == 0xE9 and to >= 0x4E4000:
                    self.back[to] = a
        ours = {v: k for k, v in self.back.items()}
        if any(self.read(CODE, 0, 0x200)) or any(self.read(VARS, 0, 0x40)):
            raise SystemExit("the place for the hooks is in use")
        at = CODE
        self.write(REAL, self.read(IAT_QPC, 0, 4))
        c = clock_code()
        self.write(at, c)
        self.write(IAT_QPC, p32(at))
        at += (len(c) + 15) & ~15
        for kind, f, n in HOOKS:
            f = ours.get(f, f)
            c = hook_code(at, kind, self.read(f, 0, n), f + n)
            self.write(at, c)
            self.write(f, b"\xe9" + struct.pack("<i", at - (f + 5)))
            at += (len(c) + 15) & ~15
        f = ours.get(SOFT, SOFT)
        c = b"\xff\x05" + p32(COUNT) + self.read(f, 0, 5)       # [COUNT]++
        self.write(at, c + b"\xe9" + struct.pack("<i", f + 5 - (at + len(c) + 5)))
        self.write(f, b"\xe9" + struct.pack("<i", at - (f + 5)))
        self.poke32(ENABLED, 1)
        self.seq = 0

    def wait(self, secs=30):
        """the next stop of the game: its kind"""
        end, n = time.time() + secs, 0
        while self.u32(SEQ) == self.seq:
            n += 1
            if n > 2000:
                time.sleep(0.0005)
                if time.time() > end:
                    raise RuntimeError(f"the game did not reach the next stop in {secs} s")
        self.seq += 1
        return self.u32(KIND)

    def go(self):
        self.poke32(ACK, self.seq)

    def clock_start(self):
        ms, tick = self.u32("timer_freq"), self.u32("timer_qpc_div")
        self.step = tick
        self.now = tick * 1000000
        self.bases = self.u32("timer_base_ms"), self.u32("timer_base")
        self.poke32("timer_base_ms", self.now // ms - START_MS)
        self.poke32("timer_base", 1000000 - START_MS * 70 // 1000)
        self.clock_set()
        self.poke32(MODE, 1)
        self.poke32(STOPS, 1)

    def clock_set(self):
        self.write(CLOCK, struct.pack("<Q", self.now))

    def clock_stop(self, stops=0):
        self.poke32("timer_base_ms", self.bases[0])
        self.poke32("timer_base", self.bases[1])
        self.poke32(MODE, 0)
        self.poke32(STOPS, stops)

    def state(self):
        n = self.u32("object_count")
        objs = bytearray(self.read(self.u32("objects"), 0, n * 0x80))
        for i in range(n):
            f = struct.unpack_from("<I", objs, i * 0x80)[0]
            struct.pack_into("<I", objs, i * 0x80, self.back.get(f, f))
        return {"players": self.read(P, 0, 0x1E0), "objects": bytes(objs), "flags": self.read("charge_levels", 0, 256),
                "triggers": self.read("trigger_counts", 0, 256), "id_objects": self.read("id_objects", 0, 0x400),
                "water_ids": self.read("water_ids", 0, 0x80), "slots": self.read("slots", 0, 0x4000),
                "random": self.read("rnd_table", 0, 0x104) + self.read("rnd_index", 0, 4),
                "level": self.read("cur_level", 0, 0xA0), "ticks": self.read("game_ticks", 0, 4)}

    def press(self, vk, letter=0):
        for q, n, v in (("key_queue", 1, letter), ("key2_queue", 2, vk)):
            if v:
                i = self.u32(q + "_count")
                self.write(self.addr(q, (i & 0xFF) * n), v.to_bytes(n, "little"))
                self.poke32(q + "_count", i + 1)

    def menu_over(self):
        """the level goes on after its menu, which ran on the real clock: from here ours again"""
        self.clock_start()
        ticks = START_MS * 70 // 1000
        self.poke32("fade_tick", ticks)
        self.poke32(P, ticks, 0x12C)            # hud_tick, set from fade_tick in the frame that is just drawn

    def pixels(self):
        w, h, pitch = self.u32("screen_width"), self.u32("screen_height"), self.u32("screen_pitch")
        b = self.read(self.u32("screen_pixels"), 0, pitch * h)
        return b if pitch == w else b"".join(b[y * pitch:y * pitch + w] for y in range(h))


class PortReplay(Replay):
    """the port: it has the stops in it (port/src/replay.c), and its variables lie in one block somewhere else"""
    def begin(self, exe):
        save = OUT / f"port-{os.getpid()}"               # its own, so that several can run
        save.mkdir(parents=True, exist_ok=True)
        self.folder = save
        env = dict(os.environ, SDL_VIDEODRIVER="dummy", PORT_REPLAY="1", PORT_QUIET="1", PORT_LOG="1", PORT_KEYS="1500:0d,3000:0d,4500:0d")
        with open(save / "port.log", "w") as log:
            self.child = subprocess.Popen([PORT, "--game", ROOT / "original/game", "--save", save, "-nosound"], env=env, stdout=log, stderr=log)
        rows = [r.split() for r in subprocess.run(["nm", PORT], capture_output=True, text=True, check=True).stdout.splitlines()]
        at = {r[2]: int(r[0], 16) for r in rows if len(r) == 3}
        maps = Path(f"/proc/{self.child.pid}/maps").read_text().splitlines()
        base = min(int(m.split("-")[0], 16) for m in maps if m.endswith(str(PORT)))
        self.block = base + at["game_memory"]
        self.back = {base + at[n]: a for n, a in self.names.items() if n in at and 0x401000 <= a < 0x445C2C}
        self.mem = open(f"/proc/{self.child.pid}/mem", "r+b", buffering=0)
        self.seq = 0

    def addr(self, what, off=0):
        a = super().addr(what, off)
        return a - BLOCK + self.block if isinstance(what, (str, Original)) and BLOCK <= a < BLOCK_END else a

    def write(self, a, b):
        super().write(self.addr(a), b)

    def end(self):
        if self.mem:
            self.mem.close()
        self.child.kill()
        self.child.wait()
        for f in self.folder.iterdir():
            f.unlink()
        self.folder.rmdir()


WINE = dict(WINEPREFIX=str(ROOT / ".work/port-wine"), WINEARCH="win32", WINEDEBUG="-all", WINEDLLOVERRIDES="mscoree=;mshtml=")


def wine_folder():
    """make it once, before several copies of the port need it"""
    if not (ROOT / ".work/port-wine/system.reg").exists():
        subprocess.run(["wineboot", "-i"], env=dict(os.environ, **WINE), check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        subprocess.run(["wineserver", "-w"], env=dict(os.environ, **WINE), check=True)


class WindowsReplay(PortReplay):
    """the port for Windows, in a Wine folder of its own"""
    def begin(self, exe):
        save = OUT / f"windows-{os.getpid()}"
        save.mkdir(parents=True, exist_ok=True)
        self.folder = save
        env = dict(os.environ, SDL_VIDEODRIVER="dummy", PORT_REPLAY="1", PORT_QUIET="1", PORT_LOG="1", PORT_KEYS="1500:0d,3000:0d,4500:0d", **WINE)
        wine_folder()
        with open(save / "port.log", "w") as log:
            self.child = subprocess.Popen(["wine", WINDOWS, "--game", f"Z:{ROOT}/original/game", "--save", f"Z:{save}", "-nosound"],
                                          env=env, stdout=log, stderr=log)
        rows = [r.split() for r in subprocess.run(["nm", WINDOWS], capture_output=True, text=True, check=True).stdout.splitlines()]
        at = {r[2][1:]: int(r[0], 16) for r in rows if len(r) == 3 and r[2][0] == "_"}
        self.block = at["game_memory"]                  # it is where it was linked: checked below
        self.back = {at[n]: a for n, a in self.names.items() if n in at and 0x401000 <= a < 0x445C2C}
        self.seq = 0
        for _ in range(300):                            # Wine loads the program into the process that we started
            time.sleep(0.1)
            try:
                self.mem = open(f"/proc/{self.child.pid}/mem", "r+b", buffering=0)
                if self.u32(ENABLED) == 1:
                    return
            except OSError:
                pass
        raise SystemExit("the port for Windows did not start: " + (save / "port.log").read_text()[-500:])


class WebReplay(PortReplay):
    """the port for the browser, in Node (port/web/replay.js): its memory is read and written through a pipe, and only while it stands still"""
    def begin(self, exe):
        save = OUT / f"web-{os.getpid()}"
        save.mkdir(parents=True, exist_ok=True)
        self.folder = save
        env = dict(os.environ, SDL_VIDEO_DRIVER="dummy", PORT_REPLAY="1", PORT_QUIET="1", PORT_LOG="1", PORT_KEYS="1500:0d,3000:0d,4500:0d")
        with open(save / "port.log", "w") as log:
            self.child = subprocess.Popen(["node", ROOT / "port/web/replay.js", WEB, ROOT / "original/game", save, "-nosound"], env=env,
                                          stdin=subprocess.PIPE, stdout=subprocess.PIPE, stderr=log)
        self.mem = self
        self.back, self.block, self.at = {}, 0, 0

    # what a file of its memory would do
    def seek(self, at):
        self.at = at

    def ask(self, what, size, data=b""):
        self.child.stdin.write(what + struct.pack("<II", self.at, size) + data)
        self.child.stdin.flush()

    def get(self, n):
        b = self.child.stdout.read(n)
        if len(b) != n:
            raise RuntimeError("the port for the browser stopped: " + (self.folder / "port.log").read_text()[-1500:])
        return b

    def read(self, what, off=None, n=None):
        self.seek(self.addr(what, off))
        self.ask(b"R", n)
        return self.get(n)

    def write(self, a, b=None):
        if b is None:                           # as the file
            b = a
        else:
            self.seek(self.addr(a))
        self.ask(b"W", len(b), b)

    def wait(self, secs=30):
        s = self.get(13)
        kind, self.block, behaviours = struct.unpack("<III", s[1:])
        if not self.back:
            count = (ROOT / "port/src/behaviour_list.h").read_text().count("\nBEHAVIOUR(")
            pairs = struct.unpack(f"<{2 * count}I", self.read(behaviours, 0, 8 * count))
            self.back = {f: (number + 0x401560) & 0xFFFFFFFF for number, f in zip(pairs[::2], pairs[1::2])}
        return kind

    def go(self):
        self.child.stdin.write(b"G")
        self.child.stdin.flush()

    def close(self):
        pass


class Script:
    """generator of steps: each next() is one tick of (keys, letter)"""
    def __init__(self, g, text):
        self.g, self.lines = g, text

    def objects(self, event):
        g = self.g
        base = g.u32("objects")
        return [base + i * 0x80 for i in range(1, g.u32("object_count"))
                if g.u32(base + i * 0x80) and g.u8(base + i * 0x80, 0x44) == event]

    def put(self, x, y):
        for off, v in ((0x14, 0), (0x18, 0), (0x0C, x), (0x10, y)):
            self.g.poke32(P, v, off)

    def hold(self, keys, n):
        for _ in range(n):
            yield keys, ""

    def ticks(self):
        g = self.g
        for line in self.lines.splitlines():
            w = line.split("#")[0].split()
            if not w:
                continue
            if w[0].isdigit():
                yield from self.hold([] if w[1] == "-" else w[1].split("+"), int(w[0]))
            elif w[0] == "put":
                self.put((int(w[1]) << 21) + 0xF0000, (int(w[2]) << 21) + 0xF0000)
            elif w[0] == "set":
                g.poke32(P, int(w[2]), FIELD[w[1]])
            elif w[0] == "nommx":
                g.poke8("mmx_on", 0)
            elif w[0] == "type":
                for c in w[1]:
                    yield [], c
            elif w[0] in ("save", "load"):
                yield [], w[0]
            elif w[0] == "visit":
                for o in self.objects(int(w[1])):
                    g.poke32(P, 7000, FIELD["energy"])
                    g.poke32(P, 9, FIELD["full"])
                    self.put(g.i32(o, 0x0C) + (int(w[2]) << 16), g.i32(o, 0x10) + (int(w[3]) << 16))
                    yield from self.hold([], 12)
                    yield from self.hold([] if w[5] == "-" else w[5].split("+"), int(w[4]))
            elif w[0] == "random":
                r = random.Random(int(w[1]))
                for _ in range(int(w[2])):
                    if r.random() < .12:
                        seen = self.objects(r.choice((33, 38, 40, 42, 43, 44, 46, 47, 48, 51, 52, 53, 58, 60, 61, 62, 63)))
                        if seen:
                            o = r.choice(seen)
                            self.put(g.i32(o, 0x0C) + (r.randint(-60, 60) << 16), g.i32(o, 0x10) - (r.randint(0, 50) << 16))
                            if r.random() < .8:
                                g.poke32(P, r.randint(500, 7000), FIELD["energy"])
                                g.poke32(P, 5, FIELD["lives"])
                                g.poke32(P, 9, FIELD["full"])
                    keys = [r.choice(("Left", "Right"))] if r.random() < .75 else []
                    keys += [k for k, p in (("Ctrl", .4), ("Space", .3), ("Up", .08), ("Down", .08)) if r.random() < p]
                    yield from self.hold(keys, r.randint(3, 45))
            else:
                raise SystemExit(f"script: {line!r}")


def record(script, out, exe=None, broken=None, picture=None):
    g = PortReplay() if exe == PORT else WindowsReplay() if exe == WINDOWS else WebReplay() if exe == WEB else Replay()
    if exe not in (PORT, WINDOWS, WEB) and winrun.load():
        raise SystemExit("a game is already running (tools/winrun.py status)")
    text = Path(script).read_text()
    rec, t0, menu = [], time.time(), None
    try:
        g.begin(exe)
        steps, item, typed = None, None, False
        while True:
            kind = g.wait(60)
            if kind == SEED:
                g.clock_start()
                if menu:                        # a saved game was loaded
                    rec.append(pack(item))
                    menu = None
                if steps is None:
                    steps = Script(g, text).ticks()
            elif kind == TICK:
                s = g.state()
                item = {"state": s}
                if len(rec) % 350 == 0:
                    item["data"] = g.read(DATA, 0, DATA_END - DATA)
                if broken == len(rec):
                    g.poke8(P, g.u8(P, 0x0E) ^ 1, 0x0E)
                try:
                    keys, letter = next(steps)
                except StopIteration:
                    break
                for k, vk in KEYS.items():
                    g.write(g.addr("keys_held", vk), bytes([k in keys]))
                if letter in ("save", "load"):  # this tick reads the escape, and then the menu comes, before the frame
                    g.press(ESCAPE)
                    menu, frames, shown = letter, g.u32("frame_count"), 0
                    g.clock_stop(stops=1)
                elif letter:
                    g.press(ord(letter.upper()), ord(letter))
            elif menu:
                shown += 1
                if g.u32("frame_count") != frames:      # back in the level: the game was saved
                    item["state"]["saved game"] = (g.folder / "SAVEGAME.000").read_bytes()
                    rec.append(pack(item))
                    menu = None
                    g.menu_over()
                    g.now += g.step
                    g.clock_set()
                elif shown == 12:               # the first ones clear the screen
                    for vk in [DOWN] * (menu == "load") + [0x0D]:
                        g.press(vk)
            else:
                b = g.pixels()
                item["frame"] = hashlib.sha1(b).hexdigest()
                if picture == len(rec):
                    save_picture(Path(out).with_suffix(".png"), b, g)
                rec.append(pack(item))
                if picture is not None and len(rec) > picture:
                    break
                g.now += g.step
                g.clock_set()
                if g.u32("game_exit_state"):
                    g.clock_stop()
            g.go()
        soft = g.u32(COUNT)
    finally:
        g.end()
    Path(out).parent.mkdir(parents=True, exist_ok=True)
    Path(out).write_bytes(pickle.dumps({"script": text, "ticks": rec}))
    print(f"{out}: {len(rec)} ticks in {time.time() - t0:.0f} s, {soft} frames drawn without MMX")


def save_picture(out, b, g):
    """the frame's bytes in the game's own colours, for a look; the bytes themselves next to it"""
    from PIL import Image
    w, h = g.u32("screen_width"), g.u32("screen_height")
    out.parent.mkdir(parents=True, exist_ok=True)
    out.with_suffix(".raw").write_bytes(b)
    Image.frombytes("L", (w, h), b).save(out)
    print(f"{out}, and its {w} x {h} bytes in {out.with_suffix('.raw')}")


def original(script):
    """the recording of the original, made when it is not there or SCRIPT has changed"""
    first = OUT / f"{Path(script).stem}-original.rec"
    if not first.exists() or pickle.loads(first.read_bytes())["script"] != Path(script).read_text():
        record(script, first)
    return first


def port_all(scripts, which):
    """several scripts at the same time, the longest first; the original one after another before that, where its recording is not there yet"""
    from concurrent.futures import ThreadPoolExecutor
    for s in scripts:
        original(s)
    scripts.sort(key=lambda s: -(OUT / f"{Path(s).stem}-original.rec").stat().st_size)

    if which == "windows":
        wine_folder()

    def one(s):
        r = subprocess.run([sys.executable, __file__, which, s], capture_output=True, text=True)
        print(f"== {Path(s).stem}\n{r.stdout}{r.stderr}", flush=True)
        return r.returncode == 0
    with ThreadPoolExecutor(max(1, (os.cpu_count() or 2) * 3 // 4)) as pool:
        return 0 if all(list(pool.map(one, scripts))) else 1


def pack(item):
    return zlib.compress(pickle.dumps(item), 1)


def unpack(b):
    return pickle.loads(zlib.decompress(b))


def where(names, a):
    n, base = max(((v, k) for k, v in names.items() if v <= a), default=(0, "?"))
    return f"{base}+{a - n:#x}" if a != n else base


def compare(a, b, limit=12):
    """prints the first differences; True when all is the same"""
    A, B = (pickle.loads(Path(x).read_bytes()) for x in (a, b))
    if A["script"] != B["script"]:
        raise SystemExit("not the same script")
    A, B = A["ticks"], B["ticks"]
    names = winmem.names()
    shown, noise = 0, {}
    for t, (x, y) in enumerate(zip(A, B)):
        x, y = unpack(x), unpack(y)
        for part, s in x["state"].items():
            o = y["state"][part]
            if s != o:
                at = next((i for i in range(min(len(s), len(o))) if s[i] != o[i]), min(len(s), len(o)))
                i = at & ~3
                what = f"object {at // 0x80} +{at % 0x80 & ~3:#x}" if part == "objects" else f"{part}+{i:#x}"
                print(f"tick {t}: {what}: {s[i:i + 4].hex()} / {o[i:i + 4].hex()}")
                shown += 1
        if x.get("frame") != y.get("frame"):      # none for the tick of a menu
            print(f"tick {t}: the frame differs")
            shown += 1
        if "data" in x:
            for i in range(0, len(x["data"]), 4):
                if x["data"][i:i + 4] != y["data"][i:i + 4]:
                    noise.setdefault(where(names, DATA + i), []).append(t)
        if shown >= limit:
            print("...")
            break
    if len(A) != len(B):
        print(f"{len(A)} ticks and {len(B)}")
        shown += 1
    clock = [int.from_bytes(unpack(x)["state"]["ticks"], "little") for x in A]
    levels = sum(i == 0 or v < clock[i - 1] for i, v in enumerate(clock))
    print(f"{min(len(A), len(B))} ticks, {levels} level(s): " + ("all the same: state and picture" if not shown else "DIFFERENT"))
    if noise:
        print(f"elsewhere in .data, {len(noise)} places differ at some of the full dumps: " + ", ".join(list(noise)[:14]))
    return not shown


def main(a):
    if len(a) < 2 or a[0] not in ("check", "self", "run", "compare", "port", "windows", "web"):
        print(__doc__.strip())
        return 2
    opt = {}
    for o in ("--exe", "--break", "--picture"):
        if o in a:
            i = a.index(o)
            opt[o] = a[i + 1]
            del a[i:i + 2]
    if a[0] in ("port", "windows", "web") and len(a) > 2:
        return port_all(a[1:], a[0])
    cmd, script = a[0], a[1]
    if cmd == "run":
        exe = Path(opt["--exe"]).resolve() if "--exe" in opt else None
        record(script, a[2], exe, *(int(opt[o]) if o in opt else None for o in ("--break", "--picture")))
        return 0
    if cmd == "compare":
        return 0 if compare(a[1], a[2]) else 1
    stem, first = Path(script).stem, original(script)
    name = {"self": "again", "port": "port", "windows": "windows", "web": "web"}.get(cmd, "ours")
    other = OUT / f"{stem}-{name}.rec"
    record(script, other, None if cmd == "self" else PORT if cmd == "port" else WINDOWS if cmd == "windows" else WEB if cmd == "web" else opt.get("--exe", ROOT / ".work/hybrid/Battery.exe"))
    return 0 if compare(first, other) else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))

# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The batterycheck contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Experiments behind docs/research/gameplay.md and input.md. Run one part at a time (each takes about half a minute):

  .work/venv/bin/python tools/winmem.py tools/experiments/rules.py PART

Parts: keys, cheats, swap, items, death, boss, water, sucker, stamper, rain. They move the player by writing its position, so they show what a rule does, not that a player can
get there."""
P = "players"
F = dict(x=0x0c, y=0x10, yspeed=0x18, state=0x58, energy=0x60, fly=0x70, lives=0x118, full=0x140, supers=0x144, empty=0x148, station=0x158,
         smoke=0x1dc)
OBJ = dict(battery_holder=0x406890, freddy=0x4056E0, pickup=0x406F10, gate=0x403FD0, boss=0x403580, button=0x403090, sucker=0x401F50,
           sucker_red=0x404250, water=0x404C60, stamper=0x4029F0)


def get(g, *what):
    return {k: g.i32(P, F[k]) for k in what or F}


def find(g, kind, event=None):
    """(index, address) of the live objects with this behaviour"""
    base = g.u32("objects")
    out = []
    for i in range(1, g.u32("object_count")):
        o = base + i * 0x80
        if g.u32(o) == OBJ[kind] and (event is None or g.u8(o, 0x44) == event):
            out.append((i, o))
    return out


def put(g, x, y):
    g.poke32(P, 0, 0x14)
    g.poke32(P, 0, 0x18)
    g.poke32(P, x, F["x"])
    g.poke32(P, y, F["y"])


def keys(g):
    print("idle:", end=" ")
    g.wait_ticks(35)
    e, t = g.i32(P, 0x60), g.u32("game_ticks")
    g.wait_ticks(140)
    print(g.i32(P, 0x60) - e, "energy in", g.u32("game_ticks") - t, "ticks")
    for k in ("Left", "Right", "Up", "Down", "Control_L", "Control_R", "Return", "Shift_L", "space", "a", "d"):
        g.down(k)
        g.wait_ticks(4)
        bits = g.u8(P, 0x1D0) | g.u8(P, 0x1D1) << 8
        g.up(k)
        g.wait_ticks(10)
        print(f"  {k}: input {bits:#06x}")
    t = g.u32("game_ticks")
    g.key("Pause")
    g.until(lambda: g.u32("game_paused"), "the pause")
    import time
    time.sleep(0.2)
    t = g.u32("game_ticks")
    time.sleep(1)
    print("paused: ticks in 1 s", g.u32("game_ticks") - t)
    g.key("space")
    time.sleep(0.3)
    print("after space: paused", g.u32("game_paused"))


def cheats(g):
    g.poke32(P, 100, F["energy"])
    for w in ("hhstroom", "hhpluseen", "hhsupbat", "hhjezus", "hhsmokin", "hhklm"):
        g.poke32(P, 3, F["full"])
        before = get(g, "energy", "lives", "supers", "fly", "smoke"), g.i32(P, 0x120), g.i32(P, 0x1D4)
        g.type(w)
        g.wait_ticks(5)
        print(w, before, "->", get(g, "energy", "lives", "supers", "fly", "smoke"), g.i32(P, 0x120), g.i32(P, 0x1D4))
    g.type("hhklm")
    print("freddies, suckers:", len(find(g, "freddy")), len(find(g, "sucker")) + len(find(g, "sucker_red")))
    g.type("hhblowfreddy")
    g.type("hhzondertanden")
    g.wait_ticks(5)
    print("after the two cheats:", len(find(g, "freddy")), len(find(g, "sucker")) + len(find(g, "sucker_red")))


def stand_at(g, o, side):
    """beside a battery holder, on the side its switch is, looking at it"""
    d = g.u8(o, 0x45)
    d = d - 256 if d > 127 else d
    put(g, g.i32(o, 0x0C) - d * (side << 16), g.i32(o, 0x10) - (8 << 16))
    g.poke8(P, d, 0x45)
    g.wait_ticks(20)
    g.poke8(P, d, 0x45)
    return d


def swap_one(g, o):
    ident = g.u32(o, 0x50)
    before, trig = get(g, "energy", "full", "supers", "empty"), g.u8("trigger_counts", ident)
    t = g.u32("game_ticks")
    g.down("space")
    g.wait_ticks(4)
    g.up("space")
    print("  space:", before, "->", get(g, "energy", "full", "supers", "empty"))
    g.until(lambda: g.u8("trigger_counts", ident) != trig, "the trigger", 5)
    print("  trigger", ident, "steps after", g.u32("game_ticks") - t, "ticks, charge", g.u8("charge_levels", ident))
    return ident


def swap(g):
    for i, o in find(g, "battery_holder"):
        stand_at(g, o, 40)
        if g.i32(P, 0xB0) or g.i32(P, 0x154):
            continue
        print("holder", i, "event tile", g.i32(o, 0x04) >> 21, g.i32(o, 0x08) >> 21)
        ident = swap_one(g, o)
        a, t = g.u8("charge_levels", ident), g.u32("game_ticks")
        g.wait_ticks(200)
        print("  charge fell", a - g.u8("charge_levels", ident), "in", g.u32("game_ticks") - t, "ticks")
        g.shot(".work/exp-swap.png")
        return


def items(g):
    for event, name in ((60, "head"), (62, "battery"), (63, "super battery")):
        o = find(g, "pickup", event)[0][1]
        a = get(g, "lives", "full", "supers")
        put(g, g.i32(o, 0x0C), g.i32(o, 0x10))
        g.wait_ticks(10)
        print(name, a, "->", get(g, "lives", "full", "supers"))
    g.poke32(P, 7, F["empty"])
    g.poke32(P, 2, F["full"])
    o = find(g, "freddy")[0][1]
    put(g, g.i32(o, 0x0C) - (40 << 16), g.i32(o, 0x10))
    t, last = g.u32("game_ticks"), 7
    while last and g.u32("game_ticks") < t + 400:
        n = g.i32(P, F["empty"])
        if n != last:
            print("  freddy: empties", n, "at tick", g.u32("game_ticks") - t)
            last = n
    g.wait_ticks(150)
    print("full batteries 2 ->", g.i32(P, F["full"]))
    g.shot(".work/exp-freddy.png")
    o = find(g, "gate")[0][1]
    g.poke32(P, 1000, F["energy"])
    put(g, g.i32(o, 0x0C), g.i32(o, 0x10))
    t = g.u32("game_ticks")
    g.until(lambda: g.i32(P, F["energy"]) >= 6990, "the gate", 8)
    print("gate: 1000 to full in", g.u32("game_ticks") - t, "ticks")


def death(g):
    import time
    g.poke32(P, 1, F["lives"])
    for _ in range(3):
        g.poke32(P, 20, F["energy"])
        g.until(lambda: g.i32(P, F["energy"]) < 0, "empty", 5)
        print("out of energy: lives", g.i32(P, F["lives"]), "state", hex(g.i32(P, F["state"])))
        g.wait_ticks(400)
        print("  400 ticks later: energy", g.i32(P, F["energy"]), "state", hex(g.i32(P, F["state"])))
        g.down("Control_L")
        time.sleep(0.6)
        g.up("Control_L")
        time.sleep(3)
        print("  after ctrl: energy", g.i32(P, F["energy"]), "lives", g.i32(P, F["lives"]), "level state", g.u32("game_exit_state"))
        if g.i32(P, F["lives"]) < 0:
            g.shot(".work/exp-gameover.png")
            return


def level(g):
    return g.read("lvl_name", 0, 32).split(b"\0")[0].decode("latin1")


def boss(g):
    import time
    for _ in range(2):
        g.poke32("game_ticks", 100000)      # the next level starts at 0 again
        g.type("hhvolgende")
        g.until(lambda: 100 < g.u32("game_ticks") < 50000, "the next level", 20)
        print("level", repr(level(g)), "objects", g.u32("object_count"))
    print("  the player has", get(g, "full", "supers", "empty"))
    g.poke32(P, 3, F["supers"])
    b, button = find(g, "boss")[0][1], find(g, "button")[0][1]
    hits = 0
    for i, o in find(g, "battery_holder"):
        ident = g.u32(o, 0x50)
        for _ in range(40):
            if g.u8("trigger_counts", ident):
                break
            if g.i32(P, 0x11C) or g.i32(P, 0x58) == 0x16:
                hits += 1
                g.wait_ticks(40)
            g.poke32(P, 7000, F["energy"])
            stand_at(g, o, 40)
            g.key("space", 0.06)
            g.wait_ticks(80 if g.i32(P, 0x58) == 5 else 2)
        print("  holder", ident, "trigger", g.u8("trigger_counts", ident), "supers", g.i32(P, F["supers"]), "full", g.i32(P, F["full"]))
    print("  hit by the boss about", hits, "times; button state", hex(g.u8(button, 0x41)))
    for _ in range(30):
        if g.u8(b, 0x3E) == 255 or g.u8(b, 0x41) in (14, 16):
            break
        g.poke32(P, 7000, F["energy"])
        put(g, g.i32(button, 0x0C), g.i32(button, 0x10) - (20 << 16))
        g.wait_ticks(5)
        g.key("space", 0.08)
        g.wait_ticks(3)
    time.sleep(0.1)
    print("  boss after the button: state", g.u8(b, 0x41), "batteries counted", g.u32(b, 0x70))
    g.until(lambda: g.u8(b, 0x41) == 3, "the boss's last state", 20)
    print("  boss in state 3, health", g.u8(b, 0x3E))
    g.wait_ticks(330)
    g.shot(".work/exp-boss.png")


def drops(g, ticks):
    """the energy lost in one go, more than walking costs: {amount: times}"""
    out, last, end = {}, g.i32(P, F["energy"]), g.u32("game_ticks") + ticks
    while g.u32("game_ticks") < end:
        e = g.i32(P, F["energy"])
        if last - e > 30:
            out[last - e] = out.get(last - e, 0) + 1
        last = e
    return out


def water(g):
    for i, o in find(g, "water"):
        if g.i32(o, 0x6C) > 60:
            g.poke32(P, 7000, F["energy"])
            put(g, g.i32(o, 0x0C) + (g.i32(o, 0x54) << 15), g.i32(o, 0x10) + (10 << 16))
            g.wait_ticks(60)
            e, t = g.i32(P, F["energy"]), g.u32("game_ticks")
            g.wait_ticks(100)
            print("water", i, "in_water", g.i32(P, 0x138), "state", hex(g.i32(P, F["state"])), "energy", g.i32(P, F["energy"]) - e, "in",
                  g.u32("game_ticks") - t, "ticks")
            g.shot(".work/exp-water.png")
            return


def sucker(g):
    for kind in ("sucker", "sucker_red"):
        for i, o in find(g, kind)[:6]:
            g.poke32(P, 7000, F["energy"])
            put(g, g.i32(o, 0x0C) + (g.i32(o, 0x54) and 60 << 16), g.i32(o, 0x10) - (20 << 16))
            d = drops(g, 350)
            print(kind, i, "takes", d)
            if d:
                break


def stamper(g):
    for i, o in find(g, "stamper"):
        g.poke32(P, 7000, F["energy"])
        put(g, g.i32(o, 0x0C), g.i32(o, 0x08) - (45 << 16))
        ident = g.u32(o, 0x50)
        g.poke8("trigger_counts", g.u8("trigger_counts", ident) + 1, ident)
        g.until(lambda: g.i32(P, 0x150) or g.i32(o, 0x24) == 0, "the stamper", 10)
        d = drops(g, 60)
        print("stamper", i, "crushes", g.i32(P, 0x150), "state", hex(g.i32(P, F["state"])), "losses", d, "energy", g.i32(P, F["energy"]))
        if g.i32(P, 0x150):
            g.shot(".work/exp-stamper.png")
            return


def rain(g):
    g.poke32("game_ticks", 100000)
    g.type("hhvolgende")
    g.until(lambda: 100 < g.u32("game_ticks") < 50000, "Rain", 20)
    print("rain_rate", g.u32("rain_rate"), "at the start", drops(g, 100))
    # rain falls only in columns without a tile above the screen (0x405890): stand on the first tile of such a column
    rows, words = g.u32("layer_rows"), g.u32("layer_words")

    def tile(x, y):
        section = int.from_bytes(g.read(g.u32(rows + 4 * y), 2 * (x >> 2), 2), "little")
        return int.from_bytes(g.read(words, section * 8 + 2 * (x & 3), 2), "little")

    done = 0
    for x in range(4, 470, 9):
        top = [next((y for y in range(90) if tile(x + k, y)), 90) for k in (-1, 0, 1)]
        if not 12 < top[1] < 88 or max(top) - min(top) > 1:
            continue
        g.poke32(P, 7000, F["energy"])
        put(g, (x << 21) + (16 << 16), (top[1] << 21) - (50 << 16))
        g.wait_ticks(25)
        d = drops(g, 70)
        print("  open to the sky at tile", x, top[1], d)
        done += 1
        if d or done > 8:
            break
    g.shot(".work/exp-rain.png")


def run(g, args):
    g.new_game()
    globals()[args[0]](g)

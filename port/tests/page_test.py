#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
# Copyright (C) 2026 The batterycheck contributors
# Additional attribution term under GPL section 7(b): see NOTICE.md
"""Play the browser version as somebody would: choose the game's folder on the page, start a level, save it, load the page again and load the game.

    page_test.py GAME OUT_FOLDER [chromium|firefox [PROGRAM]]

GAME is the folder of the installed game, a CD image or Setup.exe. It serves port/build/web/site on this computer only, and puts pictures in
OUT_FOLDER. Needs Playwright (pip install playwright, playwright install); PROGRAM is a browser to use in place of Playwright's own."""
import functools
import http.server
import os
import sys
import threading
from pathlib import Path

from playwright.sync_api import sync_playwright

SITE = Path(__file__).resolve().parent.parent / "build/web/site"
SOUND = """() => {         // the loudest value that goes to the speakers
    const real = AudioNode.prototype.connect;
    window.loudest = 0;
    AudioNode.prototype.connect = function (to, ...rest) {
        if (to === this.context.destination && !this.watched) {
            this.watched = true;
            const look = this.context.createAnalyser(), values = new Float32Array(look.fftSize);
            real.call(this, look);
            setInterval(() => {
                look.getFloatTimeDomainData(values);
                window.loudest = Math.max(window.loudest, ...values.map(Math.abs));
            }, 50);
        }
        return real.call(this, to, ...rest);
    };
}"""


PAD = """window.pad = {id: 'Test (STANDARD GAMEPAD Vendor: 045e Product: 028e)', index: 0, connected: true, mapping: 'standard', timestamp: 1,
    axes: [0, 0, 0, 0], buttons: Array.from({length: 17}, () => ({pressed: false, touched: false, value: 0}))};
navigator.getGamepads = () => [window.pad, null, null, null];
window.hold = (i, on) => { pad.buttons[i] = {pressed: on, touched: on, value: +on}; pad.timestamp = performance.now(); };"""


class Quiet(http.server.SimpleHTTPRequestHandler):
    def log_message(self, *a):
        pass


def main(game, out, name="chromium", program=None):
    out = Path(out)
    out.mkdir(parents=True, exist_ok=True)
    server = http.server.ThreadingHTTPServer(("127.0.0.1", 0), functools.partial(Quiet, directory=SITE))
    threading.Thread(target=server.serve_forever, daemon=True).start()
    lines = []
    with sync_playwright() as p:
        browser = getattr(p, name).launch(executable_path=program)
        page = browser.new_page(viewport=dict(width=1000, height=700))
        page.on("console", lambda m: lines.append(m.text))
        page.on("pageerror", lambda e: lines.append("page error: " + str(e)))
        page.on("dialog", lambda d: d.accept())
        page.add_init_script(f"({SOUND})()")
        saved = "[...game.module.FS.readdir('/save')].includes('SAVEGAME.000')"

        def picture(n):
            page.screenshot(path=out / f"{name}-{n}.png")

        def key(k, wait=700):
            page.keyboard.down(k)
            page.wait_for_timeout(80)
            page.keyboard.up(k)
            page.wait_for_timeout(wait)

        def start():
            page.click("#play")
            page.wait_for_timeout(2500)
            opening = page.evaluate("window.loudest")       # nobody has pressed a key yet
            for _ in range(3):              # past the pictures, to the menu
                key("Enter", 1200)
            return opening

        page.goto(f"http://127.0.0.1:{server.server_address[1]}/index.html")
        page.wait_for_selector("#pick:not([hidden])")
        picture("1-choose")
        page.set_input_files("#folder" if Path(game).is_dir() else "#files", game)
        page.wait_for_selector("#ready:not([hidden])")
        opening = start()
        page.wait_for_timeout(2500)
        page.keyboard.down("ArrowRight")
        page.wait_for_timeout(1500)
        page.keyboard.up("ArrowRight")
        picture("2-level")
        key("Escape", 1500)
        picture("3-menu")
        key("Enter", 1500)                  # the first line of the menu in a level: save
        picture("4-saved")
        ok = page.evaluate(saved)
        loudest = page.evaluate("window.loudest")
        page.wait_for_timeout(1000)
        page.reload()
        page.wait_for_selector("#ready:not([hidden])")
        kept = page.evaluate(saved)

        # the same with only a gamepad: A three times, a walk, Start and A
        page.evaluate(PAD + "game.module.FS.unlink('/save/SAVEGAME.000')")
        page.click("#play")
        page.wait_for_timeout(2500)
        for button, hold, wait in (0, 120, 1500), (0, 120, 1500), (0, 120, 3000), (15, 1500, 300), (9, 120, 1500), (0, 120, 1500):
            page.evaluate(f"hold({button}, true)")
            page.wait_for_timeout(hold)
            page.evaluate(f"hold({button}, false)")
            page.wait_for_timeout(wait)
        with_pad = page.evaluate(saved)

        # stop in a level (the music fades out), then in the main menu, and past the credits: the page comes back
        page.set_default_timeout(15000)
        try:
            for keys in ["Escape", "ArrowDown", "ArrowDown", "Enter"], ["ArrowDown", "ArrowDown", "Enter"]:
                for k in keys:
                    key(k, 1500)
                page.wait_for_timeout(1500)
                picture("5-stopped" if keys[0] == "Escape" else "6-credits")
            page.keyboard.down("Enter")
            page.wait_for_selector("#ready:not([hidden])")
        except Exception as error:
            print(f"{name}: the page hangs after stopping in a level: {str(error).splitlines()[0]}", flush=True)
            os._exit(1)                 # then it doesn't let itself be closed either
        browser.close()
    errors = [x for x in lines if "error" in x.lower() or "abort" in x.lower()]
    print(f"{name}: saved {ok}, still there after loading the page again {kept}, sound of the menu opening {opening:.3f}, loudest {loudest:.3f}, saved with a gamepad {with_pad}, stopped in a level True, errors: {errors or 'none'}")
    return 0 if ok and kept and with_pad and opening > 0.01 and loudest > 0.01 and not errors else 1


if __name__ == "__main__":
    if len(sys.argv) < 3:
        sys.exit(__doc__)
    sys.exit(main(*sys.argv[1:]))

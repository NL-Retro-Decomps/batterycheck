/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The batterycheck contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 */
'use strict';
// The browser version without its looks: where the player's files are kept, starting and stopping, and full screen. index.html is the page around it.
//
//   const game = new BatteryCheckGame({log: text => ..., exit: message => ...});
//   if (!await game.open()) await game.importFiles(files);
//   game.start(fullScreen);
//
// The page needs cd.js and a <canvas id="canvas">: while the game runs it covers the whole page. After that, load the page again.
class BatteryCheckGame {
    // what the game reads; uninstaller, readme and the like stay where they are
    static files = ['Battery.exe', 'Anims.j2a', 'Data.j2d', 'Binnen.j2l', 'Binnen.j2t', 'Binnen.xm', 'Rain.j2l', 'Raintile.j2t', 'Rain.xm',
        'Boss.j2l', 'Boss.j2t', 'Boss.xm'];

    constructor({base = '', log = () => {}, exit = () => {}} = {}) {
        this.base = base;
        this.log = log;
        this.onExit = exit;
        this.canvas = document.getElementById('canvas');
        this.playing = false;
        this.swallowEnter = false;
    }

    // Loads the program and what this browser kept. True when the game's files are there.
    async open() {
        await new Promise((resolve, reject) => {
            const script = document.createElement('script');
            script.src = this.base + 'batterycheck.js';
            script.onload = resolve;
            script.onerror = () => reject(new Error('The game program could not be loaded.'));
            document.head.append(script);
        });
        this.module = await BatteryCheck({
            canvas: this.canvas,
            locateFile: name => this.base + name,
            print: this.log,
            printErr: this.log,
            onAbort: reason => this.stopped(`The game stopped with an error: ${reason}`),
            onExit: code => this.stopped(code ? `The game stopped with error ${code}.` : ''),
        });
        const {FS, IDBFS} = this.module;
        IDBFS.quit = () => {};                  // it closes the storage when the game ends, also while a file is on its way there
        FS.mkdir('/game');
        FS.mkdir('/save');
        FS.mount(IDBFS, {}, '/game');
        FS.mount(IDBFS, {autoPersist: true}, '/save');          // to the browser's storage each time the game closes a file
        await this.sync(true);
        return this.hasGame();
    }

    // between the program's files and the browser's storage; true reads, false writes
    sync(read) {
        return new Promise((resolve, reject) => this.module.FS.syncfs(read, error => error ? reject(error) : resolve()));
    }

    hasGame() {
        return BatteryCheckGame.files.every(name => this.module.FS.analyzePath('/game/' + name).exists);
    }

    // Copies the game from an <input type="file">: the folder or the files of the installed game, a CD image, or the installer (cd.js).
    async importFiles(chosen) {
        const {FS} = this.module;
        let found = new Map(Array.from(chosen, file => [file.name.toLowerCase(), file]));
        // a second download is called "SETUP (1).EXE"
        const packed = [/\.iso$/i, /setup.*\.exe$/i].map(kind => Array.from(chosen).find(({name}) => kind.test(name))).find(file => file);
        if (packed && !found.has('battery.exe')) {
            found = new Map(Array.from(await BatteryCheckCD.open(packed, BatteryCheckGame.files), ([name, b]) => [name, new Blob([b])]));
        }
        const missing = BatteryCheckGame.files.filter(name => !found.has(name.toLowerCase()));
        if (missing.length === BatteryCheckGame.files.length) {
            throw new Error('The game is not in there. Choose the CD image, or the folder in which Battery Check is installed.');
        }
        if (missing.length) {
            throw new Error(`Not the whole game: ${missing.join(', ')} ${missing.length > 1 ? 'are' : 'is'} missing.`);
        }
        for (const name of BatteryCheckGame.files) {
            FS.writeFile('/game/' + name, new Uint8Array(await found.get(name.toLowerCase()).arrayBuffer()));
        }
        if (navigator.storage && navigator.storage.persist) {   // or the browser may throw it away when the disk is full
            navigator.storage.persist().catch(() => {});
        }
        await this.sync(false);
    }

    // Removes the game's files from the browser. The saved games stay.
    async forget() {
        const {FS} = this.module;
        for (const name of FS.readdir('/game').filter(name => name !== '.' && name !== '..')) {
            FS.unlink('/game/' + name);
        }
        await this.sync(false);
    }

    // From a click or a key: a browser gives sound and full screen only then.
    start(fullScreen = false, options = []) {
        this.playing = true;
        // first, because SDL has a listener of its own
        window.addEventListener('keydown', event => this.handleKey(event), true);
        window.addEventListener('keyup', event => this.handleKey(event), true);
        window.addEventListener('beforeunload', event => {      // Ctrl is a key of the game, and Ctrl+W closes the page
            if (this.playing) {
                event.preventDefault();
            }
        });
        document.addEventListener('fullscreenchange', () => {
            // Escape is the game's menu. Where this isn't there (Firefox, Safari) it leaves full screen first.
            if (document.fullscreenElement && navigator.keyboard && navigator.keyboard.lock) {
                navigator.keyboard.lock(['Escape']).catch(() => {});
            }
        });
        if (fullScreen) {
            this.toggleFullScreen();
        }
        this.module.callMain(['--game', '/game', '--save', '/save', ...options]);
    }

    // Alt+Enter, as in the other versions. The game doesn't get that Enter, also not when it is held longer than Alt.
    handleKey(event) {
        if (!this.playing || event.key !== 'Enter') {
            return;
        }
        if (event.type === 'keydown' && event.altKey && !event.repeat) {
            this.swallowEnter = true;
            this.toggleFullScreen();
        }
        if (this.swallowEnter) {
            event.preventDefault();
            event.stopImmediatePropagation();
        }
        if (event.type === 'keyup') {
            this.swallowEnter = false;
        }
    }

    // the whole page and not the canvas: the canvas follows the size of the page
    async toggleFullScreen() {
        try {
            if (document.fullscreenElement) {
                await document.exitFullscreen();
            } else {
                await document.documentElement.requestFullscreen();
            }
        } catch (error) {
            this.log(`No full screen: ${error.message}`);
        }
    }

    async stopped(message) {
        if (!this.playing) {
            return;
        }
        this.playing = false;
        if (document.fullscreenElement) {
            document.exitFullscreen().catch(() => {});
        }
        try {
            await this.sync(false);
        } catch (error) {
            message = message || `The game could not be saved: ${error.message || error}`;
        }
        this.onExit(message);
    }
}

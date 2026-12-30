/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The batterycheck contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 */
'use strict';
// Runs the browser's program in Node, without a page, for tools/replay.py:
//
//   node replay.js batterycheck.js GAME SAVE [the game's options]
//
// At each stop (port/src/replay.c) it writes 'S', the kind, and the addresses of the game's variables and of the list of behaviours. Then it
// answers until 'G' lets the game go on: 'R' address size reads its memory, 'W' address size bytes writes it. Numbers are 32 bits.
// What the game writes in its folder for saved games also goes to SAVE.
const fs = require('fs');
const path = require('path');

const [program, game, save, ...options] = process.argv.slice(2);
globalThis.window = globalThis;                 // what SDL looks at when it starts
globalThis.location = {search: ''};

function get(size) {
    const b = Buffer.alloc(size);
    for (let n = 0; n < size;) {
        const got = fs.readSync(0, b, n, size - n);
        if (!got) {
            process.exit(0);
        }
        n += got;
    }
    return b;
}

function put(b) {
    for (let n = 0; n < b.length;) {
        n += fs.writeSync(1, b, n, b.length - n);
    }
}

require(path.resolve(program))({
    print: console.error,
    printErr: console.error,
    onExit: code => process.exit(code),
    preRun: [module => {
        for (const name in process.env) {
            if (/^(PORT|SDL)_/.test(name)) {
                module.ENV[name] = process.env[name];
            }
        }
    }],
    replayStop(kind, memory, behaviours) {
        const b = Buffer.alloc(13);
        b.write('S');
        [kind, memory, behaviours].forEach((n, i) => b.writeUInt32LE(n, 1 + 4 * i));
        put(b);
        for (;;) {
            const what = String.fromCharCode(get(1)[0]);
            if (what === 'G') {
                return;
            }
            const place = get(8), at = place.readUInt32LE(0), size = place.readUInt32LE(4);
            if (what === 'R') {
                put(Buffer.from(this.HEAPU8.buffer, at, size));
            } else {
                this.HEAPU8.set(get(size), at);
            }
        }
    },
}).then(module => {
    const {FS} = module, close = FS.close;
    FS.mkdir('/game');
    FS.mkdir('/save');
    for (const name of fs.readdirSync(game)) {
        if (fs.statSync(path.join(game, name)).isFile()) {
            FS.writeFile('/game/' + name, fs.readFileSync(path.join(game, name)));
        }
    }
    FS.close = stream => {
        const name = stream.path, writing = stream.flags & 3;
        close(stream);
        if (writing && name && name.startsWith('/save/')) {
            fs.writeFileSync(path.join(save, path.basename(name)), FS.readFile(name));
        }
    };
    module.callMain(['--game', '/game', '--save', '/save', ...options]);
}).catch(error => {
    console.error(error);
    process.exit(1);
});

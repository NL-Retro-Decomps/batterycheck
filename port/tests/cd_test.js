/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The batterycheck contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 */
'use strict';
// What port/web/cd.js takes out of the installer or a CD image is the installed game, byte for byte; a damaged or cut off file is refused.
//   node cd_test.js original/game original/cd/setup/Setup.exe [BATTERYCHECK.iso]
const fs = require('fs');
const path = require('path');
const CD = require('../web/cd.js');

(async () => {
    const [game, ...sources] = process.argv.slice(2);
    const names = ['Battery.exe', 'Anims.j2a', 'Data.j2d', 'Binnen.j2l', 'Binnen.j2t', 'Binnen.xm', 'Rain.j2l', 'Raintile.j2t', 'Rain.xm',
        'Boss.j2l', 'Boss.j2t', 'Boss.xm'];
    let bad = sources.length ? 0 : 1;
    const say = (what, ok) => {
        console.log(`${what}: ${ok ? 'ok' : 'WRONG'}`);
        bad += !ok;
    };
    const refused = blob => CD.open(blob, names).then(() => false, () => true);
    for (const source of sources) {
        const b = fs.readFileSync(source);
        const files = await CD.open(new Blob([b]), names);
        say(`${source}, ${files.size} files`, names.every(name => files.has(name.toLowerCase())
            && Buffer.compare(files.get(name.toLowerCase()), fs.readFileSync(path.join(game, name))) === 0));
        say('  cut off', await refused(new Blob([b.subarray(0, 2000000)])));
        const damaged = Buffer.from(b);
        damaged[1500000] ^= 1;
        say('  one bit changed', await refused(new Blob([damaged])));
    }
    say('something else', await refused(new Blob([Buffer.alloc(100000)])));
    process.exit(bad ? 1 : 0);
})();

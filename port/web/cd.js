/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 The batterycheck contributors
 * Additional attribution term under GPL section 7(b): see NOTICE.md
 */
'use strict';
// The game's files out of a CD image (.iso) or the installer on it (setup/Setup.exe), without running that.
// The installer's format: docs/research/executables.md, "The installer's files".
//
//   const files = await BatteryCheckCD.open(file, names);       // a Map: name -> Uint8Array
const BatteryCheckCD = (() => {
    const SECTOR = 2048, BLOCK = 16384;
    const latin1 = new TextDecoder('latin1');
    const text = (b, at, length) => latin1.decode(b.subarray(at, at + length));
    const view = b => new DataView(b.buffer, b.byteOffset, b.byteLength);
    const read = async (blob, at = 0, length = blob.size) => new Uint8Array(await blob.slice(at, at + length).arrayBuffer());

    const table = Uint32Array.from({length: 256}, (_, n) => {
        for (let i = 0; i < 8; i++) {
            n = n & 1 ? 0xedb88320 ^ n >>> 1 : n >>> 1;
        }
        return n;
    });
    const crc32 = b => ~b.reduce((crc, x) => table[(crc ^ x) & 255] ^ crc >>> 8, -1) >>> 0;

    // the part of the image with the file at this path
    async function find(image, path) {
        let at = 156, folder = await read(image, 16 * SECTOR, SECTOR), entry;
        for (const part of ['', ...path]) {
            entry = null;
            while (at + 33 < folder.length) {
                if (!folder[at]) {                      // an entry never crosses into the next sector
                    at = (Math.floor(at / SECTOR) + 1) * SECTOR;
                    continue;
                }
                const name = text(folder, at + 33, folder[at + 32]).replace(/\.?;\d+$/, '');
                if (!part || name.toLowerCase() === part) {
                    entry = {sector: view(folder).getUint32(at + 2, true), size: view(folder).getUint32(at + 10, true), isFolder: folder[at + 25] & 2};
                    break;
                }
                at += folder[at];
            }
            if (!entry) {
                return null;
            }
            if (entry.isFolder) {
                folder = await read(image, entry.sector * SECTOR, entry.size);
                at = 0;
            }
        }
        return image.slice(entry.sector * SECTOR, entry.sector * SECTOR + entry.size);
    }

    // The first size bytes of a zlib stream. The installer's have no end, so this doesn't wait for one.
    async function inflate(parts, size) {
        const stream = new Blob(parts).stream().pipeThrough(new DecompressionStream('deflate')).getReader();
        const out = new Uint8Array(size);
        for (let n = 0; n < size;) {
            const {value, done} = await stream.read();
            if (done) {
                throw new Error('The installer is not complete.');
            }
            out.set(value.subarray(0, size - n), n);
            n += value.length;
        }
        stream.cancel().catch(() => {});
        return out;
    }

    async function unpack(setup, names) {
        const v = view(setup), wanted = new Set(names.map(name => name.toLowerCase()));
        let at = 0;
        while ((at = setup.indexOf(0x44, at)) >= 0 && !(text(setup, at, 8) === 'DiDi\xbe\xba\xad\xde' && text(setup, at + 40, 4) === 'FILE')) {
            at++;
        }
        if (at < 0) {
            throw new Error('That is not the installer of Battery Check.');
        }
        const groups = new Map();                       // the files of a group are one stream
        let missing = wanted.size;
        for (at += 40; missing && text(setup, at, 4) === 'FILE';) {
            const size = v.getUint32(at + 4, true), packed = v.getUint32(at + 8, true), group = v.getUint16(at + 24, true);
            const length = v.getUint16(at + 28, true), name = text(setup, at + 30, length), start = at + 30 + length;
            const blocks = Math.ceil(size / BLOCK);
            if (start + packed > setup.length) {
                throw new Error('The installer is not complete.');
            }
            if (!groups.has(group)) {
                groups.set(group, {parts: [], sums: [], files: [], size: 0});
            }
            const g = groups.get(group);
            for (let i = 0, from = start + 2 * blocks; i < blocks; i++) {
                const n = v.getUint16(start + 2 * i, true);
                g.sums.push({sum: v.getUint32(from, true), from: g.size + i * BLOCK, to: g.size + Math.min(size, (i + 1) * BLOCK)});
                g.parts.push(setup.subarray(from + 4, from + n));
                from += n;
            }
            g.files.push({name, from: g.size, to: g.size + size});
            g.size += size;
            missing -= wanted.has(name.toLowerCase());
            at = start + packed;
        }
        const files = new Map();
        for (const g of groups.values()) {
            const out = await inflate(g.parts, g.size);
            if (g.sums.some(({sum, from, to}) => crc32(out.subarray(from, to)) !== sum)) {
                throw new Error('The installer is damaged: a checksum is wrong.');
            }
            for (const {name, from, to} of g.files) {
                if (wanted.has(name.toLowerCase())) {
                    files.set(name.toLowerCase(), out.subarray(from, to));
                }
            }
        }
        return files;
    }

    async function open(file, names) {
        if (text(await read(file, 16 * SECTOR, 6), 1, 5) === 'CD001') {
            file = await find(file, ['setup', 'setup.exe']);
            if (!file) {
                throw new Error('That is a CD without setup/Setup.exe, so not the one of Battery Check.');
            }
        }
        return unpack(await read(file), names);
    }

    return {open};
})();

if (typeof module !== 'undefined') {                    // for port/tests/cd_test.js
    module.exports = BatteryCheckCD;
}

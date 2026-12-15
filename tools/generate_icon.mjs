// Run locally with Node 22 and ffmpeg. All sizes use whole art pixels.
import { execFileSync } from 'node:child_process';
import { writeFileSync } from 'node:fs';

const root = new URL('../', import.meta.url);
const images = new Map();
const ink = 0x19191e;

function gate(x, y) {
    // Four steel uprights. Leave the openings clear through to the desktop.
    const u = Math.abs(x - 32);
    const v = Math.abs(y - 32);
    const rail = Math.abs(v - 22);
    const bar = (x - 7) % 14;
    let color = null;
    if (bar >= 0 && bar < 8 && x < 57 && v < 22) {
        const steel = [ink, 0xa4a4ac, 0xffffff, 0xe5e5eb, 0xc5c5ce, 0x92929f, 0x555563, ink];
        color = steel[Math.floor(bar)];
        if (y < 18 && bar >= 1 && bar < 7) color = 0x646474;
    }
    if (rail < 5 && u < 28 && u + rail < 31) {
        const edge = Math.min(28 - u, 5 - rail, 31 - u - rail);
        const row = y < 32 ? y - 5 : y - 49;
        const metal = [ink, 0xf9f9ff, 0xd3d3dc, 0xb5b5c1, 0x9f9fac, 0x93939f, 0x868693, 0x585866, 0x444451, ink];
        color = edge < 1 ? ink : metal[Math.floor(row)];
        const bolt = Math.abs(u - 21);
        if (bolt < 2 && rail < 2) color = rail < 1 && bolt < 1 ? 0xf3f3f7 : 0x45454e;
    }
    // A brass lock plate joins the central pair of bars.
    if (u < 12 && v < 11 && u + v < 20) {
        if (u >= 10 || v >= 9 || u + v >= 17) return ink;
        if ((u < 4 && y >= 26 && y < 33 && u + Math.abs(y - 29.5) < 6) ||
            (u < 2 && y >= 32 && y < 38)) return ink;
        if (y < 25 || x < 24) return 0xfff2aa;
        if (y >= 38 || x >= 40) return 0xab551b;
        return x + y < 65 ? 0xffcd54 : 0xf29b32;
    }
    return color;
}

// At 16px the keyhole stem and steel highlights each need a full pixel.
const smallGate = [
    '................',
    '.##############.',
    '.+o++++++++++o+.',
    '.##############.',
    '..+o.+o..+o.+o..',
    '..+o.#######+o..',
    '..+o.#*****#+o..',
    '..+o.#*###*#+o..',
    '..+o.#**#==#+o..',
    '..+o.#=====#+o..',
    '..+o.#######+o..',
    '..+o.+o..+o.+o..',
    '.##############.',
    '.+o++++++++++o+.',
    '.oooooooooooooo.',
    '................',
];
const swatch = { '.': null, '#': ink, '+': 0xe5e5eb, o: 0x737380, '*': 0xffcd54, '=': 0xf29b32 };

function png(size) {
    if (images.has(size)) return images.get(size);
    const n = Math.min(size, 64);
    const pixels = Buffer.alloc(n * n * 4);
    for (let y = 0; y < n; ++y) {
        for (let x = 0; x < n; ++x) {
            const color = n === 16 ? swatch[smallGate[y][x]] : gate((x + .5) * 64 / n, (y + .5) * 64 / n);
            if (color !== null) pixels.writeUInt32BE(color * 256 + 255, 4 * (y * n + x));
        }
    }
    const data = encode(pixels, n, size);
    images.set(size, data);
    return data;
}

function encode(pixels, n, size) {
    return execFileSync('ffmpeg', ['-v', 'error', '-f', 'rawvideo', '-pix_fmt', 'rgba',
        '-s', n + 'x' + n, '-i', '-', '-vf', 'scale=' + size + ':' + size + ':flags=neighbor',
        '-frames:v', '1', '-f', 'image2pipe', '-c:v', 'png', '-'], { input: pixels });
}

function icnsChunk(type, data) {
    const header = Buffer.alloc(8);
    header.write(type);
    header.writeUInt32BE(data.length + 8, 4);
    return Buffer.concat([header, data]);
}

const mac = { icp4: 16, icp5: 32, icp6: 64, ic07: 128, ic08: 256, ic09: 512,
    ic10: 1024, ic11: 32, ic12: 64, ic13: 256, ic14: 512 };
const chunks = Object.entries(mac).map(([type, size]) => icnsChunk(type, png(size)));
writeFileSync(new URL('packaging/prisontest.icns', root), icnsChunk('icns', Buffer.concat(chunks)));

const sizes = [16, 32, 48, 64, 128, 256];
const directory = Buffer.alloc(6 + 16 * sizes.length);
directory.writeUInt16LE(1, 2);
directory.writeUInt16LE(sizes.length, 4);
let offset = directory.length;
for (const [i, size] of sizes.entries()) {
    const start = 6 + 16 * i;
    directory[start] = directory[start + 1] = size % 256;
    directory.writeUInt16LE(1, start + 4);
    directory.writeUInt16LE(32, start + 6);
    directory.writeUInt32LE(png(size).length, start + 8);
    directory.writeUInt32LE(offset, start + 12);
    offset += png(size).length;
}
writeFileSync(new URL('packaging/prisontest.ico', root), Buffer.concat([directory, ...sizes.map(png)]));
writeFileSync(new URL('ui/prisontest_icon.png', root), png(512));

// Shared by the World heading, save rows and empty save list.
function globe() {
    const pixels = Buffer.alloc(16 * 16 * 4);
    const sea = [0x244476, 0x3269aa, 0x4299d5, 0x80d4f6];
    const land = [0x29705e, 0x43a570, 0x85cc74, 0xc3eb90];
    for (let y = 0; y < 16; ++y) {
        for (let x = 0; x < 16; ++x) {
            const dx = x - 7.5, dy = y - 7.5;
            const radius = Math.hypot(dx, dy);
            if (radius > 7.9) continue;
            const west = (x + y < 10 && x < 7) || (x >= 3 && x <= 6 && y >= 6 && y < 9)
                || (x >= 5 && x <= 7 && y >= 8 && y < 12) || (x === 5 && y === 12);
            const east = (x >= 10 && y >= 3 && y < 7) || (x >= 9 && x < 13 && y >= 6 && y < 10)
                || (x === 11 && y === 10);
            const light = Math.sqrt(64 - radius * radius) - dx - dy;
            const shade = light < 0 ? 0 : light < 5 ? 1 : light < 12 ? 2 : 3;
            const color = radius > 7.1 ? 0x172e4c : (west || east ? land : sea)[shade];
            pixels.writeUInt32BE(color * 256 + 255, 4 * (y * 16 + x));
        }
    }
    return encode(pixels, 16, 16);
}
writeFileSync(new URL('ui/world.png', root), globe());

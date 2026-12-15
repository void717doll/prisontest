// Run locally with Node 22 and ffmpeg. All sizes use whole art pixels.
import { execFileSync } from 'node:child_process';
import { writeFileSync } from 'node:fs';

const root = new URL('../', import.meta.url);
const palette = [12, 21, 33, 49, 68, 88, 110, 136, 163, 190, 218, 242];

function gate(n) {
    const depth = new Float32Array(n * n);
    const metal = new Uint8Array(n * n);
    const unit = n / 16;
    for (let y = 0; y < n; ++y) {
        for (let x = 0; x < n; ++x) {
            const k = y * n + x;
            const edge = Math.min(x, y, n - x - 1, n - y - 1);
            const inset = Math.min(y, n - y - 1);
            const bar = (x - unit) % (4 * unit);
            if (edge === 0) continue;
            // Zero depth is the blue sky behind the ironwork.
            if (bar >= 0 && bar < 2 * unit) {
                const u = (bar + .5) / unit - 1;
                depth[k] = 2 + Math.sqrt(1 - u * u) * 2;
                metal[k] = 7;
            }
            if (inset < 2.5 * unit) {
                depth[k] = 5;
                metal[k] = 6;
                if (unit === 2 && inset >= 2 && inset <= 3 && bar >= 1 && bar <= 2) {
                    depth[k] = 6;
                    metal[k] = 8;
                }
            }
        }
    }
    // Light from above left. The rails cast a short shadow across the bars.
    return metal.map((tone, k) => {
        if (!tone) return 0;
        const dx = depth[k + 1] - depth[k - 1];
        const dy = depth[k + n] - depth[k - n];
        const light = Math.round(2.7 * (dx + dy) / Math.hypot(dx, dy, 1));
        const shade = depth[k - n] > depth[k] ? 1 : 0;
        return palette[Math.max(0, Math.min(palette.length - 1, tone + light - shade))];
    });
}

const images = new Map();
const sky = [0x203554, 0x2b4f78, 0x386793, 0x477fa8, 0x5797bb];
function png(size) {
    if (images.has(size)) return images.get(size);
    const n = size % 32 === 0 ? 32 : 16;
    const pixels = Buffer.alloc(n * n * 4);
    gate(n).forEach((v, k) => {
        const x = Math.min(k % n, n - 1 - k % n);
        const y = Math.min(Math.floor(k / n), n - 1 - Math.floor(k / n));
        if (x + y < n / 8) return;
        if (v) {
            pixels.fill(v, 4 * k, 4 * k + 3);
        } else if (x && y) {
            const band = Math.floor(k * sky.length / (n * n));
            pixels.writeUIntBE(sky[band], 4 * k, 3);
        }
        pixels[4 * k + 3] = 255;
    });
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

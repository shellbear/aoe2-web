// terrain.js: the Conquerors trial's terrain as the textures HD 5.8's 3D
// terrain reads (src/terrainrenderer.cpp, TerrainMesh), all under the
// terrain's storage point, _common/terrain/:
//   textures/<pictName>_00_color.png
//       each terrain the data file draws with its own picture (terrain to
//       draw -1): its Terrain.drs SLP's 100 tiles, ten by ten, turned from
//       the diamonds of the 2D game into squares of the map's x and y. The
//       mesh repeats a texture every ten tiles (u = (x mod 10) / 10).
//   blends/<name>.png
//       the nine blend masks: blendomatic.dat's 31 tiles of each blend mode
//       turned the same way, in the 8 by 8 grid of cells the mesh reads
//       (TerrainMesh::FUN_008586f0), the luminance the share of the
//       terrain blending over the tile.
//   water/normal0..3.png, water/sky_hemisphere.png
//       generated here (the 2D game has no 3D water): wave normals that
//       repeat, and a dark sky with a soft highlight.
//
// export async function convert(input): the demo's converter contract
// (docs/web-assets.md). Plain JS: runs in the browser and in Node.

import {encodePng, inflateRaw} from './png.js';

const SIZE = 512;          // HD's textures' size
const REPEAT = 10;         // tiles a terrain texture covers each way
const HALF_WIDTH = 48;     // a tile diamond's half width and height (97 by 49)
const HALF_HEIGHT = 24;

// The blend textures in the order of the blend modes (blendomatic.dat's,
// TerrainMesh::FUN_0085c170's), under the names HD's folder has them.
const BLEND_FILES = ['waterwater.png', 'watershore.png', 'landland.png', 'farmland.png', 'snowland.png',
                     'icewater.png', 'roadland.png', 'shallowswater.png', 'reserved.png'];

// The blend textures' grid: the cell each place holds, -1 none
// (TerrainMesh::FUN_008586f0).
const BLEND_GRID = [
    16, 0,  1,  2,  -1, -1, 3,  17,
    4,  -1, -1, -1, 20, -1, -1, -1,
    5,  -1, 30, -1, 26, -1, 27, -1,
    6,  -1, -1, -1, -1, -1, -1, 8,
    -1, 21, 29, -1, 22, 23, -1, 9,
    -1, -1, -1, -1, 24, 25, -1, 10,
    7,  -1, 28, -1, -1, -1, -1, 11,
    18, -1, -1, 12, 13, 14, 15, 19,
];

function findInput(input, name) {
    const wanted = name.toLowerCase().replace(/\\/g, '/');
    for (const [path, bytes] of input) {
        const p = path.toLowerCase().replace(/\\/g, '/');
        if (p === wanted || p.endsWith('/' + wanted))
            return bytes;
    }
    throw new Error('terrain: the installer has no ' + name);
}

function viewOf(bytes) {
    return new DataView(bytes.buffer, bytes.byteOffset, bytes.byteLength);
}

// A DRS archive's files: a Map of "<id>.<extension>" to bytes.
export function readDrs(bytes) {
    const view = viewOf(bytes);
    const tables = view.getInt32(0x38, true);
    const files = new Map();
    for (let t = 0; t < tables; t++) {
        const at = 0x40 + 12 * t;
        let extension = '';
        for (let i = 3; i >= 0; i--)
            extension += String.fromCharCode(bytes[at + i]);
        extension = extension.trim();
        const offset = view.getInt32(at + 4, true);
        const count = view.getInt32(at + 8, true);
        for (let i = 0; i < count; i++) {
            const id = view.getInt32(offset + 12 * i, true);
            const start = view.getInt32(offset + 12 * i + 4, true);
            const size = view.getInt32(offset + 12 * i + 8, true);
            files.set(id + '.' + extension, bytes.subarray(start, start + size));
        }
    }
    return files;
}

// A JASC-PAL palette as 256 [r, g, b].
function readPalette(bytes) {
    const lines = new TextDecoder('latin1').decode(bytes).split(/\r?\n/);
    if (lines[0].trim() !== 'JASC-PAL')
        throw new Error('terrain: not a JASC palette');
    const count = parseInt(lines[2], 10);
    const colors = [];
    for (let i = 0; i < count; i++)
        colors.push(lines[3 + i].trim().split(/\s+/).map(Number));
    while (colors.length < 256)
        colors.push([0, 0, 0]);
    return colors;
}

// An SLP's frames, each {width, height, pixels} of palette indices, -1 where
// nothing is drawn (version 2.0N; player colours as their base index, shadows
// and outlines left empty).
export function readSlp(bytes) {
    const view = viewOf(bytes);
    const count = view.getInt32(4, true);
    const frames = [];
    for (let f = 0; f < count; f++) {
        const info = 32 + 32 * f;
        const commandTable = view.getUint32(info, true);
        const outlineTable = view.getUint32(info + 4, true);
        const width = view.getInt32(info + 16, true);
        const height = view.getInt32(info + 20, true);
        const pixels = new Int16Array(width * height).fill(-1);
        for (let y = 0; y < height; y++) {
            const left = view.getInt16(outlineTable + 4 * y, true);
            if (left === -32768)
                continue;
            let at = view.getUint32(commandTable + 4 * y, true);
            let x = left;
            const put = color => {
                if (x >= 0 && x < width)
                    pixels[y * width + x] = color;
                x++;
            };
            for (;;) {
                const command = bytes[at++];
                const low = command & 0x0f;
                if (low === 0x0f)
                    break;
                if ((command & 3) === 0) {
                    for (let n = command >> 2; n > 0; n--)
                        put(bytes[at++]);
                } else if ((command & 3) === 1) {
                    x += command >> 2;
                } else if (low === 2) {
                    for (let n = ((command & 0xf0) << 4) + bytes[at++]; n > 0; n--)
                        put(bytes[at++]);
                } else if (low === 3) {
                    x += ((command & 0xf0) << 4) + bytes[at++];
                } else if (low === 6 || low === 7 || low === 0x0a || low === 0x0b) {
                    let n = command >> 4;
                    if (n === 0)
                        n = bytes[at++];
                    if (low === 6) {
                        for (; n > 0; n--)
                            put(bytes[at++]);
                    } else if (low === 7 || low === 0x0a) {
                        const color = bytes[at++];
                        for (; n > 0; n--)
                            put(color);
                    } else {
                        x += n;
                    }
                } else if (low === 0x0e) {
                    if (command === 0x4e || command === 0x6e)
                        x += 1;
                    else if (command === 0x5e || command === 0x7e)
                        x += bytes[at++];
                } else {
                    throw new Error('terrain: unknown SLP command ' + command);
                }
            }
        }
        frames.push({width, height, pixels});
    }
    return frames;
}

// The point of a tile's diamond (97 by 49) at a place in the tile, x and y
// in 0..1 along the map's axes (the 2D game's projection: m_s_obj.cpp's
// outline corners, view.cpp's centre).
function diamondPoint(fx, fy) {
    return [(fx + fy) * HALF_WIDTH, (fy + 1 - fx) * HALF_HEIGHT];
}

// A value of a diamond at a point, bilinear over the pixels drawn; get(px,
// py) the pixel's value or null where nothing is drawn.
function sampleDiamond(get, px, py, channels) {
    const x0 = Math.floor(px - 0.5), y0 = Math.floor(py - 0.5);
    const ax = px - 0.5 - x0, ay = py - 0.5 - y0;
    const sum = new Float64Array(channels);
    let weight = 0;
    for (const [dx, dy, w] of [[0, 0, (1 - ax) * (1 - ay)], [1, 0, ax * (1 - ay)], [0, 1, (1 - ax) * ay],
                               [1, 1, ax * ay]]) {
        if (w <= 0)
            continue;
        const v = get(x0 + dx, y0 + dy);
        if (v === null)
            continue;
        for (let c = 0; c < channels; c++)
            sum[c] += v[c] * w;
        weight += w;
    }
    if (weight === 0) {
        // Outside the drawn pixels (the diamond's very edge): the nearest
        // drawn pixel along the row, then the column.
        const cx = Math.round(px - 0.5), cy = Math.round(py - 0.5);
        for (let r = 1; r < 50; r++) {
            for (const [dx, dy] of [[-r, 0], [r, 0], [0, -r], [0, r], [-r, -r], [r, r], [-r, r], [r, -r]]) {
                const v = get(cx + dx, cy + dy);
                if (v !== null)
                    return v;
            }
        }
        return new Float64Array(channels);
    }
    for (let c = 0; c < channels; c++)
        sum[c] /= weight;
    return sum;
}

// The tile of an SLP's frames a map tile (x, y) draws, the frames a square
// of k by k tiles (100, or 36 and 9 for the farms): frame = (y mod k) * k +
// x mod k, x and y within the texture's ten (the order in which the
// frames' edges meet).
export function tileFrame(x, y, frames) {
    const k = Math.max(1, Math.round(Math.sqrt(frames)));
    return ((y % REPEAT) % k) * k + (x % REPEAT) % k;
}

// A terrain texture from its SLP's frames.
async function terrainTexture(frames, palette) {
    const pixels = new Uint8Array(SIZE * SIZE * 3);
    const getters = frames.map(frame => (px, py) => {
        if (px < 0 || py < 0 || px >= frame.width || py >= frame.height)
            return null;
        const index = frame.pixels[py * frame.width + px];
        return index < 0 ? null : palette[index];
    });
    const texel = SIZE / REPEAT;
    for (let row = 0; row < SIZE; row++) {
        const y = (row + 0.5) / texel;
        const ty = Math.floor(y), fy = y - ty;
        for (let column = 0; column < SIZE; column++) {
            const x = (column + 0.5) / texel;
            const tx = Math.floor(x), fx = x - tx;
            const [px, py] = diamondPoint(fx, fy);
            const color = sampleDiamond(getters[tileFrame(tx, ty, frames.length) % frames.length], px, py, 3);
            const at = (row * SIZE + column) * 3;
            pixels[at] = Math.round(color[0]);
            pixels[at + 1] = Math.round(color[1]);
            pixels[at + 2] = Math.round(color[2]);
        }
    }
    return encodePng(SIZE, SIZE, 3, pixels);
}

// blendomatic.dat: two numbers (the modes, the tiles), then each mode: the
// pixels of a tile (the diamond's 2353), 31 flags of the tiles it has, a
// bit mask of each pixel (four bytes a pixel, not used here), and its
// tiles: a weight a pixel, 0x80 the tile's own terrain, 0 the one blending
// over it.
function readBlendomatic(bytes) {
    const view = viewOf(bytes);
    const modes = view.getInt32(0, true);
    let at = 8;
    const result = [];
    for (let m = 0; m < modes; m++) {
        const size = view.getInt32(at, true);
        at += 4;
        const present = bytes.subarray(at, at + 31);
        at += 31;
        at += size * 4;
        const tiles = [];
        for (let t = 0; t < 31; t++) {
            if (present[t]) {
                tiles.push(bytes.subarray(at, at + size));
                at += size;
            } else {
                tiles.push(null);
            }
        }
        result.push({size, tiles});
    }
    return result;
}

// The diamond's rows: widths 1, 5, ... 97, ... 5, 1, each centred.
const DIAMOND_ROWS = (() => {
    const rows = [];
    let first = 0;
    for (let row = 0; row < 49; row++) {
        const width = 1 + 4 * (row < 25 ? row : 48 - row);
        rows.push({left: HALF_WIDTH - (width - 1) / 2, width, first});
        first += width;
    }
    return rows;
})();

async function blendTexture(mode) {
    const pixels = new Uint8Array(SIZE * SIZE);
    const cell = SIZE / 8;
    for (let place = 0; place < 64; place++) {
        const index = BLEND_GRID[place];
        if (index < 0 || mode.tiles[index] === null)
            continue;
        const tile = mode.tiles[index];
        const get = (px, py) => {
            if (py < 0 || py >= 49)
                return null;
            const row = DIAMOND_ROWS[py];
            if (px < row.left || px >= row.left + row.width)
                return null;
            return [tile[row.first + px - row.left]];
        };
        const left = (place % 8) * cell, top = Math.floor(place / 8) * cell;
        for (let cy = 0; cy < cell; cy++) {
            for (let cx = 0; cx < cell; cx++) {
                const [px, py] = diamondPoint((cx + 0.5) / cell, (cy + 0.5) / cell);
                const weight = sampleDiamond(get, px, py, 1)[0];
                const share = 1 - Math.min(weight, 128) / 128;
                pixels[(top + cy) * SIZE + left + cx] = Math.round(share * 255);
            }
        }
    }
    // The places of no cell: the cells' edges carried a few pixels into
    // them (the texture is filtered), the rest white (never sampled).
    const defined = new Uint8Array(SIZE * SIZE);
    for (let y = 0; y < SIZE; y++) {
        for (let x = 0; x < SIZE; x++) {
            const index = BLEND_GRID[Math.floor(y / cell) * 8 + Math.floor(x / cell)];
            defined[y * SIZE + x] = index >= 0 && mode.tiles[index] !== null ? 1 : 0;
        }
    }
    for (let pass = 0; pass < 4; pass++) {
        const next = defined.slice();
        for (let y = 0; y < SIZE; y++) {
            for (let x = 0; x < SIZE; x++) {
                const at = y * SIZE + x;
                if (defined[at])
                    continue;
                let sum = 0, count = 0;
                for (const [dx, dy] of [[-1, 0], [1, 0], [0, -1], [0, 1]]) {
                    const nx = x + dx, ny = y + dy;
                    if (nx >= 0 && ny >= 0 && nx < SIZE && ny < SIZE && defined[ny * SIZE + nx]) {
                        sum += pixels[ny * SIZE + nx];
                        count++;
                    }
                }
                if (count) {
                    pixels[at] = Math.round(sum / count);
                    next[at] = 1;
                }
            }
        }
        defined.set(next);
    }
    for (let at = 0; at < SIZE * SIZE; at++) {
        if (!defined[at])
            pixels[at] = 255;
    }
    return encodePng(SIZE, SIZE, 1, pixels);
}

// A small generator of numbers (mulberry32), so the water is the same each
// time.
function random(seed) {
    return () => {
        seed = (seed + 0x6d2b79f5) | 0;
        let t = Math.imul(seed ^ (seed >>> 15), 1 | seed);
        t = (t + Math.imul(t ^ (t >>> 7), 61 | t)) ^ t;
        return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
    };
}

// A wave normal map that repeats: a sum of waves of whole periods across
// the texture, its slopes in red and green (0.5 flat), blue 1.
async function waterNormals(seed) {
    const next = random(seed);
    const waves = [];
    for (let i = 0; i < 12; i++) {
        const angle = next() * Math.PI * 2;
        const frequency = 2 + Math.floor(next() * 10);
        const kx = Math.round(Math.cos(angle) * frequency), ky = Math.round(Math.sin(angle) * frequency);
        if (kx === 0 && ky === 0)
            continue;
        waves.push({kx, ky, amplitude: 1 / Math.hypot(kx, ky), phase: next() * Math.PI * 2});
    }
    const pixels = new Uint8Array(SIZE * SIZE * 3);
    const total = waves.reduce((n, w) => n + w.amplitude * Math.hypot(w.kx, w.ky), 0);
    for (let y = 0; y < SIZE; y++) {
        for (let x = 0; x < SIZE; x++) {
            let dx = 0, dy = 0;
            for (const w of waves) {
                const c = Math.cos((w.kx * x + w.ky * y) * 2 * Math.PI / SIZE + w.phase) * w.amplitude;
                dx += c * w.kx;
                dy += c * w.ky;
            }
            const at = (y * SIZE + x) * 3;
            pixels[at] = Math.round(128 + 110 * dx / total);
            pixels[at + 1] = Math.round(128 + 110 * dy / total);
            pixels[at + 2] = 255;
        }
    }
    return encodePng(SIZE, SIZE, 3, pixels);
}

// The sky the water reflects: dark, lighter towards the horizon, with a soft
// highlight.
async function skyHemisphere() {
    const pixels = new Uint8Array(SIZE * SIZE * 3);
    for (let y = 0; y < SIZE; y++) {
        for (let x = 0; x < SIZE; x++) {
            const u = (x + 0.5) / SIZE * 2 - 1, v = (y + 0.5) / SIZE * 2 - 1;
            const r = Math.min(1, Math.hypot(u, v));
            const glow = Math.exp(-((u - 0.35) ** 2 + (v + 0.3) ** 2) / 0.02);
            const at = (y * SIZE + x) * 3;
            pixels[at] = Math.min(255, Math.round(4 + 14 * r * r + 150 * glow));
            pixels[at + 1] = Math.min(255, Math.round(12 + 30 * r * r + 160 * glow));
            pixels[at + 2] = Math.min(255, Math.round(14 + 34 * r * r + 170 * glow));
        }
    }
    return encodePng(SIZE, SIZE, 3, pixels);
}

// The terrains the data file draws with their own pictures: [pictName, SLP]
// pairs. The data file (deflated) is read as far as its terrain table: the
// records are found by their shape (436 bytes in this version: enabled,
// random, a name and a picture name of 13 bytes, the SLP, ... terrain to
// draw at +192), the SLPs those Terrain.drs has.
async function terrainPictures(dat, slps) {
    const bytes = await inflateRaw(dat);
    const view = viewOf(bytes);
    const text = (at, length) => {
        let s = '';
        for (let i = 0; i < length; i++) {
            const c = bytes[at + i];
            if (c === 0)
                return s;
            if (c < 32 || c > 126)
                return null;
            s += String.fromCharCode(c);
        }
        return null;
    };
    const found = new Map();
    for (let at = 0; at + 436 <= bytes.length; at++) {
        if (bytes[at + 15] !== 0x67 || bytes[at + 16] !== 0x5f)   // "g_"
            continue;
        if (bytes[at] > 1 || bytes[at + 1] > 1)
            continue;
        const name = text(at + 2, 13), pict = text(at + 15, 13);
        if (name === null || pict === null || pict.length < 3)
            continue;
        const slp = view.getInt32(at + 28, true);
        if (!slps.has(slp + '.slp') || view.getInt16(at + 192, true) !== -1 || !bytes[at])
            continue;
        if (!found.has(pict))
            found.set(pict, slp);
    }
    if (found.size === 0)
        throw new Error('terrain: no terrain table in the data file');
    return found;
}

export async function convert(input) {
    const output = new Map();
    const terrainDrs = readDrs(findInput(input, 'Data/Terrain.drs'));
    const interfaceDrs = readDrs(findInput(input, 'Data/interfac.drs'));
    const paletteBytes = interfaceDrs.get('50500.bina');
    if (paletteBytes === undefined)
        throw new Error('terrain: interfac.drs has no palette 50500');
    const palette = readPalette(paletteBytes);

    const pictures = await terrainPictures(findInput(input, 'Data/empires2_x1.dat'), terrainDrs);
    for (const [pict, slp] of pictures) {
        const frames = readSlp(terrainDrs.get(slp + '.slp'));
        output.set('_common/terrain/textures/' + pict + '_00_color.png', await terrainTexture(frames, palette));
    }

    const modes = readBlendomatic(findInput(input, 'Data/blendomatic.dat'));
    for (let m = 0; m < BLEND_FILES.length; m++)
        output.set('_common/terrain/blends/' + BLEND_FILES[m], await blendTexture(modes[Math.min(m, modes.length - 1)]));

    for (let i = 0; i < 4; i++)
        output.set('_common/terrain/water/normal' + i + '.png', await waterNormals(0x5eed + i * 7919));
    output.set('_common/terrain/water/sky_hemisphere.png', await skyHemisphere());
    return output;
}

// png.js: a small PNG encoder (8-bit greyscale or RGB, no interlace) and the
// zlib streams the demo's converters need. Plain JS, no dependencies: the
// browser's and Node's CompressionStream when there is one, else zlib's
// stored blocks (a valid, uncompressed stream).

const CRC_TABLE = (() => {
    const table = new Uint32Array(256);
    for (let n = 0; n < 256; n++) {
        let c = n;
        for (let k = 0; k < 8; k++)
            c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1;
        table[n] = c >>> 0;
    }
    return table;
})();

function crc32(bytes, crc = 0xffffffff) {
    for (let i = 0; i < bytes.length; i++)
        crc = CRC_TABLE[(crc ^ bytes[i]) & 0xff] ^ (crc >>> 8);
    return crc;
}

function adler32(bytes) {
    let a = 1, b = 0;
    for (let i = 0; i < bytes.length;) {
        const end = Math.min(i + 5552, bytes.length);
        for (; i < end; i++) {
            a += bytes[i];
            b += a;
        }
        a %= 65521;
        b %= 65521;
    }
    return ((b << 16) | a) >>> 0;
}

async function throughStream(stream, bytes) {
    const writer = stream.writable.getWriter();
    writer.write(bytes);
    writer.close();
    const chunks = [];
    let length = 0;
    const reader = stream.readable.getReader();
    for (;;) {
        const {done, value} = await reader.read();
        if (done)
            break;
        chunks.push(value);
        length += value.length;
    }
    const out = new Uint8Array(length);
    let at = 0;
    for (const chunk of chunks) {
        out.set(chunk, at);
        at += chunk.length;
    }
    return out;
}

// A zlib stream of the bytes.
export async function deflate(bytes) {
    if (typeof CompressionStream === 'function') {
        try {
            return await throughStream(new CompressionStream('deflate'), bytes);
        } catch (e) {
            // Fall back to stored blocks.
        }
    }
    const blocks = Math.max(1, Math.ceil(bytes.length / 65535));
    const out = new Uint8Array(2 + bytes.length + blocks * 5 + 4);
    out[0] = 0x78;
    out[1] = 0x01;
    let at = 2;
    for (let i = 0; i < blocks; i++) {
        const start = i * 65535;
        const length = Math.min(65535, bytes.length - start);
        out[at++] = i === blocks - 1 ? 1 : 0;
        out[at++] = length & 0xff;
        out[at++] = length >> 8;
        out[at++] = ~length & 0xff;
        out[at++] = (~length >> 8) & 0xff;
        out.set(bytes.subarray(start, start + length), at);
        at += length;
    }
    const adler = adler32(bytes);
    out[at++] = adler >>> 24;
    out[at++] = (adler >>> 16) & 0xff;
    out[at++] = (adler >>> 8) & 0xff;
    out[at++] = adler & 0xff;
    return out;
}

// The bytes of a raw deflate stream (no zlib header), as the game's data
// files are compressed.
export async function inflateRaw(bytes) {
    if (typeof DecompressionStream === 'function')
        return throughStream(new DecompressionStream('deflate-raw'), bytes);
    throw new Error('this browser cannot decompress (no DecompressionStream)');
}

function chunk(type, data) {
    const out = new Uint8Array(12 + data.length);
    const view = new DataView(out.buffer);
    view.setUint32(0, data.length);
    for (let i = 0; i < 4; i++)
        out[4 + i] = type.charCodeAt(i);
    out.set(data, 8);
    view.setUint32(8 + data.length, (crc32(out.subarray(4, 8 + data.length)) ^ 0xffffffff) >>> 0);
    return out;
}

// A PNG of width by height pixels of `channels` bytes each (1 grey, 3 RGB),
// rows top to bottom with no padding.
export async function encodePng(width, height, channels, pixels) {
    const colorType = {1: 0, 3: 2, 4: 6}[channels];
    if (colorType === undefined)
        throw new Error('png: ' + channels + ' channels');
    const stride = width * channels;
    const filtered = new Uint8Array((stride + 1) * height);
    for (let y = 0; y < height; y++) {
        // Filter 1 (Sub): each byte less the one a pixel to its left.
        const row = y * (stride + 1);
        filtered[row] = 1;
        const from = y * stride;
        for (let x = 0; x < stride; x++)
            filtered[row + 1 + x] = (pixels[from + x] - (x >= channels ? pixels[from + x - channels] : 0)) & 0xff;
    }
    const header = new Uint8Array(13);
    const view = new DataView(header.buffer);
    view.setUint32(0, width);
    view.setUint32(4, height);
    header[8] = 8;
    header[9] = colorType;
    const parts = [new Uint8Array([0x89, 0x50, 0x4e, 0x47, 0x0d, 0x0a, 0x1a, 0x0a]), chunk('IHDR', header),
                   chunk('IDAT', await deflate(filtered)), chunk('IEND', new Uint8Array(0))];
    const out = new Uint8Array(parts.reduce((n, p) => n + p.length, 0));
    let at = 0;
    for (const p of parts) {
        out.set(p, at);
        at += p.length;
    }
    return out;
}

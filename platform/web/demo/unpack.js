// Unpacks the Conquerors trial installer (Age2XTrial.exe) into the demo's
// input map, in plain JS: browser and Node alike, no dependencies.
//
// The installer is a self-extracting stub with one Microsoft cabinet (CAB)
// appended: 79 files in two folders, both LZX with a 2 MB window (folder
// type 0x1503). unpack() finds the cabinet, reads its file table and
// decompresses each folder once. A bare .cab works too. Folders stored
// without compression are copied; MSZIP and Quantum are not handled (the
// trial does not use them).
//
//   import { unpack } from "./unpack.js";
//   const input = unpack(bytes);   // Map: "Data/graphics.drs" -> Uint8Array
//
// Paths are the cabinet's own with "/" for "\", as cabextract writes them.
// The LZX decoder follows the format's published description (Microsoft's
// LZX DELTA / CAB specifications; the same as libmspack's lzxd): 16-bit
// little-endian words read from the top bit, 32 KB frames, each frame's
// input realigned to a word, E8 call translation undone per frame.

const CAB_SIGNATURE = [0x4d, 0x53, 0x43, 0x46, 0, 0, 0, 0]; // "MSCF" + reserved

function u16(b, o) { return b[o] | (b[o + 1] << 8); }
function u32(b, o) { return (b[o] | (b[o + 1] << 8) | (b[o + 2] << 16) | (b[o + 3] << 24)) >>> 0; }

// The offset of the first plausible cabinet header in bytes, or -1.
export function findCabinet(bytes) {
  for (let o = 0; o + 36 <= bytes.length; o++) {
    if (bytes[o] !== 0x4d) continue;
    let ok = true;
    for (let i = 1; i < 8; i++) if (bytes[o + i] !== CAB_SIGNATURE[i]) { ok = false; break; }
    if (!ok) continue;
    const size = u32(bytes, o + 8);
    const filesAt = u32(bytes, o + 16);
    if (bytes[o + 25] === 1 && bytes[o + 24] === 3 && size >= 36 && o + size <= bytes.length
        && filesAt >= 36 && filesAt < size) return o;
  }
  return -1;
}

// The cabinet's folders and files, without decompressing anything.
export function readCabinet(bytes, at = findCabinet(bytes)) {
  if (at < 0) throw new Error("unpack: no cabinet in this file");
  const cab = bytes.subarray(at, at + u32(bytes, at + 8));
  const filesAt = u32(cab, 16);
  const nFolders = u16(cab, 26), nFiles = u16(cab, 28), flags = u16(cab, 30);
  if (flags & 3) throw new Error("unpack: cabinet sets (continued cabinets) are not handled");
  let p = 36, folderReserve = 0, dataReserve = 0;
  if (flags & 4) {
    const headerReserve = u16(cab, 36);
    folderReserve = cab[38];
    dataReserve = cab[39];
    p = 40 + headerReserve;
  }
  const folders = [];
  for (let i = 0; i < nFolders; i++, p += 8 + folderReserve) {
    folders.push({ dataAt: u32(cab, p), blocks: u16(cab, p + 4), type: u16(cab, p + 6), dataReserve });
  }
  const files = [];
  p = filesAt;
  const decoder = new TextDecoder("latin1");
  for (let i = 0; i < nFiles; i++) {
    const size = u32(cab, p), offset = u32(cab, p + 4), folder = u16(cab, p + 8);
    let e = p + 16;
    while (cab[e] !== 0) e++;
    const raw = cab.subarray(p + 16, e);
    const name = (u16(cab, p + 14) & 0x80 ? new TextDecoder("utf-8").decode(raw) : decoder.decode(raw))
      .replace(/\\/g, "/");
    files.push({ name, size, offset, folder });
    p = e + 1;
  }
  return { cab, folders, files };
}

// A folder's compressed data blocks joined, and its uncompressed size.
function folderData(cab, folder) {
  const parts = [];
  let p = folder.dataAt, packed = 0, size = 0;
  for (let i = 0; i < folder.blocks; i++) {
    const cb = u16(cab, p + 4), ucb = u16(cab, p + 6);
    const start = p + 8 + folder.dataReserve;
    parts.push(cab.subarray(start, start + cb));
    packed += cb;
    size += ucb;
    p = start + cb;
  }
  const data = new Uint8Array(packed);
  let o = 0;
  for (const part of parts) { data.set(part, o); o += part.length; }
  return { data, size };
}

// ---- LZX -------------------------------------------------------------------

const FRAME = 32768;
const MIN_MATCH = 2;
const NUM_CHARS = 256;
const PRETREE_SYMS = 20;
const LENGTH_SYMS = 249;
const ALIGNED_SYMS = 8;
const TABLE_BITS = 16; // every LZX code is at most 16 bits

const EXTRA_BITS = new Uint8Array(51);
const POSITION_BASE = new Uint32Array(51);
for (let i = 0, j = 0; i < 51; i += 2) {
  EXTRA_BITS[i] = j;
  if (i + 1 < 51) EXTRA_BITS[i + 1] = j;
  if (i !== 0 && j < 17) j++;
}
for (let i = 0, j = 0; i < 51; i++) { POSITION_BASE[i] = j; j += 1 << EXTRA_BITS[i]; }

const POSITION_SLOTS = { 15: 30, 16: 32, 17: 34, 18: 36, 19: 38, 20: 42, 21: 50 };

// A decoding table indexed by the next 16 bits: (symbol << 5) | length.
function buildTable(lengths, count, table) {
  table.fill(0);
  let code = 0;
  for (let len = 1; len <= TABLE_BITS; len++) {
    for (let sym = 0; sym < count; sym++) {
      if (lengths[sym] !== len) continue;
      const span = 1 << (TABLE_BITS - len);
      const start = code << (TABLE_BITS - len);
      if (start + span > table.length) throw new Error("unpack: LZX code table overflows");
      table.fill((sym << 5) | len, start, start + span);
      code++;
    }
    code <<= 1;
  }
  return table;
}

class BitReader {
  constructor(data) {
    this.data = data;
    this.pos = 0;     // next byte to load into the buffer
    this.buf = 0;     // bits left-aligned in 32 bits
    this.left = 0;    // bits in buf
  }
  ensure(n) {
    while (this.left < n) {
      const d = this.data, p = this.pos;
      const word = p + 1 < d.length ? d[p] | (d[p + 1] << 8) : 0; // zeros past the end
      this.pos = p + 2;
      this.buf = (this.buf | (word << (16 - this.left))) >>> 0;
      this.left += 16;
    }
  }
  peek(n) { return this.buf >>> (32 - n); }
  remove(n) { this.buf = (this.buf << n) >>> 0; this.left -= n; }
  read(n) {
    if (n === 0) return 0;
    this.ensure(n);
    const v = this.peek(n);
    this.remove(n);
    return v;
  }
  symbol(table) {
    this.ensure(16);
    const e = table[this.peek(16)];
    if (e === 0) throw new Error("unpack: LZX data does not decode (bad code)");
    this.remove(e & 31);
    return e >>> 5;
  }
  // Drops the bits up to the next word boundary (end of a frame).
  realign() {
    if (this.left > 0) this.ensure(16);
    if (this.left & 15) this.remove(this.left & 15);
  }
  // Byte-aligned reading for an uncompressed block: drops the partial word,
  // or a whole padding word when the input is already aligned.
  toBytes() {
    this.ensure(16);
    if (this.left > 16) this.pos -= 2;
    this.buf = 0;
    this.left = 0;
  }
}

// Decompresses one LZX folder of `size` bytes with a 2^windowBits window.
export function lzxDecompress(input, size, windowBits) {
  const slots = POSITION_SLOTS[windowBits];
  if (!slots) throw new Error("unpack: LZX window " + windowBits + " not handled");
  const mainSyms = NUM_CHARS + slots * 8;
  const out = new Uint8Array(size);
  const bits = new BitReader(input);
  const mainLens = new Uint8Array(mainSyms), lengthLens = new Uint8Array(LENGTH_SYMS);
  const alignedLens = new Uint8Array(ALIGNED_SYMS), preLens = new Uint8Array(PRETREE_SYMS);
  const mainTable = new Uint32Array(1 << TABLE_BITS), lengthTable = new Uint32Array(1 << TABLE_BITS);
  const alignedTable = new Uint32Array(1 << TABLE_BITS), preTable = new Uint32Array(1 << TABLE_BITS);
  let r0 = 1, r1 = 1, r2 = 1;
  let blockType = 0, blockEnd = 0, blockLength = 0;
  let lengthEmpty = true;

  function readLengths(lens, first, last) {
    for (let i = 0; i < PRETREE_SYMS; i++) preLens[i] = bits.read(4);
    buildTable(preLens, PRETREE_SYMS, preTable);
    for (let x = first; x < last;) {
      const z = bits.symbol(preTable);
      if (z === 17) {
        let run = bits.read(4) + 4;
        while (run-- && x < last) lens[x++] = 0;
      } else if (z === 18) {
        let run = bits.read(5) + 20;
        while (run-- && x < last) lens[x++] = 0;
      } else if (z === 19) {
        let run = bits.read(1) + 4;
        const y = bits.symbol(preTable);
        const v = (lens[x] - y + 17) % 17;
        while (run-- && x < last) lens[x++] = v;
      } else {
        lens[x] = (lens[x] - z + 17) % 17;
        x++;
      }
    }
  }

  // The stream header: E8 translation on, and the size it uses.
  let intelSize = 0;
  if (bits.read(1)) intelSize = ((bits.read(16) << 16) | bits.read(16)) | 0;

  let pos = 0, frameEnd = Math.min(FRAME, size);
  while (pos < size) {
    if (pos >= blockEnd) {
      if (blockType === 3) {
        if (blockLength & 1) bits.pos++;
        bits.buf = 0; bits.left = 0;
      }
      blockType = bits.read(3);
      blockLength = (bits.read(16) << 8) | bits.read(8);
      blockEnd = pos + blockLength;
      if (blockType === 2) {
        for (let i = 0; i < ALIGNED_SYMS; i++) alignedLens[i] = bits.read(3);
        buildTable(alignedLens, ALIGNED_SYMS, alignedTable);
      }
      if (blockType === 1 || blockType === 2) {
        readLengths(mainLens, 0, NUM_CHARS);
        readLengths(mainLens, NUM_CHARS, mainSyms);
        buildTable(mainLens, mainSyms, mainTable);
        readLengths(lengthLens, 0, LENGTH_SYMS);
        lengthEmpty = !lengthLens.some((l) => l !== 0);
        if (!lengthEmpty) buildTable(lengthLens, LENGTH_SYMS, lengthTable);
      } else if (blockType === 3) {
        bits.toBytes();
        const d = bits.data;
        r0 = u32(d, bits.pos); r1 = u32(d, bits.pos + 4); r2 = u32(d, bits.pos + 8);
        bits.pos += 12;
      } else {
        throw new Error("unpack: LZX block type " + blockType + " is not valid");
      }
      if (blockEnd > size) blockEnd = size;
    }

    // Decode up to the end of the block or of the frame, whichever is first.
    const runEnd = Math.min(blockEnd, frameEnd);
    if (blockType === 3) {
      const n = runEnd - pos;
      out.set(bits.data.subarray(bits.pos, bits.pos + n), pos);
      bits.pos += n;
      pos += n;
    } else {
      const aligned = blockType === 2;
      while (pos < runEnd) {
        const main = bits.symbol(mainTable);
        if (main < NUM_CHARS) { out[pos++] = main; continue; }
        const m = main - NUM_CHARS;
        let length = m & 7;
        if (length === 7) {
          if (lengthEmpty) throw new Error("unpack: LZX length tree is empty");
          length += bits.symbol(lengthTable);
        }
        length += MIN_MATCH;
        let slot = m >>> 3, offset;
        if (slot > 2) {
          const extra = EXTRA_BITS[slot];
          offset = POSITION_BASE[slot] - 2;
          if (aligned && extra >= 3) {
            if (extra > 3) offset += bits.read(extra - 3) << 3;
            offset += bits.symbol(alignedTable);
          } else if (extra > 0) {
            offset += bits.read(extra);
          } else {
            offset = 1;
          }
          r2 = r1; r1 = r0; r0 = offset;
        } else if (slot === 0) {
          offset = r0;
        } else if (slot === 1) {
          offset = r1; r1 = r0; r0 = offset;
        } else {
          offset = r2; r2 = r0; r0 = offset;
        }
        if (offset > pos) throw new Error("unpack: LZX match before the start of the data");
        if (pos + length > blockEnd) throw new Error("unpack: LZX match runs past its block");
        for (let s = pos - offset, e = pos + length; pos < e;) out[pos++] = out[s++];
      }
    }

    if (pos >= frameEnd) {
      bits.realign();
      frameEnd = Math.min(frameEnd + FRAME, size);
    }
  }

  if (intelSize !== 0) undoE8(out, intelSize);
  return out;
}

// Undoes the compressor's E8 (x86 call) translation, frame by frame. Every
// frame is translated from its own untranslated bytes, so doing it after the
// whole folder is decoded gives the same result as per frame.
function undoE8(out, fileSize) {
  const frames = Math.min(Math.ceil(out.length / FRAME), 32768);
  for (let f = 0; f < frames; f++) {
    const start = f * FRAME, frameSize = Math.min(FRAME, out.length - start);
    if (frameSize <= 10) continue;
    const end = start + frameSize - 10;
    let i = start;
    while (i < end) {
      if (out[i++] !== 0xe8) continue;
      const cur = i - 1;
      const abs = out[i] | (out[i + 1] << 8) | (out[i + 2] << 16) | (out[i + 3] << 24);
      if (abs >= -cur && abs < fileSize) {
        const rel = abs >= 0 ? abs - cur : abs + fileSize;
        out[i] = rel; out[i + 1] = rel >> 8; out[i + 2] = rel >> 16; out[i + 3] = rel >> 24;
      }
      i += 4;
    }
  }
}

// ---- the installer -----------------------------------------------------------

// The installer's (or a cabinet's) files: Map from path to Uint8Array.
// onProgress(doneFolders, allFolders) is called after each folder.
export function unpack(bytes, onProgress) {
  if (!(bytes instanceof Uint8Array)) bytes = new Uint8Array(bytes);
  const { cab, folders, files } = readCabinet(bytes);
  const result = new Map();
  folders.forEach((folder, index) => {
    const { data, size } = folderData(cab, folder);
    const kind = folder.type & 0xf;
    let plain;
    if (kind === 0) plain = data;
    else if (kind === 3) plain = lzxDecompress(data, size, (folder.type >> 8) & 0x1f);
    else throw new Error("unpack: folder compression " + kind + " is not handled (only none and LZX)");
    for (const f of files) {
      if (f.folder !== index) continue;
      if (f.offset + f.size > plain.length) throw new Error("unpack: " + f.name + " lies past its folder");
      result.set(f.name, plain.slice(f.offset, f.offset + f.size));
    }
    if (onProgress) onProgress(index + 1, folders.length);
  });
  return result;
}

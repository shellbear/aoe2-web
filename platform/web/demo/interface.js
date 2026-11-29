// interface.js: the game screen's frame of HD 5.8 (_common/slp/game_b<civ>.slp)
// made from the Conquerors trial's own interface picture, so the demo's top
// bar and bottom panel are the trial's art rather than plain stand-ins.
//
// HD draws the frame at any screen width from eight pieces of one 32-bit SLP
// (src/game/ui/gamescreen.cpp, GameScreen::draw and parent_resized):
//   0  the top bar's tile, repeated from x 0; its height is the top of the
//      map's view
//   1  the bottom panel's left piece (the command buttons' panel); its width
//      is where the object panel starts, its height the panel's height
//   2  the bottom panel's middle tile, drawn from x = width(1) - width(2),
//      repeated; 3 every fourth tile in its place
//   4  the bottom panel's right piece (the minimap's), at the right edge
//   5  drawn in the middle of the bottom panel
//   6  the top left corner: the resources' panel takes its size
//   7  behind the age's name; the age's panel takes its width
// The trial has the 2000 game's 1024x768 interface of each of its
// civilizations (interfac.drs 51120 + civilization: 51135 Aztecs, 51136
// Mayans), one picture with the map's area empty. Its bottom panel is 175
// rows, as HD's, and HD keeps its left part's and right part's places (the
// command buttons at x 37, the minimap 1366 - 1024 = 342 right of the 1024
// picture's), so the pieces are cut from it:
//   6  the resources' boxes, 392 by 25 (icons included: HD has them in the
//      frame, the trial's resico SLP is not drawn by HD)
//   0  a 120-pixel slice of the top bar (its pattern's period), its ends
//      cross-faded so the tiles join
//   1  the picture's left 325 columns of the bottom panel
//   2, 3  120-pixel slices of the parchment either side of the emblem, ends
//      cross-faded, each with a hotspot that puts its first column at
//      x = width(1) - 34 as HD's 34-pixel tile (so the first tile does not
//      cover the command panel)
//   4  the picture's right 391 columns, its left edge dithered into the tiles
//   5  the emblem (the civilization's picture on the parchment), its edges
//      dithered, its hotspot setting it at the parchment's own height
//   7  a box as the resources' ones (black, lit at the bottom and the right)
// Civilizations whose picture the trial lacks keep the stand-in. The top
// bar's buttons (btngame2x) and the Conquerors' logo (c_logo) are the
// trial's own with their frames in HD's order (REORDERED below).
//
// export async function convert(input): the demo's converter contract
// (docs/web-assets.md). Plain JS: runs in the browser and in Node.

import { readDrs } from "./drs.js";
import { readSlp } from "./terrain.js";

const PICTURE_BASE = 51120;      // + civilization id: the 1024x768 interface
const CIVILIZATIONS = 31;        // game_b1 .. game_b31
const BOTTOM = 175;              // the bottom panel's rows (768 - 593)
const TOP = 25;                  // the top bar's rows
const LEFT_WIDTH = 325;          // HD's piece 1
const RIGHT_WIDTH = 391;         // HD's piece 4
const HD_MIDDLE = 34;            // HD's tile: where the first tile starts
const TILE = 120;                // the bar's pattern's period
const FADE = 8;                  // columns cross-faded at a tile's end
const PARCHMENT_TOP = 13;        // the bottom panel's border's rows

// HD's pictures the trial has under another number with its frames in
// another order: [trial SLP, the trial's frame for each of HD's frames
// (null: an empty 1x1 frame)].
//   btngame2x: the top bar's buttons, an up and a down frame each, HD's
//     order menu, chat, technology tree, diplomacy, objectives, the
//     objectives' flashing pair (gamescreen.cpp: frames 0, 2, 4, 6, 8, 10);
//     the trial's 50754 has objectives, chat, technology tree, diplomacy,
//     menu, the menu lit. The flashing pair is the scroll down then up.
//   c_logo: the Conquerors' logo drawn at the object panel's right (frame
//     1), the trial's 53207 in the same three widths.
const REORDERED = {
  btngame2x: [50754, [8, 9, 2, 3, 4, 5, 6, 7, 0, 1, 1, 0, null, 12]],
  c_logo: [53207, [0, 1, 2]],
};

function findInput(input, lowerPath) {
  for (const [k, v] of input) if (k.toLowerCase() === lowerPath) return v;
  return null;
}

// A JASC-PAL palette as 256 0xRRGGBB.
function readPalette(bytes) {
  const lines = new TextDecoder("latin1").decode(bytes).split(/\r?\n/);
  if (lines[0].trim() !== "JASC-PAL") throw new Error("interface: not a JASC palette");
  const colors = new Uint32Array(256);
  for (let i = 0; i < 256 && 3 + i < lines.length; i++) {
    const [r, g, b] = lines[3 + i].trim().split(/\s+/).map(Number);
    colors[i] = ((r & 255) << 16) | ((g & 255) << 8) | (b & 255);
  }
  return colors;
}

// A picture: width, height, and 0xAARRGGBB pixels (0 where nothing is drawn).
function picture(width, height) {
  return { width, height, pixels: new Uint32Array(width * height) };
}

function fromSlpFrame(frame, palette) {
  const out = picture(frame.width, frame.height);
  for (let i = 0; i < frame.pixels.length; i++) {
    const index = frame.pixels[i];
    if (index >= 0) out.pixels[i] = (0xff000000 | palette[index]) >>> 0;
  }
  return out;
}

function crop(source, x0, y0, width, height) {
  const out = picture(width, height);
  for (let y = 0; y < height; y++)
    for (let x = 0; x < width; x++) {
      const sx = x0 + x, sy = y0 + y;
      if (sx >= 0 && sy >= 0 && sx < source.width && sy < source.height)
        out.pixels[y * width + x] = source.pixels[sy * source.width + sx];
    }
  return out;
}

function mix(a, b, t) {
  if (!a) return b;
  if (!b) return a;
  let out = 0xff000000;
  for (const shift of [16, 8, 0]) {
    const ca = (a >>> shift) & 255, cb = (b >>> shift) & 255;
    out |= Math.round(ca + (cb - ca) * t) << shift;
  }
  return out >>> 0;
}

// A slice of `width` columns from x0 whose last FADE columns fade into the
// columns just left of x0, so that copies laid side by side join.
function tile(source, x0, y0, width, height) {
  const out = crop(source, x0, y0, width, height);
  for (let y = 0; y < height; y++)
    for (let i = 0; i < FADE; i++) {
      const x = width - FADE + i;
      const t = (i + 1) / (FADE + 1);
      const here = source.pixels[(y0 + y) * source.width + x0 + x];
      const before = source.pixels[(y0 + y) * source.width + x0 - FADE + i];
      out.pixels[y * width + x] = mix(here, before, t);
    }
  return out;
}

// The parchment's colour, the mean of each channel over rows y0.. of the
// given columns of a picture.
function meanColor(p, x0, x1, y0) {
  const sum = [0, 0, 0];
  let n = 0;
  for (let y = y0; y < p.height; y++)
    for (let x = x0; x < x1; x++) {
      const v = p.pixels[y * p.width + x];
      if (!v) continue;
      sum[0] += (v >>> 16) & 255; sum[1] += (v >>> 8) & 255; sum[2] += v & 255;
      n++;
    }
  return n ? sum.map((c) => c / n) : [128, 128, 128];
}

// Evens out the parchment's light across a piece (rows y0..): each column
// scaled to the colour `target`, so pieces laid side by side show no bands.
function evenColumns(p, y0, target) {
  for (let x = 0; x < p.width; x++) {
    const mean = meanColor(p, x, x + 1, y0);
    const gain = mean.map((m, k) => (m > 0 ? target[k] / m : 1));
    for (let y = y0; y < p.height; y++) {
      const v = p.pixels[y * p.width + x];
      if (!v) continue;
      let out = v & 0xff000000;
      [16, 8, 0].forEach((shift, k) => {
        out |= Math.min(255, Math.round(((v >>> shift) & 255) * gain[k])) << shift;
      });
      p.pixels[y * p.width + x] = out >>> 0;
    }
  }
  return p;
}

// A fixed pseudo-random value in 0..1 for a pixel.
function noise(x, y) {
  let h = (x * 374761393 + y * 668265263) | 0;
  h = Math.imul(h ^ (h >>> 13), 1274126177);
  return ((h ^ (h >>> 16)) >>> 0) / 4294967296;
}

// Leaves pixels within `band` of the given edges out, more of them nearer
// the edge: what is drawn under shows through, so the piece's edge does
// not show as a line.
function dither(p, band, edges) {
  for (let y = 0; y < p.height; y++)
    for (let x = 0; x < p.width; x++) {
      let d = band;
      if (edges.left) d = Math.min(d, x);
      if (edges.right) d = Math.min(d, p.width - 1 - x);
      if (edges.top) d = Math.min(d, y);
      if (d < band && noise(x, y) >= (d + 0.5) / band) p.pixels[y * p.width + x] = 0;
    }
  return p;
}

// The box behind the age's name, as the resources' boxes are drawn: black,
// a light line at its right and its bottom; drawn at y 1, its first 3 rows
// left clear so that it lines up with the resources' boxes (rows 4 to 21).
function ageBox(source) {
  const width = 165, height = 21;
  const out = picture(width, height);
  const light = source.pixels[21 * source.width + 50] || 0xffddd9a6;
  for (let y = 3; y < height; y++)
    for (let x = 0; x < width; x++)
      out.pixels[y * width + x] = y === height - 1 || x === width - 1 ? light : 0xff000000;
  return out;
}

// HD's frame from the 1024x768 picture: [picture, hotspot x, hotspot y] by frame.
function gameFrame(source) {
  const bottom = source.height - BOTTOM;
  const right = source.width - RIGHT_WIDTH;
  // The parchment's plain parts either side of the emblem, and the emblem.
  // Below its border (13 rows) the parchment's light is evened out to its
  // mean between its dark edges, in the tiles and the emblem alike.
  const parchment = bottom + PARCHMENT_TOP;
  const target = meanColor(source, 292, 664, parchment);
  const middle = evenColumns(tile(source, 300, bottom, TILE, BOTTOM), PARCHMENT_TOP, target);
  const fourth = evenColumns(tile(source, 540, bottom, TILE, BOTTOM), PARCHMENT_TOP, target);
  const emblemTop = bottom + 19;
  const emblem = dither(evenColumns(crop(source, 404, emblemTop, 152, source.height - emblemTop), 0, target), 12,
                        { left: true, right: true, top: true });
  const panelRight = dither(crop(source, right, bottom, RIGHT_WIDTH, BOTTOM), 12, { left: true });
  const tileHotspot = -(TILE - HD_MIDDLE);
  return [
    [tile(source, 500, 0, TILE, TOP), 0, 0],
    [crop(source, 0, bottom, LEFT_WIDTH, BOTTOM), 0, 0],
    [middle, tileHotspot, 0],
    [fourth, tileHotspot, 0],
    [panelRight, 0, 0],
    // Drawn centred in the panel: the hotspot lowers it to its rows.
    [emblem, 0, BOTTOM - Math.floor(BOTTOM / 2) - Math.floor(emblem.height / 2) - (emblemTop - bottom)],
    [crop(source, 0, 0, 392, TOP), 0, 0],
    [ageBox(source), 0, 0],
  ];
}

// A 32-bit SLP (version 2.0N, frames' properties 7) of [picture, hx, hy]
// frames: each row's clear ends in its outline, clear runs inside skipped,
// drawn runs as colour lists (4 bytes a pixel, 0xAARRGGBB little-endian).
// A picture made wider: its left and right quarters as they are (the
// corners keep their shape), the middle stretched (linear between columns).
function widened(source, width) {
  const out = picture(width, source.height);
  const side = source.width >> 2, middle = source.width - 2 * side, wide = width - 2 * side;
  for (let x = 0; x < width; x++) {
    let fx;
    if (x < side) fx = x;
    else if (x >= width - side) fx = source.width - (width - x);
    else fx = side + (x - side + 0.5) * middle / wide - 0.5;
    const x0 = Math.floor(fx), x1 = Math.min(source.width - 1, x0 + 1), t = fx - x0;
    for (let y = 0; y < source.height; y++) {
      const a = source.pixels[y * source.width + x0], b = source.pixels[y * source.width + x1];
      const mixed = (c) => Math.round(((a >>> c) & 255) * (1 - t) + ((b >>> c) & 255) * t);
      out.pixels[y * width + x] = (0xff000000 | (mixed(16) << 16) | (mixed(8) << 8) | mixed(0)) >>> 0;
    }
  }
  return out;
}

// Darkens a box of a picture to `keep` of its light, over 10 pixels at its edges.
function shaded(p, x0, y0, x1, y1, keep) {
  for (let y = y0; y < y1; y++) {
    for (let x = x0; x < x1; x++) {
      const edge = Math.min(x - x0, x1 - 1 - x, y - y0, y1 - 1 - y, 10) / 10;
      const k = 1 - (1 - keep) * edge;
      const v = p.pixels[y * p.width + x];
      p.pixels[y * p.width + x] = (0xff000000 | (Math.round(((v >>> 16) & 255) * k) << 16) |
                                   (Math.round(((v >>> 8) & 255) * k) << 8) | Math.round((v & 255) * k)) >>> 0;
    }
  }
}

function encodeSlp32(frames) {
  const parts = [];
  let size = 32 + 32 * frames.length;
  const infos = [];
  for (const [p, hx, hy] of frames) {
    const outline = [];
    const rows = [];
    for (let y = 0; y < p.height; y++) {
      const row = p.pixels.subarray(y * p.width, (y + 1) * p.width);
      let left = 0;
      while (left < p.width && !row[left]) left++;
      if (left === p.width) {
        outline.push(-32768, -32768);
        rows.push(Uint8Array.of(0x0f));
        continue;
      }
      let last = p.width - 1;
      while (!row[last]) last--;
      outline.push(left, p.width - 1 - last);
      const bytes = [];
      let x = left;
      while (x <= last) {
        let end = x;
        const clear = !row[x];
        while (end <= last && !row[end] === clear) end++;
        for (let n = end - x; n > 0;) {
          const step = Math.min(n, 63);
          bytes.push((step << 2) | (clear ? 1 : 0));
          if (!clear)
            for (let i = 0; i < step; i++) {
              const v = row[end - n + i];
              bytes.push(v & 255, (v >>> 8) & 255, (v >>> 16) & 255, v >>> 24);
            }
          n -= step;
        }
        x = end;
      }
      bytes.push(0x0f);
      rows.push(Uint8Array.from(bytes));
    }
    const outlineAt = size;
    const outlineBytes = new Uint8Array(4 * p.height);
    const ov = new DataView(outlineBytes.buffer);
    for (let i = 0; i < outline.length; i++) ov.setInt16(2 * i, outline[i], true);
    size += outlineBytes.length;
    const tableAt = size;
    const table = new Uint8Array(4 * p.height);
    const tv = new DataView(table.buffer);
    let offset = tableAt + table.length;
    rows.forEach((row, y) => { tv.setUint32(4 * y, offset, true); offset += row.length; });
    size = offset;
    const pad = (4 - (size % 4)) % 4;
    size += pad;
    parts.push(outlineBytes, table, ...rows, new Uint8Array(pad));
    infos.push([tableAt, outlineAt, 0, 7, p.width, p.height, hx, hy]);
  }
  const out = new Uint8Array(size);
  const view = new DataView(out.buffer);
  out.set(new TextEncoder().encode("2.0N"), 0);
  view.setInt32(4, frames.length, true);
  out.set(new TextEncoder().encode("Converted from the trial"), 8);
  infos.forEach((info, i) => info.forEach((v, k) => view.setInt32(32 + 32 * i + 4 * k, v, true)));
  let at = 32 + 32 * frames.length;
  for (const part of parts) { out.set(part, at); at += part.length; }
  return out;
}

export async function convert(input) {
  const out = new Map();
  const drs = findInput(input, "data/interfac.drs");
  if (!drs) return out;
  const files = new Map();
  for (const { type, id, data } of readDrs(drs)) files.set(`${id}.${type}`, data);
  const paletteBytes = files.get("50500.bina");
  if (!paletteBytes) return out;
  const palette = readPalette(paletteBytes);
  for (let civilization = 1; civilization <= CIVILIZATIONS; civilization++) {
    const bytes = files.get(`${PICTURE_BASE + civilization}.slp`);
    if (!bytes) continue;
    const frame = readSlp(bytes)[0];
    if (!frame || frame.width !== 1024 || frame.height !== 768) continue;
    out.set(`_common/slp/game_b${civilization}.slp`, encodeSlp32(gameFrame(fromSlpFrame(frame, palette))));
  }
  // The menus' screens (scr2: saved games, a game's end; scr3: the game
  // setup, the campaign list): the trial's plain 1024x768 parchment
  // (picture 50101, palette 50532), widened to HD's 1366x768. The trial's
  // own setup picture (50104) has a sheet and a button box drawn where its
  // 800x600 layout puts them, not where HD's does, so the plain one serves
  // both.
  const parchment = files.get("50101.slp"), parchmentPalette = files.get("50532.bina");
  if (parchment && parchmentPalette) {
    const frame = readSlp(parchment)[0];
    if (frame && frame.width === 1024 && frame.height === 768) {
      const wide = widened(fromSlpFrame(frame, readPalette(parchmentPalette)), 1366);
      out.set("_common/slp/scr2.slp", encodeSlp32([[wide, 0, 0]]));
      // The setup screen's help text is light, at the foot of its right
      // half: a darker panel behind it, soft at its edges.
      shaded(wide, 655, 626, 1144, 722, 0.42);
      out.set("_common/slp/scr3_32.slp", encodeSlp32([[wide, 0, 0]]));
    }
  }
  for (const [name, [number, order]] of Object.entries(REORDERED)) {
    const bytes = files.get(`${number}.slp`);
    if (!bytes) continue;
    const frames = readSlp(bytes).map((f) => fromSlpFrame(f, palette));
    if (order.some((i) => i !== null && !frames[i])) continue;
    out.set(`_common/slp/${name}.slp`,
            encodeSlp32(order.map((i) => [i === null ? picture(1, 1) : frames[i], 0, 0])));
  }
  // The menus' small buttons (btnmain: a list's arrow, a check box and its
  // mark, the scroll bars' ends): the trial's own picture 52064, which has
  // HD's seventeen frames at HD's sizes, as it is.
  const buttons = files.get("52064.slp");
  if (buttons) out.set("_common/slp/btnmain.slp", buttons);
  return out;
}

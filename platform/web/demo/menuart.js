// The Conquerors trial's main menu (interfac.drs: the town street, picture
// 50189 with palette 50589) to HD's main menu layout
// (_common/textures/ui/main-menu/default: background.jpg, main-menu.json and
// each button's pictures), so the game's own main menu, and the page's
// front screen (front.js), show the trial's art.
//
// Picture 50189: frame 0 the 800x600 street with every sign drawn; then per
// sign its normal picture and its highlighted and pressed ones. The trial's
// executable places them; the places below were found by matching each
// sign's normal picture against frame 0 (the exit arrow by eye). The 800x600
// picture is scaled by 1.28 to 1024x768 and centred in HD's 1366x768, the
// sides filled with the street's own edges, mirrored and darkened.
//
// The buttons kept are the ones that work in the demo; the other signs stay
// drawn in the picture, not clickable. Their texts are HD's (9500 Single
// Player, ...), on each sign's board.

import { readDrs } from "./drs.js";
import { readSlp } from "./terrain.js";
import { encodePng } from "./png.js";

const OUT = "_common/textures/ui/main-menu/default/";
const SCALE = 1.28, LEFT = 171, WIDTH = 1366, HEIGHT = 768;

// name, the sign's normal frame (its highlighted one is the next, pressed
// the one after), where the normal frame sits in the 800x600 picture, the
// board's height (for the text) at the top of the highlighted frame, the
// texts. The page's front screen reads the same list (SIGNS).
export const SIGNS = [
  { name: "single-player", frame: 10, x: 313, y: 14, board: 26, text: 9500, rollover: 31000 },
  { name: "history", frame: 30, x: 107, y: 168, board: 22, text: 9505, rollover: 31005, off: true },
  { name: "options", frame: 34, x: 104, y: 352, board: 22, text: 9506, rollover: 31006 },
  { name: "tutorial", frame: 22, x: 0, y: 9, board: 26, text: 9503, rollover: 31003, off: true },
  { name: "multi-player", frame: 14, x: 267, y: 221, board: 22, text: 9501, rollover: 31001, off: true },
  // The map sign: "Your own game" (the Workshop button's slot, which the
  // page takes over: platform/web/demolimits.cpp, demo/source.js).
  { name: "mod-manager", frame: 26, x: 200, y: 277, board: 18, text: "DEMO_OWN_GAME", rollover: "DEMO_OWN_GAME_ROLLOVER" },
  { name: "exit", frame: 46, x: 0, y: 538, board: 0, text: 9509, rollover: 31009, off: true },
  // The banner: its highlighted frames hold the signs beside it too; only
  // the banner's own part is kept (crop: the normal frame's place in them).
  { name: "about", frame: 49, x: 107, y: 36, board: 0, text: "", rollover: 31008, crop: true },
];
// Buttons the game requires a definition of (MainMenuScreen) that the demo
// does not offer: a 1x1 spot off the screen, no text.
// Learn to Play needs HD's tutorial scenario and History its texts, which
// the trial does not have; multiplayer, the editor and Exit are not offered.
const HIDDEN = ["multi-player", "map-editor", "exit", "tutorial", "history"];

// The source code's sign, for a site that names where its source is
// (site.json's sourceUrl; the page opens it, demo/source.js). The trial's
// picture has a framed board low in the street with its own small board
// above for a text; the game's map editor button, which the demo does not
// offer, is put there: the board's inside (58x44 at 532,498 of the
// 1366x768 menu) painted over with a picture of our own, the marks of a
// piece of code, "</>", in blocks of three pixels as the menu's old art is.
const SOURCE_SIGN = { name: "map-editor", x: 524, y: 474, width: 76, height: 74, inner: { x: 8, y: 24, width: 58, height: 44 },
                      board: 16, text: "DEMO_SOURCE", rollover: "DEMO_SOURCE_ROLLOVER" };

// The sign's picture is a shape painted the way the menu's own signs are:
// in blocks of pixels, in a gilded ink that is lighter at the top and
// darker at the foot, with a dark edge under and to the right of it. The
// shape is the marks of a piece of code, "</>", or, with a picture given for
// the sign (make_site.py --source-icon: `icon`, its size and RGBA pixels),
// that picture's: where it is opaque, or, for a picture with no
// transparency, where it differs from its corner's colour; brought down to
// blocks of two pixels, a block on when half of it is.
function sourceShape(icon) {
  const { inner } = SOURCE_SIGN;
  const on = new Uint8Array(inner.width * inner.height);
  const set = (x, y) => { if (x >= 0 && y >= 0 && x < inner.width && y < inner.height) on[y * inner.width + x] = 1; };
  if (!icon) {
    const stroke = (x0, y0, x1, y1) => {
      const steps = Math.max(Math.abs(x1 - x0), Math.abs(y1 - y0));
      for (let i = 0; i <= steps; i++) {
        const x = Math.round(x0 + (x1 - x0) * i / steps), y = Math.round(y0 + (y1 - y0) * i / steps);
        for (let dy = -1; dy <= 1; dy++) for (let dx = -1; dx <= 1; dx++) set(x + dx, y + dy);
      }
    };
    stroke(22, 11, 11, 22); stroke(11, 22, 22, 33);       // <
    stroke(33, 9, 25, 35);                                // /
    stroke(36, 11, 47, 22); stroke(47, 22, 36, 33);       // >
    return on;
  }
  let clear = false;
  for (let i = 3; i < icon.px.length; i += 4) if (icon.px[i] < 128) { clear = true; break; }
  const corner = [icon.px[0], icon.px[1], icon.px[2]];
  const solid = (x, y) => {
    const i = 4 * (y * icon.width + x);
    if (clear) return icon.px[i + 3] >= 128 ? 1 : 0;
    return Math.abs(icon.px[i] - corner[0]) + Math.abs(icon.px[i + 1] - corner[1]) + Math.abs(icon.px[i + 2] - corner[2]) > 96 ? 1 : 0;
  };
  const BLOCK = 2;
  const left = Math.floor((inner.width - icon.width) / 2), top = Math.floor((inner.height - icon.height) / 2);
  for (let by = 0; by < icon.height; by += BLOCK) {
    for (let bx = 0; bx < icon.width; bx += BLOCK) {
      let sum = 0, n = 0;
      for (let y = by; y < Math.min(icon.height, by + BLOCK); y++)
        for (let x = bx; x < Math.min(icon.width, bx + BLOCK); x++, n++) sum += solid(x, y);
      if (2 * sum >= n)
        for (let y = 0; y < BLOCK; y++) for (let x = 0; x < BLOCK; x++) set(left + bx + x, top + by + y);
    }
  }
  return on;
}

// A face of the sign: the board's inside in `panel`, the shape in `ink`
// (shaded down the board), its edge dark, all moved by `shift` (pressed).
function sourceFace(ink, panel, shift, icon) {
  const { width, height, inner } = SOURCE_SIGN;
  const px = new Uint8ClampedArray(width * height * 4);
  const dot = (x, y, c) => {
    if (x < 0 || y < 0 || x >= inner.width || y >= inner.height) return;
    const o = 4 * ((inner.y + y) * width + inner.x + x);
    px[o] = c[0]; px[o + 1] = c[1]; px[o + 2] = c[2]; px[o + 3] = 255;
  };
  for (let y = 0; y < inner.height; y++) for (let x = 0; x < inner.width; x++) dot(x, y, panel);
  const on = sourceShape(icon), edge = [2, 3, 8];
  const at = (x, y) => x >= 0 && y >= 0 && x < inner.width && y < inner.height && on[y * inner.width + x] === 1;
  for (let y = 0; y < inner.height; y++)
    for (let x = 0; x < inner.width; x++)
      if (at(x, y)) { dot(x + 1 + shift, y + 1 + shift, edge); dot(x + 2 + shift, y + 2 + shift, edge); }
  for (let y = 0; y < inner.height; y++) {
    const shade = 1.12 - 0.42 * y / inner.height;
    for (let x = 0; x < inner.width; x++)
      if (at(x, y)) dot(x + shift, y + shift, ink.map((c) => Math.min(255, Math.round(c * shade))));
  }
  return { width, height, px };
}

function findInput(input, lowerPath) {
  for (const [path, bytes] of input) if (path.toLowerCase() === lowerPath) return bytes;
  return null;
}

function readPalette(bytes) {
  const lines = new TextDecoder("latin1").decode(bytes).split(/\r?\n/);
  const out = [];
  for (let i = 3; i < 259; i++) out.push(lines[i].trim().split(/\s+/).map(Number));
  return out;
}

// An SLP frame to RGBA (transparent where it has no pixel).
function rgba(frame, palette) {
  const px = new Uint8ClampedArray(frame.width * frame.height * 4);
  for (let i = 0; i < frame.width * frame.height; i++) {
    const c = frame.pixels[i];
    if (c < 0) continue;
    const p = palette[c];
    px[4 * i] = p[0]; px[4 * i + 1] = p[1]; px[4 * i + 2] = p[2]; px[4 * i + 3] = 255;
  }
  return { width: frame.width, height: frame.height, px };
}

// Bilinear scaling, alpha-weighted so transparent edges do not darken.
function scaled(src, width, height) {
  const out = new Uint8ClampedArray(width * height * 4);
  const sx = src.width / width, sy = src.height / height;
  for (let y = 0; y < height; y++) {
    const fy = Math.max(0, (y + 0.5) * sy - 0.5), y0 = Math.floor(fy), y1 = Math.min(src.height - 1, y0 + 1), ty = fy - y0;
    for (let x = 0; x < width; x++) {
      const fx = Math.max(0, (x + 0.5) * sx - 0.5), x0 = Math.floor(fx), x1 = Math.min(src.width - 1, x0 + 1), tx = fx - x0;
      let r = 0, g = 0, b = 0, a = 0;
      for (const [xx, yy, w] of [[x0, y0, (1 - tx) * (1 - ty)], [x1, y0, tx * (1 - ty)], [x0, y1, (1 - tx) * ty], [x1, y1, tx * ty]]) {
        const i = 4 * (yy * src.width + xx), wa = w * src.px[i + 3] / 255;
        r += src.px[i] * wa; g += src.px[i + 1] * wa; b += src.px[i + 2] * wa; a += wa;
      }
      const o = 4 * (y * width + x);
      if (a > 0) { out[o] = r / a; out[o + 1] = g / a; out[o + 2] = b / a; out[o + 3] = 255 * a; }
    }
  }
  return { width, height, px: out };
}

// The picture centred in 1366x768; the sides a dark wash of its edge
// colours (each a running mean over 97 rows, so no streaks), fading out.
function background(street) {
  const big = scaled(street, 1024, 768);
  const edge = (column) => {
    const sums = [];
    for (let y = 0; y < 768; y++) {
      const c = [0, 0, 0];
      let n = 0;
      for (let yy = Math.max(0, y - 48); yy <= Math.min(767, y + 48); yy++, n++) {
        const i = 4 * (yy * 1024 + column);
        c[0] += big.px[i]; c[1] += big.px[i + 1]; c[2] += big.px[i + 2];
      }
      sums.push(c.map((v) => v / n));
    }
    return sums;
  };
  const left = edge(0), right = edge(1023);
  const out = new Uint8ClampedArray(WIDTH * HEIGHT * 4);
  for (let y = 0; y < HEIGHT; y++) {
    for (let x = 0; x < WIDTH; x++) {
      const o = 4 * (y * WIDTH + x), sx = x - LEFT;
      let c, shade = 1;
      if (sx < 0) { c = left[y]; shade = 0.3 * Math.pow(1 + sx / LEFT, 2); }
      else if (sx >= 1024) { c = right[y]; shade = 0.3 * Math.pow(1 - (sx - 1023) / LEFT, 2); }
      else { const i = 4 * (y * 1024 + sx); c = [big.px[i], big.px[i + 1], big.px[i + 2]]; }
      out[o] = 10 + c[0] * shade; out[o + 1] = 12 + c[1] * shade; out[o + 2] = 16 + c[2] * shade; out[o + 3] = 255;
    }
  }
  return { width: WIDTH, height: HEIGHT, px: out };
}

function cropped(src, x0, y0, width, height) {
  const px = new Uint8ClampedArray(width * height * 4);
  for (let y = 0; y < height; y++)
    px.set(src.px.subarray(4 * ((y0 + y) * src.width + x0), 4 * ((y0 + y) * src.width + x0 + width)), 4 * y * width);
  return { width, height, px };
}

const png = (image) => encodePng(image.width, image.height, 4, image.px);

export const TAKES_OPTIONS = true;

export async function convert(input, options = {}) {
  const out = new Map();
  const drs = findInput(input, "data/interfac.drs");
  if (!drs) return out;
  let picture = null, paletteBytes = null;
  for (const { type, id, data } of readDrs(drs)) {
    if (id === 50189 && type === "slp") picture = data;
    if (id === 50589 && type === "bina") paletteBytes = data;
  }
  if (!picture || !paletteBytes) return out;
  const palette = readPalette(paletteBytes);
  const frames = readSlp(picture);
  if (!frames[0] || frames[0].width !== 800 || frames[0].height !== 600) return out;
  out.set(OUT + "background.jpg", await png(background(rgba(frames[0], palette))));     // PNG bytes: the loader reads the format from them

  const buttons = [];
  for (const sign of SIGNS) {
    const normal = frames[sign.frame], hover = frames[sign.frame + 1], down = frames[sign.frame + 2];
    if (!normal || !hover || !down) continue;
    // The highlighted frame is drawn where the normal one is, less the
    // normal one's hotspot (each sign's few pixels of frame).
    const view = new DataView(picture.buffer, picture.byteOffset, picture.byteLength);
    const hotX = view.getInt32(32 + 32 * sign.frame + 24, true), hotY = view.getInt32(32 + 32 * sign.frame + 28, true);
    let litSource = rgba(hover, palette), downSource = rgba(down, palette);
    let x = Math.round(LEFT + (sign.x + hotX) * SCALE), y = Math.round((sign.y + hotY) * SCALE);
    if (sign.crop) {
      litSource = cropped(litSource, -hotX, -hotY, normal.width, normal.height);
      downSource = cropped(downSource, -hotX, -hotY, normal.width, normal.height);
      x = Math.round(LEFT + sign.x * SCALE);
      y = Math.round(sign.y * SCALE);
    }
    const w = Math.round(litSource.width * SCALE), h = Math.round(litSource.height * SCALE);
    const clear = { width: w, height: h, px: new Uint8ClampedArray(w * h * 4) };
    const lit = scaled(litSource, w, h), pressed = scaled(downSource, w, h);
    out.set(OUT + sign.name + "/up.png", await png(clear));
    out.set(OUT + sign.name + "/hover-up.png", await png(lit));
    out.set(OUT + sign.name + "/down.png", await png(pressed));
    out.set(OUT + sign.name + "/hover-down.png", await png(pressed));
    if (sign.off) continue;
    const board = Math.max(16, Math.round(sign.board * SCALE) - 4);
    buttons.push({
      Name: sign.name,
      ButtonRect: { x, y, width: w, height: h },
      TextRect: { x: x + 8, y: y + 3, width: w - 16, height: board },
      ImageFileName: "",
      MouseUpBorderImageFileName: sign.name + "\\up.png",
      MouseDownBorderImageFileName: sign.name + "\\down.png",
      MouseOverBorderImageFileName: sign.name + "\\hover-up.png",
      TextKey: sign.text,
      RolloverKey: sign.rollover,
    });
  }
  if (options.sourceSign) {
    const sign = SOURCE_SIGN, night = [8, 10, 18];
    const icon = options.sourceIcon || null, lit = icon ? [40, 46, 70] : [18, 22, 36];
    out.set(OUT + sign.name + "/up.png", await png(sourceFace([222, 208, 172], night, 0, icon)));
    out.set(OUT + sign.name + "/hover-up.png", await png(sourceFace([246, 206, 112], lit, 0, icon)));
    out.set(OUT + sign.name + "/down.png", await png(sourceFace([246, 206, 112], lit, 1, icon)));
    out.set(OUT + sign.name + "/hover-down.png", await png(sourceFace([246, 206, 112], lit, 1, icon)));
    buttons.push({
      Name: sign.name,
      ButtonRect: { x: sign.x, y: sign.y, width: sign.width, height: sign.height },
      TextRect: { x: sign.x + 2, y: sign.y + 1, width: sign.width - 4, height: sign.board },
      ImageFileName: "",
      MouseUpBorderImageFileName: sign.name + "\\up.png",
      MouseDownBorderImageFileName: sign.name + "\\down.png",
      MouseOverBorderImageFileName: sign.name + "\\hover-up.png",
      TextKey: sign.text,
      RolloverKey: sign.rollover,
    });
  }
  for (const name of HIDDEN) {
    if (options.sourceSign && name === SOURCE_SIGN.name) continue;
    const dot = { width: 1, height: 1, px: new Uint8ClampedArray(4) };
    for (const state of ["up", "hover-up", "down", "hover-down"])
      if (!out.has(OUT + name + "/" + state + ".png")) out.set(OUT + name + "/" + state + ".png", await png(dot));
    buttons.push({
      Name: name,
      ButtonRect: { x: -40, y: -40, width: 1, height: 1 },
      TextRect: { x: -40, y: -40, width: 1, height: 1 },
      ImageFileName: "",
      MouseUpBorderImageFileName: name + "\\up.png",
      MouseDownBorderImageFileName: name + "\\down.png",
      MouseOverBorderImageFileName: name + "\\hover-up.png",
      TextKey: "",
      RolloverKey: "",
    });
  }
  // The campaign screen's background: the trial's own (picture 53014,
  // palette 53016), placed as the main menu's; the layout is the
  // stand-ins' (tools/demo/make_standins.py).
  let campaign = null, campaignPalette = null;
  for (const { type, id, data } of readDrs(drs)) {
    if (id === 53014 && type === "slp") campaign = data;
    if (id === 53016 && type === "bina") campaignPalette = data;
  }
  const campaignFrame = campaign && campaignPalette ? readSlp(campaign)[0] : null;
  if (campaignFrame && campaignFrame.width === 800 && campaignFrame.height === 600)
    out.set("_common/textures/ui/campaign-menu/background.jpg",
            await png(background(rgba(campaignFrame, readPalette(campaignPalette)))));

  const layout = { MainMenu: { BackgroundImageName: "background.jpg", DlcBannerPositions: [], PrimaryButtons: buttons } };
  out.set(OUT + "main-menu.json", new TextEncoder().encode(JSON.stringify(layout, null, 1)));
  return out;
}

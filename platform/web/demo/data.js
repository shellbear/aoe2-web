// Demo converter: the trial's DRS archives and loose data files to the
// paths HD 5.8 reads under resources/ (docs/web-assets.md).
//
//   Data/graphics.drs      -> _common/drs/graphics/<id>.slp
//   Data/interfac.drs      -> _common/drs/interface/<id>.<slp|wav|bina>
//   Data/sounds_x1.drs     -> _common/drs/sounds/<id>.wav
//   Data/gamedata_x1.drs   -> _common/drs/gamedata_x1/<name> (random_map.def,
//                             Yucatan.rms, the AI's .per files), names read
//                             from the trial's executable
//   Data/empires2_x1.dat   -> _common/dat/empires2_x1_p1.dat (HD reads it
//                             unchanged on data set 0)
//   Data/blendomatic.dat   -> _common/dat/blendomatic_x1.dat
//   Data/<support>.dat     -> _common/dat/<same name>
//   *.TTF                  -> _common/fonts/<lower case>.ttf
//   graphics.drs forests   -> _common/slp/f<oak|pal|pin|sno>_nn.slp (below)
//
// Terrain.drs is terrain.js's (it becomes textures), the language DLLs are
// strings.js's.
//
//   import { convert } from "./data.js";
//   const out = await convert(input);   // Map: resources path -> Uint8Array

import { readDrs } from "./drs.js";

const DRS_FOLDERS = {
  "data/graphics.drs": "_common/drs/graphics",
  "data/interfac.drs": "_common/drs/interface",
  "data/sounds_x1.drs": "_common/drs/sounds",
};

const DAT_FILES = {
  "data/empires2_x1.dat": "empires2_x1_p1.dat",
  "data/blendomatic.dat": "blendomatic_x1.dat",
  "data/blkedge.dat": "BlkEdge.Dat",
  "data/filtermaps.dat": "FilterMaps.dat",
  "data/lightmaps.dat": "lightMaps.dat",
  "data/loqmaps.dat": "LoQMaps.dat",
  "data/patternmasks.dat": "PatternMasks.dat",
  "data/shadow.col": "shadow.col",
  "data/stemplet.dat": "STemplet.dat",
  "data/tileedge.dat": "TileEdge.Dat",
  "data/view_icm.dat": "view_icm.dat",
};

// The forests' trees. HD reads a graphic's file name from _common/slp before
// its SLP number (TShape's constructor), and HD ships these four there,
// recoloured with its own palettes; the trial has the 2000 game's own of
// the same frames under the numbers the data file gives (FOAK_NN 4652,
// FPAL_NN 4653, FPIN_NN 4654, FSNO_NN 4731). Each name gets the first of
// its list the trial has, so the stand-ins' plain trees are never drawn:
// the trial has oak and palm forests but no pine or snowy pine, which
// take its oaks.
const FOREST_PICTURES = {
  "foak_nn": [4652],
  "fpal_nn": [4653],
  "fpin_nn": [4654, 4652],
  "fsno_nn": [4731, 4654, 4652],
};

// gamedata_x1.drs's text files carry ids only. The executable names them:
// the AI scripts through calls that register (name, id, "bina"), the maps
// through a switch that copies a map's file name and its id. The map types'
// definitions file is id 54000 in every version of the game.
const KNOWN_NAMES = { 54000: "random_map.def" };

function u32(b, o) { return (b[o] | (b[o + 1] << 8) | (b[o + 2] << 16) | (b[o + 3] << 24)) >>> 0; }

// A PE image's mapping from a virtual address to its file offset (-1 when
// outside every section), or null when exe is not a PE image.
function peSections(exe) {
  const pe = u32(exe, 0x3c);
  if (exe[pe] !== 0x50 || exe[pe + 1] !== 0x45) return null;
  const count = exe[pe + 6] | (exe[pe + 7] << 8);
  const optSize = exe[pe + 20] | (exe[pe + 21] << 8);
  const base = u32(exe, pe + 24 + 28);
  const sections = [];
  for (let i = 0; i < count; i++) {
    const s = pe + 24 + optSize + 40 * i;
    sections.push({ va: base + u32(exe, s + 12), size: u32(exe, s + 16), raw: u32(exe, s + 20) });
  }
  return (va) => {
    for (const s of sections) if (va >= s.va && va < s.va + s.size) return va - s.va + s.raw;
    return -1;
  };
}

function cString(exe, at) {
  if (at < 0) return null;
  let e = at;
  while (e < exe.length && exe[e] !== 0) e++;
  const s = String.fromCharCode(...exe.subarray(at, e));
  return /^[\x20-\x7e]+$/.test(s) ? s : null;
}

// {id: file name} for the gamedata DRS's text files, read from the trial's
// executable.
export function gamedataNames(exe) {
  const names = { ...KNOWN_NAMES };
  const toOffset = exe && peSections(exe);
  if (!toOffset) return names;
  const n = exe.length;
  for (let i = 0; i + 26 < n; i++) {
    // push name; push id; push "bina" (68 n32 68 id32 68 'a' 'n' 'i' 'b').
    if (exe[i] === 0x68 && exe[i + 5] === 0x68 && exe[i + 10] === 0x68 && exe[i + 11] === 0x61
        && exe[i + 12] === 0x6e && exe[i + 13] === 0x69 && exe[i + 14] === 0x62) {
      const name = cString(exe, toOffset(u32(exe, i + 1)));
      if (name) names[u32(exe, i + 6)] = name.replace(/^.*\\/, "");
    }
    // mov edi, name; or ecx, -1; xor eax, eax; lea edx, [esp+x]; repne scasb;
    // not ecx; sub edi, ecx; mov ebp, id
    if (exe[i] === 0xbf && exe[i + 5] === 0x83 && exe[i + 6] === 0xc9 && exe[i + 7] === 0xff
        && exe[i + 8] === 0x33 && exe[i + 9] === 0xc0 && exe[i + 10] === 0x8d && exe[i + 11] === 0x54
        && exe[i + 12] === 0x24 && exe[i + 14] === 0xf2 && exe[i + 15] === 0xae && exe[i + 16] === 0xf7
        && exe[i + 17] === 0xd1 && exe[i + 18] === 0x2b && exe[i + 19] === 0xf9 && exe[i + 20] === 0xbd) {
      const name = cString(exe, toOffset(u32(exe, i + 1)));
      if (name && /\.rms$/i.test(name)) names[u32(exe, i + 21)] = name;
    }
  }
  return names;
}

function findInput(input, lowerPath) {
  for (const [k, v] of input) if (k.toLowerCase() === lowerPath) return v;
  return null;
}

export async function convert(input) {
  const out = new Map();
  const warnings = [];

  for (const [from, folder] of Object.entries(DRS_FOLDERS)) {
    const bytes = findInput(input, from);
    if (!bytes) { warnings.push("no " + from); continue; }
    for (const { type, id, data } of readDrs(bytes)) out.set(`${folder}/${id}.${type}`, data.slice());
  }

  for (const [name, numbers] of Object.entries(FOREST_PICTURES)) {
    const number = numbers.find((n) => out.has(`_common/drs/graphics/${n}.slp`));
    if (number !== undefined) out.set(`_common/slp/${name}.slp`, out.get(`_common/drs/graphics/${number}.slp`));
    else warnings.push("no forest picture for " + name);
  }

  const gamedata = findInput(input, "data/gamedata_x1.drs");
  if (gamedata) {
    let exe = null;
    for (const [k, v] of input) if (/^[^/]*\.exe$/i.test(k) && /^age2/i.test(k)) exe = v;
    const names = gamedataNames(exe);
    for (const { type, id, data } of readDrs(gamedata)) {
      let name = type === "bina" ? names[id] : null;
      if (!name) {
        name = `${id}.${type}`;
        if (type === "bina") warnings.push("gamedata_x1.drs: no name for " + id);
      }
      out.set("_common/drs/gamedata_x1/" + name, data.slice());
    }
  } else {
    warnings.push("no data/gamedata_x1.drs");
  }

  for (const [from, name] of Object.entries(DAT_FILES)) {
    const bytes = findInput(input, from);
    if (bytes) out.set("_common/dat/" + name, bytes);
    else warnings.push("no " + from);
  }

  for (const [k, v] of input) {
    if (/^[^/]+\.ttf$/i.test(k)) out.set("_common/fonts/" + k.toLowerCase(), v);
  }

  if (warnings.length && typeof console !== "undefined") console.warn("data.js: " + warnings.join("; "));
  return out;
}

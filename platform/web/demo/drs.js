// Reads an Ensemble Studios DRS archive (graphics.drs, interfac.drs, ...).
//
// Layout: a 0x38-byte text header (copyright, version "1.00", "tribe"),
// then the number of tables and the offset of the first file; each table is
// {type: 4 bytes reversed ("anib" = "bina", " pls" = "slp "), its entries'
// offset, their count}, and each entry {id, offset, size}, all
// little-endian 32-bit.
//
//   import { readDrs } from "./drs.js";
//   for (const { type, id, data } of readDrs(bytes)) ...   // type "slp", "wav", "bina"

function i32(b, o) { return b[o] | (b[o + 1] << 8) | (b[o + 2] << 16) | (b[o + 3] << 24); }

export function readDrs(bytes) {
  if (bytes.length < 0x40) throw new Error("drs: file too short");
  const tables = i32(bytes, 0x38);
  const entries = [];
  for (let t = 0; t < tables; t++) {
    const at = 0x40 + 12 * t;
    let type = "";
    for (let i = 3; i >= 0; i--) type += String.fromCharCode(bytes[at + i]);
    type = type.trim();
    const listAt = i32(bytes, at + 4), count = i32(bytes, at + 8);
    for (let i = 0; i < count; i++) {
      const e = listAt + 12 * i;
      const id = i32(bytes, e), offset = i32(bytes, e + 4), size = i32(bytes, e + 8);
      if (offset < 0 || size < 0 || offset + size > bytes.length) throw new Error("drs: entry " + id + " lies past the file");
      entries.push({ type, id, data: bytes.subarray(offset, offset + size) });
    }
  }
  return entries;
}

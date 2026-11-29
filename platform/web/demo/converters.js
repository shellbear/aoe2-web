// The demo's converters, run in order over the unpacked trial installer
// (unpack.js) to make the resources tree the game reads. Each module exports
// `async convert(input)`: input is a Map from the installer's paths
// ("Data/graphics.drs", "language_x1.dll", "GEORGIA.TTF") to Uint8Array, the
// result a Map from resources-relative paths ("_common/drs/graphics/577.slp")
// to Uint8Array. A module not there yet is skipped; a later module's file
// replaces an earlier one's of the same path (ignoring case).
//
// Used by tools/demo/build_demo.mjs (Node) and the page (browser) alike:
//
//   import { unpack } from "./unpack.js";
//   import { convertAll } from "./converters.js";
//   const files = await convertAll(unpack(installerBytes));

// The converted demo's version: raised whenever a converter's output
// changes, so a browser holding an older conversion makes it again
// (source.js). 2: the main menu's and campaign screen's art (menuart.js);
// 3: the menus' parchment screens (interface.js); 4: the main menu's
// source code sign (menuart.js, for a site that names its source's address);
// 5: the sign painted as the menu's own are (shaded, with a dark edge);
// 6: our own sentence after the About dialog's notice (strings.js).
export const DEMO_VERSION = 7;

export const CONVERTERS = ["./data.js", "./strings.js", "./terrain.js", "./interface.js", "./menuart.js"];

// onLog(message) gets one line per converter (and per one skipped);
// options go to the converters that export TAKES_OPTIONS ({ sourceSign:
// true }: menuart.js); the others are called with the input alone (the
// strings' converter has a second argument of its own).
export async function convertAll(input, onLog = () => {}, options = {}) {
  const result = new Map();
  const byLower = new Map();
  for (const name of CONVERTERS) {
    let module;
    try {
      module = await import(new URL(name, import.meta.url).href);
    } catch (e) {
      // Only a module that is not there is skipped; one that fails to load is an error.
      if (/not found|cannot find|failed to fetch|404|ERR_MODULE_NOT_FOUND/i.test(String(e && (e.code || e.message)))) {
        onLog(`${name}: not there, skipped`);
        continue;
      }
      throw e;
    }
    if (typeof module.convert !== "function") { onLog(`${name}: no convert(), skipped`); continue; }
    const started = Date.now();
    const files = module.TAKES_OPTIONS ? await module.convert(input, options) : await module.convert(input);
    let replaced = 0;
    for (const [path, data] of files) {
      const key = path.toLowerCase();
      const old = byLower.get(key);
      if (old !== undefined) { result.delete(old); replaced++; }
      byLower.set(key, path);
      result.set(path, data);
    }
    onLog(`${name}: ${files.size} files${replaced ? `, ${replaced} replacing earlier ones` : ""}, ${Date.now() - started} ms`);
  }
  return result;
}

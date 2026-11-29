// Files fetched ahead of the game (docs/web-assets.md). The game reads each
// of its files the first time it needs it, with a synchronous request, one
// at a time: from a web host that is some 150 requests before the main menu
// can draw (a black page meanwhile), and a pause each time a game first
// shows a unit or plays a sound. A site's demo/preload.json (written by
// tools/demo/make_site.py from the lists next to this file) names what a
// start reads ("boot") and what a game then reads ("play"), in the order
// read. The page fetches the first list many files at a time, with a
// notice and a progress bar over the canvas, before the game's script runs;
// the second in the background once the game is up, while the player is in
// its menus. The bytes wait in Module.preloaded (platform/web/files.cpp),
// where the game's first read of a file finds them.
//
// With preload.json's "all": true (tools/pack.py full --fetch-all), the page
// then goes on to fetch every other file of the site behind the game, the
// units' pictures and sounds first: a game reads a unit's picture when it
// first draws it, and each such read waited for the server, a pause in the
// game. These are kept by the browser (blobs: Module.fetched gives the
// game their addresses), not in the page's memory. It is the whole of the
// site's game files for each visitor, some hundreds of megabytes: for a
// site of one's own.
//
// With preload.json's "game": true (tools/pack.py full --fetch-game), the
// game itself says what it will read: when a game begins, platform/web/
// prefetch.cpp walks the players' kinds of unit and building and gives
// Module.wantFiles the names of their pictures and sounds ("123.slp",
// "456.wav"); the page finds them among the site's files and fetches those,
// kept the same way. It is the part of the pack the civilizations of that
// game use, not all of it.
//
// No preload.json (every local run and replay): nothing is fetched ahead.

// How many at a time. A host that answers over HTTP/2 (most do) takes them
// all on one connection, so a start's 150 files wait for five rounds of
// answers, not twenty; an older host queues them six at a time by itself.
// A game's files are fetched as many at a time once the menu is up: a
// player who goes straight to a game needs them within seconds, and what
// has not come by then the game asks for itself, one file at a time, with
// the page stopped meanwhile (25 seconds, by one account, at six at a
// time). Until they have come, the page's status line says so and the
// setup screen's Start Game button waits (Module.gameFilesPending,
// platform/web/demolimits.cpp).
const BOOT_AT_ONCE = 32, PLAY_AT_ONCE = 32, REST_AT_ONCE = 6;
// What a game named for itself (prefetch.cpp): many small files, each some
// 200 ms of waiting on a web host whatever its size, so many at a time.
const GAME_AT_ONCE = 32;

function addressOf(Module, path) {
  return Module.dataSource ? Module.dataSource.url(path)
                           : 'resources/' + path.split('/').map(encodeURIComponent).join('/') +
                             (Module.resourcesVersion ? '?v=' + Module.resourcesVersion : '');
}

// Fetches the paths, `atOnce` at a time; tells `progress` the files and
// bytes done. A file that fails is left to the game's own request.
async function fetchAll(Module, paths, atOnce, progress) {
  let next = 0, done = 0, bytes = 0;
  async function worker() {
    while (next < paths.length) {
      const path = paths[next++];
      const key = path.toLowerCase();
      try {
        if (!Module.preloaded[key] && !(Module.loadedFiles || []).includes(path)) {
          const response = await fetch(addressOf(Module, path));
          if (response.ok) {
            const data = new Uint8Array(await response.arrayBuffer());
            // The game may have read it meanwhile, by its own request.
            if (!(Module.loadedFiles || []).includes(path))
              Module.preloaded[key] = data;
            bytes += data.length;
          }
        }
      } catch (error) { /* the game asks for it itself */ }
      done++;
      if (progress)
        progress(done, paths.length, bytes);
    }
  }
  await Promise.all(Array.from({ length: Math.min(atOnce, paths.length) }, worker));
  return bytes;
}

// Every file of the site not read or fetched yet, kept by the browser: the
// units' pictures and sounds first (what a game asks for as it goes), then
// the rest.
const REST_FIRST = ['_common/drs/graphics/', '_common/drs/gamedata_x2/', '_common/drs/sounds/', '_common/drs/interface/',
                    '_common/drs/gamedata_x1/', '_common/slp/', '_common/terrain/'];
let siteFiles = null;
async function filesOf(Module) {
  if (Module.dataSource)
    return Module.dataSource.files;
  if (!siteFiles) {
    try {
      siteFiles = (await (await fetch('files.json')).json()).files;
    } catch (error) {
      siteFiles = [];
    }
  }
  return siteFiles;
}

async function fetchRest(Module, write, from) {
  const files = await filesOf(Module);
  const rank = (path) => { const at = REST_FIRST.findIndex((start) => path.startsWith(start)); return at < 0 ? REST_FIRST.length : at; };
  const paths = files.map((f) => f[0]).sort((a, b) => rank(a.toLowerCase()) - rank(b.toLowerCase()));
  const got = await fetchKept(Module, paths);
  write('preload: everything else, ' + got.count + ' files, ' + (got.bytes / 1e6).toFixed(0) + ' MB, ready after ' +
        ((performance.now() - from) / 1000).toFixed(0) + ' s');
}

// The names a game gave (prefetch.cpp) found among the site's files: a
// picture or a sound of that name in any of the folders the game reads
// them from.
// In the game's order: what is on the map as it begins, then the rest of
// its players' kinds; the interface's sounds (a few MB, played by the game
// for what happens, not by a kind of unit) with the first.
async function fetchGame(Module, write, first, rest) {
  const from = performance.now();
  const byName = new Map();
  const sounds = [];
  for (const [path] of await filesOf(Module)) {
    const low = path.toLowerCase();
    if (!low.startsWith('_common/drs/'))
      continue;
    const name = low.substring(low.lastIndexOf('/') + 1);
    if (!byName.has(name))
      byName.set(name, []);
    byName.get(name).push(path);
    if (low.startsWith('_common/drs/interface/') && low.endsWith('.wav'))
      sounds.push(path);
  }
  const pathsOf = (names) => names.flatMap((n) => byName.get(n.toLowerCase()) || []);
  const onMap = await fetchKept(Module, pathsOf(first).concat(sounds), GAME_AT_ONCE);
  write('preload: what is on the map, ' + onMap.count + ' files, ' + (onMap.bytes / 1e6).toFixed(0) + ' MB, ready after ' +
        ((performance.now() - from) / 1000).toFixed(0) + ' s');
  const others = await fetchKept(Module, pathsOf(rest), GAME_AT_ONCE);
  write('preload: this game\'s ' + (first.length + rest.length) + ' names, ' + (onMap.count + others.count) + ' files fetched, ' +
        ((onMap.bytes + others.bytes) / 1e6).toFixed(0) + ' MB, ready after ' + ((performance.now() - from) / 1000).toFixed(0) + ' s');
}

// Fetches the paths not read, fetched ahead or kept yet, a few at a time,
// and keeps them (Module.fetched).
async function fetchKept(Module, all, atOnce) {
  const read = new Set((Module.loadedFiles || []).map((p) => p.toLowerCase()));
  Module.fetched = Module.fetched || {};
  const paths = all.filter((p) => { const key = p.toLowerCase(); return !read.has(key) && !Module.preloaded[key] && !Module.fetched[key]; });
  let next = 0, bytes = 0, count = 0;
  async function worker() {
    while (next < paths.length && !Module.webStopped) {
      const path = paths[next++], key = path.toLowerCase();
      try {
        if ((Module.loadedFiles || []).includes(path) || Module.fetched[key])
          continue;
        const response = await fetch(addressOf(Module, path));
        if (!response.ok)
          continue;
        const blob = await response.blob();
        if (!(Module.loadedFiles || []).includes(path)) {
          Module.fetched[key] = URL.createObjectURL(blob);
          bytes += blob.size;
          count++;
        }
      } catch (error) { /* the game asks for it itself */ }
    }
  }
  await Promise.all(Array.from({ length: atOnce || REST_AT_ONCE }, worker));
  return { count, bytes };
}

// What the site names to fetch ahead, or null. A source with its own files
// (the demo's, the player's) has only the paths it holds asked for.
async function lists(Module) {
  try {
    const response = await fetch('demo/preload.json', { cache: 'no-cache' });
    if (!response.ok)
      return null;
    const named = await response.json();
    const held = Module.dataSource ? new Set(Module.dataSource.files.map((f) => f[0].toLowerCase())) : null;
    const keep = (paths) => (paths || []).filter((p) => !held || held.has(p.toLowerCase()));
    return { boot: keep(named.boot), play: keep(named.play), all: !!named.all, game: !!named.game };
  } catch (error) {
    return null;
  }
}

// Before the game's script: the start's files, with the notice. Returns a
// function to call once the game runs, which fetches the rest behind it.
export async function preloadBoot(Module, write) {
  const named = await lists(Module);
  if (!named || !named.boot.length)
    return () => {};
  Module.preloaded = Module.preloaded || {};
  if (named.game)
    Module.wantFiles = (first, rest) => { Module.wantedNames = first.concat(rest); fetchGame(Module, write, first, rest); };
  const notice = document.getElementById('boot'), text = document.getElementById('boot-text');
  const bar = document.getElementById('boot-progress');
  notice.hidden = false;
  const started = performance.now();
  const bytes = await fetchAll(Module, named.boot, BOOT_AT_ONCE, (done, total, sofar) => {
    bar.value = done / total;
    text.textContent = 'Loading the game… ' + (sofar / 1e6).toFixed(0) + ' MB';
  });
  write('preload: ' + named.boot.length + ' files, ' + (bytes / 1e6).toFixed(1) + ' MB in ' +
        ((performance.now() - started) / 1000).toFixed(1) + ' s');
  // The game's start: its code compiled, then some seconds of its own
  // work with no frame of the page's in between. The notice stays, with a
  // bar that moves by itself (shell.html), until the start's last line has
  // been written (Module.gameReady, shell.html) and the game has painted
  // twice after it: the main menu, not the black frames of the start.
  bar.hidden = true;
  document.getElementById('boot-busy').hidden = false;
  text.textContent = 'Starting the game…';
  let frames = 0;
  const wait = () => {
    if (Module.webStopped || (Module.gameReady && Module.gamePainted && ++frames > 2))
      notice.hidden = true;
    else
      requestAnimationFrame(wait);
  };
  requestAnimationFrame(wait);
  return async () => {
    const from = performance.now();
    if (named.play.length) {
      const status = document.getElementById('status'), before = status.textContent;
      Module.gameFilesPending = true;
      const more = await fetchAll(Module, named.play, PLAY_AT_ONCE, (done, total, sofar) => {
        if (!Module.webStopped && status.className !== 'stopped')
          status.textContent = before + ' · getting a game\'s files ready, ' + Math.round(100 * done / total) + '%';
      });
      Module.gameFilesPending = false;
      if (!Module.webStopped && status.className !== 'stopped')
        status.textContent = before;
      write('preload: a game\'s ' + named.play.length + ' files, ' + (more / 1e6).toFixed(1) + ' MB, ready after ' +
            ((performance.now() - from) / 1000).toFixed(1) + ' s');
    }
    if (named.all)
      await fetchRest(Module, write, from);
  };
}

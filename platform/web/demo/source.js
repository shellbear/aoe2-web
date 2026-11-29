// Where the game's files come from, and the page's front screen
// (docs/web-assets.md). Imported by platform/web/shell.html, which calls
// choose() before the game's script runs.
//
// - The server's files (the default, and what every local run and replay
//   uses): the page starts the game at once and files.cpp fetches
//   files.json and resources/... as it always has.
// - With demo/site.json's "chooser": true (a hosted page), or a source
//   named (?source=demo, ?source=own):
//   The demo: the Conquerors trial's installer, downloaded from site.json's
//   "installerUrl" or picked or dropped, unpacked (unpack.js) and converted
//   (converters.js, each converter a module exporting convert(input)) in
//   the browser into IndexedDB, with a loading card (front.js) meanwhile;
//   the game reads those over the server's files (on a hosted page, the
//   stand-ins) and boots to its own main menu in the trial's art
//   (menuart.js), with the demo's limits on (Module.demoMode,
//   platform/web/demolimits.cpp).
//   Own game: the player's AoE2 HD folder, picked (the main menu's "Your
//   game" sign, the line under the game: the File System Access API's
//   picker, or <input webkitdirectory>) or dropped anywhere on the page,
//   copied into IndexedDB; the game then reads only those files and boots
//   to HD's own main menu.
//   The choice is kept: the next visit starts the same source at once;
//   ?source=own or ?source=demo starts a kept source by name.
//
// demo/site.json (a hosted page's, not in the repository): {"chooser": true,
// "installerUrl": the trial's download (its server must allow the page's
// origin, CORS), "buyUrl",
// "demoLaunch": launch settings over the demo's,
// "autoDemo": true, the demo is made from installerUrl as soon as the
// front screen opens, with nothing to choose,
// "eulaUrl": the trial's licence, linked from the page; with
// "installerHosted": true the notice says the site hosts the installer,
// "ownOnly": true, a page for the player's own game alone (the full game):
// no demo is offered or made, the card asks for the HD folder,
// "noCampaigns": true, the site's game files are without the campaigns'
// (a lean pack): the main menu's campaign button is hidden
// (Module.noCampaigns, platform/web/demolimits.cpp),
// "resources": the version of the site's resources, put in their
// addresses (?v=), so that a browser never takes one pack's kept files
// for another's,
// "sourceUrl": where the site's source code is: the demo's main menu gets
// a sign that opens it (menuart.js)};
// every key optional. tools/demo/make_site.py writes such a site: the
// trial's licence lets the installer be copied whole and unmodified, with
// its EULA, not for commercial purposes; never its files one by one.
//
// The game reads its files synchronously (files.cpp), so the stored files
// reach it as Module.dataSource: the list of [path, size] and, for each path,
// a URL: a blob: URL of the stored copy (a synchronous request can read
// one), or the server's resources/<path>.
//
// Only the page's own: nothing is sent anywhere. Plain JS, no dependencies.

import { withinLimits, fromQuery } from './menu.js';
import { createFront } from './front.js';

const DB_NAME = 'aoe2-sources';
// The demo's limits (docs/web-assets.md): Aztecs (15) and Mayans (16) on
// Yucatan (27), data set 0 (Original Game). The civilizations are kept to
// those two by menu.js's withinLimits; the map and the data set are fixed.
const DEMO_FIXED = { map: 27, dataSet: 0 };
// A file every HD resources folder has, to tell one from another folder.
const HD_MARK = '_common/dat/empires2_x1_p1.dat';

// --- IndexedDB ----------------------------------------------------------------------------------

// Stores: settings (key -> value: 'source' is the kept choice), own and demo
// ({key: path in lower case, path, blob}).
function openDb() {
  return new Promise((resolve, reject) => {
    const request = indexedDB.open(DB_NAME, 1);
    request.onupgradeneeded = () => {
      const db = request.result;
      db.createObjectStore('settings');
      db.createObjectStore('own', { keyPath: 'key' });
      db.createObjectStore('demo', { keyPath: 'key' });
    };
    request.onsuccess = () => resolve(request.result);
    request.onerror = () => reject(request.error);
  });
}

function done(transaction) {
  return new Promise((resolve, reject) => {
    transaction.oncomplete = () => resolve();
    transaction.onerror = transaction.onabort = () => reject(transaction.error || new Error('transaction aborted'));
  });
}

function asked(request) {
  return new Promise((resolve, reject) => {
    request.onsuccess = () => resolve(request.result);
    request.onerror = () => reject(request.error);
  });
}

async function getSetting(db, key) {
  return asked(db.transaction('settings').objectStore('settings').get(key));
}

async function setSetting(db, key, value) {
  const t = db.transaction('settings', 'readwrite');
  if (value === undefined)
    t.objectStore('settings').delete(key);
  else
    t.objectStore('settings').put(value, key);
  await done(t);
}

async function clearStore(db, name) {
  const t = db.transaction(name, 'readwrite');
  t.objectStore(name).clear();
  await done(t);
}

// Writes [{path, blob}] (blob: a File, a Blob, or a function giving one) in
// transactions of a few dozen files; progress(bytes written) after each.
async function storeFiles(db, name, files, progress) {
  await clearStore(db, name);
  let written = 0;
  for (let at = 0; at < files.length; at += 48) {
    const part = files.slice(at, at + 48);
    // The blobs first (a File System Access handle's file is read here),
    // then one transaction, which must not wait on anything else.
    const blobs = await Promise.all(part.map((f) => (typeof f.blob === 'function' ? f.blob() : f.blob)));
    const t = db.transaction(name, 'readwrite');
    const store = t.objectStore(name);
    part.forEach((f, i) => store.put({ key: f.path.toLowerCase(), path: f.path, blob: blobs[i] }));
    await done(t);
    written += blobs.reduce((sum, b) => sum + b.size, 0);
    progress(written, at + part.length);
  }
}

// --- collecting a folder ------------------------------------------------------------------------

// A dropped folder (DataTransferItem.webkitGetAsEntry()): [{path, blob()}].
async function walkEntry(entry, out) {
  if (entry.isFile) {
    out.push({ path: entry.fullPath.replace(/^\/+/, ''), blob: () => new Promise((ok, bad) => entry.file(ok, bad)) });
    return;
  }
  const reader = entry.createReader();
  for (;;) {
    const batch = await new Promise((ok, bad) => reader.readEntries(ok, bad));
    if (!batch.length)
      break;
    for (const child of batch)
      await walkEntry(child, out);
  }
}

// A folder from showDirectoryPicker(): [{path, blob()}].
async function walkHandle(handle, prefix, out) {
  for await (const [name, child] of handle.entries()) {
    const path = prefix + '/' + name;
    if (child.kind === 'file')
      out.push({ path, blob: () => child.getFile() });
    else
      await walkHandle(child, path, out);
  }
}

// The files under the picked folder's resources: the folder that holds
// _common (the most files agree on it), each path made relative to it. The
// player may pick the install folder, resources, or a folder above.
function resourcesOf(files) {
  const roots = new Map();
  for (const f of files) {
    const parts = f.path.split('/');
    const i = parts.findIndex((p) => p.toLowerCase() === '_common');
    if (i >= 0) {
      const root = parts.slice(0, i).join('/');
      roots.set(root, (roots.get(root) || 0) + 1);
    }
  }
  if (!roots.size)
    return [];
  const root = [...roots.entries()].sort((a, b) => b[1] - a[1])[0][0];
  const prefix = root ? root + '/' : '';
  return files.filter((f) => f.path.startsWith(prefix) && !/(^|\/)\.DS_Store$/.test(f.path))
    .map((f) => ({ path: f.path.slice(prefix.length), blob: f.blob, size: f.size }));
}

// --- the game's view of a source -----------------------------------------------------------------

// Module.dataSource for files.cpp: the server's list (when given) overlaid by
// the stored files, ignoring case, as tools/serve.py's GAME_OVERLAY does.
function makeDataSource(records, server, version) {
  const byKey = new Map();
  for (const [path, size] of server)
    byKey.set(path.toLowerCase(), { path, size });
  for (const r of records) {
    const before = byKey.get(r.key);
    byKey.set(r.key, { path: before ? before.path : r.path, size: r.blob.size, blob: r.blob });
  }
  const files = [...byKey.values()].map((e) => [e.path, e.size]).sort((a, b) => (a[0] < b[0] ? -1 : a[0] > b[0] ? 1 : 0));
  return {
    files,
    url(path) {
      const e = byKey.get(path.toLowerCase());
      if (e && e.blob) {
        if (!e.url)
          e.url = URL.createObjectURL(e.blob);
        return e.url;
      }
      return 'resources/' + path.split('/').map(encodeURIComponent).join('/') + (version ? '?v=' + version : '');
    },
  };
}

async function serverFiles() {
  try {
    const response = await fetch('files.json', { cache: 'no-cache' });
    return response.ok ? (await response.json()).files : [];
  } catch (error) {
    return [];
  }
}

// --- the demo ------------------------------------------------------------------------------------

// The trial's installer (bytes) to the demo's files: unpack.js gives a Map of
// the installer's own paths to bytes, converters.js's convertAll runs every
// converter over it into one Map of resources paths to bytes.
async function convertDemo(installer, config, say) {
  let unpacker;
  try {
    unpacker = await import('./unpack.js');
  } catch (error) {
    throw new Error('the demo\'s unpacker (demo/unpack.js) is not there yet');
  }
  const unpack = unpacker.unpack || unpacker.default;
  if (typeof unpack !== 'function')
    throw new Error('demo/unpack.js exports no unpack()');
  say('Unpacking the installer…');
  await new Promise((resolve) => setTimeout(resolve, 50));     // drawn before the work
  const input = await unpack(installer);
  if (!(input instanceof Map) || !input.size)
    throw new Error('the installer gave no files');
  let converters;
  try {
    converters = await import('./converters.js');
  } catch (error) {
    throw new Error('the demo\'s converters (demo/converters.js) are not there yet');
  }
  // The sign's picture, when the site gives one (make_site.py --source-icon).
  let sourceIcon = null;
  if (config.sourceUrl && config.sourceIcon) {
    try {
      const given = await (await fetch(config.sourceIcon)).json();
      sourceIcon = { width: given.width, height: given.height, px: Uint8Array.from(atob(given.rgba), (c) => c.charCodeAt(0)) };
    } catch (error) { /* the sign keeps its own marks */ }
  }
  const output = await converters.convertAll(input, (line) => say('Converted: ' + line),
                                             { sourceSign: !!config.sourceUrl, sourceIcon });
  if (!output.size)
    throw new Error('the converters gave no files');
  return output;
}

// The installer's bytes from a URL, with progress.
async function download(url, say) {
  const response = await fetch(url, { mode: 'cors' });
  if (!response.ok || !response.body)
    throw new Error('download: ' + response.status);
  const total = +response.headers.get('Content-Length') || 0;
  const reader = response.body.getReader();
  const parts = [];
  let got = 0;
  for (;;) {
    const { done: end, value } = await reader.read();
    if (end)
      break;
    parts.push(value);
    got += value.length;
    say('Downloading the trial: ' + mb(got) + (total ? ' of ' + mb(total) : '') + '…', total ? got / total : undefined);
  }
  const bytes = new Uint8Array(got);
  let at = 0;
  for (const p of parts) {
    bytes.set(p, at);
    at += p.length;
  }
  return bytes;
}

function mb(bytes) {
  return (bytes / 1048576).toFixed(bytes < 10485760 ? 1 : 0) + ' MB';
}

// --- the page -------------------------------------------------------------------------------------

// The main menu's signs the page answers itself: "Your own game"
// (menuart.js: the Workshop button's slot, 'mod-manager'), which picks the
// player's folder, and the source code's (the map editor's slot,
// 'map-editor', on a site that names its source's address), which opens
// it. While the game says its main menu is on top (demolimits.cpp's
// Module.onMainMenu), a click inside such a sign's place does that instead
// of reaching the game. The places are main-menu.json's, in the menu's
// 1366x768, centred in the canvas. `signs` maps a button's name to what a
// click does.
async function watchOwnSign(Module, urlOf, pick, more = {}) {
  const signs = Object.assign({ 'mod-manager': pick }, more);
  const places = [];
  try {
    const layout = await (await fetch(urlOf('_common/textures/ui/main-menu/default/main-menu.json'))).json();
    for (const button of layout.MainMenu.PrimaryButtons)
      if (signs[button.Name] && button.ButtonRect.width > 1)
        places.push({ rect: button.ButtonRect, click: signs[button.Name] });
  } catch (error) { /* no layout: no sign */ }
  if (!places.length)
    return;
  let menuTop = false, swallow = false;
  Module.onMainMenu = (top) => { menuTop = top; };
  const canvas = document.getElementById('canvas');
  // The pointer's place in the canvas's pixels: the game's code keeps it
  // while the canvas holds the pointer (Module.pointerPlace, window.cpp),
  // when the event's own place is where the pointer was taken.
  const placeAt = (event) => {
    const box = canvas.getBoundingClientRect();
    const held = Module.pointerPlace ? Module.pointerPlace(event) : null;
    const x = (held ? held[0] : (event.clientX - box.left) * canvas.width / box.width)
      - Math.max(0, (canvas.width - 1366) / 2);
    const y = (held ? held[1] : (event.clientY - box.top) * canvas.height / box.height)
      - Math.max(0, (canvas.height - 768) / 2);
    return places.find(({ rect }) => x >= rect.x && x < rect.x + rect.width && y >= rect.y && y < rect.y + rect.height);
  };
  canvas.addEventListener('mousedown', (event) => {
    const place = menuTop && event.button === 0 ? placeAt(event) : null;
    if (!place)
      return;
    event.stopImmediatePropagation();
    event.preventDefault();
    swallow = true;
    // A sign opens a page or a folder's dialog: the pointer is let go first.
    if (Module.capturePointer)
      Module.capturePointer(false);
    place.click();
  }, true);
  canvas.addEventListener('mouseup', (event) => {
    if (!swallow)
      return;
    swallow = false;
    event.stopImmediatePropagation();
    event.preventDefault();
  }, true);
}

// What a stored demo was made as: the converters' version, and whether the
// site's menu has the source code's sign (a site that gets or loses its
// source's address has the demo made again).
const demoVersion = (version, config) => (config.sourceUrl ? version + '+source' + (config.sourceIcon || '') : version);

export async function choose(Module, startGame, write) {
  const query = new URLSearchParams(location.search);
  const mode = query.get('source');
  if (mode === 'server')
    return startGame();
  // Only a hosted page has demo/site.json; a 404 is the local default.
  let config = {};
  try {
    const response = await fetch('demo/site.json', { cache: 'no-cache' });
    if (response.ok)
      config = await response.json();
  } catch (error) { /* none */ }
  if (config.noCampaigns)
    Module.noCampaigns = true;
  // The site's resources' version, in each one's address (?v=): a site may
  // let browsers keep its resources for good (make_site.py's _headers), and
  // another pack put at the same address has other files at the same paths.
  if (config.resources)
    Module.resourcesVersion = config.resources;
  const fixed = Object.assign({}, DEMO_FIXED);
  if (config.demoLaunch) {
    if (config.demoLaunch.map !== undefined)
      fixed.map = config.demoLaunch.map;
    if (config.demoLaunch.dataSet !== undefined)
      fixed.dataSet = config.demoLaunch.dataSet;
  }
  const direct = query.get('launch') === 'skirmish';
  const bar = document.getElementById('source-bar');
  function link(text, onClick) {
    const a = document.createElement('a');
    a.href = '#';
    a.textContent = text;
    a.onclick = (event) => { event.preventDefault(); onClick(); };
    return a;
  }
  function reloadWith(source) {
    const next = new URLSearchParams(location.search);
    next.delete('launch');
    if (source)
      next.set('source', source);
    else
      next.delete('source');
    location.search = next.toString();
  }

  // A local page with the demo's files on the server (serve.py's
  // GAME_RESOURCES and GAME_OVERLAY): ?demo turns the demo's limits on.
  if (!mode && !config.chooser) {
    if (query.has('demo')) {
      Module.demoMode = true;
      watchOwnSign(Module, (path) => 'resources/' + path, () => write('source: your own game is added on a hosted page'));
    }
    return startGame();
  }
  let db;
  try {
    db = await openDb();
  } catch (error) {
    write('source: no IndexedDB (' + error + '); the server\'s files');
    return startGame();
  }

  let busy = false;
  const ui = createFront({
    config,
    onInstaller: (file) => config.ownOnly
      ? ui.say('This page plays your own Age of Empires II HD: drop its folder, not the trial\'s installer.', 'bad')
      : useDemo(async () => new Uint8Array(await file.arrayBuffer())),
    onOwnFiles: (input) => useOwn(Array.isArray(input) && input.length && input[0].createReader !== undefined
      ? (async () => { const out = []; for (const entry of input) await walkEntry(entry, out); return out; })()
      : input),
    onOwnPick: async () => {
      let handle;
      try {
        handle = await window.showDirectoryPicker({ id: 'aoe2hd', mode: 'read' });
      } catch (error) {
        return;     // cancelled
      }
      const out = [];
      useOwn(walkHandle(handle, handle.name, out).then(() => out));
    },
    onDownload: async () => { await setSetting(db, 'welcomed', true); fetchDemo(); },
  });

  // A stored source: the game starts on it. The demo with its limits on
  // (demolimits.cpp) and the game's own main menu as its start screen (or,
  // with ?launch=skirmish, a game at once with the URL's settings: the
  // drive scripts'); the player's own game as it is.
  async function begin(kind) {
    // A demo converted by older converters is made again.
    if (kind === 'demo') {
      const { DEMO_VERSION } = await import('./converters.js');
      const made = await getSetting(db, 'demoVersion'), wanted = demoVersion(DEMO_VERSION, config);
      if (made !== wanted) {
        if (made !== undefined)
          write('source: the stored demo was made as ' + made + ', the site\'s is ' + wanted + ': made again');
        await clearStore(db, 'demo');
        return false;
      }
      write('source: the stored demo is the site\'s (' + wanted + ')');
    }
    const records = await asked(db.transaction(kind).objectStore(kind).getAll());
    if (!records.length)
      return false;
    const server = kind === 'demo' ? await serverFiles() : [];
    Module.dataSource = makeDataSource(records, server, config.resources);
    write('source: ' + kind + ', ' + records.length + ' stored files' +
          (server.length ? ' over the server\'s ' + server.length : ''));
    bar.hidden = false;
    // The line's last link, on a site that names where its source code is.
    const sourceLink = () => {
      const a = document.createElement('a');
      a.href = config.sourceUrl;
      a.target = '_blank';
      a.rel = 'noopener';
      a.textContent = 'Source code';
      return a;
    };
    if (kind === 'own' && config.ownOnly) {
      bar.replaceChildren('Your own game, from this browser\'s storage: an unofficial fan project, not made, ' +
        'endorsed or supported by Microsoft. ', link('Choose the folder again', () => ui.pickOwn()));
      if (config.sourceUrl)
        bar.append(' · ', sourceLink());
    } else if (kind === 'own') {
      bar.replaceChildren('Your own game, from this browser\'s storage. ',
        link('Play the free demo instead', async () => { await setSetting(db, 'source', 'demo'); reloadWith('demo'); }));
      if (config.sourceUrl)
        bar.append(' · ', sourceLink());
    } else {
      Module.demoMode = true;
      watchOwnSign(Module, (path) => Module.dataSource.url(path), () => ui.pickOwn(),
                   config.sourceUrl ? { 'map-editor': () => window.open(config.sourceUrl, '_blank', 'noopener') } : {});
      const fine = document.createElement('span');
      fine.className = 'fine';
      fine.append('The free demo of an unofficial fan project, not made, endorsed or supported by Microsoft. ',
        link('Add your own game', () => ui.pickOwn()));
      if (config.eulaUrl) {
        const eula = document.createElement('a');
        eula.href = config.eulaUrl;
        eula.target = '_blank';
        eula.textContent = 'Trial licence';
        fine.append(' · ', eula);
      }
      const buy = document.createElement('a');
      buy.href = config.buyUrl || 'https://store.steampowered.com/app/221380/';
      buy.target = '_blank';
      // The HD Edition: the one this page plays from a player's own folder
      // (the store calls it retired; the Definitive Edition's files are others).
      buy.textContent = 'Buy the HD Edition';
      fine.append(' · ', buy);
      if (config.sourceUrl)
        fine.append(' · ', sourceLink());
      bar.replaceChildren(fine);
      if (direct)
        window.__launch = withinLimits(Object.assign({}, config.demoLaunch || {}, fromQuery(query)), fixed);
    }
    ui.hide();
    startGame();
    return true;
  }

  async function useOwn(collected) {
    if (busy)
      return;
    busy = true;
    const before = ui.state;
    ui.show();
    const fail = (text) => {
      ui.setState(before === 'busy' ? (config.ownOnly ? 'own' : 'installer') : before, '');
      ui.say(text, 'bad');
      busy = false;
      if (startGame.done)
        setTimeout(() => ui.hide(), 6000);
    };
    try {
      ui.setState('busy', 'Reading the folder…');
      const files = resourcesOf(await collected);
      if (!files.some((f) => f.path.toLowerCase() === HD_MARK))
        return fail('That folder is not Age of Empires II HD: pick the game\'s folder (the one with resources in it).');
      const total = files.reduce((sum, f) => sum + (f.size || 0), 0);
      if (navigator.storage && navigator.storage.estimate && total) {
        const { quota, usage } = await navigator.storage.estimate();
        if (quota && quota - usage < total)
          return fail('This browser has room for ' + mb(quota - usage) + '; the game needs ' + mb(total) + '.');
      }
      if (navigator.storage && navigator.storage.persist)
        navigator.storage.persist().catch(() => {});
      write('source: copying ' + files.length + ' files of your own game');
      await storeFiles(db, 'own', files, (bytes, count) =>
        ui.setState('busy', 'Adding your game: ' + (total ? mb(bytes) + ' of ' + mb(total) : count + ' of ' + files.length + ' files') + '…',
                    total ? bytes / total : count / files.length));
      await setSetting(db, 'source', 'own');
      write('source: own game stored');
      ui.setState('busy', 'Your game is added. Starting it…', 1);
      reloadWith(null);
    } catch (error) {
      fail('Could not add the folder: ' + (error && error.message ? error.message : error));
    }
  }

  async function useDemo(getInstaller) {
    if (busy)
      return;
    busy = true;
    try {
      ui.show();
      ui.setState('preparing', 'Preparing the demo…');
      const installer = await getInstaller();
      const output = await convertDemo(installer, config, (text) => {
        write('source: ' + text);
        ui.setState('preparing', /^Unpacking/.test(text) ? 'Unpacking the trial…' : 'Converting the trial\'s pictures and sounds…');
      });
      const files = [...output].map(([path, bytes]) => ({ path, blob: new Blob([bytes]) }));
      await storeFiles(db, 'demo', files, (bytes, count) =>
        ui.setState('preparing', 'Storing the demo in this browser…', count / files.length));
      await setSetting(db, 'source', 'demo');
      await setSetting(db, 'demoVersion', demoVersion((await import('./converters.js')).DEMO_VERSION, config));
      write('source: demo stored, ' + files.length + ' files');
      busy = false;
      await begin('demo');
    } catch (error) {
      busy = false;
      ui.setState('error', 'Could not make the demo: ' + (error && error.message ? error.message : error) +
        '. Choose the trial\'s installer (Age2XTrial.exe) instead.');
    }
  }

  function fetchDemo() {
    write('source: the demo, made from ' + config.installerUrl);
    useDemo(() => download(config.installerUrl, (text, fraction) => {
      ui.setState('preparing', text, fraction);
    }).catch((error) => {
      throw new Error(error.message + ' (the download\'s server may not allow it)');
    }));
  }

  const kept = mode === 'own' || mode === 'demo' ? mode : await getSetting(db, 'source');
  // The player's own game, kept: as it is, with HD's main menu.
  if (kept === 'own' && mode !== 'demo' && (await begin('own')))
    return;
  // A page for the player's own game alone: the stored one, or the card
  // asks for the folder.
  if (config.ownOnly) {
    if (await begin('own'))
      return;
    ui.show();
    ui.setState('own', 'Choose your Age of Empires II HD folder (the one with resources in it), or drop it on this page.');
    write('source: waiting for your own game');
    return;
  }
  // The demo, made before: straight into the game.
  if (await begin('demo'))
    return;
  ui.show();
  if (config.installerUrl) {
    // A site that makes the demo by itself: at once, but for a player's
    // first visit, when the card first says what this is and waits for
    // the player to choose the free trial or their own game.
    if (config.autoDemo) {
      if (await getSetting(db, 'welcomed'))
        return fetchDemo();
      ui.setState('welcome', 'The trial (38 MB) is fetched from this site and made ready in your browser. ' +
        'Nothing is installed, and nothing of yours is sent anywhere.');
      write('source: waiting for the player\'s choice');
      return;
    }
    ui.setState('download', 'The demo is made from the free Conquerors trial\'s installer.');
    return;
  }
  ui.setState('installer', 'The demo is made from the free Conquerors trial\'s installer: choose Age2XTrial.exe, ' +
    'or drop it on this page.');
  write('source: waiting for the trial\'s installer');
}

// The page's loading card (docs/web-assets.md): shown over the page only
// while the demo is being made from the trial's installer, when the page
// needs that installer from the player, or while the player's own folder
// is being copied. Otherwise the game's own main menu is the start screen
// (the trial's menu art, platform/web/demo/menuart.js). Also the page-wide
// drop target: a folder dropped is the player's own game, a single .exe the
// trial's installer. platform/web/shell.html holds the markup (#front),
// demo/front.css the look; platform/web/demo/source.js drives it.
//
// States: preparing (a progress bar), busy (the same), download (a button
// downloads the installer from the site), installer (a button asks for
// Age2XTrial.exe), error (the same button, the message in red), own (a
// page for the player's own game alone, site.json's "ownOnly": a button
// asks for the HD folder, and the card says so instead of the demo's text),
// welcome (a site that makes the demo by itself, on a player's first
// visit: what this is and what will be played, a button to play the free
// trial, the line under it to use one's own game instead; nothing is
// fetched before the player has chosen).

export function createFront({ config, onInstaller, onOwnFiles, onOwnPick, onDownload }) {
  const $ = (id) => document.getElementById(id);
  const front = $('front'), status = $('front-status'), bar = $('front-progress');
  const act = $('front-act');
  let state = 'busy';

  if (config.buyUrl)
    $('buy').href = config.buyUrl;
  if (config.eulaUrl) {
    $('eula').href = config.eulaUrl;
    $('eula').hidden = false;
  }
  if (config.ownOnly) {
    $('front-title').textContent = 'Your own game';
    front.querySelector('.lead').textContent = 'The whole game, every civilization and map, from your own copy of ' +
      'Age of Empires II HD. Its files stay in this browser; nothing is uploaded.';
    front.querySelector('hr').hidden = true;
    front.querySelector('.own').hidden = true;
  }
  // A site that makes the demo by itself (autoDemo): while it does, the
  // card is only a line and a bar, as the full game's loading notice; what
  // the demo is and its notices are on the line under the game. The whole
  // card comes back when the player has to do something (an error, a file
  // to choose).
  const plain = (on) => front.classList.toggle('plain', !!on && !!config.autoDemo && !config.ownOnly);
  if (config.installerHosted)
    $('hosted-note').textContent = 'The only game file this site hosts is the free Conquerors trial\'s installer, ' +
      'unmodified, under its own licence.';

  function say(text, kind) {
    status.textContent = text || '';
    status.className = kind || '';
  }
  const title = $('front-title'), lead = front.querySelector('.lead');
  const usual = { title: title.textContent, lead: lead.textContent };
  function setState(next, text, fraction) {
    if (!config.ownOnly) {
      title.textContent = next === 'welcome' ? 'Before you play' : usual.title;
      lead.textContent = next === 'welcome'
        ? 'This is an unofficial, non-commercial fan project: the game\'s program rebuilt to run in a browser. ' +
          'It plays the free trial of Age of Empires II: The Conquerors, which Microsoft published as a demo: ' +
          'two civilizations, one map, games against the computer.'
        : usual.lead;
    }
    state = next;
    const working = next === 'preparing' || next === 'busy';
    plain(next === 'preparing');
    if (next === 'preparing' && config.autoDemo && !config.ownOnly)
      text = 'Loading the game…';
    bar.hidden = !working;
    if (working) {
      if (fraction === undefined)
        bar.removeAttribute('value');
      else
        bar.value = Math.max(0, Math.min(1, fraction));
    }
    act.hidden = working;
    act.textContent = next === 'welcome' ? 'Play the free trial'
      : next === 'own' ? 'Choose your game\'s folder'
      : next === 'download' ? 'Download the trial (38 MB) and play' : 'Choose Age2XTrial.exe';
    if (text !== undefined)
      say(text, next === 'error' ? 'bad' : '');
  }
  act.addEventListener('click', () => {
    if (state === 'own')
      pickOwn();
    else if ((state === 'download' || state === 'welcome') && onDownload)
      onDownload();
    else
      $('demo-file').click();
  });
  $('demo-file').addEventListener('change', (event) => {
    if (event.target.files[0])
      onInstaller(event.target.files[0]);
    event.target.value = '';
  });
  $('own-add').addEventListener('click', () => pickOwn());
  $('own-input').addEventListener('change', (event) => {
    const list = [...event.target.files].map((f) => ({ path: f.webkitRelativePath || f.name, blob: f, size: f.size }));
    if (list.length)
      onOwnFiles(Promise.resolve(list));
    event.target.value = '';
  });

  // The player's own folder: the File System Access picker where there is
  // one, else the folder input. Needs the click that asked for it.
  function pickOwn() {
    if (window.showDirectoryPicker)
      onOwnPick();
    else
      $('own-input').click();
  }

  // Anything dropped anywhere on the page.
  const drop = $('drop');
  let depth = 0;
  const hasFiles = (event) => event.dataTransfer && [...event.dataTransfer.types].includes('Files');
  addEventListener('dragenter', (event) => {
    if (!hasFiles(event))
      return;
    depth++;
    drop.hidden = false;
  });
  addEventListener('dragleave', () => {
    if (depth > 0 && --depth === 0)
      drop.hidden = true;
  });
  addEventListener('dragover', (event) => {
    if (hasFiles(event))
      event.preventDefault();
  });
  addEventListener('drop', (event) => {
    if (!hasFiles(event))
      return;
    event.preventDefault();
    depth = 0;
    drop.hidden = true;
    const entries = [...event.dataTransfer.items].map((item) => item.webkitGetAsEntry && item.webkitGetAsEntry()).filter(Boolean);
    const files = [...event.dataTransfer.files];
    if (entries.length === 1 && entries[0].isFile && /\.exe$/i.test(entries[0].name) && files[0])
      return onInstaller(files[0]);
    if (entries.some((entry) => entry.isDirectory))
      return onOwnFiles(entries);
    show();
    say('Drop your Age of Empires II HD folder (or the trial\'s Age2XTrial.exe), not single files.', 'bad');
  });

  function show() {
    front.hidden = false;
    document.body.classList.add('front-open');
  }
  function hide() {
    front.hidden = true;
    document.body.classList.remove('front-open');
  }
  return { setState, say, show, hide, pickOwn, get state() { return state; } };
}

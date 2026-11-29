// The page's recorder (shell.html, with ?record in the page's address): a
// video of the game with its sound, made in the page and saved as a file
// when stopped. Nothing leaves the browser.
//
// The sound is the game's own, taken where it leaves for the speakers
// (Module.webAudio.output, platform/web/dsound.cpp): a recording has it
// whether or not the computer plays it, and has nothing else of the
// computer's sound.
//
// The picture is one of two:
//   'game'    the game alone, at its own size: each frame the game shows
//             (Module.afterPresent, platform/web/webgl.js) copied with the
//             pointer drawn on it (the page's pointer is not part of the
//             game's picture; Module.pointerPicture, window.cpp).
//   'window'  what the browser shares (a window, a tab or the screen, as
//             the player picks in the browser's own dialog): the game in
//             its page, with the browser around it.
//
//   const recorder = makeRecorder(Module, canvas);
//   await recorder.start('game' | 'window');     // throws when it cannot
//   recorder.seconds();                          // while recording
//   const { blob, name } = await recorder.stop();

// The formats tried, the first the browser can make: MP4 where it can
// (played anywhere), WebM otherwise.
const TYPES = ['video/mp4;codecs=avc1.640028,mp4a.40.2', 'video/mp4', 'video/webm;codecs=vp9,opus',
               'video/webm;codecs=vp8,opus', 'video/webm'];

export function makeRecorder(Module, canvas) {
  let active = null;

  function gamePicture() {
    const stage = document.createElement('canvas');
    stage.width = canvas.width;
    stage.height = canvas.height;
    const pen = stage.getContext('2d', { alpha: false });
    const pointer = new Image();
    let pointerSource = '', last = null;
    const seen = (event) => { last = event; };
    document.addEventListener('mousemove', seen, true);
    Module.afterPresent = () => {
      pen.drawImage(canvas, 0, 0, stage.width, stage.height);
      const held = Module.pointerHeld ? Module.pointerHeld() : false;
      const look = Module.pointerPicture ? Module.pointerPicture() : null;
      if (!look || !(held || (last && last.target === canvas)))
        return;
      if (pointerSource !== look[0]) {
        pointerSource = look[0];
        pointer.src = look[0];
      }
      if (!pointer.complete || !pointer.naturalWidth)
        return;
      // The pointer at the size the page shows it beside the game: the page
      // scales the game's picture, not the pointer's.
      const scale = canvas.width / (canvas.getBoundingClientRect().width || canvas.width);
      const at = Module.pointerPlace(last || { clientX: 0, clientY: 0 });
      pen.drawImage(pointer, at[0] - look[1] * scale, at[1] - look[2] * scale, pointer.naturalWidth * scale,
                    pointer.naturalHeight * scale);
    };
    const track = stage.captureStream(60).getVideoTracks()[0];
    return { track, end() { Module.afterPresent = null; document.removeEventListener('mousemove', seen, true); track.stop(); } };
  }

  async function windowPicture() {
    const shared = await navigator.mediaDevices.getDisplayMedia({
      video: { displaySurface: 'window', frameRate: { ideal: 60 } }, audio: false, selfBrowserSurface: 'include',
    });
    const track = shared.getVideoTracks()[0];
    return { track, end() { shared.getTracks().forEach((t) => t.stop()); } };
  }

  async function start(kind) {
    if (active)
      return;
    if (typeof MediaRecorder === 'undefined')
      throw new Error('this browser cannot record');
    const picture = kind === 'window' ? await windowPicture() : gamePicture();
    const tracks = [picture.track];
    const audio = Module.webAudio;
    let tap = null;
    if (audio && audio.context && audio.output) {
      if (audio.context.state !== 'running')
        audio.context.resume();
      tap = audio.context.createMediaStreamDestination();
      audio.output.connect(tap);
      tracks.push(tap.stream.getAudioTracks()[0]);
    }
    const type = TYPES.find((t) => MediaRecorder.isTypeSupported(t)) || '';
    const media = new MediaRecorder(new MediaStream(tracks),
      Object.assign({ videoBitsPerSecond: 12000000, audioBitsPerSecond: 192000 }, type ? { mimeType: type } : {}));
    const parts = [];
    media.ondataavailable = (event) => { if (event.data && event.data.size) parts.push(event.data); };
    const stopped = new Promise((resolve) => { media.onstop = resolve; });
    media.start(1000);
    active = { media, parts, stopped, picture, tap, audio, since: performance.now(), sound: !!tap };
    // The browser's own "Stop sharing" ends the picture: the recording too.
    picture.track.addEventListener('ended', () => { if (active && typeof active.onEnded === 'function') active.onEnded(); });
    return { sound: !!tap, type: media.mimeType };
  }

  async function stop() {
    if (!active)
      return null;
    const { media, parts, stopped, picture, tap, audio } = active;
    if (media.state !== 'inactive')
      media.stop();
    await stopped;
    picture.end();
    if (tap) {
      try { audio.output.disconnect(tap); } catch (error) { /* already gone */ }
    }
    active = null;
    const type = media.mimeType || 'video/webm';
    const blob = new Blob(parts, { type });
    const stamp = new Date().toISOString().replace(/[-:]/g, '').replace('T', '-').slice(0, 15);
    return { blob, name: 'aoe2-web-' + stamp + (type.includes('mp4') ? '.mp4' : '.webm') };
  }

  return {
    start, stop,
    recording: () => !!active,
    seconds: () => (active ? Math.floor((performance.now() - active.since) / 1000) : 0),
    onEnded(callback) { if (active) active.onEnded = callback; },
  };
}

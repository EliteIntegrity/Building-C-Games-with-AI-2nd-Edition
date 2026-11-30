// Tries the web build's browser side in headless Edge, start to end:
// what loads before the title; no sound before the first key, and sound
// after it; the save kept in local storage and read back after a reload
// and after the browser restarts; the steps the run takes under the
// browser's frames, through a stall and a hidden tab; and the page at a
// screen scale of 1.5 and at a small size. Pictures go in <out>.
//
//   node scenario.mjs <url> <out> <profile folder> <port>
import { launch, connect, openPage, sleep, keys } from './cdp.mjs';
import fs from 'node:fs';

const [url, out, profile, port] = process.argv.slice(2);
fs.mkdirSync(out, { recursive: true });
const say = (...a) => console.log(...a);

const watchAudio = `(() => {
  const made = [];
  window.__audio = made;
  for (const name of ['AudioContext', 'webkitAudioContext']) {
    const Real = window[name];
    if (!Real) continue;
    window[name] = class extends Real {
      constructor(...a) {
        super(...a);
        made.push({ at: performance.now(),
          active: navigator.userActivation.hasBeenActive, ctx: this });
      }
    };
  }
})();`;

const storageKey = '/libsdl/Wickstand/Wickstand/';
const unpack = `(() => {
  const text = localStorage.getItem(${JSON.stringify(storageKey)});
  if (text === null) return null;
  const hex = (h) => new TextDecoder().decode(new Uint8Array(
    h.match(/../g).map((b) => parseInt(b, 16))));
  const lines = text.split('\\n').filter((l) => l);
  return { heading: lines[0], length: text.length,
    files: lines.slice(1).map((l) => {
      const [n, b] = l.split(' ');
      return { name: hex(n), text: hex(b || '') };
    }) };
})()`;

const state = (page) => page.eval(`({
  started: note.style.display === 'none',
  note: document.getElementById('note').textContent,
  canvas: [canvas.width, canvas.height, canvas.style.width,
           canvas.style.height],
  inner: [innerWidth, innerHeight, devicePixelRatio],
  audio: __audio.map(a => [Math.round(a.at), a.active, a.ctx.state]),
  activated: navigator.userActivation.hasBeenActive,
  visibility: document.visibilityState,
  t: Math.round(performance.now()),
})`);

// Waits for the game's window to fill the page, then for a few frames.
async function titleUp(page) {
  for (let i = 0; i < 100; ++i) {
    await sleep(100);
    const st = await state(page).catch(() => ({}));
    if (st.started) break;
  }
  await sleep(1000);
}

// A browser with the profile, and a page of the game in it, listening to
// its console and its downloads.
async function start(size) {
  const edge = await launch(profile, Number(port), size);
  const conn = await connect(edge.ws);
  const net = new Map();
  const logs = [];
  conn.on((m) => {
    const p = m.params;
    if (m.method === 'Runtime.consoleAPICalled') {
      logs.push(p.type + ': ' + p.args.map((a) => a.value).join(' '));
    } else if (m.method === 'Runtime.exceptionThrown') {
      logs.push('exception: ' + p.exceptionDetails.exception?.description);
    } else if (m.method === 'Network.responseReceived') {
      net.set(p.requestId, { url: p.response.url,
        status: p.response.status,
        encoding: p.response.headers['Content-Encoding'] || 'none' });
    } else if (m.method === 'Network.loadingFinished') {
      const r = net.get(p.requestId);
      if (r) r.wire = p.encodedDataLength;
    }
  });
  const page = await openPage(conn, null, async (s) => {
    await s('Page.addScriptToEvaluateOnNewDocument', { source: watchAudio });
  });
  return { edge, conn, page, net, logs };
}

async function stop(b) {
  await b.conn.send('Browser.close').catch(() => {});
  await sleep(800);
  b.edge.proc.kill();
}

// 1. A fresh profile: what loads, and the title before any key.
let b = await start('1600,900');
say('browser', b.edge.version);
const began = Date.now();
await b.page.send('Page.navigate', { url });
await titleUp(b.page);
say('title up within', Date.now() - began, 'ms');
for (const r of b.net.values()) {
  say('  loaded', r.url, r.status, r.encoding, r.wire, 'bytes on the wire');
}
say('before any key', JSON.stringify(await state(b.page)));
say('stored before any key', JSON.stringify(await b.page.eval(unpack)));
await b.page.shot(`${out}/01-title.png`);

// 2. The first key starts the sound and does nothing more.
await b.page.key(...keys.space);
await sleep(800);
say('after the first key', JSON.stringify(await state(b.page)));
await b.page.shot(`${out}/02-after-first-key.png`);

// 3. M turns the sound off, which the save keeps, in local storage.
await b.page.key(...keys.m);
await sleep(800);
say('after M', JSON.stringify(await state(b.page)));
say('stored after M', JSON.stringify(await b.page.eval(unpack)));
await b.page.shot(`${out}/03-after-m.png`);

// 4. A reload reads the save back: with the sound off, nothing waits.
await b.page.send('Page.reload');
await titleUp(b.page);
say('after a reload', JSON.stringify(await state(b.page)));
await b.page.shot(`${out}/04-after-reload.png`);
await stop(b);

// 5. And so does a fresh start of the browser, with the same profile.
b = await start('1600,900');
await b.page.send('Page.navigate', { url });
await titleUp(b.page);
say('after a restart', JSON.stringify(await state(b.page)));
say('stored after a restart', JSON.stringify(await b.page.eval(unpack)));
await b.page.shot(`${out}/05-after-restart.png`);

// 6. Play, and read the steps on the dev screen, between whose visits
// the run is held and the time dropped.
const now = () => b.page.eval('performance.now()');
const marks = [];
async function dev(name) {
  await b.page.key(...keys.f1);
  marks.push([name, 'F1', await now()]);
  await sleep(400);
  await b.page.shot(`${out}/${name}.png`);
}
async function play() {
  await b.page.key(...keys.escape);
  marks.push(['', 'Esc', await now()]);
}
await b.page.key(...keys.space);   // lights the lamp
await sleep(1500);
await dev('06-dev-a');
await play();
await sleep(5000);
await dev('07-dev-b');              // five seconds of play

// 7. A stall: the page's own thread busy for two seconds.
await play();
await sleep(1000);
const stalled = await b.page.eval(`(() => {
  const t = performance.now();
  while (performance.now() - t < 2000) {}
  return performance.now() - t;
})()`);
say('stalled for', Math.round(stalled), 'ms');
await sleep(1000);
await dev('08-dev-c');              // a second, two stalled, a second

// 8. A hidden tab for five seconds, between two seconds of play.
await play();
await sleep(1000);
const other = await openPage(b.conn, 'about:blank');
await b.conn.send('Target.activateTarget', { targetId: other.targetId });
marks.push(['', 'hidden', await now()]);
await sleep(300);
say('hidden', JSON.stringify(await state(b.page)));
await sleep(4700);
await b.conn.send('Target.activateTarget', { targetId: b.page.targetId });
marks.push(['', 'shown', await now()]);
await sleep(1000);
say('shown', JSON.stringify(await state(b.page)));
await b.page.shot(`${out}/09-after-hidden.png`);
await dev('10-dev-d');
for (const [name, what, t] of marks) {
  say('  mark', what.padEnd(6), Math.round(t), name);
}

// 9. A screen set to 150%, and a small window.
await b.page.send('Emulation.setDeviceMetricsOverride',
  { width: 1280, height: 720, deviceScaleFactor: 1.5, mobile: false });
await b.page.send('Page.reload');
await titleUp(b.page);
say('at 150%', JSON.stringify(await state(b.page)));
await b.page.shot(`${out}/11-scale-150.png`);
await b.page.send('Emulation.setDeviceMetricsOverride',
  { width: 1280, height: 720, deviceScaleFactor: 1, mobile: false });
await sleep(1000);
say('back to 100%', JSON.stringify(await state(b.page)));
await b.page.shot(`${out}/12-back-to-100.png`);
await b.page.send('Emulation.setDeviceMetricsOverride',
  { width: 480, height: 300, deviceScaleFactor: 1, mobile: false });
await sleep(1000);
say('small', JSON.stringify(await state(b.page)));
await b.page.shot(`${out}/13-small.png`);
say(b.logs.join('\n'));
await stop(b);

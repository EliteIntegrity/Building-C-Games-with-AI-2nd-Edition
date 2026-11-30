// The browser check's driver, from Chapter 30's seams, split from
// tests/CheckBrowser.mjs, which uses it: the page's folder served on this
// computer, on 127.0.0.1, as a web server would, never cached; Microsoft
// Edge, headless and muted, with a profile of its own, and a tab in it
// driven through Edge's DevTools, its console heard; the page's own account
// of a load, waited for; and a click at a place in the game's units, in
// the page letterboxed as the game is. It says each step as the check
// does, and a Failure stops the check, saying why.
import { spawn } from 'node:child_process';
import fs from 'node:fs';
import http from 'node:http';
import net from 'node:net';
import path from 'node:path';

export const sleep = (ms) => new Promise((done) => setTimeout(done, ms));
export const say = (...words) => console.log('browser check:', ...words);

// Stops the check, saying why, once Edge and the server are put away
export class Failure extends Error {}
export function fail(why) {
  throw new Failure(why);
}

// The page's files, served as a web server would, never cached
const TYPES = {
  '.html': 'text/html; charset=utf-8', '.js': 'text/javascript',
  '.wasm': 'application/wasm', '.json': 'application/json',
  '.ttf': 'font/ttf', '.webp': 'image/webp', '.png': 'image/png',
  '.jpg': 'image/jpeg', '.ogg': 'audio/ogg', '.wav': 'audio/wav',
  '.txt': 'text/plain; charset=utf-8',
};
export function serve(folder) {
  const root = path.resolve(folder);
  const server = http.createServer((request, response) => {
    let name = decodeURIComponent(new URL(request.url, 'http://x').pathname);
    if (name.endsWith('/')) {
      name += 'index.html';
    }
    const file = path.join(root, path.normalize(name));
    if (!file.startsWith(root) || !fs.existsSync(file) ||
        fs.statSync(file).isDirectory()) {
      response.writeHead(404);
      response.end();
      return;
    }
    const body = fs.readFileSync(file);
    response.writeHead(200, {
      'Content-Type': TYPES[path.extname(file)] || 'application/octet-stream',
      'Content-Length': body.length, 'Cache-Control': 'no-store',
    });
    response.end(body);
  });
  return new Promise((done) => {
    server.listen(0, '127.0.0.1', () => done(server));
  });
}

// A port nothing on this computer is using, for Edge's DevTools
function freePort() {
  return new Promise((done) => {
    const probe = net.createServer();
    probe.listen(0, '127.0.0.1', () => {
      const { port } = probe.address();
      probe.close(() => done(port));
    });
  });
}

// Edge, the one at this path, headless and muted, with a profile of its
// own, and a connection to its DevTools, through which a page is driven
export async function startEdge(EDGE, profile) {
  const port = await freePort();
  const edge = spawn(EDGE, [
    '--headless=new', `--remote-debugging-port=${port}`,
    `--user-data-dir=${profile}`, '--mute-audio',
    '--autoplay-policy=document-user-activation-required',
    '--no-first-run', '--no-default-browser-check',
    '--disable-extensions', '--disable-sync',
    '--disable-background-networking', '--disable-component-update',
    '--window-size=1280,720', '--enable-unsafe-swiftshader', 'about:blank',
  ], { stdio: 'ignore' });
  let address = null;
  for (let tries = 0; tries < 150 && !address; ++tries) {
    try {
      const reply = await fetch(`http://127.0.0.1:${port}/json/version`);
      address = (await reply.json()).webSocketDebuggerUrl;
    } catch {
      await sleep(100);
    }
  }
  if (!address) {
    edge.kill();
    fail(`Edge, at ${EDGE}, never answered on its DevTools port`);
  }
  const socket = new WebSocket(address);
  await new Promise((done, failed) => {
    socket.onopen = done;
    socket.onerror = failed;
  });
  let next = 1;
  const waiting = new Map();
  const listeners = [];
  socket.onmessage = (message) => {
    const data = JSON.parse(message.data);
    if (data.id && waiting.has(data.id)) {
      const { done, failed } = waiting.get(data.id);
      waiting.delete(data.id);
      if (data.error) {
        failed(new Error(JSON.stringify(data.error)));
      } else {
        done(data.result);
      }
    } else if (data.method) {
      listeners.forEach((listener) => listener(data));
    }
  };
  const send = (method, params = {}, sessionId) =>
    new Promise((done, failed) => {
      const id = next++;
      waiting.set(id, { done, failed });
      socket.send(JSON.stringify({ id, method, params, sessionId }));
    });
  return { edge, socket, send, listeners };
}

// A tab in Edge, with its cache off, its console heard, and the browser's
// record of every file it fetches kept for as many as it fetches
export async function openTab(browser) {
  const { targetId } = await browser.send('Target.createTarget',
    { url: 'about:blank' });
  const { sessionId } = await browser.send('Target.attachToTarget',
    { targetId, flatten: true });
  const send = (method, params) => browser.send(method, params, sessionId);
  const tab = { send, said: [] };
  browser.listeners.push((message) => {
    if (message.sessionId === sessionId &&
        message.method === 'Runtime.consoleAPICalled') {
      tab.said.push(message.params.args.map((arg) => arg.value).join(' '));
    } else if (message.sessionId === sessionId &&
               message.method === 'Runtime.exceptionThrown') {
      const details = message.params.exceptionDetails;
      tab.said.push('thrown: ' + (details.exception
        ? details.exception.description : details.text));
    }
  });
  await send('Page.enable');
  await send('Runtime.enable');
  await send('Network.enable');
  await send('Network.setCacheDisabled', { cacheDisabled: true });
  await send('Page.addScriptToEvaluateOnNewDocument', {
    source: 'performance.setResourceTimingBufferSize(100000);' });
  tab.eval = async (expression) => {
    const result = await send('Runtime.evaluate',
      { expression, returnByValue: true, awaitPromise: true });
    if (result.exceptionDetails) {
      fail('the page threw: ' + JSON.stringify(result.exceptionDetails));
    }
    return result.result.value;
  };
  tab.size = (width, height) => send('Emulation.setDeviceMetricsOverride',
    { width, height, deviceScaleFactor: 1, mobile: false });
  return tab;
}

// The page's own account of a load: its frames, when the title's first
// was, and every file it fetched, with when it started, on the page's clock
export const LOAD = `(() => {
  const w = window.Module && Module.wickdown;
  return {
    old: !!window.wickdownCheckWasHere,
    frames: w ? w.frames : 0,
    titleAt: w ? w.titleShownAt : null,
    loading: document.getElementById('loading')
      ? getComputedStyle(document.getElementById('loading')).display : null,
    fetched: performance.getEntriesByType('resource')
      .map((e) => ({ name: e.name, at: e.startTime })),
  };
})()`;

// Waits until the page says this of its load, or a time runs out
export async function until(tab, what, test, ms = 60000) {
  const end = Date.now() + ms;
  let load = null;
  while (Date.now() < end) {
    // A page being loaded may not answer yet, or may throw away the old
    // one's answer
    load = await tab.eval(LOAD).catch(() => null);
    if (load && test(load)) {
      return load;
    }
    await sleep(100);
  }
  const frames = load ? load.frames : 'no';
  fail(`the page never ${what}, in ${ms / 1000} seconds, with ${frames} ` +
       `frames shown. Its console said:\n${tab.said.slice(-20).join('\n')}`);
}

// Loads the page afresh, marking the one before, so nothing it says is
// taken for the new one's
export async function go(tab, url) {
  await tab.eval('window.wickdownCheckWasHere = true').catch(() => null);
  await tab.send('Page.navigate', { url });
  await until(tab, 'loaded afresh', (l) => !l.old);
}

// Loads the page afresh, and checks that nothing from later/ was fetched
// before the title's first frame, and the title's music after it
export async function loadsInOrder(tab, url, where) {
  await go(tab, url);
  const load = await until(tab, `showed the title ${where}`,
    (l) => l.titleAt !== null);
  await sleep(1500);
  const after = await tab.eval(LOAD);
  const later = after.fetched.filter((f) => f.name.includes('/later/'));
  const early = later.filter((f) => f.at < load.titleAt);
  if (early.length > 0) {
    fail(`${where}, the page fetched ${early.length} file(s) from later/ ` +
         `before the title's first frame, the first ${early[0].name}`);
  }
  const music = later.filter((f) => f.name.includes('/later/music/title/'));
  if (music.length !== 4) {
    fail(`${where}, the page fetched ${music.length} of the title's four ` +
         `music files after the title showed`);
  }
  say(`${where}: nothing from later/ before the title's first frame, at ` +
      `${Math.round(load.titleAt)} ms; then the title's music, and ` +
      `${later.length} file(s) from later/ in all`);
}

// Where the game's units, 1280 by 720, are in the page, letterboxed
export async function clickGame(tab, x, y, hold = 40) {
  const [width, height] = await tab.eval('[innerWidth, innerHeight]');
  const scale = Math.min(width / 1280, height / 720);
  const px = (width - 1280 * scale) / 2 + x * scale;
  const py = (height - 720 * scale) / 2 + y * scale;
  const at = { x: px, y: py, button: 'left', clickCount: 1 };
  await tab.send('Input.dispatchMouseEvent',
    { type: 'mouseMoved', x: px, y: py });
  await tab.send('Input.dispatchMouseEvent', { type: 'mousePressed', ...at });
  await sleep(hold);
  await tab.send('Input.dispatchMouseEvent', { type: 'mouseReleased', ...at });
  await sleep(60);
}

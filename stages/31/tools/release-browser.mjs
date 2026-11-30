// The release check's browser half, from Chapter 30, as docs/SHIP.md says:
// a copy of the web's release folder served on this computer, on
// 127.0.0.1, and opened in Microsoft Edge, headless and muted, with a
// profile of its own in the system's temporary folder, as
// tests/CheckBrowser.mjs opens the page; it passes once the page's own word
// that the title showed, Module.wickdown.titleShownAt, which the page sets
// at the title's first frame, lit or in the Dark, is there, asked through
// Edge's console. tools/release.ps1 runs it, with Emscripten's own Node:
//
//     node tools/release-browser.mjs <the folder's copy> [Edge]
//
// From Part 6's review, once the title shows, it asks the page for every
// file that comes after it, as WICKDOWN_FILES lists them, with the page's
// own Module.wickdown.want(), and waits until the page says each is ready,
// as Module.wickdown.ready() does, which it is once it has arrived, or is
// known never to: so every one must have been served, whole, and none
// asked for that the folder hasn't, nor any the page gave up on.
//
// It says what it saw, and exits with 0 if the title showed within 60
// seconds and everything after it arrived within 120 more, or else with 1,
// saying why, naming every file the page asked for that the folder hasn't,
// once Edge and the server are put away.
import { spawn } from 'node:child_process';
import fs from 'node:fs';
import http from 'node:http';
import net from 'node:net';
import os from 'node:os';
import path from 'node:path';

const [folder, edgeArg] = process.argv.slice(2);
const EDGE = edgeArg ||
  'C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe';
const sleep = (ms) => new Promise((done) => setTimeout(done, ms));
const say = (...words) => console.log('release browser check:', ...words);

// The folder's files, served as a web server would, never cached, with
// every one asked for that isn't there noted
const TYPES = {
  '.html': 'text/html; charset=utf-8', '.js': 'text/javascript',
  '.wasm': 'application/wasm', '.json': 'application/json',
  '.ttf': 'font/ttf', '.webp': 'image/webp', '.png': 'image/png',
  '.jpg': 'image/jpeg', '.ogg': 'audio/ogg', '.wav': 'audio/wav',
  '.txt': 'text/plain; charset=utf-8',
};
const missing = [];
const served = new Set();

// What the page asked for that the folder hasn't, said after a failure
function asked() {
  return missing.length === 0 ? '' :
    `\nthe page asked for ${missing.length} file(s) the folder hasn't: ` +
    missing.slice(0, 10).join(', ');
}
function serve(root) {
  const server = http.createServer((request, response) => {
    let name = decodeURIComponent(new URL(request.url, 'http://x').pathname);
    if (name.endsWith('/')) {
      name += 'index.html';
    }
    const file = path.join(root, name);
    if (!file.startsWith(root) || !fs.existsSync(file) ||
        !fs.statSync(file).isFile()) {
      missing.push(name);
      response.writeHead(404);
      response.end();
      return;
    }
    served.add(name);
    response.writeHead(200, {
      'Content-Type': TYPES[path.extname(file)] || 'application/octet-stream',
      'Cache-Control': 'no-store',
    });
    fs.createReadStream(file).pipe(response);
  });
  return new Promise((done) => {
    server.listen(0, '127.0.0.1', () => done(server));
  });
}

// A port no one is listening on, for Edge's DevTools
function freePort() {
  return new Promise((done) => {
    const probe = net.createServer();
    probe.listen(0, '127.0.0.1', () => {
      const { port } = probe.address();
      probe.close(() => done(port));
    });
  });
}

// Edge, headless and muted, with a profile of its own, and a connection to
// its DevTools, through which the page is asked what it shows
async function startEdge(profile) {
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
    throw new Error(`Edge, at ${EDGE}, never answered on its DevTools port`);
  }
  const socket = new WebSocket(address);
  await new Promise((done, failed) => {
    socket.onopen = done;
    socket.onerror = failed;
  });
  let next = 1;
  const waiting = new Map();
  const said = [];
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
    } else if (data.method === 'Runtime.consoleAPICalled') {
      said.push(data.params.args.map((arg) => arg.value).join(' '));
    }
  };
  const send = (method, params = {}, sessionId) =>
    new Promise((done, failed) => {
      const id = next++;
      waiting.set(id, { done, failed });
      socket.send(JSON.stringify({ id, method, params, sessionId }));
    });
  return { edge, socket, send, said };
}

// Opens the page, and waits for its word that the title showed
async function check() {
  const root = path.resolve(folder);
  if (!fs.existsSync(path.join(root, 'index.html'))) {
    throw new Error(`${root} has no index.html`);
  }
  const server = await serve(root);
  const profile = fs.mkdtempSync(path.join(os.tmpdir(), 'wickdown-edge-'));
  let browser = null;
  try {
    browser = await startEdge(profile);
    const { targetId } = await browser.send('Target.createTarget',
      { url: 'about:blank' });
    const { sessionId } = await browser.send('Target.attachToTarget',
      { targetId, flatten: true });
    const send = (method, params) => browser.send(method, params, sessionId);
    await send('Page.enable');
    await send('Runtime.enable');
    await send('Network.setCacheDisabled', { cacheDisabled: true });
    const url = `http://127.0.0.1:${server.address().port}/`;
    await send('Page.navigate', { url });
    const end = Date.now() + 60000;
    let shown = null;
    while (Date.now() < end && shown === null) {
      const result = await send('Runtime.evaluate', {
        expression: '(window.Module && Module.wickdown && ' +
          'Module.wickdown.titleShownAt !== undefined) ? ' +
          'Module.wickdown.titleShownAt : null',
        returnByValue: true,
      }).catch(() => null);
      shown = result && result.result ? result.result.value : null;
      if (shown === null) {
        await sleep(100);
      }
    }
    if (shown === null) {
      throw new Error('the page never said the title showed, in 60 ' +
        `seconds. Its console said:\n${browser.said.slice(-20).join('\n')}` +
        asked());
    }

    // From Part 6's review, everything that comes after the title, asked
    // for as the game asks, and waited for until the page says it's ready
    const evaluate = async (expression) => {
      const result = await send('Runtime.evaluate',
        { expression, returnByValue: true });
      if (result.exceptionDetails) {
        throw new Error(`the page couldn't answer ${expression}: ` +
          JSON.stringify(result.exceptionDetails));
      }
      return result.result.value;
    };
    const later = await evaluate('(function () {' +
      ' var later = WICKDOWN_FILES.later;' +
      ' Object.keys(later).forEach(function (p) {' +
      '   Module.wickdown.want(p); });' +
      ' return Object.keys(later).map(function (p) {' +
      '   return later[p].url; }); })()');
    const until = Date.now() + 120000;
    let waiting = later.length;
    while (Date.now() < until && waiting > 0) {
      await sleep(250);
      waiting = await evaluate('Object.keys(WICKDOWN_FILES.later)' +
        '.filter(function (p) { return !Module.wickdown.ready(p); }).length');
    }
    const unserved = later.filter((url) => !served.has('/' + url));
    const gaveUp = browser.said.filter((line) => line.startsWith('Wickdown: '));
    if (waiting > 0) {
      throw new Error(`${waiting} of the ${later.length} files that come ` +
        'after the title never arrived, in 120 seconds' + asked());
    }
    if (missing.length > 0 || unserved.length > 0 || gaveUp.length > 0) {
      throw new Error(`of the ${later.length} files that come after the ` +
        `title, ${unserved.length} weren't served: ` +
        `${unserved.slice(0, 10).join(', ')}` + asked() +
        (gaveUp.length > 0 ? `\nthe page gave up on:\n${gaveUp.join('\n')}`
          : ''));
    }
    say(`served from ${root}, the page showed the title at ` +
        `${Math.round(shown)} ms, and then fetched every one of the ` +
        `${later.length} files that come after it, none missing`);
  } finally {
    if (browser) {
      browser.socket.close();
      browser.edge.kill();
      await sleep(500);
    }
    server.close();
    fs.rmSync(profile, { recursive: true, force: true, maxRetries: 10,
      retryDelay: 200 });
  }
}

check().then(() => process.exit(0), (why) => {
  say('FAILED:', why.message);
  process.exit(1);
});

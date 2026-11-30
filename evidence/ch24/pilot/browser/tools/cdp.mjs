// Drives headless Microsoft Edge through the DevTools protocol, for trying
// the web build: launches it with a profile folder of its own, opens a
// page, presses keys, runs script in the page and saves pictures.
import { spawn } from 'node:child_process';
import fs from 'node:fs';

const edgePath =
  'C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe';

export const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

// Starts Edge headless, muted, with the autoplay rule a desktop browser
// has, and returns the process and the browser's DevTools address.
export async function launch(profile, port, size = '1280,720') {
  const args = [
    '--headless=new', `--remote-debugging-port=${port}`,
    `--user-data-dir=${profile}`, '--mute-audio',
    '--autoplay-policy=document-user-activation-required',
    '--no-first-run', '--no-default-browser-check',
    '--disable-extensions', '--disable-sync',
    '--disable-background-networking', '--disable-component-update',
    `--window-size=${size}`, '--enable-unsafe-swiftshader',
    'about:blank',
  ];
  const proc = spawn(edgePath, args, { stdio: 'ignore' });
  for (let i = 0; i < 100; ++i) {
    try {
      const r = await fetch(`http://127.0.0.1:${port}/json/version`);
      const v = await r.json();
      return { proc, ws: v.webSocketDebuggerUrl, version: v.Browser };
    } catch {
      await sleep(100);
    }
  }
  throw new Error('Edge never answered');
}

// A connection to the browser, with sessions for its pages.
export async function connect(wsUrl) {
  const ws = new WebSocket(wsUrl);
  await new Promise((r, j) => { ws.onopen = r; ws.onerror = j; });
  let next = 1;
  const waiting = new Map();
  const listeners = [];
  ws.onmessage = (m) => {
    const msg = JSON.parse(m.data);
    if (msg.id && waiting.has(msg.id)) {
      const { resolve, reject } = waiting.get(msg.id);
      waiting.delete(msg.id);
      if (msg.error) reject(new Error(JSON.stringify(msg.error)));
      else resolve(msg.result);
    } else if (msg.method) {
      for (const l of listeners) l(msg);
    }
  };
  const send = (method, params = {}, sessionId) =>
    new Promise((resolve, reject) => {
      const id = next++;
      waiting.set(id, { resolve, reject });
      ws.send(JSON.stringify({ id, method, params, sessionId }));
    });
  return { ws, send, on: (f) => listeners.push(f), close: () => ws.close() };
}

// Opens a page in a new tab and returns helpers bound to its session.
export async function openPage(conn, url, setup) {
  const { targetId } = await conn.send('Target.createTarget',
    { url: 'about:blank' });
  const { sessionId } = await conn.send('Target.attachToTarget',
    { targetId, flatten: true });
  const s = (m, p) => conn.send(m, p, sessionId);
  await s('Page.enable');
  await s('Runtime.enable');
  await s('Network.enable');
  if (setup) await setup(s);
  const page = {
    targetId, sessionId, send: s,
    async eval(expr) {
      const r = await s('Runtime.evaluate',
        { expression: expr, returnByValue: true, awaitPromise: true });
      if (r.exceptionDetails) {
        throw new Error(JSON.stringify(r.exceptionDetails));
      }
      return r.result.value;
    },
    async shot(file) {
      const r = await s('Page.captureScreenshot', { format: 'png' });
      fs.writeFileSync(file, Buffer.from(r.data, 'base64'));
    },
    async key(code, key, vk) {
      const base = { code, key, windowsVirtualKeyCode: vk,
        nativeVirtualKeyCode: vk };
      const text = key.length === 1 ? { text: key } : {};
      await s('Input.dispatchKeyEvent', { type: 'keyDown', ...base,
        ...text });
      await s('Input.dispatchKeyEvent', { type: 'keyUp', ...base });
    },
    async click(x, y) {
      for (const type of ['mousePressed', 'mouseReleased']) {
        await s('Input.dispatchMouseEvent',
          { type, x, y, button: 'left', clickCount: 1 });
      }
    },
  };
  if (url) await page.send('Page.navigate', { url });
  return page;
}

export const keys = {
  space: ['Space', ' ', 32], enter: ['Enter', 'Enter', 13],
  escape: ['Escape', 'Escape', 27], m: ['KeyM', 'm', 77],
  p: ['KeyP', 'p', 80], f1: ['F1', 'F1', 112],
  w: ['KeyW', 'w', 87], d: ['KeyD', 'd', 68], down: ['ArrowDown',
    'ArrowDown', 40], up: ['ArrowUp', 'ArrowUp', 38],
};

// Helpers for trying Wickdown's page in headless Edge: a browser with a
// profile of its own, a page of the game in it, its network log with each
// request's wall time, its console, and the game's own frame count.
import { launch, connect, openPage, sleep } from './cdp.mjs';
import fs from 'node:fs';

export { sleep };

// Watches the AudioContexts the page makes, and when, before any script.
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

// Counts the bytes of WebGL textures the page holds, as it makes and
// deletes them, so a test can see the pictures' memory let go.
const watchTextures = `(() => {
  const sizes = new Map();
  window.__textures = { bytes: 0, count: 0, peak: 0 };
  const t = window.__textures;
  for (const Gl of [window.WebGLRenderingContext,
                    window.WebGL2RenderingContext]) {
    if (!Gl) continue;
    const proto = Gl.prototype;
    const image = proto.texImage2D;
    proto.texImage2D = function (...a) {
      const tex = this.getParameter(this.TEXTURE_BINDING_2D);
      if (tex && a.length >= 9 && typeof a[3] === 'number') {
        const bytes = a[3] * a[4] * 4;
        const old = sizes.get(tex) || 0;
        if (!sizes.has(tex)) t.count++;
        sizes.set(tex, bytes);
        t.bytes += bytes - old;
        t.peak = Math.max(t.peak, t.bytes);
      }
      return image.apply(this, a);
    };
    const del = proto.deleteTexture;
    proto.deleteTexture = function (tex) {
      if (sizes.has(tex)) {
        t.bytes -= sizes.get(tex);
        t.count--;
        sizes.delete(tex);
      }
      return del.call(this, tex);
    };
  }
})();`;

export async function start({ profile, port, size = '1280,720',
                              cacheOff = true }) {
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
    } else if (m.method === 'Network.requestWillBeSent') {
      net.set(p.requestId, { url: p.request.url, wall: p.wallTime * 1000,
        time: p.timestamp });
    } else if (m.method === 'Network.responseReceived') {
      const r = net.get(p.requestId);
      if (r) {
        r.status = p.response.status;
        r.encoding = p.response.headers['Content-Encoding'] || 'none';
      }
    } else if (m.method === 'Network.loadingFinished') {
      const r = net.get(p.requestId);
      if (r) {
        r.wire = p.encodedDataLength;
        r.done = p.timestamp;
      }
    }
  });
  const page = await openPage(conn, null, async (s) => {
    await s('Page.addScriptToEvaluateOnNewDocument', { source: watchAudio });
    await s('Page.addScriptToEvaluateOnNewDocument',
      { source: watchTextures });
    if (cacheOff) await s('Network.setCacheDisabled', { cacheDisabled: true });
  });
  return { edge, conn, page, net, logs };
}

export async function stop(b) {
  await b.conn.send('Browser.close').catch(() => {});
  await sleep(800);
  try { b.edge.proc.kill(); } catch {}
}

// The game's state as the page sees it.
export const state = (page) => page.eval(`({
  frames: Module.wickdown ? Module.wickdown.frames : 0,
  firstFrameWall: Module.wickdown && Module.wickdown.firstFrameAt !== null
    ? performance.timeOrigin + Module.wickdown.firstFrameAt : null,
  loading: getComputedStyle(document.getElementById('loading')).display,
  count: document.getElementById('count').textContent,
  canvas: [canvas.width, canvas.height],
  inner: [innerWidth, innerHeight, devicePixelRatio],
  audio: (window.__audio || []).map(a => [Math.round(a.at), a.active,
    a.ctx.state]),
  sdlAudio: Module.SDL3 && Module.SDL3.audioContext
    ? Module.SDL3.audioContext.state : 'none',
  fullscreen: !!document.fullscreenElement,
  textures: window.__textures,
  heap: performance.memory ? performance.memory.usedJSHeapSize : null,
  wasm: Module.HEAPU8 ? Module.HEAPU8.length : null,
  storage: Object.keys(localStorage),
})`);

// Waits until the game has shown this many frames, or a time runs out.
export async function frames(page, count = 1, ms = 30000) {
  const until = Date.now() + ms;
  while (Date.now() < until) {
    const st = await state(page).catch(() => null);
    if (st && st.frames >= count) return st;
    await sleep(100);
  }
  throw new Error('the game showed no frame in time');
}

// Clicks at a point in game units, 1280 by 720, letterboxed in the page.
export async function clickGame(page, x, y, holdMs = 60) {
  const [w, h] = await page.eval('[innerWidth, innerHeight]');
  const scale = Math.min(w / 1280, h / 720);
  const left = (w - 1280 * scale) / 2;
  const top = (h - 720 * scale) / 2;
  const px = left + x * scale;
  const py = top + y * scale;
  await page.send('Input.dispatchMouseEvent',
    { type: 'mouseMoved', x: px, y: py });
  await page.send('Input.dispatchMouseEvent',
    { type: 'mousePressed', x: px, y: py, button: 'left', clickCount: 1 });
  await sleep(holdMs);
  await page.send('Input.dispatchMouseEvent',
    { type: 'mouseReleased', x: px, y: py, button: 'left', clickCount: 1 });
}

export async function shot(page, file, quality = 70) {
  const r = await page.send('Page.captureScreenshot',
    { format: 'jpeg', quality });
  fs.writeFileSync(file, Buffer.from(r.data, 'base64'));
}

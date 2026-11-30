// Drives one Edge, started once with "open", across many short runs, each
// attaching to the game's tab and doing what it's told, in order:
//
//   node act.mjs open <profile> <port> <url> [width,height]
//   node act.mjs <port> step...
//
// where a step is click:x,y (game units), press:x,y,ms (a long press),
// key:Name, wait:ms, shot:file, state, eval:expression, size:w,h[,mobile],
// reload, slow:kbps, fast, close.
import { spawn } from 'node:child_process';
import fs from 'node:fs';
import { connect, sleep } from './cdp.mjs';
import { state, clickGame, shot } from './game.mjs';

const edgePath =
  'C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe';
const args = process.argv.slice(2);

if (args[0] === 'open') {
  const [, profile, port, url, size = '1280,800'] = args;
  const proc = spawn(edgePath, [
    '--headless=new', `--remote-debugging-port=${port}`,
    `--user-data-dir=${profile}`, '--mute-audio',
    '--autoplay-policy=document-user-activation-required',
    '--no-first-run', '--no-default-browser-check',
    '--disable-extensions', '--disable-sync',
    '--disable-background-networking', '--disable-component-update',
    `--window-size=${size}`, '--enable-unsafe-swiftshader', url,
  ], { stdio: 'ignore', detached: true });
  proc.unref();
  for (let i = 0; i < 100; ++i) {
    try {
      await fetch(`http://127.0.0.1:${port}/json/version`);
      console.log('edge', proc.pid);
      process.exit(0);
    } catch {
      await sleep(100);
    }
  }
  throw new Error('Edge never answered');
}

const port = args[0];
const version = await (await fetch(`http://127.0.0.1:${port}/json/version`))
  .json();
const conn = await connect(version.webSocketDebuggerUrl);
const { targetInfos } = await conn.send('Target.getTargets');
const target = targetInfos.find((t) => t.type === 'page');
const { sessionId } = await conn.send('Target.attachToTarget',
  { targetId: target.targetId, flatten: true });
const s = (m, p) => conn.send(m, p, sessionId);
await s('Runtime.enable');
const page = {
  send: s,
  async eval(expr) {
    const r = await s('Runtime.evaluate',
      { expression: expr, returnByValue: true, awaitPromise: true });
    if (r.exceptionDetails) {
      throw new Error(JSON.stringify(r.exceptionDetails));
    }
    return r.result.value;
  },
};
const keyCodes = { Enter: 13, Escape: 27, Space: 32, F1: 112, F11: 122,
  ArrowLeft: 37, ArrowRight: 39, ArrowUp: 38, ArrowDown: 40, Tab: 9 };

for (const step of args.slice(1)) {
  const [what, rest = ''] = step.split(/:(.*)/s);
  const nums = rest.split(',').map(Number);
  if (what === 'click') {
    await clickGame(page, nums[0], nums[1]);
  } else if (what === 'press') {
    await clickGame(page, nums[0], nums[1], nums[2]);
  } else if (what === 'key') {
    const code = keyCodes[rest] || rest.toUpperCase().charCodeAt(0);
    const key = rest === 'Space' ? ' ' : rest;
    const codeName = rest.length === 1 ? 'Key' + rest.toUpperCase() : rest;
    const base = { key, code: codeName, windowsVirtualKeyCode: code,
      nativeVirtualKeyCode: code };
    await s('Input.dispatchKeyEvent', { type: 'keyDown', ...base,
      ...(key.length === 1 ? { text: key } : {}) });
    await s('Input.dispatchKeyEvent', { type: 'keyUp', ...base });
  } else if (what === 'wait') {
    await sleep(nums[0]);
  } else if (what === 'shot') {
    await shot(page, rest);
  } else if (what === 'small') {
    const [w, h] = await page.eval('[innerWidth, innerHeight]');
    void w; void h;
    const r = await s('Page.captureScreenshot', { format: 'jpeg',
      quality: 50 });
    fs.writeFileSync(rest, Buffer.from(r.data, 'base64'));
  } else if (what === 'turn') {
    // Every card, from the left, onto the enemy at this point, twice over,
    // then End Turn, and the enemies' turn played out
    for (let pass = 0; pass < 2; ++pass) {
      for (const x of [142, 225, 308, 391, 474, 557, 640]) {
        await clickGame(page, x, 600, 30);
        await sleep(120);
        await clickGame(page, nums[0], nums[1], 30);
        await sleep(350);
      }
    }
    await clickGame(page, 1180, 480);
    await sleep(nums[2] || 3500);
  } else if (what === 'save') {
    console.log(await page.eval("localStorage.getItem('wickdown/run.txt')"));
  } else if (what === 'state') {
    console.log(JSON.stringify(await state(page)));
  } else if (what === 'eval') {
    console.log(JSON.stringify(await page.eval(rest)));
  } else if (what === 'size') {
    const mobile = rest.includes('mobile');
    await s('Emulation.setDeviceMetricsOverride', { width: nums[0],
      height: nums[1], deviceScaleFactor: mobile ? 3 : 1, mobile });
    if (mobile) {
      await s('Emulation.setTouchEmulationEnabled',
        { enabled: true, maxTouchPoints: 5 });
    }
  } else if (what === 'nosize') {
    await s('Emulation.clearDeviceMetricsOverride');
  } else if (what === 'reload') {
    await s('Page.reload');
  } else if (what === 'slow') {
    await s('Network.enable');
    const bytes = nums[0] * 1024;
    await s('Network.emulateNetworkConditions', { offline: false,
      latency: 40, downloadThroughput: bytes, uploadThroughput: bytes });
  } else if (what === 'fast') {
    await s('Network.enable');
    await s('Network.emulateNetworkConditions', { offline: false,
      latency: 0, downloadThroughput: -1, uploadThroughput: -1 });
  } else if (what === 'close') {
    await conn.send('Browser.close').catch(() => {});
  } else {
    throw new Error('no step ' + what);
  }
}
conn.close();
process.exit(0);

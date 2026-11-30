// Watches the game's tab in the Edge that act.mjs opened, for a whole run:
// holds the window at a size, logs every request with its time, and every
// few seconds the page's memory: the WebGL textures it holds (the
// pictures, mostly), its JavaScript heap, and Edge's own processes' memory
// as the browser counts it. Stops when the file named stop appears.
//
//   node monitor.mjs <port> <log> <width,height,scale,mobile> <stop file>
import fs from 'node:fs';
import { connect, sleep } from './cdp.mjs';

const [port, logFile, size, stopFile] = process.argv.slice(2);
const [w, h, scale, mobile] = size.split(',');
const started = Date.now();
const log = (line) => fs.appendFileSync(logFile,
  `${((Date.now() - started) / 1000).toFixed(1)} ${line}\n`);

const textures = fs.readFileSync(new URL('./game.mjs', import.meta.url),
  'utf8').match(/const watchTextures = `([\s\S]*?)`;/)[1];
const version = await (await fetch(`http://127.0.0.1:${port}/json/version`))
  .json();
const conn = await connect(version.webSocketDebuggerUrl);
const { targetInfos } = await conn.send('Target.getTargets');
const target = targetInfos.find((t) => t.type === 'page');
const { sessionId } = await conn.send('Target.attachToTarget',
  { targetId: target.targetId, flatten: true });
const s = (m, p) => conn.send(m, p, sessionId);
conn.on((m) => {
  if (m.sessionId !== sessionId) return;
  if (m.method === 'Network.requestWillBeSent') {
    log(`request ${m.params.request.url.replace(/^https?:\/\/[^/]+\//, '')}`);
  } else if (m.method === 'Runtime.consoleAPICalled') {
    log(`console ${m.params.args.map((a) => a.value).join(' ')}`);
  }
});
await s('Runtime.enable');
await s('Network.enable');
await s('Network.setCacheDisabled', { cacheDisabled: true });
await s('Page.enable');
await s('Page.addScriptToEvaluateOnNewDocument', { source: textures });
await s('Emulation.setDeviceMetricsOverride', { width: Number(w),
  height: Number(h), deviceScaleFactor: Number(scale),
  mobile: mobile === 'mobile' });
if (mobile === 'mobile') {
  await s('Emulation.setTouchEmulationEnabled',
    { enabled: true, maxTouchPoints: 5 });
}
await s('Page.reload');
log(`watching at ${size}`);
const { result: perf } = await s('Performance.enable').then(() => ({
  result: null }));
void perf;
while (!fs.existsSync(stopFile)) {
  await sleep(3000);
  try {
    const r = await s('Runtime.evaluate', { returnByValue: true,
      expression: `JSON.stringify({frames: Module.wickdown &&
        Module.wickdown.frames, tex: window.__textures,
        heap: performance.memory.usedJSHeapSize})` });
    const metrics = (await s('Performance.getMetrics')).metrics;
    const pick = (name) => (metrics.find((x) => x.name === name) || {}).value;
    log(`memory ${r.result.value} jsHeapTotal=${pick('JSHeapTotalSize')}`);
  } catch (e) {
    log(`memory unreadable ${e.message}`);
  }
}
log('stopped');
process.exit(0);

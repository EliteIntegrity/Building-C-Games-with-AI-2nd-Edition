// The title in headless Edge: a fresh load with the cache off, the network
// log against the title's first frame, the title before any click, and the
// download's progress at a slowed network.
//
//   node title.mjs <url> <out> <profile> <port> [kilobytes a second]
import { start, stop, state, frames, shot, sleep } from './game.mjs';
import fs from 'node:fs';

const [url, out, profile, port, slow] = process.argv.slice(2);
fs.mkdirSync(out, { recursive: true });
const say = (...a) => console.log(...a);

const b = await start({ profile, port });
say('browser', b.edge.version);
if (slow) {
  const bytes = Number(slow) * 1024;
  await b.page.send('Network.emulateNetworkConditions', { offline: false,
    latency: 40, downloadThroughput: bytes, uploadThroughput: bytes });
  say('network slowed to', slow, 'KB/s');
}
const began = Date.now();
await b.page.send('Page.navigate', { url });
if (slow) {
  for (let i = 1; i <= 4; ++i) {
    await sleep(1500);
    const st = await state(b.page).catch(() => null);
    say('loading', i, st && st.count, st && st.loading);
    await shot(b.page, `${out}/loading-${i}.jpg`);
  }
}
const st = await frames(b.page, 1, 120000);
say('first frame after', Date.now() - began, 'ms');
await sleep(3000);
const after = await state(b.page);
say('title', JSON.stringify(after));
await shot(b.page, `${out}/title-waiting.jpg`);

// What was fetched, before and after the first frame, in order.
let before = 0;
let beforeWire = 0;
for (const r of [...b.net.values()].sort((x, y) => x.wall - y.wall)) {
  const when = r.wall < st.firstFrameWall ? 'before' : 'after ';
  if (when === 'before') {
    ++before;
    beforeWire += r.wire || 0;
  }
  const at = Math.round(r.wall - st.firstFrameWall);
  say(`  ${when} ${String(at).padStart(6)} ms`, r.status, r.encoding,
    String(r.wire).padStart(8), r.url.replace(url, ''));
}
say('requests before the first frame:', before, 'bytes on the wire:',
  beforeWire);
const later = [...b.net.values()].filter(
  (r) => r.url.includes('/later/') && r.wall < st.firstFrameWall);
say('from later before the first frame:', later.length);
say(b.logs.join('\n'));
await stop(b);

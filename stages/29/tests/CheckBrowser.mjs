// The browser check, from Part 4's review, as the owner decided it: the
// page served on this computer, in Microsoft Edge, headless and muted, with
// its cache off. It shows no request into later/ before the title's first
// frame, in a wide window and in an upright one, where the note to turn a
// phone shows first; then it plays a new expedition through its first
// fight and two more places, takes the saved run and the hash the page's
// console said with it, replays the run with the runner to that hash, and
// reloads the page to carry the run on from the title. From Part 5's
// review, it then puts each old run's save that tests/records/old keeps in
// the page's one run slot, a version 3 one last, and reloads: the console
// says what the title says of it, Carry On carries nothing on, the slot
// keeps it as it was, and a new expedition saves over it. .\check.ps1 runs
// it, with Emscripten's own Node, once the web preset has passed, where
// Edge is installed:
//
//     node tests/CheckBrowser.mjs <the page's folder> <a runner> <a folder
//         for its own files> [Edge]
//
// It serves the page itself, on 127.0.0.1, gives Edge a profile of its own
// in the system's temporary folder, and takes both away as it ends. It
// plays as simply as it can: each card it can onto an enemy, End Turn, and
// at each other place what goes on from it, such as Take None, Rest or
// Move On, by where the screens put their buttons, and Take None again
// where a place ends in cards offered, as a discovery's option can; and a
// run that ends first, as one the hero dies in does, it plays again, from a
// new expedition, up to five times. It says what it did, step by step, and
// exits with 0 if all of it was so, or else with 1, saying what wasn't.
import { spawn, spawnSync } from 'node:child_process';
import fs from 'node:fs';
import http from 'node:http';
import net from 'node:net';
import os from 'node:os';
import path from 'node:path';

const [pageFolder, runner, work, edgeArg] = process.argv.slice(2);
const EDGE = edgeArg ||
  'C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe';
const sleep = (ms) => new Promise((done) => setTimeout(done, ms));
const say = (...words) => console.log('browser check:', ...words);

// Stops the check, saying why, once Edge and the server are put away
class Failure extends Error {}
function fail(why) {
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
function serve(folder) {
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

// Edge, headless and muted, with a profile of its own, and a connection to
// its DevTools, through which a page is driven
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
async function openTab(browser) {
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
const LOAD = `(() => {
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
async function until(tab, what, test, ms = 60000) {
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
async function go(tab, url) {
  await tab.eval('window.wickdownCheckWasHere = true').catch(() => null);
  await tab.send('Page.navigate', { url });
  await until(tab, 'loaded afresh', (l) => !l.old);
}

// Loads the page afresh, and checks that nothing from later/ was fetched
// before the title's first frame, and the title's music after it
async function loadsInOrder(tab, url, where) {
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
async function clickGame(tab, x, y, hold = 40) {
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

// The run's save in the page's storage, as it's kept, and its choices
const SAVE = "localStorage.getItem('wickdown/run.txt')";
async function choices(tab) {
  const text = await tab.eval(SAVE);
  if (typeof text !== 'string') {
    return null;
  }
  const lines = text.split('\n').filter((line) => line !== '');
  const first = lines.findIndex((line) => line.startsWith('seed '));
  return lines.slice(first + 1);
}

// Whether a click made a choice: the save has more choices than these
async function after(tab, before, ms = 400) {
  const end = Date.now() + ms;
  do {
    const now = await choices(tab);
    if (now && now.length > before.length) {
      return now;
    }
    await sleep(50);
  } while (Date.now() < end);
  return null;
}

// Where the screens put what the check clicks, in game units, as their
// code lays them out: the title's buttons; the map's places, by level and
// column; the card table's hand, End Turn, the middles of up to three
// enemies, and from playtest 11 the button in a fight's end's box that
// leaves the fight, won or lost; and what goes on from the other screens
const TITLE_MIDDLE = [640, 360];
const NEW_EXPEDITION = [640, 428];
const CARRY_ON = [640, 508];
const mapPlace = (row, column) => [300 + column * 140, 104 + row * 46];
const HAND = [600, 420, 780];
const FIRST_CARD = [600, 600];
const ENEMIES = [[848, 256], [704, 256], [992, 256], [560, 256],
  [1136, 256]];
const END_TURN = [1196, 536];
const LEAVE_FIGHT = [640, 654];
const CONTINUE = [640, 666];
const TAKE_NONE = [640, 626];
const GOING_ON = [[1122, 676], [288, 375], [992, 375], [640, 448],
  [640, 520], [640, 592], [136, 208], CONTINUE];
const ENDS_A_PLACE = /^(take |skip|camp |move on|option )/;

// Plays the fight on the card table until it's over: each card it can
// onto an enemy, the one the last went onto first, then End Turn. Returns
// the choices once it's over, with the fight's end's box over the table
async function fight(tab, made) {
  let enemies = ENEMIES.slice();
  for (let turn = 0; turn < 30; ++turn) {
    let played = true;
    while (played) {
      played = false;
      for (const x of HAND) {
        for (const enemy of enemies) {
          await clickGame(tab, x, 600);
          await clickGame(tab, ...enemy);
          const now = await after(tab, made, 150);
          if (now) {
            made = now;
            played = true;
            enemies = [enemy, ...ENEMIES.filter((e) => e !== enemy)];
            break;
          }
        }
        if (played) {
          break;
        }
      }
    }
    await clickGame(tab, ...END_TURN);
    const now = await after(tab, made, 1500);
    if (!now) {
      return made;   // End Turn made no choice: the fight is over
    }
    made = now;
    await sleep(2000);
  }
  fail('a fight went on for 30 turns');
}

// Goes down from the map to a place on the level below this one, which is
// 0 above the first. A place can end in cards offered, as a discovery's
// option to take a card does, so first it takes none of them, where Take
// None is, which nothing on the map answers; then it clicks each column
// of the level until one is a place to go, a click that makes any other
// choice not counting. Returns the choices once it's gone, or null if the
// map took no click
async function goDown(tab, made, level) {
  await clickGame(tab, ...TAKE_NONE);
  const taken = await after(tab, made, 600);
  if (taken) {
    made = taken;
    say(`took none of the cards the place offered: ${taken.at(-1)}`);
  }
  for (let column = 0; column < 5; ++column) {
    await clickGame(tab, ...mapPlace(level, column));
    const now = await after(tab, made);
    if (now && now.at(-1).startsWith('path ')) {
      return now;
    }
    made = now || made;
  }
  return null;
}

// Plays a new expedition until it has been through its first fight and two
// more places. Returns "" once it has, or else how the run ended first: the
// hero dead in a fight, or a map that took no click, as the run's end shows
async function play(tab) {
  await clickGame(tab, ...TITLE_MIDDLE);
  await sleep(500);
  await clickGame(tab, ...NEW_EXPEDITION);
  let made = await choices(tab);
  for (let tries = 0; !made && tries < 50; ++tries) {
    await sleep(100);
    made = await choices(tab);
  }
  if (!made) {
    fail('New Expedition saved no run');
  }
  for (let place = 0; place < 3; ++place) {
    const went = await goDown(tab, made, place);
    if (!went) {
      return `the map took no click on level ${place + 1}, after ` +
             `${made.at(-1) || 'no choice'}`;
    }
    made = went;
    say(`went to level ${place + 1}: ${made[made.length - 1]}`);

    // A fight, if a card goes onto the enemy in the middle, or End Turn
    // ends a turn; or else whatever goes on from the place. Either click
    // may make a choice at another place, which is what goes on from it
    await sleep(1500);
    await clickGame(tab, ...FIRST_CARD);
    await clickGame(tab, ...ENEMIES[0]);
    let entered = await after(tab, made, 400);
    if (!entered) {
      await clickGame(tab, ...END_TURN);
      entered = await after(tab, made, 1500);
    }
    const first = entered ? entered[entered.length - 1] : '';
    if (/^(play |end$)/.test(first)) {
      await sleep(1000);
      made = await fight(tab, entered);
      await sleep(800);
      await clickGame(tab, ...LEAVE_FIGHT);
      await sleep(800);
      await clickGame(tab, ...CONTINUE);
      await sleep(800);
      await clickGame(tab, ...TAKE_NONE);
      const taken = await after(tab, made, 1500);
      if (!taken) {
        return 'the hero died in a fight';
      }
      made = taken;
      say(`won the fight, in ${made.length} choices so far, and took none`);
      continue;
    }
    if (entered) {
      made = entered;
    }
    let left = ENDS_A_PLACE.test(first);
    for (const spot of left ? [] : GOING_ON) {
      await clickGame(tab, ...spot);
      const now = await after(tab, made, 600);
      if (now) {
        made = now;
        if (ENDS_A_PLACE.test(made[made.length - 1])) {
          left = true;
          break;
        }
      }
    }
    if (!left) {
      fail(`nothing went on from the place on level ${place + 1}`);
    }
    say(`left the place: ${made[made.length - 1]}`);
  }
  return '';
}

// The hash the console said as the run was last saved, as the game says it
function lastHash(tab) {
  const saved = tab.said.filter((line) =>
    /^Saved the run, with the hash [0-9a-f]{16}$/.test(line));
  return saved.length > 0 ? saved[saved.length - 1].slice(-16) : null;
}

async function check() {
  fs.mkdirSync(work, { recursive: true });
  if (!fs.existsSync(path.join(pageFolder, 'index.html'))) {
    fail(`${pageFolder} has no index.html to serve`);
  }
  const server = await serve(pageFolder);
  const url = `http://127.0.0.1:${server.address().port}/`;
  const profile = fs.mkdtempSync(path.join(os.tmpdir(), 'wickdown-edge-'));
  let browser = null;
  try {
    browser = await startEdge(profile);
    const tab = await openTab(browser);

    // A wide window, then an upright one, which shows the note first
    await tab.size(1280, 720);
    await loadsInOrder(tab, url, 'in a wide window');
    await tab.size(390, 844);
    await go(tab, url);
    const note = await until(tab, 'drew the note to turn a phone',
      (l) => l.frames >= 60);
    await sleep(2000);
    const upright = await tab.eval(LOAD);
    const fetchedUpright =
      upright.fetched.filter((f) => f.name.includes('/later/'));
    if (upright.titleAt !== null || fetchedUpright.length > 0 ||
        note.loading !== 'none') {
      fail(`in an upright window, the page showed the title or fetched ` +
           `${fetchedUpright.length} file(s) from later/ while the note ` +
           `showed, or kept how far the download had got over it`);
    }
    await tab.size(1280, 720);
    const turned = await until(tab, 'showed the title once turned',
      (l) => l.titleAt !== null);
    const early = turned.fetched.filter((f) =>
      f.name.includes('/later/') && f.at < turned.titleAt);
    if (early.length > 0) {
      fail(`turned wide, the page fetched ${early[0].name} before the ` +
           `title's first frame`);
    }
    say(`in an upright window: the note, ${upright.frames} frames and ` +
        `nothing from later/, and once turned, the title, and only then ` +
        `what comes later`);

    // A new expedition, played through a fight and two more places
    // A run that ends first, as one the hero dies in does, is played
    // again, from a new expedition, and five that do fail the check
    const ended = [];
    for (let tries = 1; tries <= 5 && ended.length === tries - 1; ++tries) {
      await go(tab, url);
      await until(tab, 'showed the title to play from',
        (l) => l.titleAt !== null);
      await sleep(1000);
      const how = await play(tab);
      if (how !== '') {
        ended.push(`try ${tries}: ${how}`);
        say(`try ${tries} ended early, as ${how}, so it starts again`);
      }
    }
    if (ended.length === 5) {
      fail(`five runs ended before two places after the first fight:\n` +
           ended.join('\n'));
    }
    await sleep(1000);
    const text = await tab.eval(SAVE);
    const hash = lastHash(tab);
    if (!hash) {
      fail('the console said no hash as the run was saved');
    }
    const record = path.join(work, 'browser-run.txt');
    fs.writeFileSync(record, Buffer.from(text, 'latin1'));
    const replayed = spawnSync(runner, ['run', record], { encoding: 'utf8',
      shell: /\.(cmd|bat)$/i.test(runner) });
    const got = (replayed.stdout || '').trim();
    if (replayed.status !== 0 || got !== hash) {
      fail(`the runner replayed ${record} to "${got}", where the console ` +
           `said ${hash}. ${replayed.stderr || ''}`);
    }
    say(`took the run, ${text.split('\n').length} lines, into ${record}, ` +
        `and the runner replayed it to ${hash}, as the console said`);

    // Reloaded, the title carries it on, and the next place adds to it
    const before = await choices(tab);
    await go(tab, url);
    await until(tab, 'showed the title once reloaded',
      (l) => l.titleAt !== null);
    await sleep(1000);
    await clickGame(tab, ...TITLE_MIDDLE);
    await sleep(500);
    await clickGame(tab, ...CARRY_ON);
    await sleep(1000);
    const paths = before.filter((line) => line.startsWith('path ')).length;
    const carried = await goDown(tab, before, paths);
    if (!carried ||
        carried.slice(0, before.length).join('\n') !== before.join('\n')) {
      fail('reloaded, Carry On didn\'t carry the saved run on');
    }
    say(`reloaded, Carry On carried the run on: ` +
        `${carried[carried.length - 1]}, after its ${before.length} choices`);

    // From Part 5's review, the old saves tests/records/old keeps, each put
    // in the run's slot: one from these rules and older data, and then one
    // from version 3, the upgrade Part 5 ships. Reloaded, the title says
    // why it can't carry either on, which the game puts in the console;
    // Carry On, and a place where the map would be, change nothing; and the
    // slot keeps the save as it was, until a new expedition saves over it
    const head = text.split('\n').slice(0, 3).join('\n') + '\n';
    const olds = [
      ['run-22-before-round-3.txt', 'The saved expedition is from another ' +
       'version of the game or its data, so it can\'t be carried on.'],
      ['run-22-version-3.txt', 'The saved expedition was made with version ' +
       '3 of the rules, and these are version 4, so it can\'t be carried ' +
       'on. A new expedition will save over it.']];
    let old = '';
    for (const [name, says] of olds) {
      old = fs.readFileSync(new URL(`records/old/${name}`, import.meta.url),
        'latin1');
      await tab.eval(`localStorage.setItem('wickdown/run.txt', ` +
        `${JSON.stringify(old)})`);
      const heard = tab.said.length;
      await go(tab, url);
      await until(tab, `showed the title with ${name} saved`,
        (l) => l.titleAt !== null);
      await sleep(1000);
      if (!tab.said.slice(heard).includes(says)) {
        fail(`with ${name} saved, the console never said "${says}"`);
      }
      await clickGame(tab, ...TITLE_MIDDLE);
      await sleep(500);
      await clickGame(tab, ...CARRY_ON);
      await sleep(1000);
      await clickGame(tab, ...mapPlace(0, 2));
      await sleep(600);
      if (await tab.eval(SAVE) !== old) {
        fail(`with ${name} saved, Carry On changed the run's slot`);
      }
      say(`with ${name} saved: the title said so, Carry On carried ` +
          `nothing on, and the slot kept it as it was`);
    }
    await clickGame(tab, ...NEW_EXPEDITION);
    let fresh = null;
    for (let tries = 0; tries < 50; ++tries) {
      fresh = await tab.eval(SAVE);
      if (fresh !== old) {
        break;
      }
      await sleep(100);
    }
    if (typeof fresh !== 'string' || !fresh.startsWith(head)) {
      fail(`a new expedition didn't save over the version 3 run, whose ` +
           `slot now holds "${fresh}"`);
    }
    say('a new expedition saved over it, with this version and data');
  } finally {
    if (browser) {
      await browser.send('Browser.close').catch(() => {});
      browser.socket.close();
      await sleep(1000);
      try {
        browser.edge.kill();
      } catch {}
    }
    server.close();
    for (let tries = 0; tries < 20; ++tries) {
      try {
        fs.rmSync(profile, { recursive: true, force: true });
        break;
      } catch {
        await sleep(250);
      }
    }
  }
}

try {
  await check();
  say('passed');
  process.exit(0);
} catch (error) {
  say('FAILED:', error instanceof Failure ? error.message : error.stack);
  process.exit(1);
}

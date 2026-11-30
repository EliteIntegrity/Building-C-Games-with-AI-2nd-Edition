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
// From Chapter 30's seams, its driver of Edge and the page is
// BrowserDriver.mjs, and its play of an expedition BrowserPlay.mjs, beside
// it. From Chapter 31's review, it then packs a supply at an offer and
// plays it in the next fight, by BrowserSupply.mjs, as its comment says.
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import {
  Failure, LOAD, clickGame, fail, go, loadsInOrder, openTab, say, serve,
  sleep, startEdge, until,
} from './BrowserDriver.mjs';
import {
  CARRY_ON, NEW_EXPEDITION, SAVE, TITLE_MIDDLE, choices, goDown, lastHash,
  mapPlace, play,
} from './BrowserPlay.mjs';
import { packAndPlay } from './BrowserSupply.mjs';

const [pageFolder, runner, work, edgeArg] = process.argv.slice(2);
const EDGE = edgeArg ||
  'C:\\Program Files (x86)\\Microsoft\\Edge\\Application\\msedge.exe';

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
    browser = await startEdge(EDGE, profile);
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

    // From Chapter 31's review, a supply packed and played, live
    await packAndPlay(tab, url, runner, work);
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

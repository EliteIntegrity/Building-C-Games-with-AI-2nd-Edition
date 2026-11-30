// The browser check's live run of a supply, from Chapter 31's review, which
// tests/CheckBrowser.mjs runs once its own run and the old saves are done:
// the bot's run from the first seed from 1 that has one, as the runner's
// batch plays it, cut just before the first offer after a fight that holds
// a Used-up card and has a fight below it, is put in the page's run slot.
// Reloaded, Carry On goes to the offer, whose Pack button packs the card,
// and the save says so. Reloaded again, Carry On goes down to that fight,
// where the supply is played from the hand, and the
// save says that too; and the runner replays the save to the hash the
// page's console said, and shows the supply used up. Where it clicks is
// where the screens' code puts things, as BrowserPlay.mjs's places are.
import { spawnSync } from 'node:child_process';
import fs from 'node:fs';
import path from 'node:path';
import { clickGame, fail, go, say, sleep, until } from './BrowserDriver.mjs';
import {
  CARRY_ON, ENEMIES, SAVE, TITLE_MIDDLE, after, lastHash, mapPlace,
} from './BrowserPlay.mjs';

// Where the reward's screen puts the Pack button under the card at this
// place among this many offered, as src/screen/run/RewardCamp.cpp lays them
// out: cards 210 across and 32 apart, in the middle, from 230 down, 264
// tall, and the button 40 tall, 8 under its card
export function packAt(place, count) {
  const left = Math.trunc((1280 - (count * 210 + (count - 1) * 32)) / 2);
  return [left + place * 242 + 105, 230 + 264 + 8 + 20];
}

// Where the card table's fan puts the middle of the hand's first card, of
// this many, across, as src/screen/table/TableFan.cpp does, and how far
// down a click on it is, as BrowserPlay.mjs clicks the hand
function firstCardAt(count) {
  const step = count > 1 ? Math.min(146, Math.trunc(780 / (count - 1))) : 0;
  return [640 + Math.trunc(-(count - 1) * step / 2), 600];
}

// A point on the table above the hand and right of the caver, where a card
// picked up that needs no target is played
const ABOVE = [300, 470];

// What the runner says, which it must say with nothing refused
function runnerSays(runner, args, what) {
  const ran = spawnSync(runner, args, { encoding: 'utf8',
    shell: /\.(cmd|bat)$/i.test(runner) });
  if (ran.status !== 0) {
    fail(`the runner couldn't ${what}: ${ran.stderr || ran.stdout}`);
  }
  return (ran.stdout || '').replace(/\r/g, '');
}

// What runner show says of this record, written to this file first
function shown(runner, file, text) {
  fs.writeFileSync(file, Buffer.from(text, 'latin1'));
  return runnerSays(runner, ['show', file], `show ${file}`);
}

// The bot's run from the first seed from 1 that has one, cut just before
// the first offer after a fight that holds a card it can pack, where once
// it's packed a fight is a place the map leads to next: its seed, its text,
// its choices, the place of that card, how many cards are offered, the
// card's name, and the column of the fight below
function offerToPack(runner, work) {
  const folder = path.join(work, 'supply-batch');
  runnerSays(runner, ['batch', '5', '1', folder], 'play seeds 1 to 5');
  for (let seed = 1; seed <= 5; ++seed) {
    const lines = fs.readFileSync(path.join(folder, `run-${seed}.txt`),
      'latin1').replace(/\r/g, '').split('\n').filter((line) => line !== '');
    const first = lines.findIndex((line) => line.startsWith('seed ')) + 1;
    for (let at = first + 1; at < lines.length; ++at) {
      if (!/^(take |skip$)/.test(lines[at]) ||
          !/^(play |end$)/.test(lines[at - 1])) {
        continue;
      }
      const text = lines.slice(0, at).join('\n') + '\n';
      const said = shown(runner, path.join(work, 'supply-offer.txt'), text);
      const pack = said.match(/^ {2}pack (\d+) +Pack (.+)\.$/m);
      const below = pack && shown(runner,
        path.join(work, 'supply-packed.txt'), `${text}pack ${pack[1]}\n`);
      const fight =
        below && below.match(/^ {2}path (\d+) +Go down to the (Fight|Hard)/m);
      if (fight) {
        return { seed, text, choices: lines.slice(first, at),
          place: +pack[1], name: pack[2], column: +fight[1],
          count: (said.match(/^ {2}take \d+ /gm) || []).length };
      }
    }
  }
  fail('no run of seeds 1 to 5 has an offer after a fight with a card to ' +
       'pack, and a fight below it');
}

// Reloads the page with this save in the run's slot, or as it is, and
// carries the run on from the title
async function carryOn(tab, url, text = null) {
  if (text !== null) {
    await tab.eval(`localStorage.setItem('wickdown/run.txt', ` +
      `${JSON.stringify(text)})`);
  }
  await go(tab, url);
  await until(tab, 'showed the title to carry a run on from',
    (l) => l.titleAt !== null);
  await sleep(1000);
  await clickGame(tab, ...TITLE_MIDDLE);
  await sleep(500);
  await clickGame(tab, ...CARRY_ON);
  await sleep(1500);
}

// The live run of a supply, as the first comment says
export async function packAndPlay(tab, url, runner, work) {
  const offer = offerToPack(runner, work);
  await carryOn(tab, url, offer.text);
  await clickGame(tab, ...packAt(offer.place, offer.count));
  const packed = await after(tab, offer.choices, 2000);
  if (!packed || packed.length !== offer.choices.length + 1 ||
      packed.at(-1) !== `pack ${offer.place}`) {
    fail(`at seed ${offer.seed}'s offer, the Pack under ${offer.name} ` +
         `saved ${packed ? `"${packed.at(-1)}"` : 'nothing'}`);
  }
  say(`at seed ${offer.seed}'s offer, after ${offer.choices.length} ` +
      `choices, Pack packed ${offer.name}: ${packed.at(-1)}`);

  // Reloaded, the run goes down to the fight below
  await carryOn(tab, url);
  const level = packed.filter((line) => line.startsWith('path ')).length;
  await clickGame(tab, ...mapPlace(level, offer.column));
  const went = await after(tab, packed, 2000);
  if (!went || went.at(-1) !== `path ${offer.column}`) {
    fail(`reloaded, Carry On and the map's fight saved ` +
         `${went ? `"${went.at(-1)}"` : 'nothing'}`);
  }
  await sleep(2500);

  // The supply, first in the hand, picked up and played above it
  const table = shown(runner, path.join(work, 'supply-fight.txt'),
    await tab.eval(SAVE));
  const hand = table.match(/^Your hand, (\d+) cards?/m);
  const name = offer.name.replace(/[.*+?^${}()|[\]\\]/g, '\\$&');
  if (!hand ||
      !new RegExp(`^ {2}0 {2}${name}: .* Supply\\.$`, 'm').test(table)) {
    fail(`in the fight, the show has no supply first in the hand:\n${table}`);
  }
  // above the hand, or if it needs a target, at each enemy in turn, as
  // BrowserPlay.mjs plays its cards, until one is played
  const aims = /^ {2}play 0 +Play/m.test(table) ? [ABOVE] : ENEMIES;
  let played = null;
  for (const aim of aims) {
    await clickGame(tab, ...firstCardAt(+hand[1]));
    await sleep(300);
    await clickGame(tab, ...aim);
    played = await after(tab, went, 1500);
    if (played) {
      break;
    }
  }
  if (!played || !/^play 0( \d+)?$/.test(played.at(-1))) {
    fail(`the supply, ${offer.name}, picked up and played saved ` +
         `${played ? `"${played.at(-1)}"` : 'nothing'}`);
  }
  await sleep(1500);

  // The save, replayed, reaches the console's hash, with the supply used
  const text = await tab.eval(SAVE);
  const hash = lastHash(tab);
  const record = path.join(work, 'supply-run.txt');
  fs.writeFileSync(record, Buffer.from(text, 'latin1'));
  const got =
    runnerSays(runner, ['run', record], 'replay the supply\'s run').trim();
  if (!hash || got !== hash) {
    fail(`the runner replayed ${record} to "${got}", where the console ` +
         `said ${hash}`);
  }
  const used = shown(runner, path.join(work, 'supply-used.txt'), text);
  if (!new RegExp(`^Used up: 1 card.*\\n {2}1 x ${name}:`, 'm').test(used)) {
    fail(`the replayed run doesn't show ${offer.name} used up:\n${used}`);
  }
  say(`reloaded, it went down to a fight and played ${offer.name} from ` +
      `the hand, and the runner replayed its ${text.split('\n').length} ` +
      `lines to ${hash}, as the console said, with it used up`);
}

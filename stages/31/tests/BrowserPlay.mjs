// The browser check's play, from Chapter 30's seams, split from
// tests/CheckBrowser.mjs, which uses it: the run's save in the page's
// storage and its choices, where the screens put what the check clicks,
// and a new expedition played as simply as it can be, through its first
// fight and two more places, as the check's first comment says, by
// BrowserDriver.mjs's clicks.
import { clickGame, fail, say, sleep } from './BrowserDriver.mjs';

// The run's save in the page's storage, as it's kept, and its choices
export const SAVE = "localStorage.getItem('wickdown/run.txt')";
export async function choices(tab) {
  const text = await tab.eval(SAVE);
  if (typeof text !== 'string') {
    return null;
  }
  const lines = text.split('\n').filter((line) => line !== '');
  const first = lines.findIndex((line) => line.startsWith('seed '));
  return lines.slice(first + 1);
}

// Whether a click made a choice: the save has more choices than these
export async function after(tab, before, ms = 400) {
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
export const TITLE_MIDDLE = [640, 360];
export const NEW_EXPEDITION = [640, 428];
export const CARRY_ON = [640, 508];
export const mapPlace = (row, column) => [300 + column * 140, 104 + row * 46];
const HAND = [600, 420, 780];
const FIRST_CARD = [600, 600];
export const ENEMIES = [[848, 256], [704, 256], [992, 256], [560, 256],
  [1136, 256]];
const END_TURN = [1196, 536];
const LEAVE_FIGHT = [640, 390];
const CONTINUE = [640, 666];
// From Chapter 31, Take None is on the right, beside why taking none can be
// right, under the pack's frame
const TAKE_NONE = [1122, 662];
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
export async function goDown(tab, made, level) {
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
export async function play(tab) {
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
export function lastHash(tab) {
  const saved = tab.said.filter((line) =>
    /^Saved the run, with the hash [0-9a-f]{16}$/.test(line));
  return saved.length > 0 ? saved[saved.length - 1].slice(-16) : null;
}

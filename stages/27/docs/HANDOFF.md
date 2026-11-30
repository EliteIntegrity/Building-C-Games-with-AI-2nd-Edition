# Handover

Read this after `AGENTS.md`, the standing orders, and before anything else.
It says where things stand now, so whoever ends a session brings it up to
date before they stop: what's no longer true comes out, rather than being
added to.

## What the Game Is

Wickdown is a deckbuilder in C++20 with SDL3, for Windows and the
browser. A caver goes down a cave of three zones, twelve levels in
all, to a boss, playing cards in fights by a lamp whose Light burns down:
the Bright, the Dim and the Dark show less and less of what the enemies
mean to do. Between fights are the map's places: rewards, camps, traders,
caches and discoveries. The design is `docs/DESIGN.md`.

## How to Build and Test It

Everything is in `AGENTS.md`, under "Building and Running". The one command
a job needs before it's done is `.\check.ps1` in the project folder, which
builds the three Windows presets and, where Emscripten is in
C:\_tools\emsdk, the web's, runs every test and check in each, the three
test programs in Node too, and where Edge is, the browser check, in about
19 minutes with the presets built before. To run anything unseen and
silent, set SDL's video driver to offscreen and its audio driver to dummy.

## What Matters Most Here

- The contracts are the owner's, every file `AGENTS.md` names as one, each
  held to its hash in `tests/contracts.sha256`. No one edits one to make it
  pass; a contract that looks wrong is a question for the owner.
- The rules are plain C++ with whole numbers only, no SDL, no files and no
  clock, so a fight is its seed and its choices, and a replay reaches the
  same hash on every computer. The golden records in `tests/records`, a run
  saved in a browser among them, and the golden batch in `tests/batches`
  prove it on every build, on Windows and in Node, and the same-order check
  keeps out what two standard libraries would order differently.
- Nothing that sees a fight sees past its View, the bot among them: what
  the lamp hides isn't in the View at all.
- Every screen draws only through the Canvas, plays only through the Sound,
  and learns where it runs only from its `screen::Device`, so its tests
  need no window, no speakers and no browser.
- The documents are checked like the code. A source file opens with a
  comment that says what it's for, a part's README lists its files, and
  the map is written by the docs check, as `AGENTS.md` says.

## Where It Stands

Chapters 5 to 26 are built, on the pilot branch: a run from the title to
the boss, the same game on Windows and in a browser, the bot, the runner's
batches and its show command. Chapter 27's contract, `docs/BALANCE.md`, is
in c60be56, its tools and Round 1 in 2083287, Round 1's changes in 95477bb
(the bot takes Gear, the cold from turn 30, rules version 4, the Hammer at
14) and their golden files in bd67886, and Round 2's in 38d5b77 and
f1c8f17, as `docs/balance/round-2.md` says. The owner's three mended forms
after it, Single Jack+, Gaff Hook+ and Lantern Swing+, are made, not yet
committed, with the golden files the data's fingerprint reaches.

## What's Under Way

- The owner's look at the mended forms and the golden files after them.
- Whenever a branch merges, any new source file needs its first comment,
  its README line, and the map written again, as `AGENTS.md` says.
- The worktrees beside this folder, pilot-run, pilot-table, pilot-content
  and pilot-web, are builders' copies. Leave them alone.

## What's Next

Round 3, as `docs/BALANCE.md` says, with these numbers; then "How It
Arrives" in `docs/ARCHITECTURE.md`.

## Good to Know Now

- Round 2, in `docs/balance/round-2.md`: with its changes, the base batch
  won 2,118 of 10,000, 21.2%, and every target is met but no card better
  left untaken; Lantern Swing and Gaff Hook are worse again with the other
  cards changed, and the bot never plays the 7 darkening cards. No run is
  stopped any more, with the cold, and every mended card is better.
- The page, out/build/web/Wickdown, needs a web server. In Node, the
  programs get Windows' side of the assets, as `docs/SAME.md` says.
- When the rules or the data change on purpose, the golden files are made
  again, as "After a Change" in `docs/BALANCE.md` says, the browser's run
  by the browser check, run by hand.
- The browser check plays the page in `.\check.ps1`, a new run each time,
  kept nowhere. Throwaway harnesses: `out/ch23/try` runs the game offscreen,
  `out/playtest4/shots` draws fights, and `out/ch26/firstbatch` plays seeds.
- The files in `docs/reviews` are history, kept as they were written.

## Your First Task

A builder sent with a brief has its first task already: the brief comes
first, and it says what to read and do. Without one, before you change
anything, explain back how one part works, from its README and its code:
how a choice made on the card table, such as playing Pick Swing at the
Pale Crawler, becomes a Choice, how the fight makes it and what it
returns, and how the table plays the Events back, beat by beat, with their
cues, naming the files each step is in. Then wait for the owner's yes, or
their corrections, before your first change.

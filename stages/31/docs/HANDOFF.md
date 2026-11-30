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

Chapters 5 to 30 are built, on the pilot branch: a run from the title to
the boss, the same game on Windows and in a browser, the bot, the runner's
batches and show, balancing by the numbers, `docs/BALANCE.md`, the Field
Journal, `docs/JOURNAL.md`, what a player is told, `docs/WORDS.md`, the
card table's look restored from the first build's, merged as cdeac82 with
its seams in 8e678b3, Chapter 30's shipping, `docs/SHIP.md`, aa22c95, and
Part 6's look check, its review's fixes and playtest 12's look, to 50103d1.

This copy is the branch supplies, from pilot at aa22c95, with Chapter 31's
one-use supplies, "Supplies" in `docs/DESIGN.md`, never merged into pilot:
contract 08f18d5, build 7e7685d, soak 9df305a and Codex's review c2ba45c,
as `docs/WORDS.md` and `docs/DECISIONS.md` say. With pilot at 50103d1 in,
it's stage 30 plus the supplies; the reward's shorter cards make playtest
12's one-size paintings a little narrower than the card.

## What's Under Way

- The merge of pilot at 50103d1, staged, for the owner's look and commit.
- Whenever a branch merges, any new source file needs its first comment,
  its README line, and the map written again, as `AGENTS.md` says.
- Beside this folder are pilot and other copies. Leave them alone.

## What's Next

The owner's check of Chapter 31's lead, its commits and its evidence.
What pilot waits on comes here by a merge like this one.

## Good to Know Now

- With Round 3's changes, the base batch over 20,000 seeds won 5,475,
  27.4%; Crowbar, Splinter and Spare Wick wait for a second player, as
  `docs/balance/round-3.md` says.
- The page, out/build/web/Wickdown, needs a web server.
- When the rules or the data change on purpose, the golden files are made
  again, as "After a Change" in `docs/BALANCE.md` says, the browser's run
  by the browser check, run by hand, each golden fight record with the new
  fingerprint on its `data` line, and `tests/batches/limelight-18190.txt`
  as `AGENTS.md` shows. A long job made before its manifest can't resume.
- The browser check plays the page in `.\check.ps1`, a new run each time.
  Throwaway harnesses are in `out/`, such as `out/readability`'s pictures.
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

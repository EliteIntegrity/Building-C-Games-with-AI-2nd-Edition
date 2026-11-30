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

- The contracts are the owner's: the tests in `tests/contracts`, the shared
  headers, `docs/DATA.md`, `docs/DOCS.md`, `docs/PLATFORM.md`,
  `docs/WEB.md`, `docs/SAME.md` and the docs check's own tests, each held
  to its hash in `tests/contracts.sha256`. No one edits one to make it
  pass; a contract that looks wrong is a question for the owner.
- The rules are plain C++ with whole numbers only, no SDL, no files and no
  clock, so a fight is its seed and its choices, and a replay reaches the
  same hash on every computer. The golden records in `tests/records`, a run
  saved in a browser among them, prove it on every build, on Windows and
  in Node, and the same-order check keeps out what two standard libraries
  would order differently.
- Nothing that sees a fight sees past its View: what the lamp hides isn't
  in the View at all.
- Every screen draws only through the Canvas, plays only through the Sound,
  and learns where it runs only from its `screen::Device`, so its tests
  need no window, no speakers and no browser.
- The documents are checked like the code. A source file opens with a
  comment that says what it's for, a part's README lists its files, and
  the map is written by the docs check, as `AGENTS.md` says.

## Where It Stands

Chapters 5 to 25 are built, on the pilot branch, the last in 6d510e9, with
the book's Chapter 25 test from cd25795: a run from the title down the map
to the boss, the same game on Windows and in a browser, with the practice
fights, the dev screen, saves after every choice, the sound and music, the
paintings and the documents' check. The fixes for Codex's review of Part
4, `docs/reviews/part4.md`, are made, not yet committed, as the last entry
in `docs/DECISIONS.md` says, the browser check, `tests/CheckBrowser.mjs`,
among them.

## What's Under Way

- Whenever a branch merges, any new source file needs its first comment,
  its README line, and the map written again, as `AGENTS.md` says.
- The worktrees beside this folder, pilot-run, pilot-table, pilot-content
  and pilot-web, are builders' copies. Leave them alone.

## What's Next

"How It Arrives" in `docs/ARCHITECTURE.md`, from Chapter 26, the bot and
the runner's batches, in the order the owner's briefs give.

## Good to Know Now

- The page, out/build/web/Wickdown, needs a web server. In Node, the
  programs get Windows' side of the assets, as "Every Test in Node" and
  "The Pictures in Node" in `docs/SAME.md` say.
- When the rules change on purpose, the run saved in a browser is made
  again in one, as "The Same Records" in `docs/SAME.md` says. Chapter 25's
  builder played it in headless Edge, muted, with the scripts in the
  Chapter 24 evidence folder copied to the temp folder, and took the save
  from the page's storage with the last hash its console said.
- The browser check plays the page in `.\check.ps1`, a new run each time,
  kept nowhere; nothing else reaches the browser's side. `out/ch23/try`,
  a throwaway harness, runs the real game through the real main callbacks
  offscreen, with scripted events, saving frames; `out/playtest4/shots`
  draws fights. Build either after windows-debug, with the build tools
  started, with CMake and Ninja in its own folder. Older harnesses, such
  as `out/ch24/sound_try`, may not build.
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

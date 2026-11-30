# Handover

Read this after `AGENTS.md`, the standing orders, and before anything else.
It says where things stand now, so whoever ends a session brings it up to
date before they stop: what's no longer true comes out, rather than being
added to.

## What the Game Is

Wickdown is a deckbuilder in C++20 with SDL3, for Windows first and the
browser later. A caver goes down a cave of three zones, twelve levels in
all, to a boss, playing cards in fights by a lamp whose Light burns down:
the Bright, the Dim and the Dark show less and less of what the enemies
mean to do. Between fights are the map's places: rewards, camps, traders,
caches and discoveries. The design is `docs/DESIGN.md`.

## How to Build and Test It

Everything is in `AGENTS.md`, under "Building and Running". The one command
a job needs before it's done is `.\check.ps1` in the project folder, which
builds the three presets and runs every test and check in each. It takes
ten minutes or more, six to nine of them the AddressSanitizer build's tests,
which play the real sound into memory. To run anything unseen and silent,
set SDL's video driver to offscreen and its audio driver to dummy first,
as "Building and Running" shows.

## What Matters Most Here

- The contracts are the owner's: the tests in `tests/contracts`, the shared
  headers, `docs/DATA.md`, `docs/DOCS.md` and the docs check's own tests,
  each held to its hash in `tests/contracts.sha256`. No one edits one to
  make it pass; a contract that looks wrong is a question for the owner.
- The rules are plain C++ with whole numbers only, no SDL, no files and no
  clock, so a fight is its seed and its choices, and a replay reaches the
  same hash on every computer. The golden records in `tests/records` prove
  it on every build.
- Nothing that sees a fight sees past its View: what the lamp hides isn't
  in the View at all.
- Every screen draws only through the Canvas and plays only through the
  Sound, so its tests need no window and no speakers.
- The documents are checked like the code. A source file opens with a
  comment that says what it's for, a part's README lists its files, and
  the map is written by the docs check, as `AGENTS.md` says.

## Where It Stands

Chapters 5 to 22 are built, on the pilot branch. A run goes from the
title down the map to the boss, every fight on the card table, with the
practice fights from the title, the dev screen, taking a card back, saving
after every choice and the expedition log. Chapter 20 brought the sound and
the music, following the Light, and Chapter 21 the paintings: the caver,
the enemies, every card, the caves and the title, each at its own shape.

Chapter 22, the documents, is committed: the docs check,
`tests/CheckDocs.cmake`, written to `docs/DOCS.md`; a first comment in
every source file; a README in each part's folder, which took over what
`AGENTS.md` said of each part; the map, `docs/MAP.md`, written by the
check; and this handover. The run branch is merged since, with the first
build's Chapter 16 and 20 tests as a second check, and three of its rules
adopted, as "The Book's Tests" in `docs/ARCHITECTURE.md` says.

## What's Under Way

- Playtest 4's fixes, from the owner's brief, are done, not committed:
  text drawn at the window's own scale, one button look with four states
  (`screen/Buttons.h`), blows by kind (`table/Blows.h`), a "Next" plate,
  the hand answering while a choice plays out, the lamp's note along the
  bar, an enemy's numbers under its panel, and paintings shrunk smoothly
  from halvings. No rule or record changed. Pictures are in
  `out/playtest4/pictures`.
- Whenever a branch merges, any new source file needs its first comment,
  its part's README a line for it, and the map writing again, with the
  command in `AGENTS.md`; the docs check says so if anything's missed.
- The worktrees beside this folder, pilot-run, pilot-table and
  pilot-content, are the builders' copies from Part 3. Leave them alone.

## What's Next

What `docs/ARCHITECTURE.md` lists under "How It Arrives": the bot and the
runner's balance batches, in Chapters 26 and 27, and settings and shipping
in Chapter 29, in the order the owner's briefs give them.

## Good to Know Now

- There's no picture mode in the game yet. To look at the table without a
  window, `out/playtest4/shots` is a throwaway harness that draws fights
  at 1920 by 1080, as a maximized window does, into the folder it's given.
  It links the libraries the windows-debug build made, so build that
  first, then configure it with CMake and Ninja in its own folder, with the
  build tools started. The older harnesses in `out/` may not build.
- The files in `docs/reviews` are history, kept as they were written.

## Your First Task

Before you change anything, explain back how one part works, from its
README and its code: say how a choice made on the card table, such as
playing Pick Swing at the Pale Crawler, becomes a Choice, how the fight
makes it and what it returns, and how the table plays the Events back,
beat by beat, with their cues, naming the files each step is in. Then wait
for the owner's yes, or their corrections, before your first change.

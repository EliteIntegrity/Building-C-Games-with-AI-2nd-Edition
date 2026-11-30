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
builds the three presets and runs every test and check in each: on 27
November, 9 minutes, with the presets built before, 7 of them the
AddressSanitizer build's two test programs, which play the real sound into
memory. To run anything unseen and silent, set SDL's video driver to
offscreen and its audio driver to dummy first, as "Building and Running"
shows.

## What Matters Most Here

- The contracts are the owner's: the tests in `tests/contracts`, the shared
  headers, `docs/DATA.md`, `docs/DOCS.md`, `docs/PLATFORM.md` and the docs
  check's own tests, each held to its hash in `tests/contracts.sha256`. No
  one edits one to make it pass; a contract that looks wrong is a question
  for the owner.
- The rules are plain C++ with whole numbers only, no SDL, no files and no
  clock, so a fight is its seed and its choices, and a replay reaches the
  same hash on every computer. The golden records in `tests/records` prove
  it on every build.
- Nothing that sees a fight sees past its View: what the lamp hides isn't
  in the View at all.
- Every screen draws only through the Canvas, plays only through the Sound,
  and learns where it runs only from its `screen::Device`, so its tests
  need no window, no speakers and no browser.
- The documents are checked like the code. A source file opens with a
  comment that says what it's for, a part's README lists its files, and
  the map is written by the docs check, as `AGENTS.md` says.

## Where It Stands

Chapters 5 to 23 are built, on the pilot branch: a run from the title down
the map to the boss, with the practice fights, the dev screen, saves after
every choice, the sound and music, the paintings and the documents' check.
Chapter 23's code, behind the owner's contract in `541282b`, is committed
in a5c6e0d: Windows plays as before but for F11, which switches full
screen, and the game's apps are `game::DeviceApp`s, as the game's README
says. The book's Chapter 23 tests are copied into `tests/book` as a second
check, with `.\check.ps1` passing, not committed, for the owner's review:
of 7, 4 pass and 3 fail as marked, as `docs/ARCHITECTURE.md` says.

## What's Under Way

- Whenever a branch merges, any new source file needs its first comment,
  its part's README a line for it, and the map writing again, with the
  command in `AGENTS.md`; the docs check says so if anything's missed.
- The worktrees beside this folder, pilot-run, pilot-table and
  pilot-content, are the builders' copies from Part 3. Leave them alone.

## What's Next

Once the owner commits the second check, the browser's build, Chapter 24, as
`docs/PLATFORM.md` says: `platform::inBrowser()`'s answer there, in
`src/platform/Browser.cpp`; the two saves in the page's local storage,
behind `src/platform/Saves.cpp`; the page that fills the window, with no
scroll or zoom; and the download, under 15 MB to the title. Then "How It
Arrives" in `docs/ARCHITECTURE.md`, in the order the owner's briefs give.

## Good to Know Now

- No test reaches the browser's side. `out/ch23/try`, a throwaway harness,
  runs the real game through the real main callbacks offscreen, on
  Windows' device or, with its own `inBrowser()`, a browser's, with
  scripted events, saving frames; `out/playtest4/shots` draws fights. Build
  either after windows-debug, with the build tools started, with CMake and
  Ninja in its own folder. Older harnesses in `out/` may not build.
- A page may go full screen only at a click, so `switchFullScreen()` is
  called as the title's click is handled; Chapter 24 should check that
  SDL's browser backend honors it from there.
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

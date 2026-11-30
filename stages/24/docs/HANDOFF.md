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
builds the three Windows presets and, where Emscripten is in
C:\_tools\emsdk, the web's, and runs every test and check in each, in about
11 minutes with the presets built before. To run anything unseen and
silent, set SDL's video driver to offscreen and its audio driver to dummy.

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
Chapter 24's contract is committed in 19611c6, and its shared builder's
work, the assets' Windows side and the canvas and the sound through them,
in cb629a1, and the browser's build in aef221e, as the platform's README
says. Every test of the contract passes, and a run was played in headless
Edge from the title to the boss's fight, at a phone's size.
`docs/WEB-CHANGES.md` has two new entries for the owner: four switches
Clang warns of, which the web's build lets stand as warnings meanwhile, and
Escape, which a browser won't let start the sound. The book's Chapter 24
test, copied into `tests/book` and not committed, asks that same question
of Escape, as "The Book's Tests" in `docs/ARCHITECTURE.md` says.

## What's Under Way

- Whenever a branch merges, any new source file needs its first comment,
  its part's README a line for it, and the map writing again, with the
  command in `AGENTS.md`; the docs check says so if anything's missed.
- The worktrees beside this folder, pilot-run, pilot-table, pilot-content
  and pilot-web, are builders' copies. Leave them alone.

## What's Next

The owner's answers to entries 6 and 7 in `docs/WEB-CHANGES.md`. Then
Chapter 25: CTest runs `tests` and `canvas_tests` in Node too, settling
entries 4 and 5. Then "How It Arrives" in `docs/ARCHITECTURE.md`, in the
order the owner's briefs give.

## Good to Know Now

- The page, out/build/web/Wickdown, needs a web server. In Node there's no
  page, so every asset is ready and no picture is given; the programs read
  the computer's own files, and catch doctest's throws, as on Windows.
- No test reaches the browser's side. `out/ch23/try`, a throwaway harness,
  runs the real game through the real main callbacks offscreen, on
  Windows' device or, with its own `inBrowser()`, a browser's, with
  scripted events, saving frames; `out/playtest4/shots` draws fights. Build
  either after windows-debug, with the build tools started, with CMake and
  Ninja in its own folder. `out/ch24/sound_try/build.ps1` runs the real
  sound with assets ready only as it says. Older harnesses may not build.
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

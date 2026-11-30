# The Builder's Report, Chapter 6

A fresh Claude instance (Claude Opus 5.5, as a Claude Code subagent), given only the game's folder on `main`, the standing orders, the documents they point to, and the brief, on 10 November 2026. Before it started, the reader's own step was committed: Chapter 6's contract, replacing Chapter 5's in `src/rules` and `tests/contracts`. It took 25 minutes, 66 tool uses and about 300,000 tokens. Its pictures of the fight are in `shots`. Its report, word for word:

---

I've written the code behind Chapter 6's headers, and the game is now the playable fight you described. Every test passes, Chapter 5's included, in both Debug and Release, and I changed nothing in any header in `src/rules`. Nothing is committed.

## One rule the contract doesn't cover
The tests don't say what happens when the draw pile runs out. The design says to shuffle the discard pile, but shuffling arrives in Chapter 7. With your deck the Crawler can't otherwise die: turn 1 deals at most 15 of its 24 health, turn 2 is all Braces, and turn 3 would have no cards.

So the discard pile becomes the new draw pile in the order its cards were discarded. On turn 3 you draw your five Pick Swings again and finish it. `Event.h` has no event for this, so it happens silently. If Chapter 7 wants one (say, `Shuffled`), that's a change to a shared header and your call.

## What changed
- **Rules** (`src/rules`):
  - `Catalog.cpp` adds `findCard` and the two cards, using the design's text.
  - The new `Card.cpp` holds `needsTarget`.
  - `Fight.cpp` does the deck in order with each copy numbered from 1, Stamina, Guard, targets, the hand discarded at the end of a turn, and winning.
  - `checkSetup` now names unknown cards.
  - `describe()` is in a new `Describe.cpp`, so `Fight.cpp` has room for Chapter 7.
- **Game** (`src/game`):
  - The screen shows your hand, health, Guard and Stamina, the draw and discard pile counts, the Crawler's health, the last eight events, and a line saying what to do next.
  - Clicking an attack lifts it and outlines the Crawler; clicking the Crawler then plays it. Clicking the attack again, or empty space, puts it back. Brace plays straight away, and cards you can't pay for are faded.
  - A win shows "You won!" and a Start Again button where the hand was.
  - To keep files under 500 lines, the drawing is split across the new `DebugDraw`, `DebugText` and `DebugWords` files. `main.cpp` now holds the deck.
- **Runner**: it uses the same deck and names every event kind.
- **Build lists**:
  - `tests/CMakeLists.txt` was missing `Chapter06Tests.cpp`, so those tests weren't running at all; I added it.
  - `tests/CheckIncludes.cmake` now lists `Card.h` and `Effect.h` as vocabulary headers, as `AGENTS.md` says a new shared header should be. Please confirm that's where you want them.
- **`AGENTS.md`**: two notes for the next session.
  - A new test file must go in `tests/CMakeLists.txt`; if it's left out, CTest still reports everything passed.
  - How to start the game without a window appearing.

## How I checked it
- **Builds and tests:** both presets build with every warning treated as an error, and `ctest` passes in both: 17 test cases, 116 checks, plus the include check.
- **Runner:** its output shows the deck coming round again in order on turn 3.
- **Screen:** I drew it to pictures with a throwaway program while clicking through a whole fight: choosing and putting back, three hits, running out of Stamina, three Braces, Guard running out, the kill, the win and Start Again. Starting again gives exactly the opening screen. The 16 pictures are in `C:\LCPPBBG\WITH AI\game\out\shots\pictures`; git ignores that folder, so delete it when you like.
- **The real game:** `Wickdown.exe` started off-screen in both builds and was still running after three seconds.
- **Style:** no line is over 80 characters, and the largest file is 398 lines.

## Other choices I made without being told
- Unspent Stamina is lost: each turn sets it to 3, which the tests require.
- A Stamina event is logged only when the number actually changes.
- When the killing blow lands, the events run: the death, the card going to the discard pile, then the win.
- The damage event records the health actually lost, so the last swing on a Crawler with 4 health left logs 4.
- `describe()` writes out the whole state plus every choice and event, so the "refused choice changes nothing" test would also catch a stray event.

To try it, build `windows-debug` and run `Wickdown.exe`. Swing three times, end the turn, play the Braces, end the turn, then swing twice to win.

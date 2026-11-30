# Job 2's Builder's Report, Chapter 29

29 November 2026. A fresh builder, from `job2-brief.md`, in `pilot`, while the canvas's builder worked in `pilot-canvas` and the journal list's in `pilot-journal-list`. The lead looked at its pictures and committed it as `91de5ff`, then merged the canvas (`5d31258`) and the journal's list (`f207a80`) after it, settling the documents' conflicts by hand. On its questions, the lead decided: the health bars go red, as the first build's are, and a risen or picked-up card rises less, so it never hides an enemy's health, both in Job 6; the Moth Queen stands, as her painting sits; the nine new creatures' sizes stand; and its notes for the later jobs went into their brief. The harness's counters: 319 tool uses, about 104 minutes and 583,996 tokens. What it said, word for word:

---

Job 2 (the layout) is done and not committed, in about 1 hour 40 minutes. The final `.\check.ps1` passed on all four presets (windows-debug, windows-release, windows-asan, web) and the browser check in Edge, in 26 minutes. No golden record or batch changed, and nothing in a run changed.

## The layout now

- **One row on the floor.** Up to five enemies stand in one row, each in an equal-width place (`enemyBoxes(count)`), at its own size from a new table of creatures' sizes in `CreatureSizes.cpp`. The caver is 162 tall, as in the first build. The Drip Bat is 104, the Swarm Mother 180 (now larger than the caver) and The Unlit 200.
  - The Drip Bat and the Wick Moth fly 66 above the floor.
  - When two creatures side by side would come within 4 units of each other, every second one steps back 64 higher at 0.8 size and is drawn first. If even that isn't enough, all of them shrink alike.
  - No real fight in the data is crowded enough to trigger this. A test uses five Deep Wardens to prove it works.
- **The caver.** The panel and the word "You" are gone. Stamina, finds and Gear in play are in a slim block at the top left, with a dark backing only as big as the words. The health bar, Guard and statuses are under the caver's feet. The bar marks the damage the shown attacks would take: Bleed first, then hits past Guard, allowing for Exposed running out. Nothing is marked where no attack's number shows, as in the Dim and the Dark.
- **Under each enemy's feet:** "X / Y health", then "Guard N" (also "Guard 0") and the status chips that fit on that row. A "+N" chip stands for the rest, and its tip explains them.
- **Above each creature:** the name, with room under it for the "Arrived" tab. Names in a row sit level, above its tallest creature. Above the name, `TableBubble` gets a `BubbleBox` sized to what the next move says, with its tail pointing down. I didn't touch the bubble's drawing.
- **Clicks** find a creature by its place's column plus its figure, front row first, and still work after a death. The aimed target's whole column is lit, as before.
- **Buttons moved.** The enemies' feet now take the row End Turn and Undo were in. End Turn and Undo are now in the corner right of the hand, above the discard pile. "Used up" is under the draw pile. The reason Undo can't be used is a line under the bar, where the first build had its Undo line.
- **Text sizes** are all the book's sizes.

## Files changed

**Mine:** `TableLayout.h` and `.cpp`, `TableFigures.cpp`, `TableHero.cpp`, `TableEnemies.cpp`, and the new `CreatureSizes.h` and `.cpp`. Tests: `CardTableTests.cpp`, `EnemyPanelTests.cpp`, `TablePictureTests.cpp`, and one line in `FightScreenTests.cpp`.

**Others, kept small:**
- **`TableFan.cpp` (new):** the fan's three functions moved out of `TableLayout.cpp` unchanged, to keep that file under 500 lines.
- **`Playback.cpp`:** a card played at an enemy now waits over its figure where it's drawn now.
- **`Tips.cpp` and `Tips.h`:** the "+N" tip also explains the caver's statuses.
- **`HandPointerTests.cpp`:** one test assumed a risen card covers Undo, which no longer happens. I replaced it with a test that no card, at rest or risen, ever reaches End Turn or Undo, and kept its click checks.
- **`tests/CheckBrowser.mjs`:** the End Turn click moved from (1180, 480) to (1196, 536). The first full check failed on this alone; the second passed.
- **`TableDraw.h`:** comments only.
- **Documents:** the table's `CMakeLists.txt` and `README.md`, `docs/MAP.md` (rewritten by the docs check), a new 29 November entry in `docs/DECISIONS.md`, and `docs/HANDOFF.md` (exactly 100 lines).

**Tests:** I wrote the new tests first. Against the old layout, 7 of the 8 new cases failed; the eighth, the sizes table, can't compile without its new file. The caver's "+N" tip test failed without the `Tips.cpp` change. Now 849 tests pass, and the book's tests pass apart from their marked expected failures.

## Pictures

The pairs are in `%TEMP%\wickdown-job2-pairs`, before (e1e9fa7) on the left and after on the right, each with a `_small` copy. They cover one, three and five enemies, the Dim, the Dark, aiming, a hand of nine, the practice fight at turns 1 and 4, a lost fight, and the phone page. `compare.txt` is beside them. The raw pictures are in `<scratchpad>\job2`.

I drew them with Job 0's seeded program and `pics.py`. The after side used copies of the survey's plans with only the End Turn click moved, since End Turn has moved. Of 20 pictures, the 10 of the table differ. The other 10 have 0 pixels different: title, map, reward, trader, camp, mend, discovery, journal, dev screen and run end. In the phone pair the hand differs because the page's practice fight isn't seeded, as Job 0 found.

## For you to decide

1. **A risen or picked-up card covers part of an enemy's health block.** Its top is at 472, so it hides the Guard row and part of the health bar of the enemy above it until it's played or put back. Lowering `LIFT` to about 20 would keep the bars visible but change the fan's rise slightly, so I left it.
2. **Health bars are still the old bone colour, not red.** `Palette.h` says red is damage's colour. The damage to come is marked in that red.
3. **The Moth Queen stands on the floor,** because her painting sits. Only the Drip Bat and Wick Moth fly.
4. **Sizes for the nine creatures new to the book's game:** last_lamplighter 196, moth_queen, stone_eater and cave_shade 176, pale_twin and pale_listener 164, pale_leech and silt_crab 150, dust_beetle 110.
5. **For the other jobs:**
   - `TableEffects.cpp` (Job 4) has a short-box branch that is now never taken, and a stale comment.
   - The `compact` comment on `BubbleBox` in `TableBubble.h` (Job 3) is also stale.
   - The "You've lost." banner covers The Unlit's name (Job 6's dialog).
   - The Undo reason line is right-aligned under the lamp, because `TablePiles` draws it that way (Job 6 may centre it).
   - The book's Chapter 28 account of the table now differs.

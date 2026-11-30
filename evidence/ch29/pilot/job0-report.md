# Job 0's Builder's Report, Chapter 29

29 November 2026. A fresh builder, from `job0-brief.md`, in `pilot`, while the canvas's contract writer worked in `pilot-canvas`. The lead reviewed it and committed it as `e1e9fa7`. The harness's counters: 135 tool uses, about 47 minutes and 344,268 tokens. What it said, word for word:

---

Job 0 is done and not committed. Nothing on screen or in a run changed, and `.\check.ps1` passed on all four presets (windows-debug, windows-release, windows-asan and web), plus the browser check in Edge, in 24 minutes. It took about 50 minutes.

**What moved where**
- **The lamp:** "Light N", its pips and the three band labels moved out of `TableHero.cpp` into `TableLamp.cpp` and `TableLamp.h` as `drawLamp(canvas, scene, box)`. `drawBar()` calls it with `LIGHT_AREA`, so the lamp is drawn in the box it's handed.
- **The next move:** everything that draws it moved out of `TableEnemies.cpp` into `TableBubble.cpp` and `TableBubble.h`: the plate, its dashes and tail, the caption, the words, the parts and "hits twice". It is now `drawNextMove(canvas, scene, place, const BubbleBox&, strength)`. `nextMoveOf()` moved with it and is now public, because the layout still uses it to make room.
- **The piles and buttons:** these moved out of `TableHero.cpp` into `TablePiles.cpp`. The button helper they share with the bar became `drawTableButton()`, declared in `TableDraw.h`.
- **The cave's life:** `TableAmbience.h` and `TableAmbience.cpp` hold an `Ambience` class whose update and draw do nothing yet. `CardTable` owns one. `update()` now runs the old body, renamed `takeIn()`, then moves the ambience on. `draw()` draws it after `drawFigures()` and before `lightScreen()`.
- **The test:** "An enemy's next move says its kind in words, with no mark beside it" moved word for word into `tests/screen/table/NextMoveTests.cpp`, with copies of the helpers it uses. There are still 843 test cases.
- **Documents:** the files' first comments, `src/screen/table/README.md`, both CMake lists and the map (written again by the docs check) are updated. I also updated `docs/HANDOFF.md`, as AGENTS.md asks, keeping it at 100 lines: I took out the "gone, or going" note about the old worktrees (they are gone) and added pilot-canvas and Job 0.

**Where the plan didn't fit, and what I chose**
1. **The bubble's box.** The layout works out the plate's insides (caption, words, parts lines, hits) together with the panel, in `enemyParts()`, and one test reads `parts.intention`. So `TableBubble.h` defines a `BubbleBox`: the plate, plus where those rows go inside it. `TableEnemies.cpp` fills it from the layout. This struct is the one point where the layout job and the bubble job meet. If the bubble job wants different row sizes or plate depth, the layout job has to agree, because that arithmetic stays in `TableLayout.cpp`.
2. **The log button.** It is drawn by the bar, but uses the same helper as End Turn and Undo. I made the helper public in `TablePiles.cpp` rather than moving the log button, which would have changed the drawing order.
3. **The pips.** `drawPips` stays in `Icons.cpp`, which is the bubble job's file, because the caver's Stamina pips use it too. The lamp job should draw its grouped pips and lamp icon inside `TableLamp.cpp` rather than change `drawPips`.
4. **The test about the panel and the next move** (old lines 212–256) stays in `EnemyPanelTests.cpp`. It checks the order of the panel and the plate, which is the layout's. The panel tests find each plate by the caption "Next move", so if the bubble job changes that caption, it touches the layout job's tests.
5. **Shared files.** `TableDraw.h`, `CardTable.h` and `CardTable.cpp` changed, though they aren't in Job 0's list. `TableDraw.h` isn't in any job's list.

**The pictures**
I drew all 20 of the survey's Windows pictures, from its 16 plans in the order and with the cuts its logs used. I made the 60 bot runs again with the c694a9f runner; they are byte-identical to the survey's.
- **With the survey's program unchanged:** 17 of 20 have 0 pixels different between before and after. The other three are the practice fight at turn 1, at turn 4, and the journal it teaches. Those three also differ between two runs both at c694a9f, because a practice fight's seed comes from SDL's random numbers, which are never seeded.
- **With the seed fixed:** I added one change to a copy of the scratch picture program, an environment variable that seeds SDL's random numbers. With it, all 20 of 20 pictures have 0 pixels different, and the saves the runs left are identical.
- **The web pictures:** I compared the survey's c694a9f page with the page `check.ps1` built. The dark start, the title and the fight picker have 0 pixels different. The fight differs only in the hand, which is the same random-seed effect; the survey's own picture differs from a fresh c694a9f run in the same place.

**Constraints:** no golden record or batch changed. I kept to 8 processors or fewer, ran everything unseen and silent, and touched nothing in pilot-canvas, `src/screen/draw`, `tests/contracts`, `C:\_tools` or the Desktop. One note: the docs check writes `docs/MAP.md` with Windows line endings, and git will convert them when it's committed.

Everything is in `<scratchpad>\job0`. The pictures are in `shots-before1`, `shots-before2`, `shots-after`, `shots-before-s`, `shots-after-s`, `web-before` and `web-after`; the scripts are `pics.py` and `compare.py`, and the check's output is `check.log`.
